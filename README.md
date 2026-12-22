# Sound Rescue

Fly across Puget Sound, lower a swinging basket to survivors and carry up to six people to rooftop hospitals in Seattle or Suquamish. Each passenger counts when they reach the shelter door.

This standalone C++17 game uses [Amber8 RC1](vendor/amber8/docs/USING-AMBER8.md) and SDL3. It grew out of the hidden rescue game in [PHOSPHOR](https://github.com/tiroknee/phosphor).

[Download RC2 for Mac](https://github.com/tiroknee/sound-rescue/releases/download/v1.0.0-rc.2/sound-rescue-1.0.0-rc.2-macos-universal.zip) · [Raspberry Pi downloads](https://github.com/tiroknee/sound-rescue/releases/tag/v1.0.0-rc.2) · [Release notes](RELEASE.md)

![Seattle waterfront with a Bell 47 overhead](docs/screenshots/seattle.png)

## Play

Unzip the download and open **Sound Rescue.app**. The universal app targets macOS 11 or later on Apple silicon and Intel. SDL3 is included. This prerelease is ad hoc signed and has not been notarized. macOS may block the first launch.

The title, rescue demo and local high scores cycle automatically. Press **Return** on any screen to start sortie 1.

| Control | Action |
| --- | --- |
| W / S | Climb or descend. Tap S to land gently over H with the basket retracted. |
| A / D | Fly west or east. Seattle is east, Suquamish west. |
| Space | Hold to lower the basket. Release to reel someone in. |
| Shift | Boost. With a rider, fly steadily until the STEADY prompt before boosting. |
| Esc | Pause. Enter resumes, M returns to the title, Esc again quits. |
| Tab | View local scores from the title or mission summary screen. |

Fly the [20 sorties](ROADMAP.md) and then randomized advanced flights. One crash or three losses ends the mission. Each completed sortie forgives one loss. Countdowns start on sortie 6. Fly high until SCOUTING appears to avoid starting new timers. Watch for flares and avoid yellow tourist helicopters. A bird strike adds three people near the wreck. Their 90-second clocks start after surfacing within rescue range.

Each delivery earns 100 points plus the seconds left when caught. Deliver a whole group for another 250. A perfect sortie adds 1,000. Night adds 25%. A boarding gives nearby people with active timers up to 15 extra seconds. Scores are saved in SDL's per-user preferences folder for Sound Rescue.

## From the flight deck

| First pickup in Seattle | Fishing boat off Bainbridge Island |
| --- | --- |
| ![Swimmer reaching the basket](docs/screenshots/winch.png) | ![Boat sending up a distress flare](docs/screenshots/trawler.png) |

![Night search during a thunderstorm](docs/screenshots/storm.png)

## Build from source

Install a C++17 compiler, Make and SDL3 development files. On macOS with Homebrew, use `brew install sdl3 pkg-config`. On Linux, SDL3 must be visible to `pkg-config`.

```sh
make run
```

Press **O** on the title or pause screen to toggle **Old School**. It adds glow and scanlines. It starts off on all devices and remembers your choice. Run `./build/sound-rescue --plain` to start with effects off and leave your saved preference untouched.

## Bell 47 playtest

Run `./build/sound-rescue --bell47` to start paused over Seattle in sortie 5. Press Enter to fly and R to reset the encounter. This session leaves saved scores untouched.

## Development

`make test` runs the simulation and rendering checks without SDL. `make smoke` exercises SDL startup and presentation with the dummy video driver. See the [porting notes](PORTING.md) for sources and verification.

## Install on Raspberry Pi OS Trixie

Run `dpkg --print-architecture` on the Pi. Choose the matching installer from a release that includes Pi packages. The original Zero and Zero W use `armhf`. A Zero 2 W, Pi 3, 4 or 5 running a 64-bit OS uses `arm64`.

In the folder containing the downloaded installer, run the commands below. Replace the filename with the one you downloaded.

```sh
sudo apt update
sudo apt install ./sound-rescue-1.0.0-rc.2-armhf.deb
```

For 64-bit systems use `sudo apt install ./sound-rescue-1.0.0-rc.2-arm64.deb` instead. The `./` tells APT to use the local file. APT gets missing dependencies such as SDL3 from your configured repositories.

Launch **Games → Sound Rescue** or run `sound-rescue` from a graphical session. Install a newer file the same way to upgrade. Remove the package with `sudo apt remove sound-rescue`. Personal scores and settings stay in your home directory.

## Release builds

For every new version, update `VERSION` and run **`make release`** on macOS. This runs the game tests, builds the Mac ZIP, two Pi tarballs and both Debian packages and verifies their shared `build/release/SHA256SUMS`. It does not publish or deploy anything.

| File suffix | Target |
| --- | --- |
| `macos-universal.zip` | Apple silicon and Intel, macOS 11+ |
| `armhf.deb`, `pi-armv6.tar.gz` | Original Pi Zero and Zero W, 32-bit Raspberry Pi OS |
| `arm64.deb`, `pi-arm64.tar.gz` | Pi Zero 2 W and Pi 3/4/5, 64-bit Raspberry Pi OS |

For a manual tarball install, first install the SDL3 runtime (`sudo apt install libsdl3-0`). Extract the matching archive with `tar -xzf <archive>`, enter the extracted folder and run `./sound-rescue` from a graphical session. Both builds link dynamically against Pi OS libraries and were built with SDL 3.2.10 headers.

### Build prerequisites

- Mac builds use Apple's command line tools. `make app` uses local SDL3. `make package-mac` downloads and verifies SDL 3.4.20, embeds the universal framework and checks the extracted app.
- `make package-pi` builds both Pi binaries with Clang and LLVM LLD and packages each as a tarball and a `.deb` using macOS bsdtar. Debian versions use `~rc.2` for `-rc.2` so the final release sorts later. The default `PI_TOOLCHAINS` directory is `../tiroknee/amber8/build/toolchains`. To use another Amber8 checkout, run `make release PI_TOOLCHAINS=/path/to/amber8/build/toolchains`. Use the SDK's `emsdk/upstream/bin/lld`, install `lld` on PATH or set `PI_LLD`.
- Prepare the local snapshots once in the Amber8 checkout with `make pi-setup PI_HOST=user@zero` and `make arm64-setup ARM64_HOST=user@pi3` against matching Pi OS systems with g++ and SDL3 development files. These supply `pi-sysroot` and `arm64-sysroot`. Subsequent Pi builds run offline. The snapshots stay outside the archives.

The release command checks the archived Pi executables byte for byte. Run `SDL_VIDEO_DRIVER=dummy ./sound-rescue --smoke` on each target to check startup separately. Confirm controls and rendering on hardware before claiming physical playtest coverage.
