#pragma once
// Drawing adapted from Phosphor a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE).
#include "color.hpp"
#include "result.hpp"
#include <cstring>
#include "style.hpp"
#include "shapes.hpp"
#include "invalidation.hpp"
#include "typography.hpp"
#include <algorithm>
#include <vector>

namespace amber8 {
class CanvasView;
class SpriteView;
enum class Mask : std::uint8_t;
template<unsigned, unsigned, Mask> struct Sprite;

// Borrowed 0x00RRGGBB words. Count and row stride are in pixels.
// The caller keeps this source alive and separate from the destination.
class PixelView {
    friend class Surface;
    const std::uint32_t* pixels_;
    Size size_;
    int stride_;

    constexpr PixelView(const std::uint32_t* pixels, Size size, int stride)
        : pixels_(pixels), size_(size), stride_(stride) {}
public:
    static constexpr Result<PixelView> fromRaw(const std::uint32_t* pixels,
                                                std::size_t count, Size size, int stride) {
        if (size.width<=0 || size.height<=0 || stride<size.width)
            return Error::InvalidDimensions;
        const auto needed = std::uint64_t(size.height-1)*stride + size.width;
        if (needed>SIZE_MAX/sizeof(*pixels)) return Error::InvalidDimensions;
        if (!pixels || count<needed) return Error::IncompleteData;
        return PixelView(pixels,size,stride);
    }
    constexpr Size size() const { return size_; }
};

// Canvas and its non-owning views share this drawing interface.
class Surface {
    friend class Canvas;
    friend class CanvasView;
    friend class SpriteView;
    friend class ListView;
    using Wide = std::int64_t;
    struct Frame {
        std::uint32_t* pixels;
        Rect bounds;
        DirtyRegions repaint, pending;
    };
    Frame* frame_;
    int w_, h_;
    Wide ox_, oy_;
    Rect clip_; // Absolute framebuffer coordinates, including ancestor clipping.

    Surface(Frame* frame, Rect clip, Wide x, Wide y, int w, int h)
        : frame_(frame), w_(w), h_(h), ox_(x), oy_(y), clip_(clip) {}
    Surface(const Surface&) = default;
    Surface& operator=(const Surface&) = default;

    Rect clipped(Wide x, Wide y, int w, int h) const {
        x += ox_;
        y += oy_;
        Wide left = std::max<Wide>(clip_.x, x);
        Wide right = std::min<Wide>(clip_.x + clip_.width, x+w);
        Wide top = std::max<Wide>(clip_.y, y);
        Wide bottom = std::min<Wide>(clip_.y + clip_.height, y+h);
        if (left >= right || top >= bottom) return {};
        return {int(left), int(top), int(right-left), int(bottom-top)};
    }

    struct BlitArea {
        Point source;
        Rect dest; // Absolute framebuffer coordinates.
    };

    // Keep the displacement between corresponding pixels when either side clips.
    BlitArea blitArea(Rect available, Rect src, Point at) const {
        if (src.empty() || !available.width || !clip_.width) return {};
        Wide x=std::max(src.x,available.x), y=std::max(src.y,available.y);
        Wide right=std::min(Wide(src.x)+src.width,Wide(available.x)+available.width);
        Wide bottom=std::min(Wide(src.y)+src.height,Wide(available.y)+available.height);
        if (right<=x || bottom<=y) return {};
        auto dst=clipped(at.x+x-src.x,at.y+y-src.y,int(right-x),int(bottom-y));
        if (!dst.width) return {};
        return {{int(src.x+Wide(dst.x)-ox_-at.x),int(src.y+Wide(dst.y)-oy_-at.y)},dst};
    }

