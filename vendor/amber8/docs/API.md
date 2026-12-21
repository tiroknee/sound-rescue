# Amber8 library guide

Start with `<amber8/amber8.hpp>` for portable drawing or include individual headers. See [geometry, styling, results and versioning](api/geometry.md), [Canvas ownership, views and partial updates](api/canvas.md) and [colors, shapes and effects](api/colors.md). See [typography and text layout](api/typography.md) for measurement, anchors and wrapping. The [sprite guide](api/sprites.md) covers transforms and binary assets. Use [layout and presentation](api/layout.md) to divide the canvas and map physical positions before routing [input events](api/input.md).

## Supported headers

[Build a complete application](USING-AMBER8.md) or [migrate existing calls](MIGRATION.md). The following paths are relative to `include/amber8/`. Keep the entire directory together. Each supported header compiles on its own. The umbrella header `amber8.hpp` covers all rows except the experimental row.

| Headers | Reference |
|---|---|
| `version.hpp`, `result.hpp`, `geometry.hpp`, `style.hpp` | [Version constants, errors, coordinates and validation](api/geometry.md) |
| `canvas.hpp`, `invalidation.hpp` | [Ownership, borrowed views and presentation](api/canvas.md) |
| `color.hpp` | [RGB, palettes, primitive drawing and opacity](api/colors.md) |
| `typography.hpp` | [Measurement, fitting, wrapping and drawing](api/typography.md) |
| `sprite.hpp` | [Compiled and binary assets](api/sprites.md) |
| `input.hpp` | [Events and modifiers](api/input.md) |
| `layout.hpp`, `viewport.hpp` | [Layout and coordinate mapping](api/layout.md) |
| `widgets.hpp`, `menu.hpp`, `text_input.hpp`, `scroll.hpp` | [Controls, application storage and providers](api/widgets.md) |
| `animation.hpp` | [Timing and invalidation](api/animation.md) |
| Experimental opt-ins · `effects.hpp`, `adaptive.hpp`, `pixel_editor.hpp` | [Display effects](api/colors.md) and [optional tools](BACKENDS.md) |

The internal files `font.hpp`, `bold.hpp`, `symbols.hpp`, `utf8.hpp` and `shapes.hpp` are dependencies. Avoid direct calls to implementation helpers and `detail` namespaces. The SDL adapter lives outside the portable include tree. References to the showroom, examples, tests, generators and Make targets below apply to a development checkout.

## Standalone core

Copy include/amber8 with its MIT license into your include path. The default canvas owns one contiguous 921,600-byte framebuffer of 0x00RRGGBB words. Pass unsigned 16-bit width and height to change dimensions. All drawing clips to canvas bounds. Coordinates are integers, rectangles are filled and lines include both endpoints. Amber8 Font is the built-in 5×7 bitmap typeface derived from Phosphor. Its digit 8 also supplies the showroom mark. It supports all 95 printable ASCII characters. The Phosphor uppercase and digits are unchanged. Amber8 uses a true tilde in place of the original degree placeholder. Allow eight rows per line at 1× for the 5×7 glyphs plus descenders. Extended UTF-8 support is described below. Scale and spacing are unsigned, spacing is in unscaled columns.

```cpp
#include <amber8/canvas.hpp>
#include <amber8/invalidation.hpp>

amber8::Canvas screen;
amber8::Invalidation dirty;

int main() {
    if (!dirty.consume()) return 1;
    screen.clear();
    screen.rect({12,12,180,32}, amber8::ink, amber8::Opacity{0.25});
    screen.text("RNET", amber8::Point{20, 18}, amber8::TextStyle{amber8::Scale{3}});
    screen.line({12,46}, {191,46});
    // Present screen.data() here.
}
```

Call dirty.invalidate() on state changes from the same thread. The first paint is pending automatically. Build the standalone example with `make build/native/frame` and run `./build/native/frame > build/native/rnet.ppm`. Only the tests and Phosphor benchmarks need the reference snapshot.

## Widget API

See [widgets and stateful components](api/widgets.md) for typed geometry, migration, single-line input, host clipboard integration, scrolling and application-owned list providers.

