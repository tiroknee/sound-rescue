# Sprites and binary assets

Use `Sprite<W,H,Bits,Masked=false>` for compiled artwork and `SpriteView` for borrowed bytes. Include `<amber8/sprite.hpp>` or the umbrella header. Both draw directly into a Canvas or CanvasView without allocating a transformed image.

```cpp
#include <amber8/amber8.hpp>
#include <array>

int main() {
    using namespace amber8;
    constexpr Sprite<3,2,3,true> icon{{0x88,0xc6,0x03,0x3b}};
    std::array<std::uint8_t,12> bytes{};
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

- `surface.sprite(image, Point origin, SpriteStyle style = {})` and `image.draw(surface, origin, style)` use the active palette. Supply a custom ramp with `image.draw(surface, origin, ramp, style)`. The origin is the top left of the transformed bounding box in local coordinates.
- Defaults are scale 1, no flip, zero rotation and full opacity. First mirror the source with `Flip::None`, `Horizontal`, `Vertical` or `Both`. Horizontal exchanges left and right. Then rotate clockwise with `Rotation::Deg0`, `Deg90`, `Deg180` or `Deg270`. Finally replicate each pixel at integer scale 1–255. The mask follows every transform. A draw records at most one clipped damage rectangle.
- `size(style = {})` returns the transformed Size, swapping width and height at 90° and 270°. `at(x,y)` reads the original index, returning −1 for a transparent or out-of-bounds pixel. Opaque index zero paints the first ramp color. One bit maps to shades 0 and 7, two bits to 0, 2, 5 and 7, and three bits directly to 0–7.
- Compiled sprites retain `draw(surface, origin, Scale, Opacity = Opacity{1})`. Use the Point and SpriteStyle overload for a custom ramp. Use `view()` on a live compiled sprite to borrow its packed array.

## Reading and writing

Both factories take a byte pointer and the exact number of accessible bytes and return `Result<SpriteView>`. Check success before calling `.value()`. A view borrows the payload. Keep the backing array alive at the same address and avoid modifying it during a draw. Host code handles file I/O.

- `SpriteView::fromRaw(bytes, length, Size, Depth, bool masked = false)` takes the payload alone. Choose `Depth::One`, `Two` or `Three`. Width and height each range from 1 to 65535.
- `SpriteView::fromBytes(bytes, length)` reads a single v1 asset. Its eight-byte header begins with hex `41 38 01`. Next comes the literal bit depth with bit 2 set for a mask and bits 3–7 clear. Width then height are unsigned little-endian 16-bit fields. Asset versioning is independent of library releases.
- Pixels are row-major, low bits first, with no row padding. For N pixels at B bits each, round N × B bits up to whole bytes. An optional mask adds N bits rounded up separately. A set bit means opaque. See the paired raw and v1 fixtures (source checkout).
- `data()` and `payloadSize()` expose the color and optional mask bytes together, excluding the header. `depth()` and `masked()` report their format. `writeTo(out, capacity)` returns `Result<std::size_t>` with the number of bytes written, including `SpriteView::headerSize`. It preserves the original payload, including hidden colors. An overlapping destination can overwrite the source, so reparse after an in-place write.

| Error | Cause |
|---|---|
| InvalidFormat | Wrong magic, reserved flags or trailing bytes |
| UnsupportedVersion | Unknown asset version |
| InvalidDimensions | Invalid extent or unrepresentable byte count |
| InvalidDepth | Depth outside 1–3 |
| IncompleteData | Null input or missing header, color or mask bytes |
| BufferTooSmall | Missing or short output buffer. No bytes written. |
