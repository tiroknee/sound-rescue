# Geometry and styling values

Use `#include <amber8/amber8.hpp>` or select `<amber8/geometry.hpp>` and `<amber8/style.hpp>`. See the [API overview](../API.md) for the supported header set.

## Draw a panel

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    constexpr Color ink{0xffffff};
    Rect panel{12, 12, 180, 32};
    screen.rect(panel, ink, Opacity{0.25});
    screen.text("RNET", panel.inset(4).origin());
    screen.line(Point{12, 46}, Point{191, 46}, ink, StrokeWidth{2});
    screen.pixel(panel.center(), ink);
}
```

These overloads use the current RGB color type and default to white. Pixels and rectangles default to full opacity. Lines default to a one-pixel stroke. Point-based text uses the default font settings. See [typography](typography.md) for styled text.

## Geometry

Fields are public signed 32-bit integers and default to zero. Helpers return values and leave the original unchanged.

| Type | Members and behavior |
|---|---|
| `Point{x, y}` | `movedBy(dx, dy)` returns a translated point. Negative positions are valid. |
| `Size{width, height}` | `empty()` checks for zero extent and validates nonnegative dimensions. |
| `Rect{x, y, width, height}` | `origin()` and `size()` return the corresponding values. `empty()` checks size. `movedBy(dx, dy)` preserves dimensions. |
| `Rect::center()` | Returns the midpoint rounded down on each axis, or the origin for an empty rectangle. |
| `Rect::inset(amount)` | Moves all edges inward, stopping dimensions at zero. A negative inset expands the rectangle. |

Translation and inset use wider arithmetic and saturate at representable bounds. Negative dimensions trigger a debug assertion when consumed. Release drawing ignores invalid or empty rectangles.

## Style values

Construct values explicitly. Read the underlying number with `value()`, except for `CornerRadius`, whose `forSize(size)` checks the shape-dependent limit. Integer styles reject Boolean and fractional arguments. Each style has a distinct type even when ranges match.

| Type | Range |
|---|---|
| `Opacity` | 0.0–1.0 |
| `Scale`, `StrokeWidth` | 1–255 |
| `Spacing`, `LineSpacing` | 0–255 |
| `CornerRadius` | 0 through half the shortest side, rounded down |

Out-of-range constant expressions fail compilation even with `NDEBUG`. At runtime, debug builds assert and release builds clamp before narrowing. Release builds map NaN opacity to zero. `HorizontalAlign` provides Left, Center and Right. `VerticalAlign` provides Top, Middle and Bottom. Use them in the horizontal and vertical fields of `TextStyle`.

## Recoverable errors and version checks

`<amber8/result.hpp>` provides `[[nodiscard]] Result<T>`. Return a value or an `Error`. Check the result as a Boolean before calling `value()` on success or `error()` on failure. Accessing the wrong alternative violates the caller contract. The result stores its alternative inline. The payload retains its own allocation behavior.

```cpp
#include <amber8/amber8.hpp>

amber8::Result<amber8::Size> readSize(int width, int height) {
    if (width <= 0 || height <= 0) return amber8::Error::InvalidDimensions;
    return amber8::Size{width, height};
}

int main() {
    static_assert(amber8::version::major == 1);
    auto result = readSize(640, 360);
    if (!result) return 1;
    return result.value().width == 640 ? 0 : 1;
}
```

Error categories are `InvalidFormat`, `UnsupportedVersion`, `InvalidDimensions`, `IncompleteData` and `BufferTooSmall`. Validate external data before constructing constrained drawing values.

`<amber8/version.hpp>` provides compile-time `major`, `minor`, `patch`, `prerelease` and `string` in `amber8::version`. The candidate version is `1.0.0-rc.3`.
