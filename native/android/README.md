# Android ARM64

The Android 9 (API 28) build can check the four game images alone or link a
headless replay runner. Neither build needs a disc or a device. There is no
Android app, renderer or APK.

## Compile the game and scenes

Install CMake 3.22 or newer, Ninja, Python 3.10 or newer and Android NDK r29.
Set `ANDROID_NDK_HOME` if your NDK is elsewhere. From the repository root, run

```sh
ndk="${ANDROID_NDK_HOME:-$HOME/Android/Sdk/ndk/29.0.14206865}"
cmake -S native -B build/android -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28
cmake --build build/android --parallel 1 \
    --target game-objects wlp0-objects wlp1-objects wlp2-objects
```

The four `build/android/*.objects` files list the compiled objects.
This check skips the runtime dependencies and linker tools.

## Link the headless runner

On Linux, use CMake 3.25 or newer, GNU Make and Cargo in addition to the
tools above. The build downloads pinned SDL3, FFmpeg and
[minicoro](https://github.com/edubart/minicoro/tree/02dad0f8b7cbb12fe6e216ae7a76db15ca55cd7b)
sources. Minicoro supplies the stack switch missing from Android's C library.

```sh
ndk="${ANDROID_NDK_HOME:-$HOME/Android/Sdk/ndk/29.0.14206865}"
cmake -S native -B build/android-headless -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 \
    -DAWL_ANDROID_HEADLESS=ON -DBUILD_TESTING=ON
CMAKE_BUILD_PARALLEL_LEVEL=1 CARGO_BUILD_JOBS=1 \
    cmake --build build/android-headless --target awl-tests
ctest --test-dir build/android-headless -R '^static-' --output-on-failure
```

The host checks examine symbol bindings and calling conventions. The
Android binaries are `hmawl` and `test-static-modules`. The runner links
the game, all three scenes and the native SDK, including the memory card.
Put `libavcodec.so` and `libavutil.so` on the Android library search path.
The runner accepts `--headless --iso PATH --frames N`, `--trace`, `--replay TAPE`
and `--card DIRECTORY` as in the [desktop tests](../README.md#test-without-a-window).
Use a raw US revision 0 ISO. The Android build has no RVZ reader.

To inspect the binaries on Linux x86-64, check that each `LOAD` segment
has alignment `0x4000` or larger for devices with 16 KiB pages.

```sh
out=build/android-headless
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf" -lW \
    "$out/hmawl" "$out/test-static-modules" "$out/libavcodec.so" "$out/libavutil.so"
```
