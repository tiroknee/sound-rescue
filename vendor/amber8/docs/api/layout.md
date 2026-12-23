# Layout and presentation

Include `<amber8/layout.hpp>` for rectangle helpers and `<amber8/viewport.hpp>` for presentation, or use the umbrella header. Layout functions are in `amber8::layout`. They return values without storing a hierarchy. Place any rectangle directly or pass it to `region()` to draw in local coordinates.

| Call | Result |
|---|---|
| `inset(Rect, Insets{left, top, right, bottom})` | Apply margins or padding. Edges default to zero. Negative insets consume nothing. Left and top take priority if space runs out. |
| `split(Rect, Axis, pixels)` | A `Split{first, second}`. Horizontal takes pixels from the left, Vertical from the top. The first extent is clamped to available space. |
| `proportional(Rect, Axis, part, total)` | Split at a fraction of the extent rounded down. Clamp the fraction to 0–1. A nonpositive total gives the first side zero space. |
| `row(Rect, index, count)`, `column(Rect, index, count)` | Return one zero-based cell. Boundaries round down independently so uneven divisions cover the whole rectangle without gaps. Invalid indices and counts return empty rectangles. |
| `cell(Rect, Axis, index, count)` | Select a column for Horizontal or a row for Vertical. |
| `align(Rect, Size, HorizontalAlign, VerticalAlign)` | Fit the requested size inside the box. Defaults to Center and Middle. Odd spare pixels go to the right and bottom when centered. |

## Presentation

`Viewport::fit(Size logical, Size output)` returns the logical size and a centered `bounds` rectangle in output pixels. Use the largest whole-number scale that fits. If the output is smaller, reduce proportionally and round down to at least one pixel per axis. Empty sizes produce an empty viewport. Clear the surrounding bars and present with nearest-neighbor sampling.

`map(double x, double y)` returns `std::optional<Point>`. Pass physical coordinates relative to the output, including any bars. Convert window or CSS units to output pixels first. The left and top edges are included. Right and bottom edges, bars, nonfinite positions and empty viewports produce no point. Recompute after resizing or changing pixel density.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    auto panels = layout::split(screen.bounds(), layout::Axis::Horizontal, 160);
    auto body = layout::inset(panels.second, {8,8,8,8});
    auto first = layout::row(body, 0, 4);
    screen.rect(first, Color{0x15372b});
    auto view = Viewport::fit(screen.bounds().size(), {1366,768});
    auto hit = view.map(379,40);
    return hit && hit->x == first.x && hit->y == first.y && !view.map(42.9,24) ? 0 : 1;
}
```

Here the 640×360 canvas occupies 1280×720 pixels starting at (43, 24). See [input events](input.md) for routing the mapped position.
