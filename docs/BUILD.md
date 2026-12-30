# Build on Windows

Use this guide to compile the x64 player. To play a prebuilt version, use the [release ZIP](https://github.com/DeathRaven21/SC2-x64/releases).

## Prerequisites

Use 64-bit Python 3.12 or newer and the llvm-mingw 20261117 UCRT
toolchain with both x86 and x64 targets. Download the upstream
[zlib 1.4 source archive](https://zlib.net/zlib-1.4.tar.gz) and keep it
compressed. The script verifies the archive's SHA-256 before compiling it.
The player also needs the DirectX runtimes supplied with the game,
including D3DX9_42 and XInput 1.3.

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

Download the source ZIP from the same [release](https://github.com/DeathRaven21/SC2-x64/releases) as your player or clone the repository. From its root in PowerShell, point these variables at local files.

```powershell
$env:SC2_TC = "C:\path\to\llvm-mingw\bin"
$env:SC2_ZLIB = "C:\path\to\zlib-1.4.tar.gz"
python -B build.py -j 2
```

The default build produces the combined `port/build/port64_stockplay.exe`. Packaging names it `SC2-x64-Alpha-3.1.exe`.

- The x64 player includes the Windows entry point, engine, native audio mixer and zlib.
- The build compiles `SC2-StockAudio32.exe` from source and uses LLVM-MinGW windres to embed it as Windows resource `RCDATA/311`. The loose copy in the build directory is an intermediate file.

[Create the ZIP](#create-a-drop-in-zip) and extract it into the test copy’s `bin` folder. At first use of stock sound, the player writes the companion to a build-specific folder in its profile. It checks the file size and SHA-256 on every use and holds the file open through launch. The companion runs separately because the installed sound runtime is 32-bit. The build includes no original game code or sound banks from your installation.

The `--tests` target builds standalone comparison programs with a console entry point. It builds its own x64 zlib DLL from the same archive. Run the default target again before packaging if you built these programs.

### Launch from the build directory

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
Use the full path to the executable. The PC launch switches can follow the game path.

## Create a drop-in ZIP

Use a new output directory. From the source root, run the following commands.

```powershell
python -B port/tools/pack_preview.py ../SC2-alpha
python -B port/tests/check_preview_package.py ../SC2-alpha Alpha-3.1
```

The packager reads the combined x64 player and third-party notices. It
checks the version, both architectures, embedded companion, file list,
hashes and Windows permissions. The ZIP comment contains the checksums. To record
a source commit in the comment, supply `--revision` and a Git commit hash.

Extract both files from the ZIP into the game’s `bin` directory.
Keep `SupremeCommander2.exe` in place. The player finds the game relative
to the running EXE and stores its profile, saves and `last-launch.log` in
`%LOCALAPPDATA%\SC2-x64\Alpha-3.1`. Neither the source release nor the
player ZIP includes game data, recordings or sound banks.

## Content detection

The player checks the installed archives with `SteamMapPacks::FromArchives` using standard C++ filesystem calls. Both Windows architectures share that check. The optional Windows Steam query is excluded from the release. The source keeps it behind `SC2_USE_STEAM_DLC` in the player and the Win32 companion for later review. The file check needs no Steam library.

## Source layout

The normal build compiles the C++ files under `port/src`. The player entry point and some shared runtime headers live in `port/tests`. Keep that folder when building from a checkout. Running the optional comparison programs is a separate step.

- `port/src/moho` contains simulation, command, AI, rendering and UI code.
- `port/src/gpg` and `port/include/gpg` contain shared engine systems.
- `port/src/plat` contains platform and graphics interfaces.
- [`port/audio`](../port/audio/README.md) builds the C++17 sound mixer as a standalone library.
- `port/tools/preview_launcher.cpp` handles Windows startup inside the EXE.
- `port/tests/port_stockplay.cpp` contains the main player loop.
- `port/tests/orig32` contains the original-code comparison harness and the sound helper.
- `port/LEDGER.tsv` maps addresses to implementations, status and evidence.
  The research corpus and disassembly index used for aggregate statistics stay local.

[Run optional checks](TESTING.md) · [Playing and troubleshooting](PLAYING.md)

## Dependencies

The menu movie uses a modified MIT-licensed pl_mpeg decoder. The upstream
revision and changes are in [third_party/pl_mpeg/SOURCE.txt](../third_party/pl_mpeg/SOURCE.txt).
The bundled Lua runtime includes project changes. Its license and attribution
are in [third_party/lua51/COPYRIGHT](../third_party/lua51/COPYRIGHT).
The packaged [third-party notices](../port/tools/third_party_notices.txt) cover Lua, PL_MPEG and zlib 1.4.
This is an independent project. The original game and its assets are external
inputs. No redistribution license for the game is implied.
