# Playing Alpha 3.1

[Download SC2-x64-Alpha-3.1.zip](https://github.com/DeathRaven21/SC2-x64/releases/download/alpha-3.1/SC2-x64-Alpha-3.1.zip). The archives labeled *Source code* are for developers.

## Where to extract

Open the `bin` folder in your Supreme Commander 2 installation. Extract both files from the ZIP directly beside the original `SupremeCommander2.exe`.

```text
Supreme Commander 2/
    bin/
        SupremeCommander2.exe       (original)
        SC2-x64-Alpha-3.1.exe       (alpha)
        THIRD-PARTY-NOTICES.txt     (alpha)
    gamedata/
    movies/
    sounds/
    toc.win.bdf
```

Leave all original game files in place. Back up any existing notices file with the same name before installing.

Double-click **SC2-x64-Alpha-3.1.exe**. Press **Esc** to advance past the movies and legal screen. Select **Skirmish → Create Game**, open the second slot, choose **AI Normal** and click **Launch**. To explore alone, choose **Infinite War**.

## Infinite War Battle Pack

With the expansion installed, check **Enable DLC Content in Skirmish and Multiplayer** on the right of the main menu, below **Launch Chat**. The first launch starts with the box unchecked. The game saves your choice in the Alpha 3.1 profile.

| Setting | Skirmish maps | Research entries across all factions |
| --- | ---: | ---: |
| Off | 26 | 296 |
| On | 36 | 324 |

The switch also enables the 14 extra units on original maps. To check it quickly, choose UEF and look for the Combat Engineer on the Land research tab. The **Infinite War** victory condition is a separate setting for sandbox games. Online multiplayer is still unavailable.

If the checkbox is missing, close the player and check for all three installed archives in `gamedata` — `z_lua_dlc1.scd`, `z_dlc1.scd` and `z_dlc1_map_shared.scd`. Verify your install if any are missing. Alpha 3.1 detects these files locally. The download includes no game or expansion content.

Use the same switch setting to open a save or replay. If a game appears to be missing, go back to the main menu, change the checkbox and reopen the list.

## Update or remove Alpha 3.1

Launch the new EXE directly from `bin`. Alpha 3.1 creates a fresh profile. Older builds keep their settings, saves and replays in their own folders. You can leave older previews, their profiles and their `zlib1.dll` in place. Alpha 3.1 includes zlib inside the player.

To remove Alpha 3.1, close the game and remove `SC2-x64-Alpha-3.1.exe`. Restore any notices file you backed up. To remove the cached sound companion, remove only its `Audio-…` subfolder inside the [Alpha 3.1 profile](#saves-and-replays). Keep the rest of that profile if you want your saves.

## Language packs

Leave your original `toc.win.bdf` and `gamedata\loc_*.scd` files in place. The player uses the installed language pack automatically. If you have several, English takes priority. To choose a specific installed pack, open Command Prompt in `bin` and run `SC2-x64-Alpha-3.1.exe /language it` for Italian, replacing `it` with the code you want.

The PC index lists CN, CZ, DE, ES, FR, IT, JA, JP, KR, PL, RU, STAR and US. Detection has been tested using the English game files and test packages. Translation, font coverage and localized voices still need feedback from players. Please include your pack filename and the error shown. Keep your game files private.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| Windows asks for `zlib1.dll` | Check your shortcut. Launch `SC2-x64-Alpha-3.1.exe` directly. Older previews need the DLL from their own ZIP. |
| Missing `maps.scd`, `toc.win.bdf` or `SupremeCommander2.exe` | Keep the player next to the original EXE. The parent of `bin` should contain `gamedata` and `toc.win.bdf`. |
| No sound | Check the [sound helper and original files](#sound) and look for `Player audio` in the log. |
| Windows reports a missing `D3DX9_42.dll` or `XInput1_3.dll` | Install the DirectX components supplied with your game. |
| Game data error | Verify your installed language and the original game files in Steam. Do not rename another pack to `loc_US.scd` or download a replacement TOC. Send the exact error and build name with your report. |
| The player rejects a changed archive | Try an unmodified copy of the supported PC version. See [the expected files and revision](BUILD.md#prerequisites). |
| The display is blank or cuts off controls | Try the windowed command below. A 720-pixel window can crop the results buttons. |
| The player stops during startup | Check `last-launch.log` in the [alpha folder](#saves-and-replays). |

Open **Command Prompt** in `bin` for a windowed launch.

```bat
SC2-x64-Alpha-3.1.exe /windowed 1280 768
```

To change resolution in **Options**, launch the EXE directly. If the adapter list says **Command Line Override**, close the game and remove display switches such as `/windowed`, `/fullscreen` or `/safe` from your shortcut.

New profiles open in a 1024 × 768 window. Drag a window edge to resize it. The game remembers its window size and position. A visible window keeps playing audio when another app takes focus. Minimize it to mute the game. To bring a window back on screen, add `/position 32 32` to the command above. The `/safe` switch requests 1024 × 768 fullscreen.

Restart the player after changing the primary adapter, VSync or anti-aliasing. Switching away from exclusive fullscreen still needs testing on a physical display.

If you [report a problem](https://github.com/DeathRaven21/SC2-x64/issues), include the build name, the steps that led to it and the exact error. Remove personal paths from any log excerpt. Keep original game files private.

## Saves and replays

Paste `%LOCALAPPDATA%\SC2-x64\Alpha-3.1` into File Explorer. This folder holds `last-launch.log`, settings, saves and replays. Alpha 3.1 keeps this folder separate from your original game and older preview profiles.

Use **Menu → Save** during play. The player asks before replacing a local skirmish save. Deleting an eligible local save or replay sends it to the Windows Recycle Bin. To open a saved game, choose **Skirmish → Load Game** or use the **Campaign** menu. Keep more than one slot. A small change in construction drone positions can occur when you load a save after playing another match. This also occurs in the original game.

### Try an original PC save

1. Launch Alpha 3.1 once to create its profile, then close the player.
2. Copy one of your own `.SC2SaveGame` campaign saves or `.SC2SkirmishSaveGame` or `.SC2SkirmishSaveGameDLC` skirmish saves into `%LOCALAPPDATA%\SC2-x64\Alpha-3.1`. Keep its extension and leave the original in place.
3. Open the corresponding load menu. If the game loads, save your progress under a new name.

Imports are experimental. The player reads the copy and writes new local saves as `.sav`. It does not scan your Steam profile. A save that needs a different game version, mod or map may fail to load.

### Replays

New skirmishes started from the title record a replay in the same Alpha 3.1 folder. Look for `LastGame.SC2Replay` or `LastGame.SC2ReplayDLC`. When a name is taken the player adds `_1`, `_2` and so on. Select **Save Replay** on the results screen to name another copy. Open **Extras** at the title to watch it. A resumed game has only part of the match, so its replay button is disabled.

## Controls

Press **F1** in a match to see the installed shortcuts. These are the PC defaults. Build mode and text fields take over the keys they use.

### Camera and selection

| Input | Action |
| --- | --- |
| Left click or drag | Select a unit or a group. Hold **Shift** to change the selection. |
| Arrow keys or middle mouse drag | Pan the camera. You can also turn on edge scrolling in Options. |
| Mouse wheel or **Q** / **W** | Zoom in / out. **Shift-Q** and **Shift-W** take larger steps. |
| Hold **Space** and move the mouse | Rotate and tilt. Zooming out restores the map angle. |
| **V** / **T** | Toggle the map overview / follow a unit. |
| **Comma** / **Alt-Comma** | Select the commander and move the camera there / select without moving the camera. |
| **Period** / **Alt-Period** | Cycle idle engineers / select the nearest idle engineer. |
| **Ctrl** + **0–9** / **0–9** | Assign a group / recall it. Double-tap a group number to frame it. |
| **Shift** + **0–9** | Add that group to the selection. |
| **Ctrl-X** / **Ctrl-C** / **Ctrl-Z** | Select all your units / those in view / units of the same type as the selection. |
| **Ctrl-A** / **Ctrl-L** / **Ctrl-S** | Select mobile air, land or naval units, excluding engineers. |
| **Ctrl-B** | Select engineers. |
| **H** / **Ctrl-H** | Select the nearest factory / all factories in view. |
| **Ctrl-Shift-A** / **Ctrl-Shift-L** / **Ctrl-Shift-S** | Select the nearest air, land or naval factory. |

### Orders and construction

**Hold the right mouse button for a quarter second** with a combat unit selected. Sweep the red circle over enemies in the order you want to attack them. Each new target gets an order and a confirmation sound. Crossing the same target twice in one sweep keeps a single order.

Release to finish. If the circle covered only empty ground, your unit keeps its previous orders. For a normal move, click and release quickly. Units without an attack, such as a starting engineer, keep their usual right-click orders.

Right-click to give a contextual order. **Alt** + right click on open ground orders an attack move. Hold **Shift** when placing an order to queue it. The attack, move, patrol, guard, capture, reclaim, repair, transport, ferry and nuke keys also work with **Shift** held.

| Input | Action |
| --- | --- |
| **Esc** | Cancel the active command or clear the selection. |
| **A** / **M** / **P** / **G** | Attack / move / patrol / guard. |
| **C** / **E** / **R** / **S** | Capture / reclaim / repair / stop. |
| **U** / **F** / **N** | Transport / ferry / launch a nuke. |
| **D** or **Shift-D** | Dive or surface. Both use the PC dive command, which clears the order queue. |
| **[** | Cycle the selected units’ fire mode. |
| **Ctrl-K** | Start a self-destruct countdown. Press again on the same units to cancel before it ends. |
| **B** or **Shift-B** | Toggle build mode. Choose a tab with the number row, then press the letter shown on the build icon. |
| **L** | Pause or resume the selected builder’s queue. A mixed selection may have no active queue. |
| **Ctrl-Shift-P** / **Ctrl-Shift-U** | Pause / resume all construction. |
| **Tab** | Toggle research. |

### Unit abilities

Availability depends on the selected unit, research, resources and cooldowns.

| Input | Action |
| --- | --- |
| **Ctrl-J** / **Ctrl-T** | Jump jets / teleport. Click a valid destination. UEF and Cybran commanders can research jump jets. Illuminate commanders can research teleport. |
| **K** / **Alt-H** | Commander Hunker / mobile Hunker. |
| **O** / **Ctrl-E** | Overcharge / launch escape pod. |
| **Alt-M** / **Alt-E** | Convert energy to mass / Electroshock. |
| **Alt-D** / **Alt-R** | Detonate / engage Mega Armor. |
| **Alt-Q** / **Alt-W** | Attractor / Repulsor. |
| **Alt-Z** / **Alt-X** | Charge / fire the Bomb Bouncer’s Mega Blast. |
| **Ctrl-P** | Toggle Vortex. |

### Interface and match speed

| Input | Action |
| --- | --- |
| **F1** / **F2** / **F10** | Key bindings / scoreboard / pause menu. |
| **Pause** | Pause or resume. |
| Keypad **+** / **−** / **×** | Speed up / slow down / reset speed in replays and adjustable games. |
| **F5** / **F6** / **F7** | Mark an alert / move / attack location. |
| **Ctrl-W** / **Ctrl-I** / **Alt-L** | Toggle weapon ranges / intel coverage / health bars. |
| **Ctrl-O** / **Ctrl-Y** | Toggle strategic view / show strategic icons at close range. |
| **Ctrl-U** / **Ctrl-F** | Toggle the interface / save a bitmap in `screenshots`. |
| **Ctrl-Q** | The PC voice binding is present. Online voice chat is unavailable in this alpha. |

For an XInput controller, hold the right trigger to show orders or the left trigger for abilities. A fresh mouse movement returns control to the mouse. The automated checks use simulated controller input. Reports from physical controllers are welcome.

## Sound

A supported stock installation already has the files you need. Keep `SupremeCommander2.exe` and the entire `sounds\win\fmod` folder unchanged.

The 64-bit player includes `SC2-StockAudio32.exe`. The first time you use stock sound it saves a copy under `%LOCALAPPDATA%\SC2-x64\Alpha-3.1\Audio-…`. The folder name ends with the first 16 digits of the companion’s SHA-256. The player verifies the file before starting it. The companion uses the installed 32-bit game’s sound runtime, writes no audio files and closes with the player. Stock playback follows the Windows speaker layout for stereo, 5.1 and 7.1.

### If you hear nothing

1. Check **Options** and the Windows volume mixer. Confirm `SC2-x64-Alpha-3.1.exe` is beside the original game EXE.
2. Open `%LOCALAPPDATA%\SC2-x64\Alpha-3.1\last-launch.log`. On a clean installation, look for `Player audio source stock PC projects` and `Player audio opened XAudio`.
3. If the log reports a mismatched companion, close the game and move the indicated `Audio-…` folder out of the Alpha 3.1 profile. The player can recreate it at the next launch. If a game bank, event project or original EXE is missing or unsupported, verify the installation through Steam. The preview can still run silently.
4. If you need help, [report the issue](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md) with the relevant audio lines and your installed language. Keep personal paths, recordings and game files private.

To try the game without the sound helper, open a new Command Prompt in `bin` and run these two lines. The setting lasts for that window.

```bat
set SC2_USE_STOCK_AUDIO=0
SC2-x64-Alpha-3.1.exe
```

## Optional audio

With your own compatible PCM banks the native mixer runs inside the x64 player. It skips the 32-bit companion entirely. Alpha 3.1 supports stereo, 5.1 and 7.1 output on this path.

If you already have the nine compatible, decrypted PCM16 FSB4 banks, create **`fsb` inside the existing `sounds` folder** and put only those nine files there. You do not need `banks.txt`, logs, sample exports or extra tools beside the player.

```text
Supreme Commander 2/
    bin/SC2-x64-Alpha-3.1.exe
    sounds/
        win/fmod/         (original game files)
        fsb/
            Extra.fsb
            ...           (the other eight banks)
```

<details>
<summary>Expected filenames</summary>

```text
Extra.fsb
SC2_AMB.fsb
SC2_AMB_Important.fsb
SC2_DLC1.fsb
SC2_Final_Sounds.fsb
SC2_Final_Sounds_loops.fsb
SC2_MUSIC.fsb
SC2_VO.fsb
WEAPONS.fsb
```

</details>

The game and the player do not create these extra files. No audio files are distributed here. For help identifying compatible banks, ask in the Supreme Commander 2 Discord. Copying or renaming the original banks does not convert them.

An existing `SC2_PCM_BANKS` setting takes priority. Use an absolute path or unset it for automatic discovery. The player checks `sounds\fsb` and the older `sound\fsb` folder before trying the original PC sound projects. It never combines partial sets. To test stock sound, use a clean installation without those optional folders and unset the override.

## Optional launch switches

Open Command Prompt in `bin` and add these arguments after `SC2-x64-Alpha-3.1.exe`.

| Arguments | Effect |
| --- | --- |
| `--frontend /map SC2_MP_001 /playerlimit 2 /seed 73531` | Start a two-player map with a fixed seed. |
| `--frontend /position 96 64 /windowed 1280 768` | Choose a window position and size. |
| `--frontend /loadskirmish Match` | Open a local skirmish save. |
| `--frontend /replay Battle.SC2Replay` | Watch a trusted recording in the alpha folder. |
| `--lobby` | Open the compact lobby. |
| `--ai` | Start the default AI match directly. |

For automatic replay recording and difficulty selection, start a skirmish from the title screen.

[Back to the download and quick start](../README.md)
