#pragma once
#include "canvas.hpp"
#include "result.hpp"
#include <array>
#include <cstring>

namespace amber8 {
enum class Depth : std::uint8_t { One=1, Two=2, Three=3 };

namespace detail {
// Compute plane lengths before converting to host sizes, including on ARMv6.
constexpr std::uint64_t planeBytes(std::uint64_t count, unsigned bits) {
    return (count*bits+7)/8;
}
constexpr int spriteShade(unsigned index, unsigned bits) {
    const unsigned max = (1u<<bits)-1;
    return int((index*7+max/2)/max);
}
}

// A validated, non-owning view. The caller keeps the payload alive.
class SpriteView {
    template<unsigned, unsigned, unsigned, bool> friend struct Sprite;
    const std::uint8_t* pixels_;
    Size size_;
    Depth depth_;
    bool masked_;
    std::size_t colorBytes_;

    constexpr SpriteView(const std::uint8_t* pixels, Size size, Depth depth, bool masked)
        : pixels_(pixels), size_(size), depth_(depth), masked_(masked),
          colorBytes_(detail::planeBytes(std::uint64_t(size.width)*size.height,unsigned(depth))) {}

    constexpr bool quarterTurn(Rotation r) const {
        return r==Rotation::Deg90 || r==Rotation::Deg270;
    }

    void render(Surface& c, Point origin, const Ramp& colors, int scale,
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
                int index = at(u,v);
                if (index<0) continue;
                c.fill(origin.x+Wide(x)*scale, origin.y+Wide(y)*scale, scale, scale,
                       colors[detail::spriteShade(index,unsigned(depth_))],opacity.value(),&batch);
            }
        }
        c.record(batch);
    }

public:
    static constexpr std::size_t headerSize = 8;
    static constexpr std::uint8_t version = 1;

    static constexpr Result<SpriteView> fromRaw(const std::uint8_t* bytes, std::size_t length,
                                               Size size, Depth depth, bool masked=false) {
        if (size.width<=0 || size.width>65535 || size.height<=0 || size.height>65535)
            return Error::InvalidDimensions;
        if (unsigned(depth)<1 || unsigned(depth)>3) return Error::InvalidDepth;
        const auto count = std::uint64_t(size.width)*size.height;
        const auto required = detail::planeBytes(count,unsigned(depth))
                            + (masked ? detail::planeBytes(count,1) : 0);
        if (required>SIZE_MAX-headerSize) return Error::InvalidDimensions;
        if (!bytes || length<required) return Error::IncompleteData;
        if (length>required) return Error::InvalidFormat;
        return SpriteView(bytes,size,depth,masked);
    }

    static constexpr Result<SpriteView> fromBytes(const std::uint8_t* bytes, std::size_t length) {
        if (!bytes || length<headerSize) return Error::IncompleteData;
        if (bytes[0]!='A' || bytes[1]!='8') return Error::InvalidFormat;
        if (bytes[2]!=version) return Error::UnsupportedVersion;
        if (bytes[3]&0xf8) return Error::InvalidFormat;
        Size size{bytes[4]+256*bytes[5],bytes[6]+256*bytes[7]};
        return fromRaw(bytes+headerSize,length-headerSize,size,Depth(bytes[3]&3),(bytes[3]&4)!=0);
    }

    constexpr const std::uint8_t* data() const { return pixels_; }
    constexpr Depth depth() const { return depth_; }
    constexpr bool masked() const { return masked_; }
    constexpr std::size_t payloadSize() const {
        auto count = std::uint64_t(size_.width)*size_.height;
        return colorBytes_ + (masked_ ? detail::planeBytes(count,1) : 0);
    }
    constexpr Size size(SpriteStyle style = {}) const {
        int w=size_.width*style.scale.value(), h=size_.height*style.scale.value();
        return quarterTurn(style.rotation) ? Size{h,w} : Size{w,h};
    }
    constexpr int at(unsigned x,unsigned y) const {
        if (x>=unsigned(size_.width) || y>=unsigned(size_.height)) return -1;
        const auto i = std::uint64_t(y)*size_.width+x;
        if (masked_ && !(pixels_[colorBytes_+i/8] & (1u<<(i%8)))) return -1;
        const auto pos = i*unsigned(depth_);
        unsigned raw = pixels_[pos/8];
        if (pos%8+unsigned(depth_)>8) raw |= unsigned(pixels_[pos/8+1])<<8;
        return int((raw>>(pos%8)) & ((1u<<unsigned(depth_))-1));
    }

    // Host supplies the destination and handles file I/O. Support overlapping buffers.
    Result<std::size_t> writeTo(std::uint8_t* out, std::size_t capacity) const {
        const auto n = payloadSize();
        if (!out || capacity<headerSize+n) return Error::BufferTooSmall;
        std::memmove(out+headerSize,pixels_,n);
        out[0]='A'; out[1]='8'; out[2]=version;
        out[3]=std::uint8_t(unsigned(depth_) | (masked_ ? 4 : 0));
        out[4]=std::uint8_t(size_.width); out[5]=std::uint8_t(size_.width>>8);
        out[6]=std::uint8_t(size_.height); out[7]=std::uint8_t(size_.height>>8);
        return headerSize+n;
    }

    void draw(Surface& c, Point origin, SpriteStyle style = {}) const {
        draw(c,origin,c.palette().shades,style);
    }
    void draw(Surface& c, Point origin, const Ramp& colors, SpriteStyle style) const {
        render(c,origin,colors,style.scale.value(),style.flip,style.rotation,style.opacity);
    }
};

// Rows run together, least significant bits first. Mask bit one means opaque.
template<unsigned W, unsigned H, unsigned Bits, bool Masked=false>
struct Sprite {
    static_assert(W && H && W<=65535 && H<=65535);
    static_assert(Bits>=1 && Bits<=3);
    static constexpr unsigned depth=Bits;
    static constexpr std::size_t count = std::size_t(W)*H;
    static constexpr std::size_t bytes = detail::planeBytes(count,Bits);
    std::array<std::uint8_t,bytes+(Masked ? detail::planeBytes(count,1) : 0)> data{};

    constexpr SpriteView view() const & { return SpriteView(data.data(),{W,H},Depth(Bits),Masked); }
    SpriteView view() const && = delete;
    constexpr int at(unsigned x,unsigned y) const { return view().at(x,y); }
    static constexpr int shade(unsigned index) { return detail::spriteShade(index,Bits); }
    constexpr Size size(SpriteStyle style = {}) const { return view().size(style); }

    void draw(Surface& c, Point origin, SpriteStyle style = {}) const {
        view().draw(c,origin,style);
    }
    void draw(Surface& c, Point origin, const Ramp& colors, SpriteStyle style) const {
        view().draw(c,origin,colors,style);
    }
    void draw(Surface& c, Point origin, Scale scale, Opacity opacity=Opacity{1}) const {
        view().render(c,origin,c.palette().shades,scale.value(),Flip::None,Rotation::Deg0,opacity);
    }
};
}
