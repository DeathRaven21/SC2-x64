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
        sounds/win/fmod/    (optional audio project files)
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
preview keeps its saves and replays in `port/build/play-preview`. Back them up separately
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
playable frames of the second mission.

## Local sessions

The preview keeps the active profile in memory. Campaign saves, local
skirmish saves and replay files survive closing the window. The preview
leaves the installed game's profile alone.

* Open **Menu** and **Options** in a local game to change controls and
  sound levels, view the keyboard map or inspect graphics settings.
  Closing the panel returns you to the previous pause state. The display
  adapter and window size are fixed for the current session.
* Open **Menu** during a mission and use **Save**. Choose a new name.
  **Load** lets you resume an earlier save. The campaign menu also has
  **Continue**. The first UEF operation has been exercised from the title
  through a save, a second launch and **Restart**. Scripted opening and
  checkpoint tests cover all 18 missions. Complete playthroughs are still
  pending, and movement after loading can differ from uninterrupted play.
* A fresh local match launched through the title records a replay. Use
  **Save Replay** on its summary to name another copy. **Extras** opens
  the replay browser. A resumed match has no complete recording, so its
  **Save Replay** button stays disabled. The tests use x64 saves and
  replays. Compatibility with existing 32-bit files is unverified.
* Connect an XInput controller for gameplay. The player reads it only
  while its window has focus. Tests inject controller input into a hidden
  window. Physical hardware and full controller menu navigation still
  need testing.
* The player prefers a 1280 by 768 client area when the desktop has
  room for its height. Add `--windowed 1280 720` or another pair of
  dimensions to select a size at launch. At 720 pixels tall the bottom
  edge of the stock results buttons can be cut off.

### Optional audio

The player reads project metadata in `SC2 Game Copy/sounds/win/fmod`.
For audio, point `--banks` at a separate directory of plain PCM16 FSB4
banks. You can also set `SC2_PCM_BANKS` to an absolute directory.
The player starts silently without this input. Keep all audio assets
outside the source repository.

```powershell
python -B port/tests/play_skirmish.py --frontend --banks "D:\Local audio\fsb"
python -B port/tests/check_stockplayeraudio.py --banks "D:\Local audio\fsb"
```

The hidden test verifies decoded and mixed stereo frames without an audio
device. The interactive player requests XAudio. Slow frames can interrupt
audio. The mix, event effects and physical output still need comparison.
Online play is unavailable in the preview.

## Test against the original

```powershell
python -B build.py --tests
python -B port/tests/check_stockmovie.py
python -B port/tests/check_stockmenu.py
python -B port/tests/check_pauseoptions.py
python -B port/tests/check_stockcampaignplay.py
python -B port/tests/check_stockcampaignfiles.py
python -B port/tests/check_stockmissions.py --intro --all
python -B port/tests/check_stockmissions.py --all
python -B port/tests/check_stockplaycontroller.py
python -B port/tests/check_stockplayreplay.py
python -B port/tests/check_stockloadedresults.py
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