    void copyRows(const std::uint32_t* pixels, int stride, Point src, Rect dst) {
        const int pitch=frame_->bounds.width;
        // Overlapping rows in one canvas must be visited away from the overwrite.
        const bool reverse=pixels==frame_->pixels && dst.y>src.y;
        for (int i=0;i<dst.height;++i) {
            int y=reverse ? dst.height-1-i : i;
            auto from=pixels+std::size_t(src.y+y)*stride+src.x;
            auto to=frame_->pixels+std::size_t(dst.y+y)*pitch+dst.x;
            std::memmove(to,from,std::size_t(dst.width)*sizeof(*to));
        }
        record(dst);
    }

    // Complex primitives accumulate one visible bound instead of one region per pixel.
    void record(Rect r) { frame_->pending.add(r, frame_->bounds); }

    void fill(Wide x, Wide y, int w, int h, Color c, double opacity, Rect* batch = nullptr) {
        auto r = clipped(x, y, w, h);
        if (!r.width || !(opacity > 0)) return;
        if (!frame_->pending.full()) {
            if (batch) *batch = detail::enclosing(*batch, r);
            else record(r);
        }
        const auto stride = frame_->bounds.width;
        auto start = frame_->pixels + std::size_t(r.y)*stride + r.x;
        if (opacity >= 1 && r.width == stride) {
            std::fill_n(start, std::size_t(stride)*r.height, c.value());
            return;
        }
        for (int row = 0; row < r.height; ++row) {
            auto p = start + std::size_t(row)*stride;
            if (opacity >= 1) std::fill_n(p, r.width, c.value());
            else for (int i = 0; i < r.width; ++i) p[i] = blend(Color{p[i]}, c, opacity).value();
        }
    }
    // Convex shapes have one span per row. Remove the interior before
    // blending so even a thick corner receives opacity exactly once.
    template<class Shape>
    void shape(Shape geometry, Color color, Opacity opacity, int stroke) {
        if (!clip_.width || !opacity.value()) return;
        Rect batch{};
        Wide left = clip_.x-ox_, top = clip_.y-oy_;
        Wide last = std::min(top+clip_.height, geometry.bottom());
        for (Wide y = std::max(top, geometry.top()); y < last; ++y) {
            auto span = geometry.row(y);
            auto draw = [&](Wide x1, Wide x2) {
                x1 = std::max(x1,left);
                x2 = std::min(x2,left+clip_.width);
                if (x1 < x2) fill(x1,y,int(x2-x1),1,color,opacity.value(),&batch);
            };
            if (stroke && y-stroke >= geometry.top() && y+stroke < geometry.bottom()) {
                auto above = geometry.row(y-stroke), below = geometry.row(y+stroke);
                Wide a = std::max({span.left+stroke, above.left, below.left});
                Wide b = std::min({span.right-stroke, above.right, below.right});
                if (a < b) {
                    draw(span.left, a);
                    draw(b, span.right);
                    continue;
                }
            }
            draw(span.left, span.right);
        }
        record(batch);
    }
protected:
    ~Surface() = default;
public:
    int width() const { return w_; }
    int height() const { return h_; }
    Rect bounds() const { return {0, 0, w_, h_}; }
    CanvasView region(Rect area);
    void invalidate() { invalidate(bounds()); }
    void invalidate(Rect area) {
        if (area.empty()) return;
        auto r = clipped(area.x, area.y, area.width, area.height);
        frame_->repaint.add(r, frame_->bounds);
        frame_->pending.add(r, frame_->bounds);
    }
    void clear(Color color = Color{}, Opacity opacity = Opacity{1}) {
        fill(0, 0, w_, h_, color, opacity.value());
    }
    void pixel(Point p, Color color = Color{0xffffff}, Opacity opacity = Opacity{1}) {
        fill(p.x, p.y, 1, 1, color, opacity.value());
    }
    void rect(Rect bounds, Color color = Color{0xffffff}, Opacity opacity = Opacity{1}) {
        if (!bounds.empty())
            fill(bounds.x, bounds.y, bounds.width, bounds.height, color, opacity.value());
    }
    void line(Point from, Point to, Color color = Color{0xffffff}, StrokeWidth width = StrokeWidth{1},
              Opacity opacity = Opacity{1}) {
        drawLine(from.x, from.y, to.x, to.y, color, width.value(), opacity.value());
    }
    void blit(PixelView image, Rect src, Point at) {
        auto area=blitArea({0,0,image.size_.width,image.size_.height},src,at);
        if (area.dest.width) copyRows(image.pixels_,image.stride_,area.source,area.dest);
    }
    void blit(const Surface& image, Rect src, Point at) {
        auto visible=image.clip_;
        if (!visible.width) return;
        visible.x=int(visible.x-image.ox_);
        visible.y=int(visible.y-image.oy_);
        auto area=blitArea(visible,src,at);
        if (!area.dest.width) return;
        Point start{int(area.source.x+image.ox_),int(area.source.y+image.oy_)};
        copyRows(image.frame_->pixels,image.frame_->bounds.width,start,area.dest);
    }
    void blit(const SpriteView& image, Rect src, Point at);
    template<unsigned W, unsigned H, Mask M>
    void blit(const Sprite<W,H,M>& image, Rect src, Point at) {
        blit(image.view(),src,at);
    }
    template<class Image>
    void sprite(const Image& image, Point at, SpriteStyle style = {}) {
        image.draw(*this, at, style);
    }
    void text(std::string_view label, Point at, const TextStyle& style = {});
    void text(std::string_view label, Rect box, const TextStyle& style = {});

