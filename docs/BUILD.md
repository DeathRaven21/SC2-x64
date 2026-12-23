# Build on Windows

Use this guide to compile the x64 player. To play a prebuilt version, use the [release ZIP](https://github.com/DeathRaven21/SC2-x64/releases).

## Prerequisites

Use 64-bit Python 3.12, the llvm-mingw 20261117 UCRT toolchain with both x86
and x64 targets, and a compatible x64 `zlib1.dll`. You can use the DLL
at the top level of the preview ZIP. The player also needs the
DirectX runtimes used by the game, including D3DX9_42 and XInput 1.3.

Place a **separate local copy** of the game in a sibling directory named
`SC2 Game Copy`. Keep the installation unchanged. This snapshot expects the
following directory layout.

```text
workspace/
    SC2-x64/
        build.py
        port/
        third_party/
    SC2 Game Copy/
        bin/SupremeCommander2.exe
        bin/GameDataPath.lua
        toc.win.bdf
        gamedata/
        sounds/win/fmod/    (original audio project files)
        sounds/fsb/         (optional compatible banks)
        movies/
            FMV_FRONTEND.win.usm
            FMV_CREDITS.win.usm
```

The tested executable has SHA-256
`e80136ba3851ab6f37a8fb0b7fbcafd9d9276b2f1290911b554973d6a7477581`.
The `--game` player uses the stock PC script and file index. Keep the original
archive names. If your local copy stores the stock files as
`bin/GameDataPath.old`, `gamedata/lua.old` and `gamedata/textures.old`, the
player chooses those files first. It checks the supported revision and the
index entries of the selected packages. It skips loose mods, extra packages
and personal game directories.

The repository includes the modified Lua runtime and movie decoder.
Run `python -B build.py --prepare` to verify your copy before compiling.
It reads the local executable as data. The Direct3D 10 code reads its two
effects from that file when needed. The packager checks that neither
effect was embedded in the downloadable player.

## Compile the player

Download the source ZIP from the same [release](https://github.com/DeathRaven21/SC2-x64/releases) as your preview or clone the repository. From its root in PowerShell, point these variables at local files.

```powershell
$env:SC2_TC = "C:\path\to\llvm-mingw\bin"
$env:SC2_ZLIB = "C:\path\to\zlib1.dll"
python -B build.py -j 2
```

The default target builds `port/build/port64_stockplay.exe` from source.
It links the Windows startup code and game engine into one EXE. Packaging
gives that file the release name `SC2-x64-24.exe`. The comparison target
`--tests` uses a console entry point. Run the default target again before
packaging if you built the comparison programs.
The direct player uses the packages in `SC2 Game Copy`. It keeps its local
profile, saves and replays in `port/build/play-game`. Omit `--game` to use
the staged test inputs and a separate session in `port/build/play-preview`.
Back up your progress before removing any build directories.

Open the main menu with this command.

```powershell
python -B port/tests/play_skirmish.py --game --frontend
```

To run the executable directly, change to an empty writable folder outside
the game copy and use `port64_stockplay.exe --game "D:\SC2 Game Copy"`.
Use the full path to the executable or place it and its x64 zlib DLL in
the working folder. The PC launch switches can follow the game path.

## Create a drop-in ZIP

Use a new output directory. From the source root, run the following commands.

```powershell
python -B port/tools/pack_preview.py ../SC2-preview
python -B port/tests/check_preview_package.py ../SC2-preview 24
```

The packager reads the combined Windows player, its x64 zlib DLL and the
third-party notices. It checks the executable version, file list, hashes
and Windows permissions. The ZIP comment contains the checksums. To record
a source commit in the comment, supply `--revision` and a Git commit hash.

Extract only the three files from the ZIP into the game’s `bin` directory.
Keep `SupremeCommander2.exe` in place. The preview finds the game relative
to the running EXE and stores its profile, saves and `last-launch.log` in
`%LOCALAPPDATA%\SC2-x64\Preview-24`. Neither the source release nor the
player ZIP includes game data, recordings or sound banks.

## Source layout

The normal build compiles the C++ files under `port/src`. The player entry point and some shared runtime headers live in `port/tests`. Keep that folder when building from a checkout. Running the optional comparison programs is a separate step.

- `port/src/moho` contains simulation, command, AI, rendering and UI code.
- `port/src/gpg` and `port/include/gpg` contain shared engine systems.
- `port/src/plat` contains platform and graphics interfaces.
- `port/tools/preview_launcher.cpp` handles Windows startup inside the EXE.
- `port/tests/port_stockplay.cpp` contains the main player loop.
- `port/tests/orig32` contains the original-code comparison harness.
- `port/LEDGER.tsv` maps addresses to implementations, status and evidence.
  The research corpus and disassembly index used for aggregate statistics stay local.

[Run optional checks](TESTING.md) · [Playing and troubleshooting](PLAYING.md)

## Dependencies

The menu movie uses a modified MIT-licensed pl_mpeg decoder. The upstream
revision and changes are in [third_party/pl_mpeg/SOURCE.txt](../third_party/pl_mpeg/SOURCE.txt).
The bundled Lua runtime includes project changes. Its license and attribution
are in [third_party/lua51/COPYRIGHT](../third_party/lua51/COPYRIGHT).
The packaged [third-party notices](../port/tools/third_party_notices.txt) cover Lua, PL_MPEG and the preview’s zlib DLL.
This is an independent project. The original game and its assets are external
inputs. No redistribution license for the game is implied.
