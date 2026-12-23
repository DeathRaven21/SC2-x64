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
preview keeps its saves, replays and local profile in `port/build/play-preview`.
Back them up separately before removing any build directories.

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

You can pass the original PC startup switches after `--frontend`. These
use the game's own local launch script and skip the opening movies when
the request succeeds.

```powershell
python -B port/tests/play_skirmish.py --frontend /map SC2_MP_001 /faction 1 /playerlimit 2 /seed 73531
python -B port/tests/play_skirmish.py --frontend /map SC2_MP_001 /useteams /factionall 3 /playerlimit 3
python -B port/tests/play_skirmish.py --frontend /scenario SC2_CA_U01 /diff 2 /nonis /nofmv
```

Use `/loadskirmish Match`, `/loadcampaign First` or
`/replay Battle.SC2Replay` with a trusted file in
`port/build/play-preview`. Save names may include the `.sav` extension.
The player looks for plain names inside that folder. It does not
search an installed game profile. A direct map launch uses the
script's free-for-all default and allows speed changes on the local
client. Use the title's skirmish menu for automatic replay recording.

The PC player accepts `/window`, `/windowed` or `/size` with two
dimensions anywhere in the frontend arguments. For example, use
`--frontend /position 96 64 /window 1280 768 /map SC2_MP_001 /playerlimit 2`
to place a window and launch a two-army skirmish. The shipped Lua
leaves the opponent on Normal with a lone `/aidiff Easy` argument.
Choose the difficulty in the lobby to select Easy.

The first title launch plays the game's opening movies. Use Escape, Enter,
Space, either main mouse button or the release of A or Start to jump to
the legal screen. Repeat to enter the title. A return from gameplay goes
straight to the title.

For the UEF preview, open **Campaign**, choose **Select Campaign**, then
launch **Prime Target**. Click to continue when loading finishes. Skip Briefing
bypasses the intro. During the second attack, Ctrl-L selects land combat units
and M starts a move order. After victory, choose **Next Operation** to enter
**Off Base**. Its first objective is **Look to the Skies**. A separate test
flies the first sorties, destroys the gunships and ground defenses and checks
the transfer of three factories to the player. Use `check_stockoffbase.py --full`
to play the rest of the operation, including Economic Opportunist, and
check that the third UEF mission becomes available. Use
`check_stockstrike.py --full` to play **Strike While Cold** through the naval
battle and verify that **Titans of Industry** is available after victory.
In the fourth UEF mission, `check_stocktitans.py --full` captures both
platforms and defeats Coleman. The separate `--brutal` route leaves both
platforms alone and earns **Brutal Conqueror**. Each uses an in-memory
profile and checks that the fifth mission unlocks.

`check_stockfamily.py` covers the evacuation in **Factions or Family
Plan**. Use `--full` to take out both silos first, or `--lynch-first` to
defeat Lynch before the silos. Both wins unlock **End of an Alliance**.
The `--experimenter` route builds four AC-1000s. The `--defeat` route
checks the restart request after the commander goes down.

## Local sessions

The title menu stores campaign progress and accepted settings in
`port/build/play-preview/x64-profile/Gas Powered Games/Supreme Commander 2/Game.prefs`.
It leaves the installed game's profile alone. Direct starts with `--play`,
`--ai` or `--lobby` use temporary preferences. Mission saves and replay files
are separate from the profile.

* Open **Menu** and **Options** in a local game to change controls and
  sound levels, view the keyboard map or inspect graphics settings.
  Closing the panel returns you to the previous pause state. The display
  adapter and window size are fixed for the current session.
* **F1** shows key bindings. **F2** toggles the skirmish scoreboard.
  Hold **Alt** and right-click open ground to attack move. Hold **Shift** as
well to add that order to the queue. Release **Alt** to resume ordinary
movement orders.

**V** switches between a map overview and the saved view. **T** follows
the selected unit. Press it again to release the camera. Double-tap a
group number within one second to frame its units.

**Ctrl-F** saves a bitmap in the play folder's `screenshots` directory.
**F10** opens the pause menu and resumes play. In the world, **Escape**
cancels a command first, then clears the selection. **Period** cycles idle
  engineers and **Comma** selects the commander. **Ctrl-K** starts a
  self-destruct countdown for eligible units. Press **Ctrl-K** again on
  the same units before it expires to cancel.
* Press **F5** for a yellow alert, **F6** for a blue move marker or **F7**
  for a red attack marker at the pointer. Click an off-screen arrow to
  move the camera to the marked location. Standard pings last six seconds.
