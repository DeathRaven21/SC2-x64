# Supreme Commander 2 x64

**Work in progress.** We’re actively developing this unofficial Windows x64 port for offline skirmishes. You’ll need your own PC copy of the game.

**[Download Preview 23 for Windows x64](https://github.com/DeathRaven21/SC2-x64/releases/download/preview-23/SC2-x64-preview-23.zip)** · [Release notes](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-23)

## Play a skirmish

1. Open the game folder containing `toc.win.bdf` and `gamedata`.
2. Extract the **entire ZIP** there. Keep the included `engine` folder beside the launcher. Leave the original files in place.
3. Double-click **Play SC2 x64 - Preview 23.exe**. Press **Esc** to skip the opening movies.
4. Choose **Skirmish → Create Game**, add an AI opponent in the second slot, and click **Launch**.

Keep your original `toc.win.bdf` and language pack. Your launcher and saves stay separate.

## Sound

**The preview runs silently by default.** The game doesn’t include the nine decrypted PCM16 FSB4 banks required for audio. If you have them, place them in `sound\fsb` beside the launcher or set `SC2_PCM_BANKS` to their folder. [Check the filenames](docs/PLAYING.md#optional-audio).

## Known limits

- Keep several save slots. Movement can change after a reload.
- Multiplayer is unavailable. Campaign support is experimental.

## Help improve the preview

[Share feedback or report a bug](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md). Include your preview number and what happened.

[Controls and troubleshooting](docs/PLAYING.md) · [Build from source](docs/BUILD.md) · [Changelog](CHANGELOG.md)
