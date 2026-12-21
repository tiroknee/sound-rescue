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
inline constexpr Color ink{0x89ffad}, background{0x020c09};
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

struct Theme {
    Color paper, text, accent, muted, track;
};
inline constexpr Theme phosphor{background, ink, ink, Color{0x70ba91}, Color{0x15372b}};
inline constexpr Theme amber{Color{0x130e09}, Color{0xffe4b3}, Color{0xffb43e}, Color{0xd7a76c}, Color{0x44301d}};
inline constexpr Theme ice{Color{0x081323}, Color{0xe1f3ff}, Color{0x68dcff}, Color{0x92b8d2}, Color{0x193451}};

struct Palette {
    Ramp shades;
    Theme theme;
    constexpr explicit Palette(Ramp colors)
        : shades(colors), theme{colors[0], colors[7], colors[6], colors[4], colors[2]} {}
    constexpr Palette(Ramp colors, Theme roles) : shades(colors), theme(roles) {}
    constexpr Color operator[](Shade s) const { return shades[s.value()]; }

    static const Palette Green, Amber, Ice;
};
inline constexpr Palette Palette::Green{ramp(ink), phosphor};
inline constexpr Palette Palette::Amber{ramp(amber.accent), amber};
inline constexpr Palette Palette::Ice{ramp(ice.accent), ice};

// Resolve at draw time so existing views follow palette switches.
class Paint {
    Color rgb_;
    int index_ = -1;
public:
    constexpr Paint(Color color) : rgb_(color) {}
    constexpr Paint(Shade shade) : index_(shade.value()) {}
    constexpr Color resolve(const Palette& palette) const {
        return index_ < 0 ? rgb_ : palette.shades[index_];
    }
};
}