    void outline(Rect box, Color color=Color{0xffffff}, StrokeWidth width=StrokeWidth{1},
                 Opacity opacity=Opacity{1}) {
        if (!box.empty()) shape(detail::RoundedBox{box,0}, color, opacity, width.value());
    }
    void roundRect(Rect box, CornerRadius radius, Color color=Color{0xffffff}, Opacity opacity=Opacity{1}) {
        if (!box.empty()) shape(detail::RoundedBox{box,radius.forSize(box.size())}, color, opacity, 0);
    }
    void roundRect(Rect box, CornerRadius radius, Color color, StrokeWidth width, Opacity opacity=Opacity{1}) {
        if (!box.empty()) shape(detail::RoundedBox{box,radius.forSize(box.size())}, color, opacity, width.value());
    }
    void ellipse(Rect box, Color color=Color{0xffffff}, Opacity opacity=Opacity{1}) {
        if (!box.empty()) shape(detail::Ellipse{box}, color, opacity, 0);
    }
    void ellipse(Rect box, Color color, StrokeWidth width, Opacity opacity=Opacity{1}) {
        if (!box.empty()) shape(detail::Ellipse{box}, color, opacity, width.value());
    }
    void circle(Point center, int radius, Color color=Color{0xffffff}, Opacity opacity=Opacity{1}) {
        if (radius < 0) return detail::invalidDrawingValue();
        shape(detail::Circle{center,radius}, color, opacity, 0);
    }
    void circle(Point center, int radius, Color color, StrokeWidth width, Opacity opacity=Opacity{1}) {
        if (radius < 0) return detail::invalidDrawingValue();
        shape(detail::Circle{center,radius}, color, opacity, width.value());
    }
    void triangle(Point a, Point b, Point c, Color color=Color{0xffffff}, Opacity opacity=Opacity{1}) {
        shape(detail::Triangle{a,b,c}, color, opacity, 0);
    }
    void triangle(Point a, Point b, Point c, Color color, StrokeWidth width, Opacity opacity=Opacity{1}) {
        shape(detail::Triangle{a,b,c}, color, opacity, width.value());
    }

private:
    // Clip along the dominant axis without changing Phosphor's division rounding.
    void drawLine(int x, int y, int endX, int endY, Color c, int weight, double opacity) {
        if (weight <= 0 || !clip_.width) return;
        Wide dx = Wide(endX)-x, dy = Wide(endY)-y;
        Wide ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        bool horizontal = ax >= ay;
        Wide start = horizontal ? Wide(x)+ox_-clip_.x : Wide(y)+oy_-clip_.y;
        Wide limit = horizontal ? clip_.width : clip_.height;
        bool forward = (horizontal ? dx : dy) >= 0;
        Wide first = forward ? 1-weight-start : start-limit+1;
        Wide last = forward ? limit-1-start : start+weight-1;
        Wide n = std::max(ax, ay);
        if (!n) return fill(x, y, weight, weight, c, opacity);
        Rect batch{};
        Wide prevX = 0, prevY = 0;
        for (Wide i = std::max<Wide>(0, first); i <= std::min(n, last); ++i) {
            Wide u = std::uint64_t(ax)*i/n, v = std::uint64_t(ay)*i/n;
            Wide px = x + (dx < 0 ? -u : u), py = y + (dy < 0 ? -v : v);
            if (weight == 1 || opacity >= 1 || i == std::max<Wide>(0, first)) {
                fill(px, py, weight, weight, c, opacity, &batch);
            } else {
                // Successive stamp positions differ by at most one on each axis.
                if (px != prevX)
                    fill(px < prevX ? px : px+weight-1, py, 1, weight, c, opacity, &batch);
                if (py != prevY)
                    fill(std::max(px,prevX), py < prevY ? py : py+weight-1,
                         weight-int(px!=prevX), 1, c, opacity, &batch);
            }
            prevX = px;
            prevY = py;
        }
        record(batch);
    }