* **Alt-L** toggles health bars. **Ctrl-Y** keeps strategic icons visible
  at close range. Press it again to restore zoom-dependent icons.
* **Ctrl-W** shows weapon ranges. **Ctrl-I** shows intelligence coverage.
  Use the same keys to turn each off. **Ctrl-O** toggles the strategic
  view. Zoom out and click a group count to select its units.
* **Ctrl-U** hides or restores the interface. Hidden controls still accept
  clicks. Press the same key again to restore a hidden skirmish summary.
* **Pause** pauses a local game. Opening the menu and closing it again
  preserves a manual pause. In an adjustable-speed skirmish use keypad
  **+**, **−** and multiply to speed up, slow down or reset the speed.
* Hover over a resource, research or idle builder control to see its
  tooltip. To turn these off, go to **Options**, **Interface**, then
  **Display Tooltips**.
* **Campaign** includes a tutorial. The headless checks run the 15
  objectives on the first map and the five on the second separately.
  The hidden player check captures the warehouse and reaches Tank Attack.
  Add `--complete` to play both maps and load Prime Target. Add
  `--windowed 1280 768` to check a taller window.
* Open **Menu** during a mission and use **Save**. Choose a new name.
  **Load** lets you resume an earlier save. The campaign menu also has
  **Continue**. The first UEF operation has been exercised from the title
  through a save, a second launch and **Restart**. Scripted opening and
  checkpoint tests cover all 18 missions. The rendered test has completed
  Prime Target and entered Off Base. CPU tests have completed the first
  five UEF operations through the unlock for End of an Alliance. Later
  missions need full playthroughs. Movement and combat can change after loading.
  In the 18 opening saves, all 3,527 units matched the fields checked at
  load. Seven seconds later, 16 missions differed from uninterrupted play.
  A second load reproduced the first loaded result in all 16. In the
  second Illuminate mission, the counter tracked all 45 attackers through
  the opening fight. Both reloads finished one tick earlier than the
  uninterrupted run with the test seed.
* A fresh local match launched through the title records a replay. Use
  **Save Replay** on its summary to name another copy. **Extras** opens
  the replay browser. A resumed match has no complete recording, so its
  **Save Replay** button stays disabled. The tests use x64 saves and
  replays. Compatibility with existing 32-bit files is unverified.
* During playback, press **Pause** to stop or resume the replay. The
  keypad **+** and **−** keys change speed and multiply resets it. Closing
  the pause menu keeps a replay paused if you paused it before opening
  the menu. Following a player selects that player's result messages,
  self-destruct countdown and victory or defeat cue. The neutral view
  announces outcomes by name.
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
python -B port/tests/check_stocksplash.py
python -B port/tests/check_stockplaysplash.py
python -B port/tests/check_stockmenu.py
python -B port/tests/check_stocksummary.py
python -B port/tests/check_stockplayprofile.py
python -B port/tests/check_stockplayprofile.py --wave
python -B port/tests/check_stockunittext.py
python -B port/tests/check_stockping.py
python -B port/tests/check_stockhudscenes.py
python -B port/tests/check_pauseoptions.py
python -B port/tests/check_stocktutorial.py
python -B port/tests/check_stocktutorial.py --second
python -B port/tests/check_stockplaytutorial.py
python -B port/tests/check_stockplaytutorial.py --complete
python -B port/tests/check_stockcampaignplay.py
python -B port/tests/check_stockcampaignfiles.py
python -B port/tests/check_stockoffbase.py --full
python -B port/tests/check_stockstrike.py --full
python -B port/tests/check_stocktitans.py --full
python -B port/tests/check_stocktitans.py --brutal
python -B port/tests/check_stockfamily.py --full
python -B port/tests/check_stockfamily.py --lynch-first
python -B port/tests/check_stockfamily.py --experimenter
python -B port/tests/check_stockfamily.py --defeat
python -B port/tests/check_stockmissions.py --intro --all
python -B port/tests/check_stockmissions.py --all
python -B port/tests/check_stockplaycontroller.py
python -B port/tests/check_stockranges.py
python -B port/tests/check_stockstrategicplay.py
python -B port/tests/check_stockplayerhud.py --adjustable
python -B port/tests/check_stockpauseframes.py
python -B port/tests/check_stockreplay.py
python -B port/tests/check_stockreplaycontinuity.py
python -B port/tests/check_stockreplayparty.py
python -B port/tests/check_stockplayreplay.py
python -B port/tests/check_stockplaystartup.py
python -B port/tests/check_stockreplaypings.py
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
