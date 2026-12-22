# Supreme Commander 2 x64 port

A Windows x64 engine port in development, with local skirmish and UEF campaign previews. This
repository contains the C++ implementation, the Lua runtime used by the port,
the comparison harnesses, and the source for the player. The implementation
aims to reproduce the behavior of the Windows game, including quirks that affect
simulation results. Full game compatibility remains under test.

You need your own game files. Do not put them in this repository. The build
reads two built-in shader strings from your local executable after checking the
revision. It writes the resulting include to an ignored path. The preview uses
the game's own scripts, maps, art and effects. For a list of all native sources
included in the player, inspect the build script and the generated object list.

## Build on Windows

Use 64-bit Python 3.12, the llvm-mingw 20261117 UCRT toolchain with both x86
and x64 targets, and a compatible x64 zlib1.dll. The player also needs the
DirectX runtimes used by the game, including D3DX9_42 and XInput 1.3.

Place a **separate local copy** of the game in a sibling directory named
`SC2 Game Copy`. Keep the installation unchanged. This snapshot expects the
following directory layout.

```text
workspace/
    SC2-x64-source/
        build.py
        port/
        third_party/
    SC2 Game Copy/
        bin/SupremeCommander2.exe
        gamedata/
        movies/FMV_FRONTEND.win.usm
        movies/FMV_CREDITS.win.usm
        movies/    (keep the complete movie collection for campaign play)
```

The tested executable has SHA-256
`e80136ba3851ab6f37a8fb0b7fbcafd9d9276b2f1290911b554973d6a7477581`.
The script checks currently use the filenames from the research copy.
They expect stock `lua.old`, `uncompiled_lua.old` and `textures.old` archives
under `gamedata` alongside the stock `.scd` archives. If your stock archives
use the corresponding `.scd` filenames, make copies with those `.old` names
only in the separate game copy. Leave the original files intact.
Archive checks may reject a different revision or modified content.

From the repository root in PowerShell, point these variables at local files.

```powershell
$env:SC2_TC = "C:\path\to\llvm-mingw\bin"
$env:SC2_ZLIB = "C:\path\to\zlib1.dll"
python -B build.py -j 2
```

The default target builds `port/build/port64_stockplay.exe` from source.
Use these commands to run a hidden check and then open the main menu.
They stage local resources under the ignored build directory. The interactive
preview keeps its saves in `port/build/play-preview`. Back them up separately
before removing any build directories.

```powershell
python -B port/tests/check_stockplay.py
python -B port/tests/play_skirmish.py --frontend
```

Choose **Skirmish** and **Create Game**. Open the second player slot and
choose **AI Normal**, then select **Launch**. Use
`--lobby` to open the earlier compact lobby directly, or `--ai` to start a
match with the default settings.
In the main menu path, **End Game** goes back to the title. Use **Skirmish**
and **Load Game** to reopen a local save. **Extras** and **Credits** play the
credits movie. Escape returns to the menu.

For the UEF preview, open **Campaign**, choose **Select Campaign**, then
launch **Prime Target**. Click to continue when loading finishes. Skip Briefing
bypasses the intro. During the second attack, Ctrl-L selects land combat units
and M starts a move order. After victory, choose **Next Operation** to enter
**Look to the Skies**. The campaign checks cover this route through the first
playable frames of the second mission. Campaign progress stays in memory for
this session. Campaign save and resume, audio output, and online play remain
under development.

## Test against the original

```powershell
python -B build.py --tests
python -B port/tests/check_stockmovie.py
python -B port/tests/check_stockmenu.py
python -B port/tests/check_stockcampaignplay.py
.\port\tests\run_diff.bat
```

This is a large test build. The paired tests in `port/tests/tests.txt` run
two independent executables per test. The x64 executable runs the port. The
32-bit harness loads the specified local game image in its own process and
calls individual routines with controlled test data. Use only a trusted copy
of the supported executable. The harness compares complete transcripts.
Single-program and hardware integration checks have separate Python drivers.
The results establish coverage for those cases. Whole-game behavior, retail
save compatibility, audio, campaigns and online play require further work.

## Inspect the implementation

- `port/src/moho` contains simulation, command, AI, rendering and UI code.
- `port/src/gpg` and `port/include/gpg` contain shared engine systems.
- `port/src/plat` contains platform and graphics interfaces.
- `port/tests/port_stockplay.cpp` contains the preview entry point.
- `port/tests/orig32` contains the original-code comparison harness.
- `port/LEDGER.tsv` maps addresses to implementations, status and evidence.
  The research corpus and disassembly index used for aggregate statistics stay local.

The menu movie uses a modified MIT-licensed pl_mpeg decoder. The upstream
revision and changes are in [third_party/pl_mpeg/SOURCE.txt](third_party/pl_mpeg/SOURCE.txt).
The bundled Lua runtime includes project changes. Its license and attribution
are in [third_party/lua51/COPYRIGHT](third_party/lua51/COPYRIGHT).
This is an independent project. The original game and its assets are external
inputs. No redistribution license for the game is implied.
