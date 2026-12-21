# Animation and invalidation

Include `<amber8/animation.hpp>` and `<amber8/invalidation.hpp>` or use the umbrella header. Keep one Animation per independent timeline. Supply monotonic milliseconds as `std::uint64_t` using the same clock for every call. The host owns the wait and redraw loop.

| Operation | Contract |
|---|---|
| `start(now, unsigned fps, unsigned durationMs)` | Start or restart. Clamp the rate to 1–1000. The initial sample is due immediately. Zero duration completes on the first tick. |
| `running()` | Initially false. True until stopped or the final sample is delivered. |
| `waitMs(now)` | Returns an int. −1 means no deadline, 0 means due now, positive values give milliseconds until the next sample. |
| `tick(now, unsigned& positionMs)` | Returns false and leaves the output alone if early or idle. Otherwise deliver the latest due position relative to the start. Skip missed samples and deliver the exact duration once at completion. |
| `setRate(now, unsigned fps)` | While running, retime the next sample from the original start using the same clamp. The duration stays fixed. |
| `stop()` | Cancel without emitting a final sample. |
| `Invalidation::invalidate()` and `consume()` | A separate single-threaded Boolean flag for model changes. Starts dirty. Multiple requests coalesce. Consume returns the previous flag and clears it. |

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen{100, 10};
    Animation sweep;
    Invalidation dirty;
    sweep.start(1000, 10, 500);
    unsigned position = 0;
    int paints = 0;
    for (auto now : {1000, 1040, 1320, 1500, 1700}) {
        if (sweep.tick(now, position)) dirty.invalidate();
        if (!dirty.consume()) continue;
        Widgets{screen}.meter(screen.bounds(), int(position / 5));
        ++paints;
    }
    return paints == 3 && position == 500 && sweep.waitMs(1700) == -1 ? 0 : 1;
}
```

The example paints at positions 0, 300 and 500 ms. A host can combine the deadline with input waits and cursor blink timing. Service [pending uploads](canvas.md) even if the model is clean. Adaptive rate control is experimental and requires a separate include.
