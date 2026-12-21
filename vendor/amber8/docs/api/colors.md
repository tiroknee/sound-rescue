# Colors, shapes and display effects

## Drawing with a palette

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    auto panel = screen.region({12,12,220,80});
    screen.setPalette(Palette::Amber);
    screen.consumeRepaint();
    screen.clear();
    panel.roundRect(panel.bounds(), CornerRadius{6}, Shade{2});
    panel.roundRect(panel.bounds(), CornerRadius{6}, Shade{6}, StrokeWidth{1});
    panel.circle({18,18}, 6, Shade{7});
    panel.text("SIGNAL", Point{34,15}, TextStyle{Scale{1}, Shade{7}});
    panel.triangle({182,12}, {202,18}, {182,24}, Color{0xffd49c}, Opacity{0.8});
    Widgets ui{panel};
    ui.meter({14,48,192,10}, 70);
    return screen.pending().full() ? 0 : 1;
}
```

`Color{0xRRGGBB}` selects a direct RGB value. `value()` returns the low 24 bits as a 32-bit word. The high byte is ignored. `Shade{0}` through `Shade{7}` select entries in the current palette. Typed drawing takes a `Paint` constructed from either one and resolves it at draw time. Omitting the paint selects shade 7 for typed primitives and text. A parameterless `clear()` uses the current theme's paper color. Pass an explicit Color to preserve a fixed RGB value across palette changes.

**Migration from 6.2.** Wrap numeric drawing colors in `Color{...}`. Framebuffer storage and the presentation callback still use `std::uint32_t` words. Replace old `Color*` pixel pointers accordingly. Use `color.value()` when passing a color to a raw host API.

### Themes and custom ramps

Green is the initial palette. `Palette::Green`, `Palette::Amber` and `Palette::Ice` preserve the existing phosphor, amber and ice widget colors. Each built-in shade ramp goes from black to its accent. `ramp(Color)` rounds each channel to the nearest of eight evenly spaced levels. A custom `Ramp` can contain any eight colors.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    Widgets ui{screen};
    Palette cool{ramp(Color{0x80dfff})};
    cool.theme.accent = Color{0xffffff};
    screen.setPalette(cool);
    screen.clear();
    ui.opacity = Opacity{0.75};
    ui.toggle({20,20}, true);
    return ui.colors().accent == cool.theme.accent ? 0 : 1;
}
```

| Derived custom theme role | Paper | Text | Accent | Muted | Track |
|---|---|---|---|---|---|
| Shade index | 0 | 7 | 6 | 4 | 2 |

Edit individual roles before applying the palette or pass a complete `Theme` as the second constructor argument. Canvas copies the palette. Existing views and `Widgets{surface}` follow changes. `Widgets{surface, theme}` keeps the supplied theme. Changing either shades or roles invalidates the entire canvas. Service that request with an application repaint. Applying identical values schedules no work. See [partial updates](canvas.md).

### Shapes and opacity

All coordinates are local to the target surface. Each closed shape below draws a fill by default. Supply a `StrokeWidth` after the paint to draw the inner outline. Rectangles use the separate `outline` method.

| Geometry | Calls | Coverage |
|---|---|---|
| Rectangle | `rect(box, paint)`, `outline(box, paint, width)` | Half-open bounds, default outline width 1 |
| Rounded rectangle | `roundRect(box, CornerRadius{4}, paint)` | Radius at most half the shorter side |
| Circle | `circle(center, radius, paint)` | Integer radius in pixels, zero paints one pixel |
| Ellipse | `ellipse(box, paint)` | Pixel centers within the bounding ellipse |
| Triangle | `triangle(a, b, c, paint)` | Horizontal spans including edge pixels, any vertex order |
| Line | `line(a, b, paint, width)` | Includes both endpoints, default width 1 |

Append `Opacity{0.5}` for half opacity, after any stroke width. Standard RGB blending rounds to the nearest channel value. Zero opacity leaves pixels and update bounds unchanged. Strokes blend each covered pixel once. The same opacity type applies to clear, pixels, point-based text, sprites and widgets. Widget opacity scales the opacity of each drawing operation, including dimmed labels.

`sprite.draw(surface, Point{x,y}, Scale{2}, Opacity{0.8})` uses the active ramp. Use [SpriteStyle](sprites.md) for transforms and custom ramps. The mask skips transparent pixels. Unmasked index zero paints the first ramp color.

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
