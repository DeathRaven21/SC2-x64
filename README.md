# Supreme Commander 2 x64

An unofficial Windows x64 preview for offline skirmishes. You’ll need your own installed PC copy of **Supreme Commander 2**.

**[Download Preview 21 for Windows x64](https://github.com/DeathRaven21/SC2-x64/releases/download/preview-21/SC2-x64-preview-21.zip)** · [Release notes](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-21)

## Play a skirmish

1. Open the game folder containing `toc.win.bdf` and `gamedata`.
2. Extract the **entire ZIP** there. Keep the included `engine` folder beside the launcher. Leave the original files in place.
3. Double-click **Play SC2 x64 - Preview 21.exe**. Press **Esc** to skip the opening movies.
4. Choose **Skirmish → Create Game**, add an AI opponent in the second slot, and click **Launch**.

The preview uses a separate launcher and keeps its own saves and settings.

## Sound

**The preview runs silently by default.** The game doesn’t include the nine decrypted sound banks this preview needs. If you have all nine PCM16 FSB4 files, put them in `sound\fsb` beside the launcher or set `SC2_PCM_BANKS` to their folder. [Check the filenames](docs/PLAYING.md#optional-audio).

## Known limits

- Keep several save slots. Movement can change after a reload.
- Multiplayer is unavailable. Campaign support is experimental.

[Controls and troubleshooting](docs/PLAYING.md) · [Build from source](docs/BUILD.md) · [Report a problem](https://github.com/DeathRaven21/SC2-x64/issues)
