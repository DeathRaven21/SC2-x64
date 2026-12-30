# Optional tests

The [Windows build guide](BUILD.md) covers the playable executable. Run checks from the source root in PowerShell. No test program is required to play the release ZIP.

## Start small

The normal player build supports a hidden skirmish check. Run it after building the player and setting up the separate game copy.

```powershell
python -B port/tests/check_stockplay.py --game
```

### Keyboard, mouse and controller

The hidden input check requires a clean profile with the default PC bindings. It verifies the installed command targets, substitutes counters during the key test, then restores the original bindings before exercising a simulated XInput device. No physical controller is required.

```powershell
python -B port/tests/check_stockplaycontroller.py --game
```

Expect 117 keyboard bindings, two repeating keys and 18 controller mappings. The test checks held modifiers during camera movement, pointer exit and focus loss. It also covers selection, Guard, waypoints, trigger thresholds, mouse handoff and reconnects. The same run temporarily assigns the PC split-view and chat line actions. It checks the two camera targets, a mouse selection in the second view, text editing and focus after closing chat. The original bindings are restored before exit. Use the normal skirmish test above to exercise commands on the map.

The same test checks a held right mouse button before and after the 250 ms delay, an empty sweep, two enemy buildings, a repeat pass, cancellation and an engineer move. The `pad-paint` screenshot shows the red circle. For a manual check, sweep across two enemies and back to the first. The two attacks should remain queued in that order when you release.

The stock game leaves Home unassigned. Pan away and press **Home** to check that the camera holds its position. **Comma** should select and frame the commander. When testing a controller, report the model and whether you used native XInput or a remapping layer.

The display check simulates focus loss, retries a failed reset and resets the actual hidden Direct3D device. It checks movie playback and compares the skirmish before and after the reset. It leaves your desktop display mode alone. For the separate exclusive mode check, run `python -B port/tests/check_stockfullscreen.py --help`. It briefly switches away from a visible game window and returns to the same match. The x64 and original PC builds both recovered at 2560 by 1440 and 60 Hz.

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
- **Map packs** checks the original menu control, saved preference, exact catalog and official mod activation with simulated store responses. The installed player uses local content detection.

## Infinite War on an installed player

Run the following command on a PC copy with the complete expansion. Each hidden run uses a temporary profile and offline sound output.

```powershell
python -B port/tests/check_stockdlc.py "D:\Supreme Commander 2\bin\SC2-x64-Alpha-3.1.exe"
```

The test launches all ten DLC maps, also checks a base map with DLC on and off, and follows research purchases for all three factions. It compares the simulation and player tables, the 14 DLC units, the research layout and factory permissions. The last steps restart, save and reopen a DLC match, then play a recording back to the recorded quit. Use `--files-only` for just the profile, save and replay checks. Use `--missing` only on an existing installation missing a required DLC archive. The test never changes the installed game data.

## Installed player

