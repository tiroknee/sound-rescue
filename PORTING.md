# Standalone port

The source is [PHOSPHOR a2bdb4f](https://github.com/tiroknee/phosphor/tree/a2bdb4f3d55b8a9222dbb458101089c68367af37). The original MIT notice is in [LICENSE](LICENSE). The local PHOSPHOR checkout also had a pending native optimization for the original Pi Zero W. The standalone host now defaults to plain rendering on every board. Old School enables both glow and scanlines.

[Amber8 v1.0.0-rc.2](https://github.com/tiroknee/amber8/tree/ac4dd2238e9c62db7c0a94a473d7ff93aa86613b) core release headers, licenses, example and docs are under `vendor/amber8`. The header tree matches the tagged checkout. No sibling checkout is needed to build.

| File | Purpose |
| --- | --- |
| src/rescue.hpp, src/rescue_coast.hpp | Flight physics, rescue simulation, scoring, offscreen coastline canvas, lines, circles, panel regions and masked sprites |
| src/campaign.hpp | Starting roster, vessels, lighting, weather and air traffic for each sortie |
| src/lake.hpp, src/effects.hpp | Seattle scenery and weather adapted from lake, living and effects. Amber8 Canvas owns the pixels and draws rectangles and text. |
| src/controller.hpp | Mode selection, pause, score entry and retry separated from the clock |
| src/main.cpp | Amber8 SDL3 key translation, per-user score path, Amber8 effects and SDL3 texture presentation |
| tests/test.cpp | Adapted PHOSPHOR regressions and campaign checks |

The experimental SDL3 input header under `vendor/amber8/backends` comes from the same RC2 revision. The host retains SDL's resizable letterbox display because Amber8's display adapter uses integer scaling and sets a minimum window size. Shift remains an independent boost modifier, including while pressing Tab.

The Bell 47 canopy and rescue basket use compile-time RGB sprites with binary masks. `Canvas::blit` copies the visible section of the panorama. The sky blends over an explicit dark green base to preserve the original colors after RC2 changed the default background to black. The player aircraft still needs per-column pitch and fractional scaling. Odd-width labels retain the original centering rule to avoid a one-pixel shift.

## Verification on macOS

- Ran the original PHOSPHOR `testRescue()` before importing. It captured both modes including basket, rooftop, bird and night scenes. Reference frames are local build outputs.
- With presentation effects disabled on both sides, eight Free Play frames matched byte for byte. These were base, lift, ride, unloading, raft, ferry, tumble and flock-free. Amber8's optional glow filter differs from PHOSPHOR's bloom.
- The standalone suite checks 100 seeds per scheduled sortie, renders all 20, flies the first sortie with key inputs, checks independent raft motion, tourist departures, strikes, timer limits, losses, bonuses and score persistence. The sortie 13 return test starts with a full cabin near mid-route and suppresses other bird traffic to isolate the countdown.
- The suite passed with AddressSanitizer and UndefinedBehaviorSanitizer. Both SDL dummy display paths and a single native Mac frame passed.

Manual flight feel, complete human playthroughs, physical Pi performance and the future compressed RNET package remain unverified.


## RC1 distribution

Sound Rescue RC1 shipped with Amber8 core RC1. The Mac ZIP includes SDL3 from the [official 3.4.20 release](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.20) and license notices in the app’s Resources folder. The extracted app passed native startup on Apple silicon. The dynamic loader reported SDL3 inside the app bundle. Neither Developer ID signing nor notarization was available for RC1.
