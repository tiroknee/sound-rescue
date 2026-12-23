# Building applications with Amber8

Amber8 draws into memory. Your application owns state and decides when to repaint. A host callback sends pixels to a display, file or test buffer. You can build the first screen with a C++17 compiler and the standard library alone.

## Install the headers

Keep the supplied `include/amber8/` tree intact, including its license and implementation headers. Add the **parent of amber8** to the compiler include path. Prefer `#include <amber8/amber8.hpp>`. No library to link, SDK, reference checkout, font files or generator is required. Pin a revision or release in your application and record `amber8::version::string` when reporting issues.

For an application that vendors Amber8 at `vendor/amber8/`, retain its documentation next to `include/`. Add this line to the application's own `AGENTS.md`.

> Before editing display code, read vendor/amber8/docs/USING-AMBER8.md and the relevant pages linked from vendor/amber8/docs/API.md. Build the examples with our pinned headers. Keep device code in the host.

## Run a complete application

Save this as `main.cpp`. It renders a synthetic battery meter, idles, then redraws only the meter when the charge changes. The file host saves a complete image for each submission so either file can be opened independently.

```cpp
#include <amber8/amber8.hpp>
#include <fstream>

int main() {
    using namespace amber8;
    Canvas screen{160, 56};
    constexpr WidgetStyle green{Color{0x020c09}, Color{0x89ffad}, Color{0x89ffad},
                                Color{0x70ba91}, Color{0x15372b}};
    Widgets ui{screen, green};
    constexpr Rect bar{12, 32, 136, 12};
    int charge = 25;
    int frames = 0;

    auto save = [&](const std::uint32_t* pixels, const DirtyRegions&) {
        std::ofstream file(frames == 0 ? "low.ppm" : "high.ppm", std::ios::binary);
        file << "P6\n" << screen.width() << ' ' << screen.height() << "\n255\n";
        for (int y = 0; y < screen.height(); ++y) {
            for (int x = 0; x < screen.width(); ++x) {
                auto rgb = pixels[y * screen.width() + x];
                for (int shift : {16, 8, 0})
                    file.put(static_cast<char>((rgb >> shift) & 255));
            }
        }
        file.close();
        if (!file) return false;
        ++frames;
        return true;
    };

    auto pump = [&] {
        auto repaint = screen.consumeRepaint();
        if (repaint.full()) {
            screen.clear(ui.style.background);
            ui.label({12, 8}, "BATTERY");
        }
        if (!repaint.empty()) ui.meter(bar, charge);
        return screen.present(save);
    };

    if (!pump() || !pump() || frames != 1) return 1;
    charge = 75;
    screen.invalidate(bar);
    return pump() && frames == 2 ? 0 : 1;
}
```

Run from a writable directory containing `main.cpp` and `include/`. Use `-Ivendor/amber8/include` instead for the vendor layout above.

```sh
c++ -std=c++17 -O2 -Iinclude main.cpp -o battery
./battery
```

Expect exit code zero and two binary PPM images, `low.ppm` and `high.ppm`. Each is 160×56. The title and background stay fixed. The bright fill grows from 34 to 102 pixels. The second pump call has no pending work and creates no file.

## Move from files to a display

1. Keep one Canvas alive. The initial nonempty canvas requests a full repaint. Route input to the focused component, update the model and invalidate affected rectangles. For a simple full redraw call `screen.invalidate()`.
2. Consume repaint requests once. Redraw every affected layer, including old and new bounds for moving objects. The example has only one changing layer. For several, iterate the rectangles or redraw the whole frame. Drawing already records upload bounds.
3. Call `present` even when no repaint was requested. It skips the callback while idle. On a failed upload return false and retry later. The example exits on file failure. Keep the canvas alive and avoid recursive presentation.
4. The callback receives the framebuffer base and a borrowed batch of framebuffer rectangles. For each row, start at `pixels + y * screen.width() + rect.x`. Copy `rect.width` words. A word is `0x00RRGGBB`. Convert channels for the destination, including alpha if required. The row pitch is the full width times four. Return true only after accepting the whole batch.
5. Wait for input, a retry or the next animation deadline. Pass monotonic milliseconds from the host. Keep input, drawing and presentation serialized.

## Choose an API

| Task | Start here |
|---|---|
| Draw shapes with RGB colors | [Colors and shapes](api/colors.md) and [typed arguments](api/geometry.md) |
| Limit drawing to a panel or copy changed rows | [Canvas and views](api/canvas.md) |
| Measure, fit or wrap UTF-8 labels | [Typography](api/typography.md). Use the same TextStyle throughout. |
| Load an icon or reuse a compiled sprite | [Sprite views and transforms](api/sprites.md) |
| Handle input, position panels and reject clicks in the bars | [Events](api/input.md) and [layout](api/layout.md) |
| Edit a command or browse a long list | [Widgets](api/widgets.md) |
| Schedule a transition and sleep while idle | [Animation](api/animation.md) |

The linked guides contain compiled examples. See the [header reference](API.md), [host guide](BACKENDS.md), [performance notes](PERFORMANCE.md) and [migration guide](MIGRATION.md).

## Avoid common failures

- A default 640×360 canvas uses 921,600 bytes for pixels. Allocate it once. A view shares pixels and clips locally. A clone allocates another framebuffer. Recreate views and reacquire pointers after moving an owner.
- Keep borrowed text, editable buffers, providers and sprite payloads alive. Check a Result before accessing its value. Direct writes through `data()` need explicit invalidation.
- Write `Point{x,y}` or `Rect{x,y,w,h}` explicitly for overloaded text calls. Coordinates are logical pixels. Use `Color{0xffb43e}` for RGB.
- The font has a fixed repertoire. Complex text shaping, arbitrary font loading and general image decoding are outside the core. Hosts provide windows, file access, clipboard, event translation and clocks. The library supplies no application focus manager, transport or persistent storage.
