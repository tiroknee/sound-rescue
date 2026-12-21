# Typography and text layout

Use `<amber8/amber8.hpp>` for drawing or `<amber8/typography.hpp>` for measurement alone. The same `TextStyle` controls both. The layout engine borrows UTF-8 text for the duration of the call. Drawing, fitting and wrapping use no heap storage.

## A heading and a bounded message

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    TextStyle heading;
    heading.scale = Scale{3};
    heading.weight = font::Weight::Bold;
    heading.color = Shade{6};
    heading.horizontal = HorizontalAlign::Center;
    screen.text("North relay", Point{320, 16}, heading);

    TextStyle body;
    body.scale = Scale{2};
    body.wrap = TextWrap::Word;
    body.lineSpacing = LineSpacing{3};
    body.overflow = TextOverflow::Ellipsis;

    Rect box{24, 60, 220, 54};
    auto message = u8"Meet at the café by the ferry terminal.\nBring a radio.";
    Size used = font::measure(message, box.size(), body);
    screen.text(message, box, body);
    return used.height > 0 && used.height <= box.height ? 0 : 1;
}
```

## Placement

`screen.text(label, Point{x,y}, style)` anchors the text at a point. Right and bottom anchor the exclusive edges. Center and middle round the starting coordinate down, including negative coordinates. For example, an 11-pixel label centered at x = 20 starts at x = 14. Hard line breaks work without a box.

`screen.text(label, Rect{x,y,w,h}, style)` lays out a block within a clipped region. Alignment places each line horizontally and the whole block vertically. Nested views retain their ancestor clips. Supply an explicit `Point` or `Rect` when using braces. Omitting the style selects the defaults.

| Field | Default | Meaning |
|---|---|---|
| `scale` | `Scale{1}` | Integer pixel magnification |
| `color` | `Shade{7}` | Palette shade or direct `Color` |
| `weight` | `font::Weight::Regular` | Regular or Bold |
| `opacity` | `Opacity{1}` | Coverage from 0 to 1 |
| `spacing` | `Spacing{1}` | Unscaled columns between glyphs. Six-column terminal cells stay contiguous. |
| `lineSpacing` | `LineSpacing{0}` | Extra output pixels between lines |
| `horizontal` | `HorizontalAlign::Left` | Left, Center, Right |
| `vertical` | `VerticalAlign::Top` | Top, Middle, Bottom |
| `wrap` | `TextWrap::None` | None, Word, Character |
| `overflow` | `TextOverflow::Clip` | Clip or Ellipsis |

## Measurement and fitting

- `font::measure(label, style)` returns a `Size` in scaled pixels for the text with explicit line breaks. `font::width` and `font::height` return its components. The empty string measures zero. A blank line reserves seven scaled rows.
- `font::measure(label, bounds, style)` takes a `Size` and uses the same wrapping, truncation and clipping constraints as drawing. Use the actual box for placement. The result describes the space occupied by the lines, excluding alignment offsets.
- `font::fit(label, available, style)` returns a borrowed `std::string_view` of the longest first-line prefix fitting the pixel budget. Keep the original string alive. Fitting stops at a line break and never splits a valid UTF-8 code point.
- Measurement includes glyph cells, descenders and visible Bold expansion. The last ordinary spacing gap is excluded. At default settings `AB` measures 11 pixels and fits in 11. A scale of 2 doubles the regular width to 22.

Word wrapping breaks at ASCII spaces, discards separator spaces at a soft break and falls back to code points for long words. Character wrapping uses code points. A single oversized glyph is clipped. LF, CR and CRLF are explicit breaks. Clipping permits a partial last line. Ellipsis reserves three ASCII periods on a truncated line or the final line when the next line cannot fit. If the periods alone exceed the available width, the truncated line draws nothing.

## Migration

Replace positional text calls with a location and a reusable style. For example, replace `screen.text("AB", 20, 10, 2, ink)` with `screen.text("AB", Point{20,10}, TextStyle{Scale{2},ink})`. Set alignment by name. Pass the same style to fitting and drawing without manually dividing the available width by the scale.

The built-in typeface, glyph coverage and fallback behavior are described in the [library guide](../API.md#extended-character-set).
