#pragma once
#include "geometry.hpp"
#include <type_traits>

namespace amber8 {
namespace detail {
template<class T>
using Integer = std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int>;

// Compare in the input type's range before narrowing to compact storage.
template<class T>
constexpr unsigned bounded(T n, unsigned low, unsigned high) {
    if constexpr (std::is_signed_v<T>) {
        if (n < 0) {
            invalidDrawingValue();
            return low;
        }
    }
    const auto value = static_cast<std::uintmax_t>(n);
    if (value < low || value > high) invalidDrawingValue();
    return static_cast<unsigned>(std::clamp<std::uintmax_t>(value, low, high));
}

template<class Tag, unsigned Low, unsigned High>
class ByteValue {
    std::uint8_t value_;
public:
    template<class T, Integer<T> = 0>
    explicit constexpr ByteValue(T n) : value_(bounded(n, Low, High)) {}
    constexpr std::uint8_t value() const { return value_; }
};
}

using Shade = detail::ByteValue<struct ShadeTag, 0, 7>;
using Scale = detail::ByteValue<struct ScaleTag, 1, 255>;
using StrokeWidth = detail::ByteValue<struct StrokeWidthTag, 1, 255>;
using Spacing = detail::ByteValue<struct SpacingTag, 0, 255>;
using LineSpacing = detail::ByteValue<struct LineSpacingTag, 0, 255>;

class Opacity {
    double value_;
public:
    explicit constexpr Opacity(double n) : value_(n) {
        if (!(n >= 0 && n <= 1)) {
            detail::invalidDrawingValue();
            value_ = n > 1 ? 1 : 0;
        }
    }
    template<class T, std::enable_if_t<std::is_same_v<T, bool>, int> = 0>
    Opacity(T) = delete;
    constexpr double value() const { return value_; }
};

// The upper bound depends on the shape, so validate it when consumed.
class CornerRadius {
    std::int32_t value_;
public:
    template<class T, detail::Integer<T> = 0>
    explicit constexpr CornerRadius(T n) : value_(detail::bounded(n, 0, INT32_MAX)) {}
    constexpr std::int32_t forSize(Size size) const {
        if (size.empty()) return 0;
        return detail::bounded(value_, 0, std::min(size.width, size.height) / 2);
    }
};

enum class Flip { None, Horizontal, Vertical, Both };
enum class Rotation { Deg0, Deg90, Deg180, Deg270 };
struct SpriteStyle {
    Scale scale{1};
    Flip flip = Flip::None;
    Rotation rotation = Rotation::Deg0;
    Opacity opacity{1};
};

enum class HorizontalAlign { Left, Center, Right };
enum class VerticalAlign { Top, Middle, Bottom };
}
