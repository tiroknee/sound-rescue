# Memory and performance

A Canvas stores four bytes per pixel. At 640×360 the pixel buffer takes 921,600 bytes (900 KiB). A CanvasView shares it. A clone or enabled effects output adds another 900 KiB at this size. Allow separate memory for driver textures, host conversions, assets, application data and any queued frames.

Allocate resources at setup. Draw only changed layers and keep generated labels out of hot loops. Use a borrowed list provider for large data. Keep dirty rectangles tight where that saves work. A full repaint can be cheaper than many small uploads. Dirty tracking merges overlaps and falls back to one full frame beyond 16 separate regions. A static screen should produce no submissions after the initial successful upload.

## Measure the right stage

- Measure scene drawing with labels prepared in advance. Warm up, collect many samples and record median and p95. Report compiler, options, device, palette and canvas size.
- Measure upload, composition, presentation and event wakeups separately. A renderer returning from present cannot establish physical refresh or input latency. At 60 Hz, all stages together have about 16.67 ms per interval.
- Compare identical workloads and verify pixels first. In a development checkout, `make benchmark` covers headless rendering, `make benchmark-effects` isolates optional effects and `make benchmark-sdl` exercises the host. Keep emulation and hardware measurements separate.

## Platform evidence

Local native builds, offline WebAssembly, Chromium, SDL dummy/software readback and ARMv6 QEMU provide development checks. Physical Zero 2 W validation remains open. Prior original Zero W trials predate the candidate. Repeat on hardware before claiming candidate performance. Linux desktop and interactive macOS presentation also require candidate validation. Pi 3–5 compatibility remains unverified. Windows is best effort.
