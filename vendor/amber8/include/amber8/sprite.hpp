#pragma once
#include "canvas.hpp"
#include "result.hpp"
#include <array>
#include <cstring>

namespace amber8 {
enum class Mask : std::uint8_t { None, Binary };

namespace detail {
constexpr std::uint64_t spriteBytes(std::uint64_t count, Mask mask) {
    return count*3 + (mask==Mask::Binary ? (count+7)/8 : 0);
}
}

// A validated, non-owning view. The caller keeps the payload alive.
class SpriteView {
    template<unsigned, unsigned, Mask> friend struct Sprite;
    const std::uint8_t* pixels_;
    Size size_;
    Mask mask_;
    std::size_t colorBytes_;

    constexpr SpriteView(const std::uint8_t* pixels, Size size, Mask mask)
        : pixels_(pixels), size_(size), mask_(mask),
          colorBytes_(std::size_t(size.width)*size.height*3) {}

    constexpr bool quarterTurn(Rotation r) const {
        return r==Rotation::Deg90 || r==Rotation::Deg270;
    }

    void render(Surface& c, Point origin, int scale,
                Flip flip, Rotation rotation, Opacity opacity) const {
        if (!scale || !opacity.value() || !c.clip_.width) return;
        // Clip in destination space first. A tiny viewport into a large sprite
        // should only visit source cells that can reach the framebuffer.
        using Wide = std::int64_t;
        const Wide left = c.clip_.x-c.ox_-origin.x, top = c.clip_.y-c.oy_-origin.y;
        const int w = size_.width, h = size_.height;
        const Wide firstX = std::max<Wide>(0,left)/scale;
        const Wide firstY = std::max<Wide>(0,top)/scale;
        const Wide lastX = std::min<Wide>(quarterTurn(rotation) ? h : w,
                                         (left+c.clip_.width+scale-1)/scale);
        const Wide lastY = std::min<Wide>(quarterTurn(rotation) ? w : h,
                                         (top+c.clip_.height+scale-1)/scale);
        if (firstX>=lastX || firstY>=lastY) return;
        Rect batch{};
        for (int y=int(firstY); y<lastY; ++y) {
            for (int x=int(firstX); x<lastX; ++x) {
                // Invert rotation, then source flips. Mask and color share this lookup.
                int u=x, v=y;
                switch (rotation) {
                    case Rotation::Deg0: break;
                    case Rotation::Deg90: u=y; v=h-1-x; break;
                    case Rotation::Deg180: u=w-1-x; v=h-1-y; break;
                    case Rotation::Deg270: u=w-1-y; v=x; break;
                }
                if (flip==Flip::Horizontal || flip==Flip::Both) u=w-1-u;
                if (flip==Flip::Vertical || flip==Flip::Both) v=h-1-v;
                int rgb = at(u,v);
                if (rgb<0) continue;
                c.fill(origin.x+Wide(x)*scale, origin.y+Wide(y)*scale, scale, scale,
                       Color{unsigned(rgb)},opacity.value(),&batch);
            }
        }
        c.record(batch);
    }

public:
    static constexpr std::size_t headerSize = 8;
    static constexpr std::uint8_t version = 2;

    static constexpr Result<SpriteView> fromRaw(const std::uint8_t* bytes, std::size_t length,
                                               Size size, Mask mask=Mask::None) {
        if (size.width<=0 || size.width>65535 || size.height<=0 || size.height>65535)
            return Error::InvalidDimensions;
        if (mask!=Mask::None && mask!=Mask::Binary) return Error::InvalidFormat;
        const auto required = detail::spriteBytes(std::uint64_t(size.width)*size.height,mask);
        if (required>SIZE_MAX-headerSize) return Error::InvalidDimensions;
        if (!bytes || length<required) return Error::IncompleteData;
        if (length>required) return Error::InvalidFormat;
        return SpriteView(bytes,size,mask);
    }

