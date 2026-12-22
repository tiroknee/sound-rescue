# Sound Rescue

Fly across Puget Sound, lower a swinging basket to survivors and carry up to six people to rooftop hospitals in Seattle or Suquamish. Each passenger counts when they reach the shelter door.

This standalone C++17 game uses [Amber8 RC1](vendor/amber8/docs/USING-AMBER8.md) and SDL3. It grew out of the hidden rescue game in [PHOSPHOR](https://github.com/tiroknee/phosphor).

[Download RC1 for Mac](https://github.com/tiroknee/sound-rescue/releases/download/v1.0.0-rc.1/sound-rescue-1.0.0-rc.1-macos-universal.zip) · [Release notes](RELEASE.md)

![Seattle waterfront with a Bell 47 overhead](docs/screenshots/seattle.png)

## Play

Unzip the download and open **Sound Rescue.app**. The universal app targets macOS 11 or later on Apple silicon and Intel. SDL3 is included. This prerelease is ad hoc signed and has not been notarized. macOS may block the first launch.

In the current source build, the title, rescue demo and local high scores cycle automatically. Press **Return** on any screen to start sortie 1. The RC1 download still uses the original mode menu.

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

In source builds, press **O** on the title or pause screen to toggle **Old School**. It adds glow and scanlines. It starts off on all devices and remembers your choice. Run `./build/sound-rescue --plain` to start with effects off and leave your saved preference untouched.

## Bell 47 playtest

Run `./build/sound-rescue --bell47` to start paused over Seattle in sortie 5. Press Enter to fly and R to reset the encounter. This session leaves saved scores untouched.

## Development

`make test` runs the simulation and rendering checks without SDL. `make smoke` exercises SDL startup and presentation with the dummy video driver. See the [porting notes](PORTING.md) for sources and verification.


On macOS, `make app` builds a local app linked to your installed SDL3. For distribution, use `make package-mac` with the Apple command line tools. It downloads the official SDL 3.4.20 disk image, checks its SHA-256, embeds the universal framework and verifies the extracted app. The ZIP and checksum are in `build/release/`.
