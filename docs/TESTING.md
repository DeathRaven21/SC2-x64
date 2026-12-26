# Optional tests

The [Windows build guide](BUILD.md) covers the playable executable. Run checks from the source root in PowerShell. No test program is required to play the release ZIP.

## Start small

The normal player build supports a hidden skirmish check. Run it after building the player and setting up the separate game copy.

```powershell
python -B port/tests/check_stockplay.py --game
```

The display check simulates focus loss, retries a failed reset and resets the actual hidden Direct3D device. It checks movie playback and compares the skirmish before and after the reset. It leaves your desktop display mode alone. Exclusive fullscreen still needs a manual Alt+Tab check.

```powershell
python -B port/tests/check_stockplaydisplay.py --game
```

Build all comparison programs using `python -B build.py --tests` before running the standalone frontend tests. To check the lobby and game rules, choose one of the following commands.

```powershell
python -B port/tests/check_stockfrontend.py --exclusions
python -B port/tests/check_stockfrontend.py --custom-ai
python -B port/tests/check_stockfrontend.py --map-packs
```

- **Exclusions** checks every row, then compares factory permissions with and without No Air on both sides.
- **Custom AI** checks that all seven options reach the Lua brain after creating and editing a player.
- **Map packs** checks the menu switch and selection with simulated responses. The check stops before starting a match. Live Steam behavior remains unverified.

## Installed player

After [packaging](BUILD.md#create-a-drop-in-zip) and extracting the three files, you can test the installed copy. This starts the player in a hidden window with a temporary profile. It ignores `SC2_PCM_BANKS` for this check. Add `--expect-audio` to check for a nonzero title mix from your optional `sounds\fsb` folder without opening an audio device.

```powershell
python -B port/tests/check_preview_package.py ../SC2-preview 25 --installed "D:\Supreme Commander 2\bin"
```

## Optional audio check

If you have [compatible local banks](PLAYING.md#optional-audio), the hidden audio test checks stereo output without a physical audio device.

```powershell
python -B port/tests/check_stockplayeraudio.py --banks "D:\Local audio\fsb"
```

## Data for script tests

Some separate script checks still use the filenames from the research copy.
They expect stock `lua.old`, `uncompiled_lua.old` and `textures.old` archives
under `gamedata` alongside the stock `.scd` archives. If your stock archives
use the corresponding `.scd` filenames, make copies with those `.old` names
only in the separate game copy. Leave the original files intact.
Archive checks may reject a different revision or modified content.

## Comparison and integration tests

This is a large test build. The paired tests in `port/tests/tests.txt` run
two independent executables per test. The x64 executable runs the port. The
32-bit harness loads the specified local game image in its own process and
calls individual routines with controlled test data. Use only a trusted copy
of the supported executable. The harness compares complete transcripts.
Single-program and hardware integration checks have separate Python drivers.
The results establish coverage for those cases. Whole-game behavior, retail
save compatibility, audio, campaigns and online play require further work.

<details>
<summary>Commands for the individual suites</summary>

```powershell
python -B build.py --tests
python -B port/tests/check_stockmovie.py
python -B port/tests/check_stocksplash.py
python -B port/tests/check_stockplaysplash.py
python -B port/tests/check_stockmenu.py
python -B port/tests/check_stocksummary.py
python -B port/tests/check_stockplayprofile.py --game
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
python -B port/tests/check_stockalliance.py
python -B port/tests/check_stockalliance.py --full
python -B port/tests/check_stockalliance.py --bridge
python -B port/tests/check_stockalliance.py --nuke
python -B port/tests/check_stockalliance.py --defeat
python -B port/tests/check_stockdelta.py
python -B port/tests/check_stockdelta.py --full
python -B port/tests/check_stockdelta.py --defeat
python -B port/tests/check_stockmissions.py --intro --all
python -B port/tests/check_stockmissions.py --all
python -B port/tests/check_stockplaycontroller.py --game
python -B port/tests/check_stockmaps.py --game --ai
python -B port/tests/check_stocklobby.py --game
python -B port/tests/check_stockranges.py
python -B port/tests/check_stockstrategicplay.py
python -B port/tests/check_stockplayerhud.py --adjustable
python -B port/tests/check_stockpauseframes.py
python -B port/tests/check_stockreplay.py
python -B port/tests/check_stockreplay.py --team-game
python -B port/tests/check_stockreplaycontinuity.py
python -B port/tests/check_stockreplayparty.py
python -B port/tests/check_stockplayreplay.py --game
python -B port/tests/check_stockplaystartup.py
python -B port/tests/check_stockreplaypings.py
python -B port/tests/check_stockloadedresults.py
.\port\tests\run_diff.bat
```

</details>

## Track offline skirmish tests

Inside `port`, run `gameplay_progress.bat` or generate a searchable report
with `python -B tools/gameplay_progress.py --html gameplay.html`. Each row of
`GAMEPLAY.tsv` counts once. The report separates verified x64 behavior from
checks compared with original gameplay. Both columns span multiple test
builds. Open a row for its scope and evidence. The private recordings and
test outputs remain local. Campaign and multiplayer are outside this list.

## Additional scenarios

<details>
<summary>Campaign scenarios and known reload differences</summary>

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

`check_stockalliance.py` follows the rescue in **End of an Alliance**.
Use `--full` to win with four goals or `--bridge` to also earn
**None Shall Pass!**. Both routes check the score screen, the saved result
in a private profile and the unlock of the first Illuminate mission.
Use `--nuke` for **Nuke King** and the missile defense check. Use
`--defeat` for a loss that keeps Illuminate locked.

`check_stockdelta.py` starts **Delta Force** from the Illuminate menu.
It checks two civilian captures and the first naval wave. Use `--full` for
six waves, the Soul Ripper, four objectives and the next operation unlock.
Use `--defeat` to let the fleet past the blockade and check Replay Operation.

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
  Prime Target and entered Off Base. Several later missions have native
  checks through victory. Further full playthroughs are still needed.
  Movement and combat can change after loading.
  In the 18 opening saves, all 3,527 units matched the fields checked at
  load. Seven seconds later, 16 missions differed from uninterrupted play.
  A second load reproduced the first loaded result in all 16. In the
  second Illuminate mission, the counter tracked all 45 attackers through
  the opening fight. Both reloads finished one tick earlier than the
  uninterrupted run with the test seed. All three runs produced six new
  targets and credited the five research points 73 ticks after the last
  opening kill.

  Openings and short restores on all 18 operations now have reference
  checks against the original PC player. The restore checks compare the
  first 161 frames per operation and use recorded dialogue replies when
  needed. They do not verify every battle or the timing of every cutscene.
  Use `check_stockcampaignfiles.py --game --pc-save FILE` with a copy of
  your own early Prime Target save in a playable state. The test checks
  both title paths, the five queued ticks when pausing, a UI timer while
  paused, and the first frame after the game resumes. The file is copied
  to a private test directory and checked for changes.

</details>
