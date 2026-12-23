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

## Optional adaptive rate

Include `<amber8/adaptive.hpp>` separately. The application chooses performance goals. The host measures elapsed time, process CPU time and completed frames. The controller recommends a rate. The host applies it to the animation without changing the timeline or simulation speed.

```cpp
#include <amber8/adaptive.hpp>
#include <amber8/animation.hpp>

int main() {
    using namespace amber8;
    AdaptiveRate rate{AdaptiveRate::Goals{80, 20, 60, 500}};
    Animation flight;
    flight.start(0, rate.fps(), 15000);
    rate.observe(500, 100, 10);  // elapsed ms, CPU ms, frames
    flight.setRate(500, rate.fps());
    rate.configure({25, 5, 30});  // reduced power
    flight.setRate(500, rate.fps());
    return rate.fps()==30 ? 0 : 1;
}
```

- `AdaptiveRate::Goals` contains `cpuTarget` (25% of one core), `minFPS` (1), `maxFPS` (60) and `sampleIntervalMs` (2000). The CPU target is a best effort. A minimum rate can require more CPU than requested. Hardware can deliver fewer frames than requested.
- The controller starts at 5 FPS within the chosen bounds. CPU targets clamp to 1–100%, with nonfinite targets reset to 25%. The maximum clamps to 1–1000 FPS and the minimum to 1 through the maximum. Hosts can cap the maximum at the display refresh rate.
- `configure(goals)` keeps the current rate within the new bounds and resets recovery. Start a fresh measurement window after changing goals. Equal bounds select a fixed rate. `goals()` returns the normalized settings by value. `budget()` returns the CPU target and `fps()` the current recommendation.
- The host checks elapsed time after each frame. Once it reaches `rate.goals().sampleIntervalMs`, submit the whole window and reset the counters. The interval defaults to two seconds and clamps to at least 1 ms. To change just the interval, use `auto g = rate.goals(); g.sampleIntervalMs = 500; rate.configure(g);` and reset the window. Omitting the fourth field in a fresh set of goals restores the default.
- Pass independent samples to `observe(elapsedMs, cpuMs, frames)`. The controller ignores samples shorter than the configured interval, negative CPU time, nonfinite times and empty samples. After missed deliveries, the controller probes upward by at most 25% or one frame per second, whichever is larger, per successful sample until it reaches the ceiling. Apply changed rates with `Animation::setRate`.
- The original `AdaptiveRate(budgetPct, refreshHz)` constructor still caps the maximum at 60 FPS. The controller is experimental and has no platform dependencies.
