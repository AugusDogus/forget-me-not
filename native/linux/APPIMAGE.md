# Linux AppImage

Use Linux x86-64 with glibc 2.28 or newer and a Vulkan driver. Save the
AppImage in a permanent location, make it executable, then run it.

```sh
chmod +x Forget-Me-Not-linux-x86_64.AppImage
./Forget-Me-Not-linux-x86_64.AppImage
```

Choose your own US revision 0 disc image (GYWEE9) or put `game.iso` or
`game.rvz` beside the AppImage. Pass `--choose-disc` to change a saved
selection. The [portable archive](README.md) and AppImage use the same
profile. Back up `GYWEE9.awlcard` under `$XDG_DATA_HOME/forget-me-not`
or `~/.local/share/forget-me-not` before updating.

For an optional desktop shortcut, run the AppImage with `--add-to-menu`.
Repeat after moving the file. Use `--remove-from-menu` to remove the shortcut
and icon while keeping your saves.

The runtime can extract the game temporarily when FUSE is unavailable.
Use `--appimage-extract-and-run` to force this mode. To inspect the notices
or replace the FFmpeg libraries, run `--appimage-extract` in an empty
directory. Open `squashfs-root/AppRun` to run the extracted copy.

## Package a local build

Build the [portable archive](README.md#build-and-check-the-archive) first.
From the repository root, run

```sh
python3 -B native/linux/appimage.py --check "/path/to/game.iso"
```

This reads `build/Forget-Me-Not-linux-x86_64.tar.gz` and writes
`build/Forget-Me-Not-linux-x86_64.AppImage`. You can pass a different
archive as a positional argument to place the AppImage next to it.
The optional `--check` runs the 1,800-frame opening replay offscreen
from a private profile, with a read-only disc copy beside the staged
AppImage. A failed check leaves the previous AppImage in place.
The disc and test profile stay outside the packaged filesystem.

The packager uses [uruntime 0.8.5](https://github.com/VHSgunzo/uruntime/releases/tag/v0.8.5)
and includes its MIT license in `licenses/uruntime/LICENSE`. It uses
`mksquashfs` with Zstandard support or extracts that tool from
[appimagetool 1.9.1](https://github.com/AppImage/appimagetool/releases/tag/1.9.1).
Downloads are checked against pinned SHA-256 hashes and cached in
`build/appimage-tools`. Pass `--tools DIRECTORY` to reuse an existing cache.
No system installation is required.

Run the staging tests without a disc or network connection using
`python3 -B -m unittest native.linux.appimage_test`.
