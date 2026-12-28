Play *Harvest Moon: A Wonderful Life* on desktop with keyboard or controller support, widescreen, higher resolutions and optional smoother motion.

**You need your own US revision 0 GameCube disc image (`GYWEE9`).** Choose a complete ISO or lossless RVZ when prompted. The player reads it in place. No disc image, movies, music or saves are included.

## Download a player

| System | Download | Getting started |
| --- | --- | --- |
| Windows 10+ (x64) | [Windows ZIP](@DOWNLOAD@/Forget-Me-Not-windows-x86_64.zip) | Extract everything and run `hmawl.exe`. Keep the DLLs beside it. This build is unsigned. |
| macOS 13+ (Apple Silicon and Intel) | [Universal ZIP](@DOWNLOAD@/Forget-Me-Not-macos-universal.zip) | Extract and open `Forget-Me-Not.app`. The app is ad hoc signed and has not been notarized by Apple. |
| Linux x86-64 | [AppImage](@DOWNLOAD@/Forget-Me-Not-linux-x86_64.AppImage) or [tar.gz](@DOWNLOAD@/Forget-Me-Not-linux-x86_64.tar.gz) | Run `chmod +x Forget-Me-Not-linux-x86_64.AppImage` and open it, or extract the archive and run `hmawl`. Requires Vulkan and glibc 2.28+. |

[SHA-256 checksums](@DOWNLOAD@/SHA256SUMS) cover all five downloads. The source archives below are for developers.

## Your first morning

Choose **New Game** with W or S and press Space. Move with WASD, cancel with Shift and open the rucksack with Enter. Press Esc for settings or F11 for fullscreen. On a gamepad, press Back + Start for settings.

Write in the diary beside the bed to save your progress. Both diary entries share `GYWEE9.awlcard`. Quit and back it up before updating. To transfer a farm to or from Dolphin, download the optional [diary converter](@DOWNLOAD@/Forget-Me-Not-Diary.pyz) and follow the [transfer guide](@SOURCE@/native/README.md#transfer-a-farm-with-dolphin). It requires Python 3.9 or later.

This is a development build. Some events are still untested, movie timing can vary and the GBA link is unavailable. See [what works](@SOURCE@/README.md#what-works) and the [controls and save locations](@SOURCE@/native/README.md).
