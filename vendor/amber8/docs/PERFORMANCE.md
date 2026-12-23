# Memory and performance

A Canvas stores four bytes per pixel. At 640×360 the pixel buffer takes 921,600 bytes (900 KiB). A CanvasView shares it. A clone or enabled effects output adds another 900 KiB at this size. Allow separate memory for driver textures, host conversions, assets, application data and any queued frames.

Allocate resources at setup. Draw only changed layers and keep generated labels out of hot loops. Use a borrowed list provider for large data. Keep dirty rectangles tight where that saves work. A full repaint can be cheaper than many small uploads. Dirty tracking merges overlaps and falls back to one full frame beyond 16 separate regions. A static screen should produce no submissions after the initial successful upload.

## Measure the right stage

- Measure scene drawing with labels prepared in advance. Warm up, collect many samples and record median and p95. Report compiler, options, device, palette and canvas size.
- Measure upload, composition, presentation and event wakeups separately. A renderer returning from present cannot establish physical refresh or input latency. At 60 Hz, all stages together have about 16.67 ms per interval.
- Compare identical workloads and verify pixels first. In a development checkout, `make benchmark` covers headless rendering, `make benchmark-effects` isolates optional effects and `make benchmark-sdl` exercises the host. Keep emulation and hardware measurements separate.

## RC2 sprite comparison

A 64×64 RGB sprite requires 12,288 bytes, up from 1,536 bytes for a three-bit source. Either mask adds 512 bytes. Budget separately for retained source data.

On arm64 macOS with C++17 and `-O2 -ffp-contract=off`, the 640×360 standard animation rendered 48 moving Ice stars at 3×. Ten alternating runs per build of `build/benchmarks/standard/suite animation 0` drew 600 frames each. The pre-change checkout and RC2 ended at tick 600 with the same frame hash `b06a766c`. Median throughput rose from 9,602 to 10,567 frames/s (+10.1%). Median p95 fell from 112.6 to 103.1 µs. Both used 2,640 KiB median peak RSS. The RGB star was expanded at compile time. These headless results exclude decoding, presentation and Pi hardware.

In single before/after `make benchmark` runs, Amber8 text median time was 60.46 → 60.50 µs and receiver time was 33.88 → 31.71 µs. The unchanged reference redraw moved from 4.48 to 4.53 ms. Treat small differences as observations.

## RC2 blitting

On arm64 macOS with C++17 and `-O2`, seven runs of `make benchmark-blit` compared 300 moving 640×360 camera frames per run against manual row copies. Every pixel matched. Median times across runs are in microseconds. The game comparison used alternating builds of `make benchmark-rescue` with floating-point contraction disabled and 300 deterministic frames per run.

| Headless draw | Previous median | Blit median | Previous p95 | Blit p95 |
|---|---:|---:|---:|---:|
| Panorama copy | 45.48 | 47.13 | 78.42 | 78.71 |
| Sound Rescue frame | 153.67 | 154.71 | 180.13 | 187.54 |

Blitting includes clipping and pending-region tracking. The panorama measurement excludes source validation. The game includes it. The first post-change `make benchmark` text and receiver medians rose from 60.79 and 31.67 µs to 66.54 and 42.13 µs. A repeat measured 60.63 and 31.58 µs. These timings vary between runs.

With Python's default XZ compression of unstripped ARM64 cross-builds, the standard suite grew from 89,436 to 89,936 bytes and the showroom from 137,140 to 137,684 bytes. These are whole executables. Game-only package cost, Pi frame times and physical presentation remain unmeasured for blitting.

## Platform evidence

Local native builds, offline WebAssembly, Chromium, SDL dummy/software readback and ARMv6 QEMU provide development checks. Physical Zero 2 W validation remains open. Prior original Zero W trials predate the candidate. Repeat on hardware before claiming candidate performance. Linux desktop and interactive macOS presentation also require candidate validation. Pi 3–5 compatibility remains unverified. Windows is best effort.

## RC2 widget sizing

On arm64 macOS with C++17 and -O2, all 14 SDL dummy/software tour BMPs and the original widget fixture bytes matched before and after D64. Single headless `make benchmark` runs varied substantially. Receiver median time went from 38.13 to 51.85 µs and text from 62.25 to 80.00 µs. Repeating the saved receiver executables nine times each in alternating order gave median draw times of 30.96 and 30.83 µs respectively, with median p95 of 31.21 and 31.00 µs. These measurements exclude display presentation. Physical Pi timing remains open.
