# Colors, shapes and display effects

## Drawing with RGB

`Color{0xRRGGBB}` stores a direct RGB value. The high byte is ignored. Use `value()` to get a 32-bit word. New canvases and `clear()` use black. Primitives and text default to white. `blend(a,b,opacity)` mixes two colors. `ramp(color)` returns eight RGB levels from black to the supplied color with each channel rounded to the nearest integer. For new themed artwork and interfaces prefer `toneRamp(background, ink)`: 16 inclusive tones (indices 0–15), independent of hue. For paper use `toneRamp(Color{0xffffff}, Color{0x000000})`; it returns 16 neutral levels with RGB components in steps of 17. Legacy eight-tone art, full RGB and deliberate effects remain available. The canvas remains RGB; this is a palette policy, not a universal quantizer.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    constexpr auto levels = ramp(Color{0xffb43e});
    screen.clear(Color{0x130e09});
    auto panel = screen.region({12,12,220,80});
    panel.roundRect(panel.bounds(), CornerRadius{6}, levels[2]);
    panel.roundRect(panel.bounds(), CornerRadius{6}, levels[6], StrokeWidth{1});
    panel.circle({18,18}, 6, levels[7]);
    panel.text("SIGNAL", Point{34,15}, TextStyle{Scale{1}, levels[7]});
    panel.triangle({182,12}, {202,18}, {182,24}, Color{0xffd49c}, Opacity{0.8});
}
```

## Styling widgets

The application chooses colors for each [widget group](widgets.md). Use the same style for any primitives that should match.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    WidgetStyle warm;
    warm.accent = Color{0xffb43e};
    Widgets normal{screen}, alert{screen, warm};
    normal.meter({12,12,120,10}, 50);
    alert.meter({12,32,120,10}, 75);
    screen.circle({150,37}, 5, alert.style.accent);
    return screen.data()[12*640+12]==0x3399ff && screen.data()[32*640+12]==0xffb43e ? 0 : 1;
}
```

### Shapes and opacity

All coordinates are local to the target surface. Each closed shape below draws a fill by default. Supply a `StrokeWidth` after the color to draw the inner outline. Rectangles use the separate `outline` method.

| Geometry | Calls | Coverage |
|---|---|---|
| Rectangle | `rect(box, color)`, `outline(box, color, width)` | Half-open bounds, default outline width 1 |
| Rounded rectangle | `roundRect(box, CornerRadius{4}, color)` | Radius at most half the shorter side |
| Circle | `circle(center, radius, color)` | Integer radius in pixels, zero paints one pixel |
| Ellipse | `ellipse(box, color)` | Pixel centers within the bounding ellipse |
| Triangle | `triangle(a, b, c, color)` | Horizontal spans including edge pixels, any vertex order |
| Line | `line(a, b, color, width)` | Includes both endpoints, default width 1 |

Append `Opacity{0.5}` for half opacity, after any stroke width. Standard RGB blending rounds to the nearest channel value. Zero opacity leaves pixels and update bounds unchanged. Strokes blend each covered pixel once. The same opacity type applies to clear, pixels, point-based text, sprites and widgets. Widget opacity scales the opacity of each drawing operation, including dimmed labels.

`sprite.draw(surface, Point{x,y}, Scale{2}, Opacity{0.8})` uses the stored RGB colors. Use [SpriteStyle](sprites.md) for transforms. Masked pixels can be transparent. Black is a valid opaque color.

## Experimental effects

Include `<amber8/effects.hpp>` separately. Keep one filter with its canvas and use it for every submission. Recreate it after replacing or moving the canvas.

```cpp
#include <amber8/effects.hpp>

int main() {
    using namespace amber8;
    Canvas screen{64,32};
    Effects display{screen};
    display.configure(Opacity{0.5}, Opacity{0.25});
    screen.consumeRepaint();
    screen.clear(Color{});
    screen.pixel({12,12}, Color{0xffffff});
    bool ok = display.present([](const std::uint32_t* pixels, const DirtyRegions& regions) {
        return regions.full() && pixels[12*64+13] != 0;
    });
    return ok && screen.data()[12*64+13] == 0 ? 0 : 1;
}
```

`configure(glow, scanlines)` accepts independent strengths from zero to one. Configuration changes invalidate the frame. Glow adds the four adjacent RGB samples, scaled by a quarter of the strength, with saturation. Pixels outside the frame contribute black. Scanlines then dim odd framebuffer rows. Intensities use 1/256 steps.

Both effects start off. With both off, presentation forwards source pixels directly without an extra framebuffer. Enabling either allocates one RGB output buffer during configuration (900 KiB at 640×360). Disabling both releases it. Rendering and submission do not allocate. The source image remains unchanged. Glow expands dirty bounds by one pixel and failed submissions remain pending for retry.