Include `<amber8/menu.hpp>`. Construct `amber8::Widgets ui{canvas, amber8::amber}` for label, button, meter and toggle drawing. Themes contain paper, text, accent, muted and track colors. Use `Widgets{canvas}` to follow the canvas palette or supply a theme with five explicit `Color` values. Clear to the theme paper before each complete repaint.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    Widgets ui{screen};
    Menu<3> menu{std::array<Item,3>{{{"TUNE"}, {"SCAN", false}, {"SETTINGS"}}}};
    auto action = menu.press(Key::down); // skips SCAN
    menu.list(ui, {24,80,180,60});       // keep focus in a two-row window
    return action == Action::moved ? 0 : 1;
}
```

Menu copies the items and borrows their title strings. Keep those strings alive. selected() returns a zero-based index or N if no item is enabled. Use row() for horizontal commands or list() for vertical menus. The host handles Action::activate and Action::back. Invalidate on Action::moved and visible model changes. See examples/radio/receiver.hpp for the complete loop.

Tests compare all four 640×26 Phosphor command strips on identical backgrounds, exercise navigation and palette changes, and include the receiver in the allocation counter. The receiver benchmark (build/benchmarks/widgets.json) advances focus and paints a full 640×360 frame per sample using the same timing method as the core tests. It excludes Tk and stream output. Its workload differs from the full Phosphor scene.

## Indexed pixel art
See MeshCore sizing and RNET bitmap v1 (source checkout) for the proposed on-air format and its offline tests.

Open #art for a portable radio, mountain lake and icons rendered at three depths. Click or drag across the 16×16 sprite editor. Choose Erase or use the right mouse button for transparency. The fourth icon updates in every column. Choose the export depth to save a transparent sprite PNG in the current theme or a reusable C++17 header. Save PNG above the display exports the whole comparison. The editor holds changes in memory until reload.

```cpp
#include <amber8/sprite.hpp>

int main() {
    amber8::Canvas canvas;
    constexpr amber8::Sprite<4,1,2> mySprite{{0xe4}};
    constexpr auto shades = amber8::ramp(amber8::amber.accent);
    mySprite.draw(canvas, amber8::Point{12,12}, shades, amber8::SpriteStyle{amber8::Scale{3}});
}
```

The library header is amber8/sprite.hpp. Sprite<W,H,Bits,Masked> holds a fixed array of packed indices. Pixel i = y*W+x begins at bit i*Bits, least significant bit first. Rows have no padding. A mask, if present, starts at the next whole byte after the color plane and uses one bit per pixel in the same order. One means opaque. Index zero uses the first ramp entry, black for built-in ramps. at(x,y) returns -1 for a transparent or out-of-bounds pixel.

- One bit uses shades 0 and 7. Two bits map RNET values 0–3 to 0, 2, 5 and 7. Three bits use all eight.
- The ramp rounds each RGB channel times the index divided by seven to the nearest integer. The theme accent supplies the full color. Precompute once per theme change. Text and the existing 32-bit framebuffer are unchanged.
- A masked 16×16 sprite occupies 64, 96 or 128 bytes at the three depths. An unmasked 640×360 three-bit image takes 86,400 bytes.
- Run python3 tools/generators/art.py to regenerate the original demo assets. make test-browser compiles the downloaded star headers and compares their bytes with the generated examples. Run make test-web for native and WASM comparison in all three themes.

## Extended character set

Open #symbols to browse 165 additional glyphs. Filter by category, name, pasted character or Unicode code point. Select a tile to copy the Unicode text. If clipboard access is unavailable, copy from the selected field. Paste into Bitmap text to try a mixed line. Save PNG exports the complete 640×360 atlas in the selected palette. Other apps use their own fonts for pasted text.

Amber8 Font has 260 glyphs including 95 printable ASCII characters, 12 faces, 4 reactions, 8 device icons, 36 terminal glyphs, 42 general symbols and 63 accented or extended Latin letters. Custom 16×16 icons are separate sprites and have no font code points. Use UTF-8 source files with C++17.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    TextStyle body{Scale{2}};
    screen.text(u8"📻 Café 21°C  © 2026", Point{12,12}, body);
    screen.text(u8"┌───────┐", Point{12,44}, body);
    screen.text(u8"│ RNET  │", Point{12,60}, body);
    screen.text(u8"└───────┘", Point{12,76}, body);
}
```

Regular is the default. Change the weight on a reusable style.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    TextStyle heading{Scale{3}, amber.accent};
    screen.text("North relay", Point{12,12}, heading);
    heading.weight = font::Weight::Bold;
    screen.text("North relay", Point{12,44}, heading);
}
```

Bold uses the eight-shade ink ramp for ASCII and extended Latin. Icons and terminal graphics retain their original pixels. At 1×, shaded strokes include hand-tuned edges for `MWm8@0Be`. Larger sizes expand strokes by 35% horizontally and 26.25% vertically, using the available spacing. Both weights share advances. Alignment accounts for the additional rendered extent of Bold. With zero spacing the right edge stops at the glyph boundary.

Measure in output pixels with `font::measure(label, style)`. Use `font::fit(label, available, style)` to trim at UTF-8 boundaries. Glyphs align at the top. Allow 12 rows for mixed lines with faces, 8 for standard text and icons. Terminal blocks and lines use contiguous 6×8 cells. Glyphs inherit the text color and opacity.

The decoder supports a fixed repertoire of individual code points and skips text and emoji presentation selectors. Unknown characters and malformed sequences use a question mark. Complex emoji sequences, skin tones, flag pairs and combining marks have no shaping support. Use precomposed letters in native code. The browser sample normalizes to NFC.

Edit tools/generators/symbols.py and run `python3 tools/generators/symbols.py` to regenerate the checked-in C++ tables and search metadata. Rebuild and run native, WASM and browser checks after changes. The reference renderer and snapshots stay frozen.
