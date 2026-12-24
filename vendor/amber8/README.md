# Amber8

**A graphics toolkit for people who want to build their own kind of computer.**

**[Build your first Amber8 application](docs/USING-AMBER8.md)** · [Documentation index](docs/README.md) · [Migration guide](docs/MIGRATION.md)

**[Amber8 1.0.0-rc.3](https://github.com/tiroknee/amber8/releases/tag/v1.0.0-rc.3)** adds a 16-tone E Ink preview, font comparisons and Mac-to-Pi ARM64 builds. See the [package guide](docs/RELEASE.md).

**[Amber8 1.0.0-rc.2](https://github.com/tiroknee/amber8/releases/tag/v1.0.0-rc.2)** introduces [RGB sprites](docs/api/sprites.md). Upgrading from RC1? Read the [migration guide](docs/MIGRATION.md).

Choose the [portable core or SDL3 bundle](docs/RELEASE.md). Both include the complete header tree and a standalone status example.

![Sound Rescue at dusk, with a helicopter on a rooftop above Seattle’s waterfront](docs/showroom/rescue.png)

*The Seattle waterfront in Sound Rescue (source checkout), drawn on a 640 × 360 Amber8 canvas.*

Amber8 is a header-only C++17 library for drawing interfaces and 2D games on Raspberry Pi. It grew out of [Phosphor](#license-and-attribution) and is built for devices where the screen gives the whole product its character.

## Why use Amber8?

- **Control every pixel.** Combine bitmap type, sprites, shapes and widgets on the same canvas. A radio dial and a game cockpit can share the same drawing code.
- **Keep hardware requirements modest.** The core draws into memory on the CPU without a GPU or external libraries. When only a meter changes, you can update just that part of the screen.
- **Develop on your desktop.** Keep drawing code portable and let the host handle input and display. The showroom uses the same C++ scenes in SDL3 and in the browser through WebAssembly.

## What can you build?

| A radio terminal | A live instrument display |
| --- | --- |
| ![Green receiver readout tuned to 145.500 MHz with a signal meter and command bar](docs/showroom/receiver.png) | ![Amber spectrum sweep showing signal peaks from 144 to 146 MHz](docs/showroom/spectrum.png) |
| **An audio control panel** | **Pixel art for a game or device** |
| ![Six adjustable audio levels with volume selected](docs/showroom/widgets.png) | ![Blue radio, landscape and icons drawn with two, four, eight and sixteen shades](docs/showroom/art.png) |

### Try the showroom

With a C++17 compiler, Make, pkg-config and SDL 3.2 or newer installed, run `make showroom` from the repository root. Press **1** for the receiver, **2** for audio controls, **6** for pixel art, **7** for the simulated spectrum sweep, **8** for Sound Rescue or **0** for the searchable station directory. Press **R** for a comparison of the selected ANAKRON 8×12 terminal and pre-rasterized Atkinson Hyperlegible Next reading faces, with the built-in 5×7 retained for dense text and compatibility. Press **T** on the receiver to cycle through Phosphor, Amber, Ice and E Ink. The E Ink preview uses neutral 16-level grayscale; the default target for new themed UI is 16 tones of any chosen hue, with legacy and RGB exceptions.

See the showroom guide (source checkout) for the full controls and offline browser setup.

## Draw your first screen

Copy [include/amber8](include/amber8/) with its [MIT license](include/amber8/LICENSE) into your include path. This example draws a signal meter at 75% strength.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    constexpr Color ink{0x89ffad};
    Canvas screen;
    screen.clear(Color{0x020c09});
    screen.text("SIGNAL", Point{24, 24}, TextStyle{Scale{2}, ink});
    screen.rect(Rect{24, 48, 200, 12}, ink, Opacity{0.25});
    screen.rect(Rect{24, 48, 150, 12}, ink);
}
```

The pixels are now in memory. To show them in a window, see how the native showroom (source checkout) uses the SDL3 adapter (source checkout).

Explore [typed drawing](docs/api/geometry.md), [partial updates](docs/api/canvas.md), [colors, shapes and effects](docs/api/colors.md), [text layout](docs/api/typography.md), [sprites](docs/api/sprites.md), [input](docs/api/input.md), [layout](docs/api/layout.md), [widgets](docs/api/widgets.md) and [animation](docs/api/animation.md). The [library guide](docs/API.md) covers the canvas, widgets, fonts and sprites.

## Performance

### Raspberry Pi Zero W · Headless vs. HDMI

On the original single-core Zero W, the scrolling terminal used **14% of the CPU** to draw 30 frames per second into memory. Sending those frames to HDMI raised CPU use to **72%**. Both runs completed 300 frames in ten seconds. Two HDMI submissions finished late.

| 640 × 360 workload at 30 FPS | Draws/s | Headless CPU | Peak RAM | HDMI submissions/s | HDMI CPU | Peak RAM |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Idle | — | <0.01% | 3.7 MiB | — | <0.01% | 59.2 MiB |
| Scrolling terminal | 30.00 | 13.97% | 3.7 MiB | 30.00 | 72.21% | 59.2 MiB |
| Spectrum dashboard | 30.00 | 2.77% | 3.6 MiB | 30.00 | 27.59% | 59.2 MiB |
| 48 moving sprites | 30.00 | 18.50% | 3.5 MiB | 30.00 | 75.82% | 59.2 MiB |
| Sound Rescue in rain | 23.18 | 99.02% | 11.3 MiB | 14.22 | 95.48% | 65.0 MiB |

**Texture uploads were the largest display cost at 30 FPS.** The terminal uploaded the full canvas each frame, averaging 17.7 ms per upload. The dashboard uploaded 11.8% of the canvas on average and spent 5.5 ms per frame on uploads. A 30 FPS application has 33.3 ms for the entire frame.

The Pi scaled the canvas to 1280 × 720 at 60 Hz using SDL3 and OpenGL. CPU is a percentage of one core and peak RAM covers the whole process. Idle waits after drawing once. HDMI rates count completed SDL submissions. Actual panel cadence was not measured.

See all rates and display costs (source checkout) or run the comparison (source checkout) on a Zero W. Each pass uses the same scripted workloads at 15, 30 and 60 FPS, plus an uncapped run.

## Development

**RC1 hardware baseline.** The original Zero W regression (source checkout) passed. Zero 2 W validation remains open. See the roadmap (source checkout) for release milestones and the [changelog](CHANGELOG.md) for recent changes.

Run commands from the repository root. Native checks need Python 3, a C++17 compiler, GNU Make, `sha256sum` and `cmp`.

| Command | Purpose |
| --- | --- |
| `make test` | Check native rendering against the frozen reference and baseline images |
| `make benchmark` | Run the short reference benchmarks |
| `make benchmark-standard` | Measure five workloads on this computer |
| `make benchmark-standard-zero` | Run headless on the original Pi Zero W (source checkout) over SSH |
| `make benchmark-pair-zero` | Compare headless and HDMI on the Zero W, pausing and restoring the showroom |
| `make showroom` | Launch the native showroom with SDL3 |
| `make web` | Build the offline showroom at `build/web/index.html` with Emscripten and Python 3 |

### Cross-compile for 64-bit Raspberry Pi OS on a Mac

Use Apple Clang, GNU Make, Python 3.12+ and LLVM LLD. Make looks for the local Emscripten SDK’s `lld` first, then `lld` on PATH. Override `PI_CXX` and `PI_LLD` if needed. The trusted Pi needs a Debian ARM64 userland, SSH key access, `g++` and `libsdl3-dev`. Setup reads the Pi’s headers and libraries over SSH. It leaves installed packages alone.

    export ARM64_HOST=user@host
    make arm64-setup
    make -j4 arm64
    make test-arm64
    make benchmark-standard-arm64

- **Setup** requires a trusted SSH destination. Replace `user@host` with your login and hostname or an SSH alias. SSH uses your normal configuration unless you set `ARM64_KEY` to a key file. Refresh the cached sysroot after changing OS or library versions. For privately extracted Debian packages, pass `ARM64_SDL_PREFIX=/absolute/path/to/usr` at setup. Setup remembers the prefix for the same SSH host. Keep that directory on the Pi for SDL tests or switch back with `make arm64-setup ARM64_SDL_PREFIX=/usr`.
- **Build** works offline after setup. It writes Linux AArch64 executables `build/arm64/showroom` (SDL3) and `build/arm64/suite` (headless).
- **Test** transfers the showroom temporarily and runs its SDL3 dummy video and software renderer checks on the Pi. No monitor or service changes are needed. HDMI output and physical input require separate checks.
- **Benchmark** runs the five headless workloads on the Pi and saves `build/arm64/suite.json` locally. Preserve results in `build/logs/` before cleaning.

For the **32-bit original Zero W**, set `PI_HOST` to the board’s SSH destination before running `make pi-setup`, `make -j3 pi`, `make test-pi` (QEMU) and `make benchmark-standard-zero` (hardware). Its ARMv6 sysroot and binaries stay separate. See the Zero W deployment guide (source checkout).

## Project guide

- Showroom controls and setup (source checkout) cover the native and browser hosts, pixel editor, radio demo and Sound Rescue.
- Testing and benchmarks (source checkout) lists the platform suites and explains the measurements.
- Architecture (source checkout) and roadmap (source checkout) record design decisions and open hardware checks.
- Pi workflow (source checkout) covers cross-compilation, QEMU and deployment.

The shared showroom lives in `examples/showroom/` alongside its `native/` and `web/` hosts. The reusable SDL3 adapter lives in `backends/sdl3/`. Build rules are grouped by task in `mk/`. Generated builds and local measurements go in `build/`. Recorded benchmark runs live in `benchmarks/results/`.

## Build directories

Run `make clean` to remove the five output directories below. Save any benchmark results you want to keep in `build/logs/` first.

| Directory under `build/` | Contents | Clean removes it |
| --- | --- | --- |
| `native/` | Native programs, tests and captured frames | Yes |
| `web/` | Offline showroom, parity tests and browser exports | Yes |
| `benchmarks/` | Benchmark binaries, extracted LVGL, reports and measurements | Yes |
| `arm64/` | ARM64 SDL3 showroom, headless suite, objects and measurements | Yes |
| `pi/` | Zero W ARMv6 objects, executable and QEMU boot files | Yes |
| `toolchains/` | Emscripten SDK, browser environment and both Pi sysroots | No |
| `dependencies/` | Verified LVGL source archive | No |
| `logs/` | Hardware records, QEMU log and saved experiments | No |

If using the local SDK, run `source build/toolchains/emsdk/emsdk_env.sh` before web builds. Browser tests use `build/toolchains/browser/bin/python` when available and otherwise use `python3`. Override this with `BROWSER_PYTHON`.

## Contributing

Read the contribution guide (source checkout) before proposing changes. Follow the security policy (source checkout) to report a vulnerability privately.

## License and attribution

Amber8 is distributed under the MIT License (source checkout). Keep the original license and revision with code derived from Phosphor.

[Phosphor a2bdb4f](https://github.com/tiroknee/phosphor/tree/a2bdb4f3d55b8a9222dbb458101089c68367af37) by tiroknee, copyright 2026, [MIT](reference/LICENSE). The reference/core directory is an unmodified copy of src/core at reference/REVISION. The native test and benchmark targets check the snapshot manifest. Upstream AGENTS.md, CONTRIBUTING.md and PROJECT.md informed the separation of core and hosts.
