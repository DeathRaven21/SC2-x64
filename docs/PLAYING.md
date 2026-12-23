# Playing the preview

[Download the Windows x64 preview](https://github.com/DeathRaven21/SC2-x64/releases) and choose the **SC2-x64-preview-23.zip** file under **Assets**. The two archives labeled *Source code* are for developers.

## Where to extract

Open the folder that contains `toc.win.bdf` and `gamedata`. Extract the complete ZIP there, keeping its folders intact. The number below changes with each release.

```text
Supreme Commander 2/
    Play SC2 x64 - Preview 23.exe
    Play x64 Campaign and Skirmish - Preview 23.bat
    README-SC2-x64-23.txt
    engine/port/build/play-preview-23/
        port64_stockplay_23.exe
        zlib1.dll
        THIRD-PARTY-NOTICES.txt
    toc.win.bdf
    gamedata/
    bin/
```

Run **Play SC2 x64**. Press **Esc** to advance past the movies and legal screen. Select **Skirmish → Create Game**, open the second slot, choose **AI Normal** and click **Launch**. To explore alone, choose **Infinite War**.

You can also extract the ZIP into a separate writable folder. In that layout, put a complete copy of the game in a subfolder called `SC2 Game Copy`, beside the launcher and `engine`.

## Update or remove the preview

Extract a newer ZIP next to the old launcher. Choose the new numbered EXE.
Each preview keeps a separate profile. Keep the older folder if you still need its saves.

To remove Preview 23, close the game and back up your [preview saves](#saves-and-replays). Remove the two Preview 23 launchers, `README-SC2-x64-23.txt` and only the numbered `engine\port\build\play-preview-23` folder. Leave the rest of the game and any other previews in place.

## Language packs

Leave your original `toc.win.bdf` and `gamedata\loc_*.scd` files in place. The preview uses the installed pack automatically. If you have several, English takes priority. To choose a specific installed pack, run the batch launcher with its two-letter code, for example `--frontend /language it` for Italian.

The PC index lists CN, CZ, DE, ES, FR, IT, JA, JP, KR, PL, RU, STAR and US. Detection has been tested using the English game files and test packages. Translation, font coverage and localized voices still need feedback from players. Please include your pack filename and the error shown. Keep your game files private.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| The launcher cannot find the player or `zlib1.dll` | Close the ZIP and extract it all again. Check that the launcher and the numbered folder under `engine` are from the same preview. |
| The launcher cannot find `maps.scd` or `toc.win.bdf` | Check that the launcher is in the game folder, one level above `gamedata`. |
| Windows reports a missing `D3DX9_42.dll` or `XInput1_3.dll` | Install the DirectX components supplied with your game. |
| Game data error | Verify your installed language and the original game files in Steam. Do not rename another pack to `loc_US.scd` or download a replacement TOC. Send the exact error and preview number with your report. |
| The player rejects a changed archive | Try an unmodified copy of the supported PC version. See [the expected files and revision](BUILD.md#prerequisites). |
| The display is blank or cuts off controls | Try the windowed command below. A 720-pixel window can crop the results buttons. |
| The player stops during startup | Check `last-launch.log` in the [preview folder](#saves-and-replays). |

Open **Command Prompt** in the game folder and use the name of your own batch launcher.

```bat
"Play x64 Campaign and Skirmish - Preview 23.bat" --frontend /windowed 1280 768
```

New profiles open in a 1024 × 768 window. The player reads the saved window size and remembers where you moved it. To bring a window back on screen, add `/position 32 32` to the command above. The `/safe` switch requests 1024 × 768 fullscreen.

Restart the player after changing the primary adapter, VSync or anti-aliasing. Switching away from exclusive fullscreen still needs testing on a physical display.

If you [report a problem](https://github.com/DeathRaven21/SC2-x64/issues), include the preview number, the steps that led to it and the exact error. Remove personal paths from any log excerpt. Keep original game files private.

## Saves and replays

Each version has its own folder. Replace `23` with the number on your launcher.

- For an installation in the game folder, paste `%LOCALAPPDATA%\SC2-x64\Preview-23` into File Explorer.
- For the separate `SC2 Game Copy` layout, open `engine\port\build\play-preview-23` beside the launcher.

Use **Menu → Save** during play and **Skirmish → Load Game** at the title. Keep more than one save. Movement and combat can change after loading. Compatibility with 32-bit saves and recordings is unverified.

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

## Optional audio

The game includes the original recordings and event descriptions in `sounds\win\fmod`. Leave those files in place. This preview can read the event descriptions, but sound playback also requires nine already-decrypted PCM16 FSB4 banks. A normal installation doesn’t include that set. Neither the launcher nor the game creates it.

If you already have a compatible set, use either of these options.

- Put all nine files under `sound\fsb` next to the preview launcher. The first file below would be at `sound\fsb\Extra.fsb`.
- Set `SC2_PCM_BANKS` to the full path of the folder containing the nine files, then restart the launcher. This setting takes priority over the nearby folder.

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

The original banks use the same names. Renaming or copying them won’t change the format. The preview works without audio. Please leave recordings and game files out of issue reports.

## Optional launch switches

The batch launcher accepts the following arguments. Add them after its quoted filename in Command Prompt.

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
