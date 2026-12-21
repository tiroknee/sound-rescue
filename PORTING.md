# Moving Sound Rescue out of PHOSPHOR

Wait for Amber8 RC1 before importing the game or starting the conversion. Until then, PHOSPHOR holds the playable implementation.

## Source map

These paths refer to [PHOSPHOR at a2bdb4f](https://github.com/tiroknee/phosphor/tree/a2bdb4f3d55b8a9222dbb458101089c68367af37). Choose the actual import revision when work begins.

| Area | Where to look in PHOSPHOR |
| --- | --- |
| Game and coastline | `src/core/rescue.hpp`, `src/core/rescue_coast.hpp` |
| Shared scenery and wildlife | `src/core/living.hpp` |
| Clock integration, controls and menus | `src/core/controller.hpp`, `src/core/lakeside.hpp` |
| Native host | `src/native/main.cpp` |
| Gameplay tests | `tests/test_rescue.hpp` |
| Player guide | `docs/sound-rescue.md` |

## Proposed sequence after RC1

1. Record the PHOSPHOR commit and Amber8 release. Check for newer gameplay and performance changes, including the original Pi Zero W’s handling of glow and scanlines.
2. Run the original tests and capture reference flights in both modes. Include a basket pickup, a rooftop delivery, a bird encounter and a night sortie.
3. Import the game, required dependencies and tests with PHOSPHOR’s MIT notice. Separate the game from the clock launcher, settings and score storage.
4. Connect the standalone game to Amber8. Compare handling, timing, visuals and scores against the reference flights. Record desktop and physical Pi results separately.
