# Sound Rescue 1.0.0 RC2

Fly across Puget Sound, lower the basket to survivors and bring them back to a rooftop hospital. Press **Return** during the title, demo or high scores to start the first of 20 sorties.

## New in RC2

- Raspberry Pi builds include Debian installers and standalone tarballs.
- The title screen cycles through rescue demos and local high scores. Return starts Arcade directly.
- Glow and scanlines start off. Press **O** on the title or pause screen to toggle **Old School**. The game remembers your choice.

## Mac

Download **sound-rescue-1.0.0-rc.2-macos-universal.zip**, unzip it and drag **Sound Rescue.app** to Applications. The app includes SDL3 and targets Apple silicon and Intel Macs running macOS 11 or later. It is ad hoc signed and has not been notarized. macOS may block the first launch. See [Apple’s instructions for opening apps](https://support.apple.com/en-us/102445).

## Raspberry Pi OS Trixie

Run `dpkg --print-architecture` on the Pi. Download the matching installer and run the command from the download folder after `sudo apt update`.

| Architecture | Typical devices | Install |
| --- | --- | --- |
| armhf | Original Zero and Zero W | `sudo apt install ./sound-rescue-1.0.0-rc.2-armhf.deb` |
| arm64 | Zero 2 W and Pi 3, 4 or 5 running a 64-bit OS | `sudo apt install ./sound-rescue-1.0.0-rc.2-arm64.deb` |

Open **Games → Sound Rescue** or run `sound-rescue` from a graphical session. To uninstall, run `sudo apt remove sound-rescue`.

For a manual install, choose the **pi-armv6** or **pi-arm64** tarball, install `libsdl3-0`, extract the archive and run `./sound-rescue` in the extracted folder. **SHA256SUMS** covers all five downloads.

## First flight

Use **WASD** to fly. Hold **Space** to lower the basket and release to lift. Tap **S** over the hospital H with the basket retracted to land. Passengers count when they reach the shelter door.

![A Bell 47 above the Seattle waterfront](https://raw.githubusercontent.com/tiroknee/sound-rescue/v1.0.0-rc.2/docs/screenshots/seattle.png)

Testing covered the gameplay suite and headless startup on Apple silicon and in QEMU for ARMv6 and ARM64. Physical Pi and Intel Mac playtests are still open. Please [report issues](https://github.com/tiroknee/sound-rescue/issues) with your device, OS version and sortie number.
