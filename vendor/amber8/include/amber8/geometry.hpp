#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>

namespace amber8 {
namespace detail {
// Deliberately non-constexpr so invalid constants fail even with NDEBUG.
inline void invalidDrawingValue() {
    assert(false && "Amber8 drawing value outside its valid range");
}
constexpr std::int32_t coordinate(std::int64_t n) {
    return std::clamp<std::int64_t>(n, INT32_MIN, INT32_MAX);
}
}

struct Point {
    std::int32_t x = 0, y = 0;

    constexpr Point movedBy(std::int32_t dx, std::int32_t dy) const {
        return {detail::coordinate(std::int64_t(x) + dx),
                detail::coordinate(std::int64_t(y) + dy)};
    }
};

struct Size {
    std::int32_t width = 0, height = 0;

    constexpr bool empty() const {
        if (width < 0 || height < 0) detail::invalidDrawingValue();
        return width <= 0 || height <= 0;
    }
};

struct Rect {
    std::int32_t x = 0, y = 0, width = 0, height = 0;

    constexpr Point origin() const { return {x, y}; }
    constexpr Size size() const { return {width, height}; }
    constexpr bool empty() const { return size().empty(); }
    constexpr Point center() const {
        if (empty()) return origin();
        return origin().movedBy(width / 2, height / 2);
    }
    constexpr Rect movedBy(std::int32_t dx, std::int32_t dy) const {
        auto p = origin().movedBy(dx, dy);
        return {p.x, p.y, width, height};
    }
    constexpr Rect inset(std::int32_t amount) const {
        if (empty()) return {x, y, 0, 0};
        auto p = origin().movedBy(amount, amount);
        auto twice = std::int64_t(amount) * 2;
        return {p.x, p.y, std::max(0, detail::coordinate(width - twice)),
                          std::max(0, detail::coordinate(height - twice))};
    }
};
}
