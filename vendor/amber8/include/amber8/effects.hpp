#pragma once
// Experimental presentation filter. Keep this opt-in and outside amber8.hpp.
#include "canvas.hpp"

namespace amber8 {
class Effects {
    Canvas& source_;
    Opacity glow_{0}, scanlines_{0};
    std::vector<std::uint32_t> output_;

    void filter(const std::uint32_t* pixels, Rect region) {
        const int w = source_.width(), h = source_.height();
        const unsigned glow = unsigned(glow_.value()*256+.5);
        const unsigned dim = unsigned((1-scanlines_.value())*256+.5);
        for (int y=region.y; y<region.y+region.height; ++y) {
            const unsigned gain = (y&1) ? dim : 256;
            for (int x=region.x; x<region.x+region.width; ++x) {
                auto i = std::size_t(y)*w+x;
                auto rgb = pixels[i];
                if (!glow && gain==256) {
                    output_[i] = rgb;
                    continue;
                }
                std::uint32_t result = 0;
                for (unsigned shift : {0u,8u,16u}) {
                    auto channel = [&](std::size_t j) { return (pixels[j] >> shift)&255u; };
                    unsigned value = channel(i);
                    if (glow) {
                        unsigned neighbors = (x ? channel(i-1) : 0) + (x+1<w ? channel(i+1) : 0)
                                           + (y ? channel(i-w) : 0) + (y+1<h ? channel(i+w) : 0);
                        value = std::min(255u, value + ((neighbors*glow+512)>>10));
                    }
                    result |= ((value*gain+128)>>8) << shift;
                }
                output_[i] = result;
            }
        }
    }

public:
    explicit Effects(Canvas& canvas) : source_(canvas) {}
    Effects(const Effects&) = delete;
    Effects& operator=(const Effects&) = delete;

    // Allocate only on configuration, never while drawing or presenting.
    void configure(Opacity glow, Opacity scanlines) {
        if (glow.value()==glow_.value() && scanlines.value()==scanlines_.value()) return;
        if (glow.value() || scanlines.value())
            output_.resize(std::size_t(source_.width())*source_.height());
        else std::vector<std::uint32_t>().swap(output_);
        glow_ = glow;
        scanlines_ = scanlines;
        source_.invalidate();
    }

    template<class Present>
    bool present(Present&& submit) {
        if (output_.empty()) return source_.present(std::forward<Present>(submit));
        Rect bounds = source_.bounds();
        if (output_.size() != std::size_t(bounds.width)*bounds.height) return false;
        return source_.present([&](const std::uint32_t* pixels, const DirtyRegions& changes) {
            DirtyRegions expanded;
            for (Rect r : changes) {
                if (glow_.value()) {
                    int x = std::max(0,r.x-1), y = std::max(0,r.y-1);
                    r = {x,y,std::min(bounds.width,r.x+r.width+1)-x,
                             std::min(bounds.height,r.y+r.height+1)-y};
                }
                expanded.add(r,bounds);
            }
            for (auto r : expanded) filter(pixels,r);
            return submit(std::as_const(output_).data(), std::as_const(expanded));
        });
    }
};
}
