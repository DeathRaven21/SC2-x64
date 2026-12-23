# Supreme Commander 2 x64

**Work in progress.** This unofficial Windows x64 port is in active development for offline skirmishes. You’ll need your own PC copy of the game.

**[Download Preview 24 for Windows x64](https://github.com/DeathRaven21/SC2-x64/releases/download/preview-24/SC2-x64-preview-24.zip)** · [Release notes](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-24)

## Play a skirmish

1. Open the game’s **`bin`** folder containing `SupremeCommander2.exe`.
2. Extract **all three files** from the ZIP there. Keep the original EXE in place.
3. Double-click **`SC2-x64-24.exe`**. Press **Esc** to skip the opening movies.
4. Choose **Skirmish → Create Game**, add an AI opponent in the second slot and click **Launch**.

The player runs directly from `bin`. Older previews can stay installed.

## Sound

The preview runs silently with the standard game banks. For sound, put the nine compatible, already-decrypted PCM16 FSB4 files in **`sounds\fsb`** under the game folder. Leave `sounds\win\fmod` untouched. [Check the filenames and folder layout](docs/PLAYING.md#optional-audio).

## Known limits

- Keep several save slots. Movement can change after a reload.
- Multiplayer is unavailable. Campaign support is experimental.

## Help improve the preview

[Share feedback or report a bug](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md). Include your preview number and what happened.

[Controls and troubleshooting](docs/PLAYING.md) · [Build from source](docs/BUILD.md) · [Changelog](CHANGELOG.md)
