#pragma once
#include "canvas.hpp"
#include <optional>

namespace amber8 {
struct Widgets {
    Surface& canvas;
    std::optional<Theme> overrideTheme{};
    Opacity opacity{1};
    const Theme& colors() const { return overrideTheme ? *overrideTheme : canvas.palette().theme; }

    void label(Point at, std::string_view title, Scale scale = Scale{2}) const {
        TextStyle style{scale, colors().text};
        style.opacity = opacity;
        canvas.text(title, at, style);
    }

    // Adapted from Phosphor Screen::band, copyright 2026 tiroknee (MIT, see LICENSE).
    void button(Rect box, std::string_view title, bool focused, bool enabled = true) const {
        if (box.empty()) return;
        focused = focused && enabled;
        if (focused) canvas.rect(box, colors().accent, opacity);
        auto color = focused ? colors().paper : enabled ? colors().text : colors().muted;
        TextStyle style{Scale{2},color};
        style.opacity = Opacity{opacity.value() * (focused ? 1 : enabled ? .9 : .55)};
        style.horizontal = HorizontalAlign::Center;
        style.vertical = VerticalAlign::Middle;
        canvas.text(font::fit(title,box.width,style), box, style);
    }

    void meter(Rect box, int percent) const {
        if (box.empty()) return;
        int filled = int(std::int64_t(box.width)*std::clamp(percent, 0, 100)/100);
        canvas.rect({box.x,box.y,filled,box.height}, colors().accent, opacity);
        canvas.rect({box.movedBy(filled,0).x,box.y,box.width-filled,box.height}, colors().track, opacity);
    }

    void toggle(Point at, bool on) const {
        canvas.rect({at.x,at.y,40,18}, on ? colors().accent : colors().track, opacity);
        auto knob=at.movedBy(on ? 24 : 2,2);
        canvas.rect({knob.x,knob.y,14,14}, on ? colors().paper : colors().muted, opacity);
    }
};
}
