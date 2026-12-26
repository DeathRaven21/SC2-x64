# Playing the preview

[Download SC2-x64-preview-26.zip](https://github.com/DeathRaven21/SC2-x64/releases/download/preview-26/SC2-x64-preview-26.zip). The archives labeled *Source code* are for developers.

## Where to extract

Open the `bin` folder in your Supreme Commander 2 installation. It contains the original `SupremeCommander2.exe`. Extract the three files directly beside it. If you see another folder containing the three files, move the three files up into `bin`.

```text
Supreme Commander 2/
    bin/
        SupremeCommander2.exe       (original)
        SC2-x64-26.exe              (preview)
        SC2-StockAudio32.exe        (preview sound helper)
        THIRD-PARTY-NOTICES.txt     (preview)
    gamedata/
    movies/
    sounds/
    toc.win.bdf
```

Leave all original files in place. If `bin` already contains a different copy of a supporting file, back it up before installing. Keep the preview EXEs from the same ZIP together. The sound helper starts automatically when needed.

Double-click **SC2-x64-26.exe**. Press **Esc** to advance past the movies and legal screen. Select **Skirmish → Create Game**, open the second slot, choose **AI Normal** and click **Launch**. To explore alone, choose **Infinite War**.

## Update or remove the preview

Launch the new numbered EXE directly from `bin`. You can leave older previews, their profiles and their `zlib1.dll` in place. Preview 26 includes zlib inside the player.

To remove Preview 26, close the game and remove `SC2-x64-26.exe`. Remove the two supporting files only if you added them and no other build needs them. Restore any files you backed up. Your [preview profile and saves](#saves-and-replays) stay separate.

## Language packs

Leave your original `toc.win.bdf` and `gamedata\loc_*.scd` files in place. The preview uses the installed pack automatically. If you have several, English takes priority. To choose a specific installed pack, open Command Prompt in `bin` and run `SC2-x64-26.exe /language it` for Italian, replacing `it` with the code you want.

The PC index lists CN, CZ, DE, ES, FR, IT, JA, JP, KR, PL, RU, STAR and US. Detection has been tested using the English game files and test packages. Translation, font coverage and localized voices still need feedback from players. Please include your pack filename and the error shown. Keep your game files private.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| Windows asks for `zlib1.dll` | Check your shortcut. Launch `SC2-x64-26.exe` directly. Older previews need the DLL from their own ZIP. |
| Missing `maps.scd`, `toc.win.bdf` or `SupremeCommander2.exe` | Keep the preview next to the original EXE. The parent of `bin` should contain `gamedata` and `toc.win.bdf`. |
| No sound | Check the [sound helper and original files](#sound) and look for `Player audio` in the log. |
| Windows reports a missing `D3DX9_42.dll` or `XInput1_3.dll` | Install the DirectX components supplied with your game. |
| Game data error | Verify your installed language and the original game files in Steam. Do not rename another pack to `loc_US.scd` or download a replacement TOC. Send the exact error and preview number with your report. |
| The player rejects a changed archive | Try an unmodified copy of the supported PC version. See [the expected files and revision](BUILD.md#prerequisites). |
| The display is blank or cuts off controls | Try the windowed command below. A 720-pixel window can crop the results buttons. |
| The player stops during startup | Check `last-launch.log` in the [preview folder](#saves-and-replays). |

Open **Command Prompt** in `bin` for a windowed launch.

```bat
SC2-x64-26.exe /windowed 1280 768
```

New profiles open in a 1024 × 768 window. The player reads the saved window size and remembers where you moved it. To bring a window back on screen, add `/position 32 32` to the command above. The `/safe` switch requests 1024 × 768 fullscreen.

Restart the player after changing the primary adapter, VSync or anti-aliasing. Switching away from exclusive fullscreen still needs testing on a physical display.

If you [report a problem](https://github.com/DeathRaven21/SC2-x64/issues), include the preview number, the steps that led to it and the exact error. Remove personal paths from any log excerpt. Keep original game files private.

## Saves and replays

Paste `%LOCALAPPDATA%\SC2-x64\Preview-26` into File Explorer. This folder holds `last-launch.log`, settings, saves and replays. Preview 26 leaves your original and previous preview profiles alone.

Use **Menu → Save** during play. To open a saved game, choose **Skirmish → Load Game** or use the **Campaign** menu. Keep more than one slot. Some unit movement after loading can differ from an uninterrupted match. We also observed this in the original game.

### Try an original PC save

1. Launch Preview 26 once to create its profile, then close the player.
2. Copy one of your own `.SC2SaveGame` campaign saves or `.SC2SkirmishSaveGame` skirmish saves into `%LOCALAPPDATA%\SC2-x64\Preview-26`. Keep its extension and leave the original in place.
3. Open the corresponding load menu. If the game loads, save your progress under a new name.

Imports are experimental. The player reads the copy and writes new preview saves as `.sav`. It does not scan your Steam profile. A save that needs a different game version, mod or map may fail to load.

### Replays

New skirmishes started from the title record a replay. Select **Save Replay** on the results screen to name another copy. Open **Extras** at the title to watch it. A resumed game has only part of the match, so its replay button is disabled.

## Controls

| Key or action | Effect |
| --- | --- |
| **F1** / **F2** / **F10** | Key bindings / scoreboard / pause menu |
| **Pause** | Pause or resume. Keypad **+**, **−** and **×** change or reset the speed in replays and adjustable games. |
| **Esc** | Cancel a command, then clear the selection. |
| Left click or drag / right click | Select units / give an order. Hold **Shift** to queue orders. |
| **Alt** + right click on open ground | Attack move. Hold **Shift** too to queue it. |
| **Comma** / **Period** | Select the commander / cycle idle engineers. |
| **Ctrl** + number / number | Assign a group / recall it. Double-tap to frame the group. |
| **V** / **T** | Toggle the map overview / follow a unit. |
| **B** / **Tab** | Open construction / research. |
| **F5** / **F6** / **F7** | Mark an alert / move / attack location. |
| **Ctrl-W** / **Ctrl-I** / **Alt-L** | Toggle weapon ranges / intel coverage / health bars. |
| **Ctrl-O** / **Ctrl-Y** | Toggle strategic view / force strategic icons at close range. |
| **Ctrl-U** / **Ctrl-F** | Toggle the interface / save a bitmap in `screenshots`. |
| **D** | Dive or surface. **Shift-D** also clears queued orders. |
| **Ctrl-K** | Start a self-destruct countdown. Press again on the same units before it ends to cancel. |

Open **Options** to change bindings, tooltips and sound levels. For an XInput controller, hold the right trigger to show orders or the left trigger for abilities. Physical controller support still needs testing.

## Sound

A supported stock installation already has the files you need. Keep `SupremeCommander2.exe` and the entire `sounds\win\fmod` folder unchanged.

The x64 player starts `SC2-StockAudio32.exe` to use the sound software built into the original 32-bit game. The helper handles local sound events, writes no audio files and closes with the player. Stock playback follows the Windows speaker layout for stereo, 5.1 and 7.1. The optional native bank player uses stereo.

### If you hear nothing

1. Check **Options** and the Windows volume mixer. Close the game and extract both preview EXEs from the same ZIP into `bin`.
2. Open `%LOCALAPPDATA%\SC2-x64\Preview-26\last-launch.log`. On a clean installation, look for `Player audio source stock PC projects` and `Player audio opened XAudio`.
3. If the log mentions a missing bank, a changed event project or an unsupported original EXE, verify your game files through Steam. The preview can still run silently.
4. If you need help, [report the issue](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md) with the relevant audio lines and your installed language. Keep personal paths, recordings and game files private.

To try the game without the sound helper, open a new Command Prompt in `bin` and run these two lines. The setting lasts for that window.

```bat
set SC2_USE_STOCK_AUDIO=0
SC2-x64-26.exe
```

## Optional audio

This section only applies if you use your own compatible banks, including those set up for older previews.

If you already have the nine compatible, decrypted PCM16 FSB4 banks, create **`fsb` inside the existing `sounds` folder** and put only those nine files there. You do not need `banks.txt`, logs, sample exports or extra tools beside the player.

```text
Supreme Commander 2/
    bin/SC2-x64-26.exe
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

The game and the preview do not create these extra files. No audio files are distributed here. For help identifying compatible banks, ask in the Supreme Commander 2 Discord. Copying or renaming the original banks does not convert them.

An existing `SC2_PCM_BANKS` setting takes priority. Use an absolute path or unset it for automatic discovery. The player checks `sounds\fsb` and the older `sound\fsb` folder before trying the original PC sound projects. It never combines partial sets. To test stock sound, use a clean installation without those optional folders and unset the override.

## Optional launch switches

Open Command Prompt in `bin` and add these arguments after `SC2-x64-26.exe`.

| Arguments | Effect |
| --- | --- |
| `--frontend /map SC2_MP_001 /playerlimit 2 /seed 73531` | Start a two-player map with a fixed seed. |
| `--frontend /position 96 64 /windowed 1280 768` | Choose a window position and size. |
| `--frontend /loadskirmish Match` | Open a local skirmish save. |
| `--frontend /replay Battle.SC2Replay` | Watch a trusted recording in the preview folder. |
| `--lobby` | Open the compact lobby. |
| `--ai` | Start the default AI match directly. |

For automatic replay recording and difficulty selection, start a skirmish from the title screen.

[Back to the download and quick start](../README.md)
