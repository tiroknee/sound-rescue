# Display hosts and optional adapters

The portable library stops at [framebuffer submission](api/canvas.md). Use the [file host](USING-AMBER8.md) first to check drawing independently of device setup. The [partial upload example](api/canvas.md) copies changed scanlines into a persistent destination.

## Implement a host

1. Allocate the source canvas and a persistent destination texture or equivalent. On first use, device loss or recreation request a full upload with `screen.invalidate()`. A window expose can reuse a valid texture.
2. Translate events to [logical input](api/input.md). Compute [Viewport::fit](api/layout.md) from physical output pixels. Account for window density, reject letterbox input and cancel gestures released outside. The application owns focus and clipboard.
3. Repaint dirty content, then upload each rectangle from the correct source offset with full row pitch. Preserve the destination outside the uploaded rectangles. On failure return false to keep the batch pending.
4. Clear the bars, draw with nearest-neighbor sampling into the viewport and present. Move the cursor overlay separately if it is host-rendered. Sleep until input or the next [animation deadline](api/animation.md).

| Environment | Integration |
|---|---|
| SDL3, including Raspberry Pi | The experimental adapter uses an XRGB8888 streaming texture. Pair the host with its matching core revision. The development checkout provides `make showroom` and `make test-sdl` for dummy/software readback. |
| Browser | Compile the portable C++ with Emscripten. Convert words to RGBA bytes with opaque alpha for ImageData. Reacquire heap views after memory growth. The offline showroom uses `make web`, `make test-web` and `make test-browser`. |
| Other C++17 hosts | Implement synchronous submission. If transferring asynchronously, copy the necessary pixels and bounds to host-owned storage before returning success. |

## Experimental opt-ins

- [Effects](api/colors.md) are off by default. Include `amber8/effects.hpp` explicitly.
- See [adaptive goals and runtime configuration](api/animation.md#optional-adaptive-rate). `amber8/adaptive.hpp` also provides `AdaptiveRate(double budgetPct = 25, int refreshHz = 60)`. Pass elapsed milliseconds, CPU milliseconds and completed frames to `observe(elapsedMs,cpuMs,frames)`. Samples below the configured interval (default 2000 ms), negative CPU and zero frames are ignored. Read `fps()` and `budget()`. Use a separate controller per workload.
- `examples/pixelart/pixel_editor.hpp` provides `PixelEditor(Icon initial = {})` for masked 16×16 sprites. Use `press(x,y,erase=false)`, `drag(x,y)`, `endStroke()`, `apply(Command)`, `replace(icon)`, `canUndo()`, `sprite()` and `draw(canvas,style,status={})`. The host handles file commands. The returned sprite reference belongs to the editor.

The optional SDKs, application loop and physical display drivers are separate from the portable headers. See [performance and validation limits](PERFORMANCE.md).