After [packaging](BUILD.md#create-a-drop-in-zip), extract both files into a clean copy of the PC game. Run this command to check the installed build. It uses a temporary profile, a hidden window and a device-free mixer. The check clears audio overrides for that process only.

```powershell
python -B port/tests/check_preview_package.py ../SC2-alpha Alpha-3.1 --installed "D:\Supreme Commander 2\bin" --expect-stock
```

The stock check compares the profile companion with the embedded resource, starts the title and requires a nonzero mix from the original projects. For an installation using an optional `sounds\fsb` folder, replace `--expect-stock` with `--expect-audio`. Omit both flags to allow a silent launch. You can run `python -B port/tests/test_preview_package.py` to test the package validation rules without a game installation.

## Native audio

The [portable mixer tests](../port/audio/README.md) use synthetic audio to
check stereo, 5.1, 7.1 and event fades. The PC event check exercises
completion, repeated release, restart and immediate stop. The loading
track overlaps the three skirmish music layers for 240,000 frames at
48 kHz. The native event test checks the last overlapping frame and the
first frame with only the match score.

## Optional audio check

If you have [compatible local banks](PLAYING.md#optional-audio), the hidden audio test checks stereo output without a physical audio device.

```powershell
python -B port/tests/check_stockplayeraudio.py --banks "D:\Local audio\fsb"
```

<details>
<summary>Developer check using the installed PC sound projects</summary>

The checks use the event runtime inside the supported 32-bit game EXE.
Only the player opens the output device. The helper returns blocks for
stereo, 5.1 or 7.1 playback and never writes audio files.

Build the x64 player first, then run the following command from the source
root with the same compiler selected.

```powershell
python -B port/tests/build_pc_audio.py
```

Copy the six EXEs from `port/build/pc-audio-tests` into the `bin` directory
of a **separate test copy** of the PC game. Keep the original EXE and
`sounds/win/fmod` intact. If you built the comparison suite instead of
the normal player, include its x64 `zlib1.dll` too.

From that `bin` directory, run these checks without opening a sound device.

```powershell
.\port64_projectframes.exe ..\sounds\win\fmod
.\port64_stockeventplay.exe
```

The first command checks partial blocks, mute, invalid layouts and recovery
after renderer failure. The second plays events into memory and checks eight
source directions with both 5.1 and 7.1 mixing.

To open the development player, run `.\SC2-x64-Audio-Test.exe`. To play
nine short cues at **5% master volume** instead, run one of the commands
below. The near camera brings the footsteps, stop and tank shot into range.

```powershell
.\port64_stockplay_cues.exe --listen
.\port64_stockplay_cues.exe --listen --near
```

</details>

<details>
<summary>Measure live audio timing and levels on Windows</summary>

Windows build 20348 or newer supports the process meter. It measures the
game process and its children in 10 ms intervals. It saves numeric levels
and timestamps. It never uses the microphone or records the desktop mix.

Run this command from the source root. Use the separate game copy you
prepared above and a new output directory for each measurement.

```powershell
python -B port/tests/measure_cues.py --game "D:\SC2 Test" --output measurements\player --listen --near
```

For comparison with an instrumented PC match, the local UI probe is
[`audio_cues.lua`](../port/tests/probes/audio_cues.lua). It requires a private
offline test installation with a UserSync hook. On SC2_MP_001, set its
`near` flag to match your player run, use a fresh game log and attach the
meter during loading, before the first cue. Replace `1234` with that
game process ID. The probe exits the test match after the last cue.

```powershell
python -B port/tests/measure_cues.py --game "D:\SC2 Test" --output measurements\pc --pc-pid 1234 --log "D:\SC2 Test\match.log"
python -B port/tests/check_cue_levels.py measurements\pc measurements\player
python -B port/tests/test_cue_levels.py
```

The report separates audibility, level and onset. An obscured start has no
timing estimate. The battle events may play different samples. The probe
stops background music before testing the win and loss cues in isolation.

Preview 26 was checked with process loopback on one Windows 7.1 output.
All nine nearby sounds played. Their median start-time difference was 21 ms.
The largest difference was the voice line, 54 ms earlier on x64. These
measurements describe one setup. Other devices and full matches can differ.

</details>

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
python -B port/tests/check_stockoperations.py --mission I02
python -B port/tests/check_stockoperations.py --mission I03
python -B port/tests/check_stockoperations.py --mission I04
python -B port/tests/check_stockoperations.py --mission I05
python -B port/tests/check_stockoperations.py --mission I06
python -B port/tests/check_stockoperations.py --mission C01
python -B port/tests/check_stockoperations.py --mission C02
python -B port/tests/check_stockoperations.py --mission C03
python -B port/tests/check_stockoperations.py --mission C04
python -B port/tests/check_stockoperations.py --mission C05
python -B port/tests/check_stockoperations.py --mission C06
python -B port/tests/check_stockmissions.py --outpost
python -B port/tests/check_stockmissions.py --takeover
python -B port/tests/check_stockmissions.py --silos
python -B port/tests/check_stockmissions.py --relays
python -B port/tests/check_stockmissions.py --blockade
python -B port/tests/check_stockmissions.py --landing
python -B port/tests/check_stockmissions.py --colossus
python -B port/tests/check_stockmissions.py --teleport
python -B port/tests/check_stockmissions.py --cannon
python -B port/tests/check_stockmissions.py --temple
python -B port/tests/check_stockmissions.py --maddox
python -B port/tests/check_stockmissions.py --brain
python -B port/tests/check_stockmissions.py --rogue
python -B port/tests/check_stockmissions.py --station
python -B port/tests/check_stockmissions.py --soul
python -B port/tests/check_stockmissions.py --carrier
python -B port/tests/check_stockmissions.py --coil
python -B port/tests/check_stockmissions.py --kraken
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

The five controlled mission tests below use Normal difficulty and a fixed
seed. Keep the game data and any recorded logs local.

| Option | Mission | What to check |
| --- | --- | --- |
| `--outpost` | Off Base | Gunships, structures and the next two objectives |
| `--takeover` | Titans of Industry | Loss of a partial capture, then ownership of all six buildings |
| `--silos` | Factions or Family Plan | Evacuation, silo damage and objective progression |
| `--relays` | End of an Alliance | Rescue and the three relay timers |
| `--blockade` | Delta Force | The blockade warning and the last ship |

To compare a private original-game run, use `campaign_launch.lua` for
`SinglePlayerLaunch.lua`, `campaign.lua` followed by `campaign_triggers.lua`
for `simInit.lua`, and `campaign_triggers_ui.lua` for `UserSync.lua`.
The scripts change mission state and exit the game automatically. Use an
isolated offline test copy and a separate profile. Pass `/map SC2_CA_U04
/diff 2 /seed 73531 /nonis /nofmv /nosound` for the gantry test. Change the
map ID for another row. Run `check_campaign_trigger_probe.py pc.log native.log`
on the two logs. New runs include an `SC2CLOCK START` marker and one
`SC2CLOCK REPLY` per due portrait. The checker rejects early, missing and
duplicate replies. Use a fresh pair of logs for timing comparisons.
These scenarios check particular triggers and skip ordinary combat setup.

### Compare the opening difficulty and save

The standard command uses Normal. To check menu selection and restoration,
pass `--difficulty 1` for Easy or `--difficulty 3` for Hard to
`check_stockmissions.py` alongside `--mission SC2_CA_U01`. Each test
checks the menu selection, new session, saved difficulty and actual
scenario setting after loading. The additional landing defense and
research reward checks in I02 use the Normal roster.

For a PC match, use the same number with `/diff` on the original,
`--difficulty` on the `stockmissions` executable and `--difficulty` on
`check_campaign_probe.py`. This comparison uses the two samples from
uninterrupted play. The restore checks are separate.

### Compare the same campaign battle on PC and x64

Use two empty working folders with their own profiles, the test archives
`bp.scd`, `lua.old` and `loc_US.scd`, and an empty `data` subfolder. Use
the same original data for each run. Keep the recordings, original files,
logs, profiles and test hooks out of the installed game and release.

1. Make a separate build of the desired viewport test with
   `-DSC2_RECORD_CAMPAIGN`. To reproduce **Delta Force**, use the
   `stockdelta` compiler line from `port/build_port.bat` with that define
   and a different output name. Also build `tests/port_stockroutescore.cpp`
   with the same includes and libraries. The score driver needs no define.
2. In the recording folder, create `watch.lua` from
   `tests/probes/campaign_route.lua`. For I01, U06, C01, C05 and C06
   append `campaign_chapter.lua`. Use the same observer in all three
   simulations. It waits at least 32 ticks for each Cybran notification
   and 90 for each of the other two. The movie panel must still finish.
   The C01 recording route includes a defensive commander move while
   the Cybran download runs.
3. Run the recording build with the absolute path to the original
   `gamedata` folder and the desired route (`--full` for Delta Force).
   Retain its stdout as `source.log` and its `Route.SC2Replay`. Take the
   tick from the unique `SC2STORY` result line.
4. In a private offline PC copy, hook `simInit.lua` with `campaign.lua`
   followed by the contents of the recording folder's `watch.lua`.
   Leave the `SinglePlayerLaunch.lua` hook empty. In the `UserSync.lua`
   hook declare `local STORY_CUTOFF` equal to the result tick plus five
   and `local CHAPTER_REPLAY` equal to `true` for the five movie cases
   or `false` otherwise. Append `campaign_route_ui.lua`. Start the original
   with a fresh `/prefs`, `/log`, `/nomovie /nosound /nofmv /window 1280 720`
   and `/replay` followed by the absolute path of the recording. The game
   exits after reporting the result. Keep the log as `pc.log`.
5. In the second working folder, copy `watch.lua` and append
   `campaign_score.lua`. Run the score driver with the same absolute
   `gamedata` path, the operation ID (e.g. `SC2_CA_I01`) and the path of
   the unchanged recording. Save stdout as `playback.log`. Check the
   recording digest before and after both playbacks.
6. Compare the three logs from the source tree.

```text
python -B port/tests/check_campaign_route_probe.py pc.log source.log playback.log --report comparison.json
```

A pass requires the same ordered observations through victory, the same
samples while the debrief is open and all twelve score and medal values.
The verifier rejects an incomplete recording, a missing commander sample,
an unmatched portrait, a different chapter notification, an observer view
or a sync diagnostic. The PC playback is silent. Check sound and visuals
in the installed player separately.

To check an alternate UEF victory, record a separate battle with the
matching driver option. Use the three logs from that run for the same
comparison. The optional flag also verifies the objective order.

| Mission | Recorder option | Comparison option | Required outcome |
| --- | --- | --- | --- |
| Factions or Family Plan | `stockfamily --lynch-first` | `--branch lynch` | Lynch falls before either silo |
| End of an Alliance | `stockalliance --bridge` | `--branch bridge` | None Shall Pass! appears before Core Damage |

Pass the path to `gamedata` before the recorder option. Include the U06
chapter hook when checking the bridge. The hidden objective can also be
awarded when the operation ends. The bridge check requires an earlier
interception and completion of the other four goals.

```text
python -B port/tests/check_campaign_route_probe.py pc.log source.log playback.log --branch bridge --report bridge.json
```

### Play the campaign and check alternative routes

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
Use `--repeat-bridge` to play that route twice in separate profiles.
It checks the orders and unit states on every tick and reports where
the first difference occurs.
Use `--nuke` for **Nuke King** and the missile defense check. Use
`--defeat` for a loss that keeps Illuminate locked.

`check_stockdelta.py` starts **Delta Force** from the Illuminate menu.
It checks two civilian captures and the first naval wave. Use `--full` for
six waves, the Soul Ripper, four objectives and the next operation unlock.
Use `--defeat` to let the fleet past the blockade and check Replay Operation.

`check_stockoperations.py --mission I02` runs **Lethal Weapons**. It defends
the starting base, researches the Bodaboom, destroys the six factories
and intercepts the Colossus. The check verifies the transfer of the enemy
buildings, four completed objectives and access to I03.

Use `--mission I03` for **Back on the Chain Gang**. The commander
researches teleport, sends an air group against the shields and gates
and captures the prison. The test checks the stock Ctrl+T and C bindings,
the resulting orders, ownership and progression to I04.

Use `--mission I04` for **Steamed**. This route builds an experimental
gantry through the construction panel and earns Experimental Fanatic.
It verifies both stages of the commander objective, saved results and
access to I05. The separate `check_stockmissions.py --cannon` trial sets
up the northern cannon before the eastern commander falls. It checks the
first ten tanks and distinguishes the brief layer changes at the launcher
from the landings across the map.

Use `check_stockmissions.py --maddox` to compare the three commander
losses and the timing of the protection and Bot Lord objectives in I06.

Use `check_stockmissions.py --brain` for the Cybran shield generator
research, construction order, objective and five-point award on C01.

Use `check_stockmissions.py --rogue` for a controlled **Master Thief**
capture in C02. Compare `rogue.lua` and `rogue_ui.lua` results with
`check_rogue_probe.py pc.log native.log`. The check covers transfer,
the original unit's lifetime, the bonus and research income.

Use `check_stockmissions.py --station` to follow the first attack on
Dr. Snyder's station in **The Great Leap Forward**. Compare `station.lua`
and `station_ui.lua` results with `check_station_probe.py pc.log native.log`.
The test samples health, unit counts and the economy every five ticks.

Use `check_stockmissions.py --soul` to test **Sultan of Soul** in C04.
Compare `soul.lua` and `soul_ui.lua` results with `check_soul_probe.py
pc.log native.log`. Removing one unit before the fourth is created
checks that the bonus requires four active Soul Rippers.

Use `check_stockmissions.py --carrier` to follow all three carriers in
**Surface Tension**. Compare the `carrier.lua` and `carrier_ui.lua` run
with `check_carrier_probe.py pc.log native.log`. This records exact patrol
positions and stored aircraft before the attack.

Use `check_stockmissions.py --coil` to check the four coils, research
rewards and Gauge's defeat through the final score in **The Final Countdown**.
For a PC comparison, run the private `campaign.lua`, `coil.lua` and
`coil_ui.lua` probes in a visible window. Use `--coil --movie-log pc.log`
to replay the three movie completion times. Compare the logs with
`check_coil_probe.py pc.log native.log`. Both escape pod requests and the
closing videos must occur in order.

Use `check_stockmissions.py --temple` to check the commander's approach,
Space Temple ownership, objective and delayed research award in I05.

Use `--mission I05` for **Cliff Diving**. The commander teleports to the
mesa under air cover. The test checks the four extractor sites, capture
of the Space Temple, research, destruction of the science center and
access to I06.

Use `--mission I06` for **Prime Time**. The test produces a Darkenoid,
researches the Loyalty Gun, defeats all three commanders and protects
Maddox. It checks that the summary leads to the Cybran campaign and that
Fact Finder is available from the catalog.

Use `--mission C01` for **Fact Finder**. The test defends the Proto-Brain,
checks the shield and research objectives, waits for the download and
moves the commander to the quantum gate. It checks all four saved goals
and access to C02.

Use `--mission C02` for **The Trouble With Technology**. This route uses
Ctrl+J to jump across the ridge and C to capture the Server Core. It
checks the C03 unlock with research deliberately left unfinished. The
summary must show one completed objective and one unchecked row.

Use `--mission C03` for **The Great Leap Forward**. Keep Dr. Snyder's
station alive through the Guardian's defeat and the dinosaur attack.
Verify the transport research, both station objectives and both kills,
then check that the results allow the player to continue to C04.

Use `--mission C04` for **Gatekeeper**. Watch the enemy commander
objective advance once per kill. Both allied commanders must survive
and the player must finish Soul Ripper II research before entering C05.

Use `--mission C05` for **Surface Tension**. Check that all three
carriers are destroyed while Commander Stockwell is still alive.
Verify Land Walking research, defeat Stockwell and check the C06 unlock.

Use `--mission C06` for **The Final Countdown**. The test attacks all
four coils and Gauge, researches the Cybranasaurus Rex and checks Master
of Pawns. The campaign must end with four completed objectives, no next
operation and a working return to the main menu.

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
  Prime Target and entered Off Base. All 18 missions also have native
  victory checks using scripted commands.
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
  first 161 ticks per operation and use recorded dialogue replies when
  needed. They do not verify every battle or the timing of every cutscene.
  Use `check_stockcampaignfiles.py --game --pc-save FILE` with a trusted
  campaign save in a playable state, with a live commander and an active
  objective. For another mission, include the operation ID. For example,
  run this from the source root for **Back on the Chain Gang**.

  ```text
  python -B port/tests/check_stockcampaignfiles.py --game --pc-save FILE --operation SC2_CA_I03
  ```

  The test copies the file into a temporary profile and checks its hash.
  Load and Continue must reach the same 15 ticks of play. A pause must
  settle after five more ticks and hold for 32 UI frames while a wall
  timer fires. Resume must advance the simulation by one tick.
  At the first recon update the player must receive exactly the visible
  primary objective markers. Targets hidden by fog stay hidden even when
  marked in the simulation. In U04, the enemy commander can still be
  outside the player's vision while the gantries change hands.

  For an independent simulation read, use a clean working directory with
  the test archives, a local copy of `port/tests/probes/team_restore.lua`
  and a copy of the save named `mission.sav`. For a Normal mission started
  with its briefing enabled, run the command below. With Skip Briefing
  enabled, use `--checkpoint` instead. Compare two separate loads from
  the same untouched save. The comparison covers 161 consecutive ticks,
  including unit state, objectives and transmissions.

  ```text
  port64_stockmissions.exe GAMEDATA SC2_CA_I03 --checkpoint-intro mission.sav
  ```

  The first UEF briefing also checks the warm sky above the hills during
  Daxil's first transmission at 16:9. For a visual comparison, capture the
  same shot on the original PC game at the same resolution, with default
  postprocessing and matching textures. The test samples the sky between
  4% and 44% of the width and 13% and 16% of the height.

  Run `python -B port/tests/check_stockmovie.py` from the source root
  with the PC movie folder available. In addition to the front end,
  loading screens and credits, it covers two 12 fps campaign portraits
  and a 29.97 fps portrait. It checks the video rate, frame count, first
  and last frames, catch-up, pause and restart. The duration check uses
  the same movie system as the rendered player. The original player
  reports the 240-frame Brackman portrait one float below 20 seconds.

</details>
