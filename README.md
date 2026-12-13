<div align="center">

# CODMW3iOS

**Call of Duty: Modern Warfare 3 for Xbox 360, recompiled to native ARM64 and rendered with Metal on an iPhone.**

![Platform](https://img.shields.io/badge/platform-iOS%2026-black)
![CPU](https://img.shields.io/badge/CPU-native%20ARM64-blue)
![Graphics](https://img.shields.io/badge/graphics-direct%20Metal-orange)
![Frame rate](https://img.shields.io/badge/iPhone%20Duo-60%20FPS-brightgreen)
![Status](https://img.shields.io/badge/status-experimental-yellow)

</div>

This is an experimental static recompilation of the Xbox 360 release of Call of Duty: Modern Warfare 3, built with [ReXGlue](https://github.com/rexglue/rexglue-sdk). The game's PowerPC code is translated to C++ ahead of time and compiled for the phone, so no CPU is emulated at run time. Graphics go straight to Metal through the [XeniOS](https://github.com/xenios-jp/XeniOS) renderer. On an iPhone Duo the menus and most of the campaign run at the game's 60 FPS cap.

This repository holds only the build recipe, the iOS app shell, the Metal driver glue and the runtime patches. It contains no game code or assets. You need your own disc image and your own iOS signing.

## Contents

- [Status](#status)
- [How it works](#how-it-works)
- [What you need](#what-you-need)
- [Build](#build)
- [Install and run](#install-and-run)
- [Controls, HUD and settings](#controls-hud-and-settings)
- [Performance](#performance)
- [Technical notes](#technical-notes)
- [Repository layout](#repository-layout)
- [License](#license)

## Status

| Area | State |
| --- | --- |
| Boot, intro video, first-run setup, title screen, main menu | Working |
| Campaign: new game, opening mission, Black Tuesday | Played on macOS through Black Tuesday and on the iPhone Duo; movement, shooting and the HUD work |
| Campaign progress | Saved and offered as Resume Game and Mission Select after a restart, on macOS |
| Frame rate | 60 FPS, the game's cap, in menus and most mission windows on an iPhone Duo, see [Performance](#performance) |
| Audio | Menus crackled until the [audio driver change](#audio); clean in a 71-second menu session after it |
| Multiplayer | Not available, see below |
| Special Ops | Not tested |

### Known issues

- **Multiplayer does not start.** It is a separate executable, `default_mp.xex`, that the game switches to through `XamLoaderLaunchTitle`. ReXGlue 0.13.1 records the requested path but does not relaunch into another image, so choosing Multiplayer ends the title with a "Title exited" message. Only `default.xex` is recompiled here.
- **Some mission stretches run below 60 FPS when the phone is hot.** In a session at thermal state 2, 13 of 20 in-mission windows ran at 37–58 FPS with short frames (longest 32–50 ms in most) and the GPU 37–74% busy. Cause not yet diagnosed.
- The campaign has not been played beyond Black Tuesday, and the touch layout is the generic one shared by these ports.

## How it works

```mermaid
flowchart LR
    A[default.xex<br/>PowerPC] -->|ReXGlue codegen| B[77 C++ files]
    B -->|clang, ARM64| C[Native game code]
    C --> D[ReXGlue runtime<br/>kernel, XAM, files, audio, input]
    C --> E[Xenos GPU emulation]
    E -->|direct Metal driver| F[iPhone GPU]
```

| Layer | Approach |
| --- | --- |
| CPU | Recompiled ahead of time to native ARM64. Nothing is interpreted or JIT-compiled. |
| GPU | Emulated. Xbox 360 graphics commands and shaders are translated straight to Metal by the bundled driver. |
| System | Reimplemented. ReXGlue provides the Xbox kernel, XAM, file system, audio and input. |

### Direct Metal driver

The app renders straight to Metal, without Vulkan or MoltenVK, using the XeniOS renderer packaged as a ReXGlue graphics driver in [metal-driver](metal-driver). It is the same driver as in [RivalsiOS](https://github.com/ibuhs/RivalsiOS), [CryiOS](https://github.com/ibuhs/CryiOS) and [cry2iOS](https://github.com/ibuhs/cry2iOS). The driver needs iOS 26.

When the driver is bundled the app uses it. Without it, or with `CODMW3_GPU=vulkan` in the environment, the app falls back to ReXGlue's Vulkan driver on MoltenVK. That path has not been tested with this game.

## What you need

- An Apple Silicon Mac with Xcode, CMake, Ninja and Python 3.9 or later
- The [ReXGlue 0.13.1](https://github.com/rexglue/rexglue-sdk/releases/tag/v0.13.1) macOS ARM64 SDK
- The [MoltenVK 1.4.2](https://github.com/KhronosGroup/MoltenVK/releases/expanded_assets/v1.4.2) iOS release, which the runtime links
- A [XeniOS](https://github.com/xenios-jp/XeniOS) checkout built for iOS, for the Metal driver
- Your own Call of Duty: Modern Warfare 3 disc image, in the revision below
- An iOS development signing identity, or another way to sideload

### Verified disc revision

The USA/Europe release is a single disc.

| Field | Value |
| --- | --- |
| Title ID | `415608CB` |
| Media ID | `30775D59` |
| Base executable version | `0.0.0.2` |
| Disc | 1 of 1 |
| Executables | `default.xex` (campaign and Special Ops, recompiled here) and `default_mp.xex` (multiplayer, not recompiled) |

[disc-manifest.json](disc-manifest.json) pins the hash of `default.xex`. `stage.py` refuses any other revision.

## Build

All commands run from the repository root. Everything generated lands in `local/`, which git ignores. Keep it private: it holds the original executable, the generated C++ and the compiled game code.

### 1. Translate the game code

```sh
rexglue_sdk='/path/to/extracted/rexglue-sdk'
python3 stage.py '/path/to/Call Of Duty Modern Warfare 3.iso'
cd local && "$rexglue_sdk/bin/rexglue" codegen codmw3_manifest.toml && cd ..
```

`stage.py` verifies the disc revision and executable hash, then stages only `default.xex`. Code generation writes 77 C++ files holding 24,957 functions in about 3 seconds.

### 2. Build the iOS runtime

The released ReXGlue 0.13.1 libraries target macOS, so the runtime is built from source with the [runtime patches](runtime-patches) applied. Set `moltenvk_ios` to the full path of `static/MoltenVK.xcframework/ios-arm64/libMoltenVK.a` in the MoltenVK package.

```sh
git clone --branch v0.13.1 --recurse-submodules \
  https://github.com/rexglue/rexglue-sdk.git local/rexglue-source
for patch in runtime-patches/*.patch; do
  git -C local/rexglue-source apply "$PWD/$patch" || break
done
moltenvk_ios='/path/to/ios-arm64/libMoltenVK.a'
ios_sdk=$(xcrun --sdk iphoneos --show-sdk-path)
cmake -S local/rexglue-source -B local/rexglue-source/out/build/ios-arm64 -G Ninja \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0 \
  -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_MACOSX_BUNDLE=OFF \
  -DCMAKE_BUILD_TYPE=Release -DREXGLUE_BUILD_TESTS=OFF -DREXGLUE_ENABLE_TRACY=OFF \
  -DIconv_IS_BUILT_IN=OFF -DIconv_LIBRARY="$ios_sdk/usr/lib/libiconv.tbd" \
  -DREXGLUE_IOS_MOLTENVK_LIBRARY="$moltenvk_ios"
cmake --build local/rexglue-source/out/build/ios-arm64 --parallel 8 --target \
  rexapp rexxam rexxbdm rexfilesystem rexapu rexhid rexui rexgpu-xenos-vulkan \
  rexapu-sdl3 rexhid-sdl3 rexui-sdl3
```

The app expects the finished `.dylib` files in `local/rexglue-source/out/ios-arm64`.

### 3. Build the Metal driver

The driver compiles the XeniOS graphics sources unmodified against the stand-in headers in [metal-driver/shim](metal-driver/shim) and links XeniOS's own static libraries. Build XeniOS for iOS first, following its instructions, with Ninja in Release mode. This project was built against XeniOS commit `0761cac`.

```sh
XENIOS_SOURCE='/path/to/XeniOS' \
XENIOS_BUILD='/path/to/XeniOS/ios-release-build' \
REXGLUE_SDK="$rexglue_sdk" \
  metal-driver/build-ios.sh
```

The result is `local/xenios-gpu/ios/librexgpu-xenos-metal.dylib`.

### 4. Build the app

```sh
cmake -S ios-app -B local/build-ios -G Ninja \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0 \
  -DCMAKE_BUILD_TYPE=Release -DREXGLUE_RECOMP_OPTIMIZATION=O1 \
  -DREXGLUE_SDK="$rexglue_sdk" -DREXGLUE_IOS_SOURCE="$PWD/local/rexglue-source" \
  -DCODMW3_METAL_DRIVER="$PWD/local/xenios-gpu/ios/librexgpu-xenos-metal.dylib"
cmake --build local/build-ios --parallel 8
```

The app's configure step also builds the recompiled game code from [ios-cpu](ios-cpu).

### Windowed macOS build for testing

`stage.py` also copies [mac-app](mac-app) into `local/`, which makes `local/` a buildable source tree for the same translated code. It is the quickest way to check a change before touching a phone. For Metal on the Mac, build XeniOS for macOS, run `metal-driver/build-mac.sh` with the same variables as above, and copy `local/xenios-gpu/librexgpu-xenos-metal.dylib` next to the executable.

```sh
cmake -S local -B local/build-mac -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DREXGLUE_RECOMP_OPTIMIZATION=O1 \
  -Drexglue_DIR="$rexglue_sdk/lib/cmake/rexglue"
cmake --build local/build-mac --parallel 10
local/build-mac/codmw3 --app.root="$PWD/local/mac-run" \
  --title.game_root='/path/to/Call Of Duty Modern Warfare 3.iso' \
  --gpu.driver=metal --apu.mute=true --ui.fullscreen=false --hid.mnk_mode=true
```

## Install and run

1. Sign `local/build-ios/codmw3.app` with your development identity, or sideload it. The bundle ID is `org.codmw3recomp.ios`. The bundle contains compiled game code, so keep it with your private build outputs.
2. Copy the verified disc image to `Documents/Call Of Duty Modern Warfare 3.iso` inside the app's container.
3. Launch **MW3** from the home screen.

**Icon.** To use your own icon, place an asset catalog with an `AppIcon.appiconset` at `local/AppIcon.xcassets` before configuring, or pass `-DCODMW3_APP_ICON_ASSETS=/path/to/AppIcon.xcassets`.

**Memory.** The [entitlements file](ios-app/App.entitlements) requests the [Increased Memory Limit](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.developer.kernel.increased-memory-limit) entitlement. The test builds were signed with a wildcard development profile that does not grant it, and the game ran without it.

## Controls, HUD and settings

**Touch controls.** The landscape overlay provides two analog sticks, a D-pad, ABXY, both bumpers and triggers, stick clicks, View and Menu. Tap **Layout** to drag individual controls, then **Done** to play. Positions are saved, and **Reset** restores the default layout. The layout is the generic one shared by these ports and has not been tuned for this game. A connected controller hides the touch controls.

**Fit and Fill.** The switch keeps the original aspect ratio (**Fit**) or stretches the image to the full display (**Fill**).

**Performance HUD.** The panel shows FPS, the app's CPU share, GPU use, memory footprint and the iOS [thermal state](https://developer.apple.com/documentation/foundation/processinfo/thermalstate-swift.enum). The gear button opens the settings panel, where the HUD can be turned off.

**Background shader compilation.** On, the default, new shaders compile in the background while the game plays; some draws still wait, and effects can briefly be missing or look wrong. Turning this switch off in the settings panel compiles each new shader before its first draw instead, which pauses that frame but draws it correctly. It takes effect after the game is fully closed and opened again.

## Performance

Measured on an iPhone Duo with the direct Metal driver. The driver writes one line to `Documents/logs` for every 300 frames the game presents, which is a 5-second window at 60 FPS. Windows with the GPU under 20% busy are menus and videos; the rest are inside missions.

**First launch, about 8.5 minutes** (menus, a campaign start, mission play). The phone went from normal to thermal state 2 during the session.

| Measure | Result |
| --- | --- |
| Menu and video windows | 46; 42 at 59.0–60.1 FPS, the others 34.4–58.5 FPS during the first loads |
| Mission windows | 55; 40 at 59.0–60.1 FPS with the longest frame 21–75 ms and the GPU 22–78% busy |
| Slower mission windows | 15, at 39.2–58.8 FPS |
| Longest single frame | 3.4 s, once, in the first mission load while 429 shaders compiled |

**Second launch, about 3.5 minutes, thermal state 2 throughout.**

| Measure | Result |
| --- | --- |
| Menu and video windows | 19; 18 at 59.4–60.0 FPS |
| Mission windows | 20; 7 at 59.0–60.0 FPS, 13 at 37.4–58.0 FPS |
| GPU busy in mission windows | 24–74% |
| Longest frame in the slower mission windows | 32–204 ms; two of the 13 had a frame over 50 ms |

In its first window the second launch restored 3,266 shaders and pipelines compiled in the first session, with the longest frame 104 ms, so it had none of the first launch's loading stutter.

On macOS most windows in the menus and Black Tuesday ran at 58.9–60.0 FPS outside loading.

## Technical notes

### Recompilation

ReXGlue 0.13.1 generated 77 C++ files holding 24,957 functions from the verified executable. The local [registration template](templates/codegen/register_cpp.inja) walks the existing function mapping table instead of emitting one call per function, which keeps that unit quick to compile.

### Script error jumps

The game's script interpreter (`sub_822BA910`, an opcode loop over a 153-entry jump table) protects each script call with `setjmp` and recovers from script errors with `longjmp`. Translated as plain functions, `longjmp` returned to the wrong place with the interpreter's base register cleared, and **New Game** crashed with a write to guest address `0x2034`. The [manifest](codmw3_manifest.toml) maps the Xbox CRT's `setjmp` and `longjmp`, at `0x824C0AF0` and `0x824C1590`, to ReXGlue's native jump handling. Both were found by shape: `setjmp` stores `f14`–`f31`, `r13`–`r31` from offset 152 and the vector registers into the buffer, and `longjmp` reads the same layout back with `r3` as the buffer and `r4` as the return value.

### AI state table

`sub_821CF6C8` looks up the handler for an actor's state and jumps to it. The handlers are separate functions, but ReXGlue translated the jump as a `switch` whose only cases are empty, which stops the game when it runs. [game_fixes.cpp](game_fixes.cpp) replaces the function with the same steps ending in a call to the handler. The fault was found through [CODGhostsiOS](https://github.com/ibuhs/CODGhostsiOS), which has the same function and crashed in it when a dog's AI first changed state. No crash had been seen here, and a resumed mission played normally on macOS with the replacement.

### Audio

The [iOS audio driver](ios-app/remoteio.mm) feeds a stereo RemoteIO device from a ring buffer kept about 32 ms full. A mixer thread asks ReXGlue for one 256-sample period every 5.33 ms, matching the Xbox audio frame interval, and the device callback only copies what is there. iOS asked for up to 1024 frames per callback on the test phone.

In the menus the audio crackled. The runtime's counters showed the game never ran out of queued audio; instead the device found the ring short 5–14 times every 5 seconds. With the phone nearly idle, the mixer thread woke late and dropped the periods it had missed, so the ring drained. The thread now runs at the user-interactive scheduling class and makes up missed periods (still one period per call, and never past the ring's target) instead of dropping them. In a 71-second menu session after the change, the device found the ring short zero times. Both counters are written to the log every 5 seconds when they change.

### Runtime patches

| Patch | Purpose |
| --- | --- |
| [0001](runtime-patches/0001-darwin-vm-region.patch) | Memory region queries on Darwin |
| [0002](runtime-patches/0002-ios-runtime-build.patch) | Build the runtime libraries for iPhoneOS |
| [0003](runtime-patches/0003-ios-metal-presentation.patch) | Present through the UIKit window's Metal layer |
| [0004](runtime-patches/0004-ios-guest-memory.patch) | Guest memory backing on iOS |
| [0005](runtime-patches/0005-stream-large-disc-images.patch) | Read large disc images in chunks when a whole-file mapping fails |
| [0006](runtime-patches/0006-ios-gpu-timing.patch) | GPU timing for the HUD |
| [0007](runtime-patches/0007-sdl-display-pixel-density.patch) | Selectable output pixel density |
| [0008](runtime-patches/0008-integer-resolve-destinations.patch) | Correct integer-format render-target copies |
| [0009](runtime-patches/0009-readback-size-limit.patch) | `gpu.xenos.readback_resolve_max_kb` |
| [0010](runtime-patches/0010-idle-yield-sleep.patch) | Idle workers sleep instead of spinning |
| [0011](runtime-patches/0011-guest-memory-uploads-at-submission-start.patch) | `gpu.vulkan.upload_guest_memory_at_submission_start` |
| [0012](runtime-patches/0012-pause-gpu-while-inactive.patch) | Stop GPU work while the app is not active |
| [0013](runtime-patches/0013-resolve-to-texture.patch) | `gpu.xenos.resolve_to_texture` |
| [0014](runtime-patches/0014-no-placeholder-pipelines.patch) | No render-thread stalls for shader compilation |
| [0015](runtime-patches/0015-reset-gpu-ring-on-initialization.patch) | Reset both GPU ring positions when a ring is initialized again |
| [0016](runtime-patches/0016-memexport-readback-changed-words.patch) | Copy back only the words a shader export changed |

The patches are shared with the other ports they were written for. Patches 0007 to 0016 affect the Vulkan fallback driver only.

## Repository layout

| Path | Contents |
| --- | --- |
| [stage.py](stage.py), [tools/](tools) | Disc verification and staging |
| [game_fixes.cpp](game_fixes.cpp) | The AI state hook, shared by both hosts |
| [codmw3_manifest.toml](codmw3_manifest.toml), [disc-manifest.json](disc-manifest.json) | Recompilation manifest and pinned disc hash |
| [templates/](templates) | Code generation template |
| [ios-cpu/](ios-cpu) | Build of the recompiled main executable |
| [ios-app/](ios-app) | App shell: entry point, touch overlay, settings, audio driver, guest hooks |
| [mac-app/](mac-app) | Windowed macOS host for testing |
| [metal-driver/](metal-driver) | Direct Metal graphics driver built on the XeniOS renderer |
| [runtime-patches/](runtime-patches) | Patches for the ReXGlue 0.13.1 runtime |
| [third-party/](third-party) | Upstream license notices |
| `local/` | Your private build outputs, ignored by git |

## License

The ReXGlue-derived patches and code generation template retain the [upstream license notice](third-party/ReXGlue-LICENSE). The Metal driver's stand-in headers mirror interfaces from XeniOS and Xenia, whose [license notice](third-party/XeniOS-LICENSE) is included.

Call of Duty: Modern Warfare 3 is the property of its respective owners. This project is not affiliated with or endorsed by them, ships none of their code or assets, and requires a disc you own.
