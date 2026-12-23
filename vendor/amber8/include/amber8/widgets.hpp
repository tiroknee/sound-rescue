#pragma once
#include "canvas.hpp"

namespace amber8 {
struct WidgetStyle {
    Color background{0x000000};
    Color foreground{0xffffff};
    Color accent{0x3399ff};
    Color muted{0x888888};
    Color track{0x333333};
    Opacity normalOpacity{0.9};
    Opacity disabledOpacity{0.55};
    HorizontalAlign buttonAlignment = HorizontalAlign::Center;
    font::Weight weight = font::Weight::Regular;
};

struct WidgetMetrics {
    Scale textScale{2};
    int buttonHeight = 26;
    int buttonPadding = 13;
    int rowGap = 8;
    int toggleWidth = 40;
    int toggleHeight = 18;
    int togglePadding = 2;
};

namespace detail {
inline int widgetExtent(int value, int minimum=0) {
    if (value<minimum) invalidDrawingValue();
    return std::max(value,minimum);
}

// Shared by menu layout, list painting, hit testing and scrolling.
struct WidgetRows {
    int height, stride;
    explicit WidgetRows(const WidgetMetrics& metrics)
        : height(widgetExtent(metrics.buttonHeight,1)),
          stride(coordinate(std::int64_t(height)+widgetExtent(metrics.rowGap))) {}
    std::size_t count(Rect box) const {
        return box.empty() ? 0 : 1+std::max(0,box.height-height)/stride;
    }
};
}

struct Widgets {
    Surface& canvas;
    WidgetStyle style{};
    Opacity opacity{1};
    WidgetMetrics metrics{};

    Size buttonSize(std::string_view title) const {
        TextStyle text{metrics.textScale,style.foreground,style.weight};
        auto width=font::width(title,text)+2LL*detail::widgetExtent(metrics.buttonPadding);
        return {detail::coordinate(width),detail::widgetExtent(metrics.buttonHeight,1)};
    }
    Size toggleSize() const {
        return {detail::widgetExtent(metrics.toggleWidth,1),detail::widgetExtent(metrics.toggleHeight,1)};
    }
    int rowHeight() const { return detail::WidgetRows{metrics}.stride; }

    void label(Point at, std::string_view title) const { label(at,title,metrics.textScale); }
    void label(Point at, std::string_view title, Scale scale) const {
        TextStyle labelStyle{scale,style.foreground,style.weight};
        labelStyle.opacity = opacity;
        canvas.text(title, at, labelStyle);
    }

    // Adapted from Phosphor Screen::band, copyright 2026 tiroknee (MIT, see LICENSE).
    void button(Rect box, std::string_view title, bool focused, bool enabled = true) const {
        if (box.empty()) return;
        focused = focused && enabled;
        if (focused) canvas.rect(box, style.accent, opacity);
        auto color = focused ? style.background : enabled ? style.foreground : style.muted;
        TextStyle labelStyle{metrics.textScale,color,style.weight};
        auto alpha = enabled ? style.normalOpacity : style.disabledOpacity;
        labelStyle.opacity = focused ? opacity : Opacity{opacity.value()*alpha.value()};
        labelStyle.horizontal = style.buttonAlignment;
        labelStyle.vertical = VerticalAlign::Middle;
        canvas.text(font::fit(title,box.width,labelStyle), box, labelStyle);
    }

    void meter(Rect box, int percent) const {
        if (box.empty()) return;
        int filled = int(std::int64_t(box.width)*std::clamp(percent, 0, 100)/100);
        canvas.rect({box.x,box.y,filled,box.height}, style.accent, opacity);
        canvas.rect({box.movedBy(filled,0).x,box.y,box.width-filled,box.height}, style.track, opacity);
    }

    // Deduce only explicit Rect arguments so toggle({x,y}, on) remains unambiguous.
    template<class Box, std::enable_if_t<std::is_same_v<Box,Rect>,int> = 0>
    void toggle(Box box, bool on) const {
        if (box.empty()) return;
        canvas.rect(box, on ? style.accent : style.track, opacity);
        int side=std::min(box.width,box.height);
        int pad=std::min(detail::widgetExtent(metrics.togglePadding),(side-1)/2);
        int size=side-2*pad;
        auto knob=box.origin().movedBy(on ? box.width-pad-size : pad,(box.height-size)/2);
        canvas.rect({knob.x,knob.y,size,size}, on ? style.background : style.muted, opacity);
    }
    void toggle(Point at, bool on) const {
        auto size=toggleSize();
        toggle(Rect{at.x,at.y,size.width,size.height},on);
    }
};
}