    void paintLine(std::string_view label, bool dots, Wide x, Wide y, const TextStyle& style) {
        if (!clip_.width || !style.opacity.value()) return;
        Rect batch{};
        const int scale = style.scale.value();
        const int spacing = style.spacing.value();
        const Color c = style.color;
        const double opacity = style.opacity.value();
        Wide pen = x;
        const auto shades = style.weight == font::Weight::Bold ? ramp(c) : Ramp{};
        auto paint = [&](int dx,int dy,int w,int h,int shade) {
            fill(pen+dx,Wide(y)+dy,w,h,shades[shade],opacity,&batch);
        };
        while ((!label.empty() || dots) && pen < clip_.x+Wide(clip_.width)-ox_) {
            if (label.empty()) {
                label = "...";
                dots = false;
            }
            auto code = font::decode(label);
            if (font::selector(code)) continue;
            font::detail::Glyph g(code);
            if (g.heavy(style)) {
                font::detail::bold(g.letter(),g.symbol ? 0 : g.ascii,scale,spacing!=0,paint);
            } else if (auto symbol = g.symbol) {
                for (int r=0; r<symbol->height; ++r) {
                    auto row=font::rows[symbol->offset+r];
                    for (int b=0; b<symbol->width; ++b)
                        if (row & (1 << (symbol->width-b-1)))
                            fill(pen+b*scale, y+r*scale, scale, scale, c, opacity, &batch);
                }
            } else {
                auto bits = font::glyph[font::chars.find(g.ascii)];
                for (int r = 0; r < 7; ++r) {
                    // Clip and track one horizontal run at a time.
                    unsigned row = (bits >> ((6-r)*8)) & 31;
                    for (int b = 0; b < 5;) {
                        if (!(row & (16 >> b))) { ++b; continue; }
                        int first = b++;
                        while (b < 5 && (row & (16 >> b))) ++b;
                        fill(pen+first*scale, y+(r+g.drop)*scale,
                             (b-first)*scale, scale, c, opacity, &batch);
                    }
                }
            }
            pen += g.advance(style);
        }
        record(batch);
    }
};

class CanvasView : public Surface {
    friend class Surface;
    using Surface::Surface;
};

inline CanvasView Surface::region(Rect area) {
    if (area.empty() || !clip_.width)
        return {frame_, {}, 0, 0, std::max(0, area.width), std::max(0, area.height)};
    return {frame_, clipped(area.x, area.y, area.width, area.height),
            ox_+area.x, oy_+area.y, area.width, area.height};
}

namespace detail {
inline std::int64_t halfFloor(std::int64_t n) { return n/2 - (n%2 < 0); }
}

inline void Surface::text(std::string_view label, Point at, const TextStyle& style) {
    if (label.empty() || !clip_.width) return;
    if (style.horizontal==HorizontalAlign::Left && style.vertical==VerticalAlign::Top &&
        label.find('\n')==std::string_view::npos && label.find('\r')==std::string_view::npos) {
        paintLine(label,false,at.x,at.y,style);
        return;
    }
    Wide top = at.y;
    if (style.vertical!=VerticalAlign::Top) {
        Wide height = font::height(label,style);
        top += style.vertical==VerticalAlign::Middle ? detail::halfFloor(-height) : -height;
    }
    font::detail::layout(label,{INT32_MAX,INT32_MAX},style,[&](const auto& line,Wide y) {
        Wide x = at.x;
        if (style.horizontal==HorizontalAlign::Center) x += detail::halfFloor(-line.metrics.width);
        if (style.horizontal==HorizontalAlign::Right) x -= line.metrics.width;
        paintLine(line.body,line.dots,x,top+y,style);
    });
}

inline void Surface::text(std::string_view label, Rect box, const TextStyle& style) {
    auto view = region(box);
    if (label.empty() || !view.clip_.width) return;
    Wide top = 0;
    if (style.vertical!=VerticalAlign::Top) {
        Wide spare = box.height-font::measure(label,box.size(),style).height;
        top = style.vertical==VerticalAlign::Middle ? spare/2 : spare;
    }
    font::detail::layout(label,box.size(),style,[&](const auto& line,Wide y) {
        Wide spare = box.width-line.metrics.width;
        Wide x = style.horizontal==HorizontalAlign::Center ? detail::halfFloor(spare)
               : style.horizontal==HorizontalAlign::Right ? spare : 0;
        view.paintLine(line.body,line.dots,x,top+y,style);
    });
}

class Canvas : public Surface {
    std::vector<std::uint32_t> pixels_;
    Frame storage_;

