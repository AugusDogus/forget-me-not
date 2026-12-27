# Prior work and licenses

## Game research

- [ChrisNonyminus/hmawl](https://github.com/ChrisNonyminus/hmawl/tree/a6a08786729e8cc87794003acf2dc6756158719e) documented the four US executable hashes and supplied leads for SDK symbol names. This build checks each linked file against the corresponding retail file.
- [meiameiameia/AWL-Native](https://github.com/meiameiameia/AWL-Native/tree/e755d3079ee4ebe681fd99e1717a9ff0edfd80b1) provided research on the clock, movement, map collision records, the CLZ stream format, animation playback and character models. Its room and sound records helped check table interpretations. The disc tests read the user's own files.
- [thebabyhippo303/Harvest-Moon-AWL-GC-RECOMP](https://github.com/thebabyhippo303/Harvest-Moon-AWL-GC-RECOMP/tree/d1119bc3a6d082d9631774befa2ca39014bdef0e) and [doldecomp/melee](https://github.com/doldecomp/melee/tree/80d9ed0001f2223d4f6efd61be093d1d489cd5fd) were consulted for related work on recompilation and GameCube libraries.

## Library sources and headers

The following directories contain selected files with local changes for this game. Compiler settings are in [tools/libraries.py](tools/libraries.py). Original license files and per-file notices apply to the respective components.

| Local directory | Upstream revision | License |
| --- | --- | --- |
| `libs/bfbb` | [bfbbdecomp/bfbb](https://github.com/bfbbdecomp/bfbb/tree/fa9a0ee69f41b9ce884b2d93cfccbae55130bc17) | [CC0](libs/bfbb/LICENSE), Sun notices in source |
| `libs/bloodyroar` | [TechLovin/bloody-roar-r-primal-fury-gble52](https://github.com/TechLovin/bloody-roar-r-primal-fury-gble52/tree/4074fda1ab0ec819dbb29de1f81063a98570a3c4) | [CC0](libs/bloodyroar/LICENSE) |
| `libs/doshin` | [retro-meister/doshin-decomp](https://github.com/retro-meister/doshin-decomp/tree/3c6830143cfa48c8d4c0f4cac4c703cd1d05c437) | [CC0](libs/doshin/LICENSE) |
| `libs/fzero` | [karamzov123/fzero-gx-decomp](https://github.com/karamzov123/fzero-gx-decomp/tree/2b11d8c1b3673edd2452988b341334b84d4b1a5e) | [CC0](libs/fzero/LICENSE), Sun notices in source |
| `libs/kar` | [wowjinxy/KAR](https://github.com/wowjinxy/KAR/tree/cb94b157612a1d8d187f0bd6ecb5c02aa4c77b57) | [CC0](libs/kar/LICENSE), [additional notices](libs/kar/THIRD_PARTY_NOTICES.md) |
| `libs/kero` | [ProjectKero/Kero](https://github.com/ProjectKero/Kero/tree/70469d95b0845b0bf97afedd811bfbe1f12ca856) | [CC0](libs/kero/LICENSE) |
| `libs/mkdd` | [doldecomp/mkdd](https://github.com/doldecomp/mkdd/tree/0c3baef1ba96867f4ebbcdde02f7a43624224a85) | [CC0](libs/mkdd/LICENSE) |
| `libs/musyx` | [AxioDL/musyx](https://github.com/AxioDL/musyx/tree/75a6ffdbdae8334c091f7b494c8943df9b18ba7a) | [CC0](libs/musyx/LICENSE) |
| `libs/pikmin2` | [projectPiki/pikmin2](https://github.com/projectPiki/pikmin2/tree/33278d4d1bae66b2acad12e02b9dfb9e84350285) | [CC0](libs/pikmin2/LICENSE.MD) |
| `libs/ttyd` | [doldecomp/ttyd](https://github.com/doldecomp/ttyd/tree/62131fc31866f85a12e4817a8dc37f0c25eb5f8c) | [MIT](libs/ttyd/LICENSE) |
| `libs/xd` | [imyourhuckleberryponcho/Pokemon-XD-Decomp](https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp/tree/c7f6c38a448c713e67329f29ae31aef7f7c08baf) | [CC0](libs/xd/LICENSE) |

Ribbit King's decompilation supplied matching [MetroTRK](libs/kero/src/TRK_MINNOW_DOLPHIN) message handling, serial transport and target support functions, plus [Metrowerks Standard Library](libs/kero/src/MSL) routines.

The [startup routine](libs/pikmin2/src/Dolphin/os/__start.c) comes from Pikmin 2. The [MetroTRK vector stubs](src/sdk/ExceptionVectors.s) adapt its [exception table](https://github.com/projectPiki/pikmin2/blob/33278d4d1bae66b2acad12e02b9dfb9e84350285/src/Dolphin/TRK_MINNOW_DOLPHIN/__exception.s) into assembly macros with explicit vector offsets.

AxioDL's [MusyX](libs/musyx) supplies 367 matched PowerPC functions. The twelve C sources and two headers in [the DSP directory](libs/musyx/src/musyx/dsp) are unchanged from the revision above. The build compiles them in MusyX 2.0.0 link order and [embeds the result](src/sdk/musyx/DspSlave.s) in the main executable.

The native port uses the same CC0 revision's [PC renderer](libs/musyx/include/musyx/pc.h) and [SDL3 output](libs/musyx/src/musyx/runtime/hw_pc_sdl.c) for sound effects, sequences, high-quality reverb and buffered streams. Local PC changes discard disabled debug arguments and use a promoted count for the variadic effect API. The [host build](native/sdk/musyx.cmake) renames overlapping entry points. The [SDK adapter](native/sdk/musyx.cpp) validates the game's archive sections, stores native listener records and passes refill requests to the game thread. All sound data comes from the user's disc at runtime.

The [memory card status layout](include/game/MemoryCards.h) follows the [Pikmin 2 SDK header](libs/pikmin2/include/Dolphin/card.h). Its [CARDGetStatus implementation](libs/pikmin2/src/Dolphin/card/CARDStat.c) explains the distinction between the stored comment address and the calculated banner offset at 0x3C.

The [MetroTRK file handlers](libs/kar/src/metrotrk/traps.c) use the PowerPC trap sequence in Kirby Air Ride's `src/metrotrk.c`. Their names and argument registers agree with the F-Zero GX symbol map and [Geist's target interface](https://github.com/Armusss/geist-decompiled/blob/5a30bf4a4d4b437d0fe050c0d91201f6a4c36dbb/include/TRK_MINNOW_DOLPHIN/ppc/Export/targsupp.h).

The HAL library combines several versions of SysDolphin. The [particle interpreter](libs/bloodyroar/src/sysdolphin/baselib/psinterpret_particle.c) adapts Pokémon XD's particle commands to the Bloody Roar C interfaces. The [generator](libs/bloodyroar/src/sysdolphin/baselib/generator.c) and [particle updates](libs/bloodyroar/src/sysdolphin/baselib/psinterpret.c) use the joint flags, callbacks and math helpers identified in Kirby Air Ride and Pokémon XD. The [billboard and display routines](libs/xd/src/game/maximum/GSAPI/particle) use Pokémon XD's renderer.

[Melee's base library](https://github.com/doldecomp/melee/tree/80d9ed0001f2223d4f6efd61be093d1d489cd5fd/src/sysdolphin/baselib) informed controller queues, rumble, heap setup, particle rotation, object allocation, spline integration and constraints. The local [Bloody Roar](libs/bloodyroar/src/sysdolphin/baselib) and [Kirby Air Ride](libs/kar/src/sysdolphin) sources adapt those routines to this game's structures, analog trigger flags and allocation calls. Matrix transforms and texture expressions also draw on Pokémon XD.

The THP player uses the layout documented in [Kero's THPPlayer.h](https://github.com/ProjectKero/Kero/blob/70469d95b0845b0bf97afedd811bfbe1f12ca856/include/thp/THPPlayer.h). Its audio mixer adapts the remaining-sample logic from Kero's `THPPlayer.c` and Doshin's `THPSimple.cpp`.

The math library uses fdlibm sources from [F-Zero GX](libs/fzero/src) and [Battle for Bikini Bottom](libs/bfbb/src). They share the [inline square root](libs/fzero/include/msl/math_private.h) used by the US F-Zero GX build.

The character pipeline in doshin-decomp informed the ACT skeleton layout. Its Bézier interpolation and skinning routines were adapted in [AnimationMath.cpp](src/game/AnimationMath.cpp), [charPipeline headers](include/charPipeline) and [skinning](libs/doshin/src/charPipeline/skinning). This game supplies bone matrices and the destination vertex buffer separately and uses different cache synchronization.

[Arc.cpp](src/sdk/Arc.cpp) adapts the ARC implementation from [TwilitRealm/dusklight](https://github.com/TwilitRealm/dusklight/tree/cc279a3f3098c91caedced0031e3462bdfa2373b) (CC0) and the SDK interface from ttyd. The ttyd SDK headers also informed the math intrinsics, ARQ requests, alarm and thread structures.

## Native platform

The [Jibolba port](https://github.com/AugusDogus/jibolba) informed frame
pacing, the F9 comparison and the approach to interpolating GX commands.
The [lighting patch](native/patches/aurora-lighting.patch) comes from
[Jibolba's Aurora patch 0003](https://github.com/AugusDogus/jibolba/blob/ac90f80b87ef46388a303c868e4e49e6d43efcd2/docs/aurora/0003-Add-optional-per-pixel-lighting.patch)
([GPL-3.0](LICENSE)). The build applies it and the local
[filtering patch](native/patches/aurora-filtering.patch) to a private copy
of Aurora so a shared dependency checkout stays unchanged.

The [controller and keyboard pictures](native/button_pictures.cpp) adapt
[Jibolba's button artwork generator](https://github.com/AugusDogus/jibolba/blob/f82d7d34678258dcf86b76d0fd1c7e8b7a61876a/src/options/button_pictures.cpp).
The keyboard layout and GameCube trigger handling follow
[Jibolba's SDL input code](https://github.com/AugusDogus/jibolba/blob/f82d7d34678258dcf86b76d0fd1c7e8b7a61876a/src/shell/input.cpp).
The [startup pipeline generator](native/tools/pipelines.py) adapts
[Jibolba's pipeline tool](https://github.com/AugusDogus/jibolba/blob/66df166aa5522a7f8c35ac600e22b1089ba638c2/extern/pipelines.py).
These use the [GPL-3.0 license](LICENSE). The [draw settings](native/tools/pipelines.txt)
come from this game's boot sequence and title screen.

The [Android scheduler](native/android/context.h) uses
[minicoro](https://github.com/edubart/minicoro/tree/02dad0f8b7cbb12fe6e216ae7a76db15ca55cd7b)
(Unlicense or MIT-0) to switch stacks. The [Android build](native/android/dependencies.cmake)
pins the same revision used by Jibolba.

The [render worker patch](native/patches/aurora-idle.patch) follows
[Jibolba's work on idle waits](https://github.com/AugusDogus/jibolba/commit/33727155ec005c03d86e016dd14212e9f1f93825).
The [AppImage packager](native/linux/appimage.py) uses the runtime and
SquashFS approach from [Jibolba's Linux builds](https://github.com/AugusDogus/jibolba/commit/37ab296188ae6ae901e4be3a2c9e8976abbbff4a).
The package includes [uruntime 0.8.5](https://github.com/VHSgunzo/uruntime/releases/tag/v0.8.5)
and its [MIT license](native/linux/appimage-uruntime.LICENSE).

The native port follows the approach used for [Tak 2](https://github.com/AugusDogus/tak2). It compiles the recovered game and scene code with native pointers and replaces the console services underneath them. The [renderer configuration](native/aurora.cmake) pins [Aurora](https://github.com/encounter/aurora/tree/f77492f74b0a81895511220bafa6bdc7e8bb9734) (MIT) for GX rendering and window management. The [linker helper](native/tools/cw) uses [cwdemangle 1.0.0](https://github.com/encounter/cwdemangle) (MIT or Apache 2.0) to read CodeWarrior names.

The port uses [SDL3](https://www.libsdl.org/) for controllers, file selection and audio, [FFmpeg](https://ffmpeg.org/) for disc verification and THP and DVD decoding, and [libpng](http://www.libpng.org/pub/png/libpng.html) for captures. Linux development builds use system packages. The Windows, macOS and portable Linux packages compile SDL 3.4.20 statically and bundle replaceable FFmpeg 9.0.3 libraries with the THP, ADPCM THP and ADPCM DTK decoders (LGPL-2.1 or later). The [reference tools](native/reference) use [Dolphin](https://dolphin-emu.org/) to compare gameplay with the GameCube build.

The portable Linux [package list](native/linux/packages.txt), [toolchain](native/linux/toolchain.cmake) and [Dawn compatibility code](native/linux/dawn_glibc.c) adapt Jibolba's Linux build tools (GPL-3.0). They use an AlmaLinux 8.9 runtime baseline and additional desktop headers from AlmaLinux 9.5. The archive links zlib-ng, libpng, FreeType, SQLite, zstd, libstdc++ and libgcc. It includes GCC's runtime library exception. The optional [desktop shortcut](native/linux/desktop/AppRun) adapts [Jibolba's AppRun](https://github.com/AugusDogus/jibolba/blob/d7d6943c100b7cbcd259584ab3c6b4220c693559/assets/linux/AppRun) under the same GPL-3.0 license.

[The packed image reader](native/disc_image.cpp) uses [nod v2.0.0-alpha.12](https://github.com/encounter/nod/tree/v2.0.0-alpha.12) ([MIT](native/nod-LICENSE)). The choice of library, its release checksums, the SDL disc picker and the packaging approach follow the Tak 2 port, Jibolba ([GPL-3.0](LICENSE)). The [MinGW patch](native/windows/dawn-mingw.patch) and [debugger header](native/windows/include/DXProgrammableCapture.h) adapt Jibolba's Dawn support. Windows builds [Dawn](https://github.com/encounter/dawn/tree/1155e0ed531126f33a1279afa029349651ca1c93) for LLVM-MinGW. The Mac app uses Dawn's Metal backend. Cross-built Mac apps include [LLVM compiler-rt](https://github.com/llvm/llvm-project/tree/llvmorg-23.1.7/compiler-rt) support for Darwin platform and processor checks. Packages include the corresponding notices.

### fdlibm notices

The [SunPro implementation](libs/fzero/src/e_pow.c) carries this notice.

    Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.

    Developed at SunPro, a Sun Microsystems, Inc. business.
    Permission to use, copy, modify, and distribute this
    software is freely granted, provided that this notice
    is preserved.

The [SunSoft implementation](libs/bfbb/src/s_atan.c) carries this notice.

    Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.

    Developed at SunSoft, a Sun Microsystems, Inc. business.
    Permission to use, copy, modify, and distribute this
    software is freely granted, provided that this notice
    is preserved.

## Build and analysis

- Build configuration and support scripts are adapted from [encounter/dtk-template](https://github.com/encounter/dtk-template/tree/8a90f3c7cb73cf48f0f7a709e5e20437fc39e65d) (CC0). [ninja_syntax.py](tools/ninja_syntax.py) retains Google's [Apache 2.0](tools/analysis/GameCubeLoader/LICENSE) notice.
- [decomp-toolkit](https://github.com/encounter/decomp-toolkit) splits, disassembles and rebuilds GameCube files. [objdiff](https://github.com/encounter/objdiff) compares objects and generates coverage reports. [configure.py](configure.py) pins the PowerPC tools.
- [gc-audiator v0.1.0](https://github.com/PrimeDecomp/gc-audiator/releases/tag/v0.1.0) compiles the DSP program. [The download script](tools/download_tool.py) checks the SHA-256 of its Linux x86-64 release. The compiler is installed locally under `build/tools/`.
- [doldecomp/mweppc](https://github.com/doldecomp/mweppc/tree/919828d97d33d236da675824d43c5d57332afe74) and the Geist project's [register allocation](https://github.com/Armusss/geist-decompiled/blob/5a30bf4a4d4b437d0fe050c0d91201f6a4c36dbb/docs/regalloc.md) and [matching notes](https://github.com/Armusss/geist-decompiled/blob/5a30bf4a4d4b437d0fe050c0d91201f6a4c36dbb/docs/matching-tricks.md) helped explain CodeWarrior instruction scheduling and register choices, including the [storage icon layout](src/wlp1/methods/Logic0000E92C.cpp). No compiler source was imported.
- [Ghidra](https://github.com/NationalSecurityAgency/ghidra) and [m2c](https://github.com/matt-kempster/m2c) assisted with decompilation. The local Ghidra export uses processor files from [Cuyler36/Ghidra-GameCube-Loader](https://github.com/Cuyler36/Ghidra-GameCube-Loader/tree/78f0a72852330010060bd92c30cc4d30f5a3d0fb), included under the [Apache 2.0 license](tools/analysis/GameCubeLoader/LICENSE).

The above licenses cover their respective projects. The original game and its assets belong to their rights holders. This project requires a local copy of the US game.

## Documentation and artwork

The [code map generator](assets/progress.py) adapts the squarified treemap from [AugusDogus/tak2](https://github.com/AugusDogus/tak2/blob/10e9a27713842fe826f0817948e9c9db12f3a26d/assets/progress.py) ([GPL-3.0](LICENSE)). This version reads the four Harvest Moon symbol lists and groups functions by address and module.

The [README banner](assets/banner.jpg) combines the game's title logo and a view of the valley rendered in [Dolphin](https://dolphin-emu.org/) from the US GameCube disc. Both were sharpened with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN).

The [app icon](assets/Forget-Me-Not.png) is the middle frame of the game's [memory card animation](src/wlp1/methods/Logic00041F3C.cpp) from `card_icon.tpl`, with the black background removed. Run `python3 assets/icons.py` with Pillow to regenerate the Linux, Windows and macOS sizes. The original artwork and trademarks belong to their respective rights holders and are excluded from the project's license.