    static constexpr Result<SpriteView> fromBytes(const std::uint8_t* bytes, std::size_t length) {
        if (!bytes || length<headerSize) return Error::IncompleteData;
        if (bytes[0]!='A' || bytes[1]!='8') return Error::InvalidFormat;
        if (bytes[2]!=version) return Error::UnsupportedVersion;
        if (bytes[3]&0xfb) return Error::InvalidFormat;
        Size size{bytes[4]+256*bytes[5],bytes[6]+256*bytes[7]};
        return fromRaw(bytes+headerSize,length-headerSize,size,bytes[3] ? Mask::Binary : Mask::None);
    }

    constexpr const std::uint8_t* data() const { return pixels_; }
    constexpr bool masked() const { return mask_==Mask::Binary; }
    constexpr std::size_t payloadSize() const {
        return detail::spriteBytes(std::uint64_t(size_.width)*size_.height,mask_);
    }
    constexpr Size size(SpriteStyle style = {}) const {
        int w=size_.width*style.scale.value(), h=size_.height*style.scale.value();
        return quarterTurn(style.rotation) ? Size{h,w} : Size{w,h};
    }
    constexpr int at(unsigned x,unsigned y) const {
        if (x>=unsigned(size_.width) || y>=unsigned(size_.height)) return -1;
        const auto i = std::size_t(y)*size_.width+x;
        if (masked() && !(pixels_[colorBytes_+i/8] & (1u<<(i%8)))) return -1;
        const auto* p = pixels_+3*i;
        return (int(p[0])<<16) | (int(p[1])<<8) | p[2];
    }

    // Host supplies the destination and handles file I/O. Support overlapping buffers.
    Result<std::size_t> writeTo(std::uint8_t* out, std::size_t capacity) const {
        const auto n = payloadSize();
        if (!out || capacity<headerSize+n) return Error::BufferTooSmall;
        std::memmove(out+headerSize,pixels_,n);
        out[0]='A'; out[1]='8'; out[2]=version;
        out[3]=masked() ? 4 : 0;
        out[4]=std::uint8_t(size_.width); out[5]=std::uint8_t(size_.width>>8);
        out[6]=std::uint8_t(size_.height); out[7]=std::uint8_t(size_.height>>8);
        return headerSize+n;
    }

    void draw(Surface& c, Point origin, SpriteStyle style = {}) const {
        render(c,origin,style.scale.value(),style.flip,style.rotation,style.opacity);
    }
};

inline void Surface::blit(const SpriteView& image, Rect src, Point at) {
    const Size size=image.size();
    const auto area=blitArea({0,0,size.width,size.height},src,at);
    const auto d=area.dest;
    if (!d.width) return;
    Rect batch{};
    for (int y=0;y<d.height;++y) {
        auto row=frame_->pixels+std::size_t(d.y+y)*frame_->bounds.width+d.x;
        int first=d.width, last=-1;
        for (int x=0;x<d.width;++x) {
            int rgb=image.at(area.source.x+x,area.source.y+y);
            if (rgb<0) continue;
            row[x]=std::uint32_t(rgb);
            first=std::min(first,x);
            last=x;
        }
        if (last>=0) batch=detail::enclosing(batch,{d.x+first,d.y+y,last-first+1,1});
    }
    record(batch);
}

// RGB triples in row order, followed by an optional LSB-first opacity mask.
template<unsigned W, unsigned H, Mask M=Mask::None>
struct Sprite {
    static_assert(W && H && W<=65535 && H<=65535);
    static_assert(M==Mask::None || M==Mask::Binary);
    static constexpr std::uint64_t count = std::uint64_t(W)*H;
    static_assert(detail::spriteBytes(count,M)<=SIZE_MAX-SpriteView::headerSize);
    std::array<std::uint8_t,detail::spriteBytes(count,M)> data{};

    constexpr SpriteView view() const & { return SpriteView(data.data(),{W,H},M); }
    SpriteView view() const && = delete;
    constexpr int at(unsigned x,unsigned y) const { return view().at(x,y); }
    constexpr Size size(SpriteStyle style = {}) const { return view().size(style); }

    void draw(Surface& c, Point origin, SpriteStyle style = {}) const {
        view().draw(c,origin,style);
    }
    void draw(Surface& c, Point origin, Scale scale, Opacity opacity=Opacity{1}) const {
        draw(c,origin,SpriteStyle{scale,Flip::None,Rotation::Deg0,opacity});
    }
};
}
