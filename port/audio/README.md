# SC2 Audio

Build the sound mixer independently of the game, Lua and the Windows output
device. The game uses these C++ sources directly. Other hosts can use the
19 functions in [SC2Audio.h](SC2Audio.h) from C, C++, Swift or another language
with a C calling convention.

## Build and test

Run these commands from the directory containing `port`. Use CMake 3.20
or newer, a C++17 compiler, a C compiler and Python 3.9 or newer for the tests.

```sh
cmake -S port/audio -B build/audio -DCMAKE_BUILD_TYPE=Release
cmake --build build/audio --config Release --parallel 4
ctest --test-dir build/audio -C Release --output-on-failure
cmake --install build/audio --config Release --prefix build/audio-install
```

The default build produces a shared library. Add `-DBUILD_SHARED_LIBS=OFF`
to the configure command to link statically. Use a new build directory for
each architecture and configuration. Set `-DBUILD_TESTING=OFF` to omit the
two test programs and the Python dependency.

On macOS, use the current Mac toolchain to build and run the tests locally.
For a universal build, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` when
configuring. A cross-compiled library still needs a playback check on the
target machine. On Windows, use the corresponding i686 or x86_64 LLVM-MinGW
compilers with Ninja. Both architectures use the same interface. Match the
library to the host process.

### What the tests cover

CTest generates small projects and a constant 96-frame mono tone in the
build directory. It checks sample values, category and voice volume, mute,
voice limits, speaker routing, fade timing, completion, reopen and failures. No game installation is needed.

The optional `sc2_audio_projects` test accepts two paths. Supply your own
project directory and a complete set of matching PCM16 FSB4 banks. From
a single-configuration Unix build, run the command below with local paths.

```sh
build/audio/sc2_audio_projects "/path/to/sounds/win/fmod" "/path/to/sounds/fsb"
```

This prints counters and sample checksums. Neither test opens the speakers
or writes recordings. The PC content check covers two projects, nine banks,
2,730 events, 2,101 waves and 2,528 event-to-wave references. It includes
the PC listener position where distant tank fire is silent and the explosion
is audible.

## Host integration

1. Call `sc2_audio_version()` and compare it to `SC2_AUDIO_ABI`. Create one
   context with `sc2_audio_create()`. Serialize calls on that context.
2. Call `sc2_audio_open()` with UTF-8 paths for the FEV projects and plain
   PCM16 banks. The last argument selects the DLC project as well as the base.
   Check the status before continuing. Read `sc2_audio_error()` on failure.
3. Set the camera position and orientation with `sc2_audio_listener()`.
   Use right-handed axes. The default view faces negative Z with positive Y up.
   Pass the world position of a 3D source to `sc2_audio_play()`. A missing
   position leaves a 3D source at the world origin.
4. Use `sc2_audio_render()` for stereo or `sc2_audio_render_interleaved()`
   for 2, 6 or 8 speakers. Allocate `frames * speakers` floats at 48 kHz.
   Use a mixer thread. A bank read can block, so the platform device callback
   should only consume ready data.
5. Use `sc2_audio_release()` to play an event’s fade-out, or
   `sc2_audio_stop()` to end it immediately. Keep rendering until the voice
   finishes if you need to hear the tail.
6. Stop the consumer and mixer threads before `sc2_audio_destroy()`.

### Output channels

| Layout | Interleaved channel order | Floats per 512 frames |
| --- | --- | --- |
| Stereo | left, right | 1,024 |
| 5.1 | left, right, center, LFE, rear left, rear right | 3,072 |
| 7.1 | 5.1 plus side left, side right | 4,096 |

Map the channels to your device’s order before playback. Menu sounds and
music stay on the front pair. The 3D panner routes point sources between
neighboring speakers and leaves the low-frequency channel silent. An invalid
layout leaves the buffer and the voice clocks alone. Older ABI 1 libraries
only provide stereo and immediate stops. Use the matching library and
header when calling the two additional functions.

The host owns the audio device, resampling for other device rates, voice
priorities outside the mixer, scripted music changes and game-specific
volume ducking. The full engine supplies these services through its sound
manager. The standalone target excludes the manager and Windows helper.

## File support

This native mixer reads the supplied FEV1 projects and **plain PCM16 FSB4**
banks. It cannot open the protected retail banks directly. On Windows the
full player can also ask the installed game’s 32-bit sound runtime to render
the original projects. That optional path is Windows-specific. This package
includes no game files, audio, bank keys or third-party sound runtime.

Current verification covers Windows x86 and x64 execution. Intel and Apple
Silicon macOS, Linux x86-64 and Linux ARM64 have cross-compiled and linked.
Their runtime and audio device integration still need on-device tests.
