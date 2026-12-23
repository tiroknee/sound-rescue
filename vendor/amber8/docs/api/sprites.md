# Sprites and binary assets

Use `Sprite<W,H,Mask M=Mask::None>` for compiled artwork and `SpriteView` for borrowed bytes. Include `<amber8/sprite.hpp>` or the umbrella header. Both draw directly into a Canvas or CanvasView without allocating a transformed image.

```cpp
#include <amber8/amber8.hpp>
#include <array>

int main() {
    using namespace amber8;
    constexpr Sprite<3,2,Mask::Binary> icon{{0,0,0, 18,52,86, 255,255,255,
                                           0,255,0, 255,0,0, 0,0,255, 0x3b}};
    std::array<std::uint8_t,27> bytes{};
    auto written = icon.view().writeTo(bytes.data(), bytes.size());
    if (!written) return 1;
    auto loaded = SpriteView::fromBytes(bytes.data(), written.value());
    if (!loaded) return 2;

    Canvas display{32,24};
    SpriteStyle style{Scale{3}, Flip::Horizontal, Rotation::Deg90, Opacity{0.8}};
    display.sprite(loaded.value(), Point{4,2}, style);
    auto bounds = icon.size(style);
    return bounds.width == 6 && bounds.height == 9 ? 0 : 3;
}
```

## Drawing

For a tile or frame within a larger sprite, use [blit](canvas.md#copying-a-rectangle) with source coordinates. This preserves the original row width and mask offsets.

- `surface.sprite(image, Point origin, SpriteStyle style = {})` and `image.draw(surface, origin, style)` draw the stored RGB colors directly. The origin is the top left of the transformed bounding box in local coordinates.
- Defaults are scale 1, no flip, zero rotation and full opacity. First mirror the source with `Flip::None`, `Horizontal`, `Vertical` or `Both`. Horizontal exchanges left and right. Then rotate clockwise with `Rotation::Deg0`, `Deg90`, `Deg180` or `Deg270`. Finally replicate each pixel at integer scale 1–255. The mask follows every transform. A draw records at most one clipped damage rectangle.
- `size(style = {})` returns the transformed Size, swapping width and height at 90° and 270°. `at(x,y)` returns 0xRRGGBB or −1 for transparent and out-of-bounds pixels. Zero means opaque black.
- Compiled sprites also accept `draw(surface, origin, Scale, Opacity = Opacity{1})`. Borrow the bytes with `view()` on a live sprite. Store large sprites outside the call stack.

## Application color changes

Resolve source artwork to RGB when loading it. Keep a copy of the source to rebuild themed sprites when the colors change. See the example loader (source checkout) and [RC1 migration](../MIGRATION.md).

## Reading and writing

Both factories take a byte pointer and the exact number of accessible bytes and return `Result<SpriteView>`. Check success before calling `.value()`. A view borrows the payload. Keep the backing array alive at the same address and avoid modifying it during a draw. Host code handles file I/O.

- `SpriteView::fromRaw(bytes, length, Size, Mask mask = Mask::None)` takes an exact payload. Width and height each range from 1 to 65535.
- `SpriteView::fromBytes(bytes, length)` reads one v2 asset. The header begins with hex `41 38 02`, followed by 00 for opaque or 04 for masked. Width and height are unsigned little-endian 16-bit fields.
- Store each pixel as three bytes R, G, B from left to right and top to bottom without padding. For N pixels the color plane takes 3N bytes. With `Mask::Binary`, append ceil(N/8) bytes. Pixel i is opaque when bit i%8 in mask byte i/8 is set. See the fixtures (source checkout).
- `data()` and `payloadSize()` expose the color and optional mask bytes together, excluding the header. `masked()` reports whether the mask is present. `writeTo(out, capacity)` returns `Result<std::size_t>` with the number of bytes written, including `SpriteView::headerSize`. It preserves the original payload, including hidden colors. An overlapping destination can overwrite the source, so reparse after an in-place write.

| Error | Cause |
|---|---|
| InvalidFormat | Wrong magic, reserved flags or trailing bytes |
| UnsupportedVersion | Unknown asset version |
| InvalidDimensions | Invalid extent or unrepresentable byte count |
| IncompleteData | Null input or missing header, color or mask bytes |
| BufferTooSmall | Missing or short output buffer. No bytes written. |
