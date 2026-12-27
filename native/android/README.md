# Android ARM64 compile check

Compile the game and its three scene modules for Android 9 (API 28).
This check produces object files only. There is no Android launcher or APK.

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
No disc image, device or desktop runtime dependencies are required.
