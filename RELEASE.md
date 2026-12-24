# Sound Rescue 1.0.0 RC6

Fly across Puget Sound, lower the basket to survivors and bring them back to a rooftop hospital. Press **Return** during the title, demo or high scores to start the first of 20 sorties.

## New in RC6

- Updated Amber8 to 1.0.0-rc.3. Controls, rendering settings and flight timing are unchanged.

## New in RC5

- Adaptive rendering starts at 60 FPS and adjusts once a second to target 45–60 FPS on desktop or 30–60 FPS on Raspberry Pi.
- Press **F3** (or **Fn+F3** on Mac) to toggle the live FPS and CPU overlay. It starts hidden.

## New in RC4

- Amber8 RC2 now draws the scrolling coastline, Bell 47 canopy and rescue basket. The original colors, controls and flight timing are unchanged.

## New in RC3

- Windows x64 builds include SDL3 in a portable ZIP.
- Escape pauses or resumes flight, returns from the mission summary and leaves the title screen open. Quit from any screen with **Command+Q** on Mac or **Ctrl+Q** on Windows, Raspberry Pi and Linux.

## New in RC2

- Raspberry Pi builds include Debian installers for ARMv6 and ARM64.
- The title screen cycles through rescue demos and local high scores. Return starts Arcade directly.
- Glow and scanlines start off. Press **O** on the title or pause screen to toggle **Old School**. The game remembers your choice.

## Mac

Download **sound-rescue-1.0.0-rc.6-macos-universal.zip**, unzip it and drag **Sound Rescue.app** to Applications. The app includes SDL3 and targets Apple silicon and Intel Macs running macOS 11 or later. It is ad hoc signed and has not been notarized. macOS may block the first launch. See [Apple’s instructions for opening apps](https://support.apple.com/en-us/102445).

## Windows x64

Extract **sound-rescue-1.0.0-rc.6-windows-x64.zip** and launch **sound-rescue.exe** from the extracted folder. Keep **SDL3.dll** beside the executable. This build is unsigned.

## Raspberry Pi OS Trixie

Run `dpkg --print-architecture` on the Pi. Download the matching installer and run the command from the download folder after `sudo apt update`.

| Architecture | Typical devices | Install |
| --- | --- | --- |
| armhf | Original Zero and Zero W | `sudo apt install ./sound-rescue-1.0.0-rc.6-armhf.deb` |
| arm64 | Zero 2 W and Pi 3, 4 or 5 running a 64-bit OS | `sudo apt install ./sound-rescue-1.0.0-rc.6-arm64.deb` |

Open **Games → Sound Rescue** or run `sound-rescue` from a graphical session. To uninstall, run `sudo apt remove sound-rescue`.

**SHA256SUMS** covers both desktop ZIPs and both Pi installers.

## First flight

Use **WASD** to fly. Hold **Space** to lower the basket and release to lift. Tap **S** over the hospital H with the basket retracted to land. Passengers count when they reach the shelter door.

![A Bell 47 above the Seattle waterfront](https://raw.githubusercontent.com/tiroknee/sound-rescue/v1.0.0-rc.3/docs/screenshots/seattle.png)

Testing covered the gameplay suite and headless startup on Apple silicon. The Windows and Pi packages were checked during cross-compilation. Windows, physical Pi and Intel Mac playtests are still open. Please [report issues](https://github.com/tiroknee/sound-rescue/issues) with your device, OS version and sortie number.