    void bind(int w, int h) {
        storage_.pixels = pixels_.data();
        storage_.bounds = {0, 0, w, h};
        static_cast<Surface&>(*this) = Surface(&storage_, storage_.bounds, 0, 0, w, h);
    }
public:
    explicit Canvas(std::uint16_t width = 640, std::uint16_t height = 360)
        : Surface(nullptr, {}, 0, 0, 0, 0), pixels_(std::size_t(width)*height) {
        bind(width, height);
        invalidate();
    }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    Canvas(Canvas&& other) noexcept : Canvas(0, 0) { *this = std::move(other); }
    Canvas& operator=(Canvas&& other) noexcept {
        if (this != &other) {
            pixels_ = std::move(other.pixels_);
            storage_ = std::exchange(other.storage_, Frame{});
            bind(other.width(), other.height());
            other.bind(0, 0);
        }
        return *this;
    }
    Canvas clone() const {
        Canvas copy(width(), height());
        std::copy(pixels_.begin(), pixels_.end(), copy.pixels_.begin());
        return copy;
    }
    std::uint32_t* data() { return pixels_.data(); }
    const std::uint32_t* data() const { return pixels_.data(); }
    bool needsRepaint() const { return !storage_.repaint.empty(); }
    DirtyRegions consumeRepaint() { return std::exchange(storage_.repaint, {}); }
    const DirtyRegions& pending() const { return storage_.pending; }

    // Commit only the submitted batch. Writes during the callback remain pending.
    template<class Present>
    bool present(Present&& submit) {
        if (pending().empty()) return true;
        auto batch = std::exchange(storage_.pending, {});
        struct Retry {
            Canvas& canvas;
            const DirtyRegions& batch;
            bool success = false;
            ~Retry() {
                if (!success)
                    for (auto r : batch) canvas.storage_.pending.add(r, canvas.bounds());
            }
        } retry{*this, batch};
        retry.success = submit(static_cast<const std::uint32_t*>(data()), std::as_const(batch));
        return retry.success;
    }
};
}
