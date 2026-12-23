# Canvas, views and partial updates

Include `<amber8/canvas.hpp>` or `<amber8/amber8.hpp>`. A `Canvas` owns pixels and update state. A `CanvasView` borrows them. Both implement `Surface`, the drawing interface accepted by widgets and sprites. Pass a `Surface&` to a drawing helper that can target either.

## Example

This example uploads only the affected rows into a synthetic display. The first submission covers the whole frame. The second covers a single panel. The third call is idle.

```cpp
#include <amber8/amber8.hpp>
#include <algorithm>
#include <array>

int main() {
    using namespace amber8;
    Canvas screen{80, 32};
    constexpr Color ink{0xffffff}, background{};
    auto panel = screen.region({40, 0, 40, 32});
    std::array<std::uint32_t, 80 * 32> display{};
    int presents = 0;

    auto submit = [&](const std::uint32_t* pixels, const DirtyRegions& changes) {
        for (Rect r : changes) {
            for (int y = r.y; y < r.y + r.height; ++y) {
                auto start = y * screen.width() + r.x;
                std::copy_n(pixels + start, r.width, display.begin() + start);
            }
        }
        ++presents;
        return true; // A real host returns success only after presenting.
    };

    auto paint = [&](Color paper) {
        for (Rect area : screen.consumeRepaint())
            screen.region(area).clear(paper);
        return screen.present(submit);
    };

    if (!paint(background)) return 1;
    panel.invalidate();
    if (!paint(ink) || !paint(ink)) return 1;
    return presents == 2 && display[39] == background && display[40] == ink ? 0 : 1;
}
```

## Copying a rectangle

Use `destination.blit(source, Rect{sx,sy,w,h}, Point{dx,dy})` on a Canvas or CanvasView. Source pixel (sx,sy) maps to (dx,dy) in destination coordinates. Clipping either side keeps the remaining pixels aligned. For instance, when sx is −2, source column zero lands at dx + 2.

```cpp
#include <amber8/amber8.hpp>
#include <array>

int main() {
    using namespace amber8;
    Canvas screen{4,2};
    // Each row has three visible pixels and a stride of four words.
    std::array<std::uint32_t,7> scenery{1,2,3,0,4,5,6};
    auto landscape=PixelView::fromRaw(scenery.data(),scenery.size(),{3,2},4);
    if (!landscape) return 1;
    screen.blit(landscape.value(),{1,0,2,2},{0,0});
    screen.blit(screen,{0,0,2,2},{2,0});
    constexpr Sprite<2,1> tiles{{0,0,0, 255,32,64}};
    screen.blit(tiles,{1,0,1,1},{0,0});
    return screen.data()[0]==0xff2040 && screen.data()[7]==6 ? 0 : 1;
}
```

- A Canvas or CanvasView source can overlap the destination. The result is as if the original pixels had been read first. Both views respect their own clipping and local coordinates.
- `PixelView::fromRaw(pointer, count, Size, stride)` returns `Result<PixelView>`. Supply a read-only array of 0x00RRGGBB words. Count and stride are in pixels. The last row needs no trailing padding. Nonpositive dimensions, stride below width or an unrepresentable extent give `InvalidDimensions`. Null or short input gives `IncompleteData`. Use `size()` for the logical dimensions.
- A [Sprite or SpriteView](sprites.md) uses RGB triples and skips masked pixels. Include `<amber8/sprite.hpp>` for these overloads. Keep borrowed pixel and sprite sources alive, unchanged and separate from the destination. Use a Canvas source for in-place scrolling.
- Copies run at 1:1 without blending, scaling or allocations. Use `sprite()` for whole-sprite transforms and opacity. Blitting records the bounds of written pixels for presentation. No separate invalidation is needed.

## Ownership and clipping

- `Canvas(width, height)` defaults to 640×360. It is move-only. Use `clone()` to allocate an independent image with identical pixels and a full initial update. A move transfers pending work and leaves the source empty.
- `region(Rect)` returns a copyable, non-owning view. Recreate all views and pixel pointers after moving or replacing the owner. Never use them after destruction. A nested view depends on the owning Canvas, so a temporary parent view can expire safely.
- `width()`, `height()` and `bounds()` describe the requested local area. A view starts at (0, 0) even if its left or top edge is clipped. For example, in a view starting at (−3, 0), local x = 3 maps to framebuffer x = 0. Each ancestor further restricts visible pixels. Empty intersections draw nothing.
- `clear()`, primitives, text, widgets and sprites clip to the visible intersection. Views allocate no pixels. Only Canvas exposes `data()`. The framebuffer stride in pixels is the owning canvas width.

## Repaint versus presentation

| Operation | Behavior |
|---|---|
| `invalidate()`, `invalidate(Rect)` | Request a repaint and mark the clipped area for upload. Available on the canvas and views. Call after direct writes to `data()` as those bypass drawing operations. |
| `needsRepaint()` | Reports outstanding application repaint requests. The first nonempty frame starts with a full request. |
| `consumeRepaint()` | Returns the current repaint rectangles by value and clears those requests. Rendering updates the upload list without requesting another repaint. |
| `pending()` | Borrows the current upload list. Inspect it before submission. Drawing automatically adds conservative clipped bounds even if the color was unchanged. |
| `present(submit)` | Calls the synchronous host callback with the base pixel pointer and submitted regions. Returns true without calling the host if idle. A false return restores the batch. Exceptions also restore it before propagating. Work added inside the callback survives either outcome. |

Both lists use framebuffer coordinates. `DirtyRegions` supports range iteration, `size()`, `empty()` and `full()`. Each holds up to 16 rectangles inline. Overlaps merge transitively. A seventeenth disjoint rectangle falls back to one full-frame update. Order is unspecified. Lines, text and sprites each contribute at most one visible bounding rectangle.

Use one thread. Service repaint requests before presenting. Retry pending uploads even when no new repaint is requested. Do not call `present` recursively, replace the canvas during submission or retain callback references. A successful host submission does not measure what reached a physical panel.
