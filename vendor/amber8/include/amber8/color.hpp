#pragma once
// Derived from Phosphor a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE).
#include "style.hpp"
#include <array>
#include <cstdint>

namespace amber8 {
class Color {
    std::uint32_t rgb_ = 0;
public:
    constexpr Color() = default;
    explicit constexpr Color(std::uint32_t rgb) : rgb_(rgb & 0xffffffu) {}
    constexpr std::uint32_t value() const { return rgb_; }
    friend constexpr bool operator==(Color a, Color b) { return a.rgb_ == b.rgb_; }
    friend constexpr bool operator!=(Color a, Color b) { return !(a == b); }
    friend constexpr bool operator==(std::uint32_t a, Color b) { return a == b.rgb_; }
    friend constexpr bool operator==(Color a, std::uint32_t b) { return b == a; }
};
using Ramp = std::array<Color,8>;

constexpr Ramp ramp(Color full) {
    Ramp result{};
    for (unsigned i=0;i<8;++i) {
        std::uint32_t rgb = 0;
        for (int shift : {0,8,16})
            rgb |= ((((full.value() >> shift)&255)*i+3)/7)<<shift;
        result[i] = Color{rgb};
    }
    return result;
}

inline Color blend(Color a, Color b, double opacity) {
    if (!(opacity > 0)) return a;
    if (opacity >= 1) return b;
    std::uint32_t result = 0;
    for (int shift : {0, 8, 16}) {
        int x = (a.value() >> shift) & 255, y = (b.value() >> shift) & 255;
        result |= std::uint32_t(x + (y - x) * opacity + .5) << shift;
    }
    return Color{result};
}
}
