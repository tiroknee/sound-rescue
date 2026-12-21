#pragma once
#include "geometry.hpp"
#include <array>
#include <utility>

namespace amber8 {
class Invalidation {
    bool dirty_ = true;
public:
    void invalidate() { dirty_ = true; }
    bool consume() { return std::exchange(dirty_, false); }
};

namespace detail {
// Inputs are already clipped to the framebuffer.
inline Rect enclosing(Rect a, Rect b) {
    if (!a.width) return b;
    int x = std::min(a.x, b.x), y = std::min(a.y, b.y);
    return {x, y, std::max(a.x+a.width, b.x+b.width)-x,
                  std::max(a.y+a.height, b.y+b.height)-y};
}
}

class DirtyRegions {
public:
    static constexpr std::size_t capacity = 16;
    const Rect* begin() const { return regions_.data(); }
    const Rect* end() const { return begin() + count_; }
    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    bool full() const { return full_; }

private:
    friend class Surface;
    friend class Effects;
    friend class Canvas;
    std::array<Rect, capacity> regions_{};
    std::size_t count_ = 0;
    bool full_ = false;

    void add(Rect r, Rect frame) {
        if (full_ || !r.width || !r.height) return;
        for (std::size_t i = 0; i < count_;) {
            auto a = regions_[i];
            if (a.x >= r.x+r.width || r.x >= a.x+a.width ||
                a.y >= r.y+r.height || r.y >= a.y+a.height) {
                ++i;
                continue;
            }
            if (a.x <= r.x && a.y <= r.y && a.x+a.width >= r.x+r.width &&
                a.y+a.height >= r.y+r.height) return;
            r = detail::enclosing(a, r);
            regions_[i] = regions_[--count_];
            i = 0; // The larger bounds may now overlap an earlier region.
        }
        if (count_ == capacity || (r.width == frame.width && r.height == frame.height)) {
            full_ = true;
            count_ = 1;
            regions_[0] = frame;
        } else {
            regions_[count_++] = r;
        }
    }
};
}
