# Changelog

The Windows x64 port is in active development. Each build has a separate download and matching source archive on [GitHub Releases](https://github.com/DeathRaven21/SC2-x64/releases).

## [Alpha 3.1](https://github.com/DeathRaven21/SC2-x64/releases/tag/alpha-3.1)

- Restored [hold right-click to queue attacks](docs/PLAYING.md#orders-and-construction). The red circle follows the cursor, highlights enemies and plays the confirmation sound as you add targets. Passing over a target again keeps one order.
- Releasing a paint gesture removes the circle and leaves the orders in place. Quick clicks still give contextual orders. Engineers without an attack keep their normal right-click behavior.
- Fixed a hidden layer that could block map clicks after you closed the legacy chat window.

This hotfix includes the Alpha 3 changes below and uses a separate profile.

## [Alpha 3](https://github.com/DeathRaven21/SC2-x64/releases/tag/alpha-3)

- Fixed **Ctrl** and **Shift** being lost when you released **Space** or moved the pointer outside the window. The player now loads the installed controller mappings for each match.
- Corrected **Home** so it leaves the camera in place when unbound. **Comma** selects and frames the commander. The [controls guide](docs/PLAYING.md#controls) covers group selection, construction and faction abilities.
- Restored the unassigned split-view and legacy chat line commands. Neither adds a default shortcut.
- Updated map framing and camera tilt in skirmishes and campaigns. Zooming out after rotating the view now restores the map angle at the PC threshold.
- Restored window resizing, repositioned skirmish popups after display changes and matched how the PC game mutes audio when minimized.
- Updated campaign skies, portrait playback and mission timing checks. Improved skirmish research tabs, combat feedback and replay endings.

Alpha 3 has its own profile. In a comparison of three saves, construction drones showed the same small movement differences in both games after a prior match. The port preserves that behavior.

## [Alpha 2](https://github.com/DeathRaven21/SC2-x64/releases/tag/alpha-2)

- Fixed dragging sliders and scrollbars, releasing the mouse outside a control, and applying or cancelling settings from the main menu and pause screen.
- Updated the skirmish lobby, save and load dialogs, replay speed display and end-of-match score bars.
- Improved construction and ability buttons, idle builder selection, objective links and research requirements across all three factions.
- Fixed a blank title frame after display changes. Improved movie playback, subtitles, dialogue and interface sounds.

Alpha 2 starts with its own profile. Earlier builds keep their saves and replays. Some hover sounds, selection order and dialogue timing can still differ from the original PC game.

## [Alpha 1](https://github.com/DeathRaven21/SC2-x64/releases/tag/alpha-1)

- Restored the main-menu checkbox for installed Infinite War Battle Pack content. It adds ten skirmish maps, fourteen units and the expanded research trees.
- Restored research links and the sounds for opening, navigating, buying and closing research. Fixed selection and deselection sounds on the unit panel.
- Restored launch, save and load messages. Saving returns you to the match. The opening camera now zooms from the map overview to your commander.
- Added confirmation for replacing and recycling local skirmish files. Alpha 1 keeps base and DLC saves and replays separate. DLC recordings use `.SC2ReplayDLC`.

- Added 5.1 and 7.1 speaker routing to the optional native audio mixer. It follows the original game’s camera and speaker directions.
- Restored the fade settings for 145 sound events, including ambience and the five-second transition from loading music to a match. The stock sound companion now honors gradual stops.
- Added surround rendering and graceful stops to the [portable C interface](port/audio/README.md).

## [Preview 26](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-26)

- Play with the original sound banks on a supported Windows installation. The x64 player starts a small 32-bit helper for the installed sound runtime.
- Restored 5.1 and 7.1 speaker routing and brought menu, unit and battle cue timing closer to the PC game.
- Fixed reversed stereo positions and distant sounds in the optional [native mixer](port/audio/README.md). You can also build this library separately.
- The player now includes the sound companion and zlib. Extract the EXE and notices into `bin` and run `SC2-x64-26.exe`. Keep the original game EXE in place.
- Stock sound uses a verified companion in the preview profile. If sound is unavailable, you can still play. [Check the launch log](docs/PLAYING.md#sound) for details.

Use a separate save slot when trying the preview. Campaigns and original save imports are experimental. Online multiplayer remains unavailable. [Share feedback](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md).

## [Preview 25](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-25)

- Fixed the map path saved with skirmishes and campaign missions. The campaign browser can now open a copy of an original PC save and resume it with **Continue**.
- Matched more of the PC game's movement, aircraft collisions, projectile trajectories and command timing. Fixed camera defaults when starting a skirmish or recentering the view.
- Fixed campaign dialogue timers stalling during a pause. Corrected the handling of queued commands when pausing and resuming.
- Fixed replay startup and the final observer view. Opening Options keeps the active player profile.

Extract all three files into `bin` and run `SC2-x64-25.exe`. This preview uses its own [profile and save folder](docs/PLAYING.md#saves-and-replays). Keep backups. Campaign support is experimental and online multiplayer remains unavailable.

## [Preview 24](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-24) · December 23, 2026

- Extract three files into the game’s **bin** folder. Launch **SC2-x64-24.exe** directly. The launcher and engine now run in a single process.
- Put the nine optional compatible PCM16 FSB4 banks in `sounds\fsb` next to the original `sounds\win` folder. Leave the supplied game files alone. The older `sound\fsb` path and `SC2_PCM_BANKS` setting still work.
- Check `%LOCALAPPDATA%\SC2-x64\Preview-24\last-launch.log` to see the selected audio source. The game can start silently with the original retail banks.

## [Preview 23](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-23) · December 23, 2026

- Fixed startup on installations with a local language pack and no `loc_US.scd`. The title and match use the same installed language.
- The player checks the file index against the installed packages so compatible copies can use their original `toc.win.bdf`. The launcher shows the game data error directly.
- This release changes startup only. Keep the full ZIP together and run the new numbered launcher.

## [Preview 22](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-22) · December 23, 2026

- Windowed games use the saved size and position. New preview profiles start at 1024 × 768 so the results buttons fit. You can still override the size and position with launch switches.
- The player now waits for Direct3D to become available again and restores the title or match after a graphics reset. Recovery passed in hidden windows with and without 4× anti-aliasing. Switching away from exclusive fullscreen still needs testing.
- In the skirmish lobby, Escape closes an open list first. With the list closed, Escape returns to the title even if your mouse is still over a player slot.
- Switching windows with the F1 key bindings open no longer leaves the camera scrolling when you return.
- The Save dialog now recognizes when you release Ctrl or Shift during a mouse click in the name field.

## [Preview 21](https://github.com/DeathRaven21/SC2-x64/releases/tag/preview-21) · December 23, 2026

### Skirmish

- Create and edit custom AI opponents in the lobby. The game uses the profile, type, build speed, income, veterancy, intel and target preference you choose.
- Set unit restrictions through **Exclusions**. For example, **No Air** stops both sides from building air factories.
- The map list now checks availability before showing optional maps. Live Steam ownership detection still needs testing.

### Installation

- Extract the Windows ZIP beside `toc.win.bdf` and open the numbered launcher. Each preview keeps its own settings, saves and replays.
- The player reads two graphics effects from your local game when needed. The release packager checks that neither effect was bundled.
- The launcher gives more detail when Windows can’t load a required library.

### Still in progress

Use multiple save slots. Unit motion can differ after loading. Sound requires [compatible local banks](docs/PLAYING.md#optional-audio). Campaign support is experimental and multiplayer is unavailable.

## Preview 20 · Superseded

Introduced installation directly in the game folder alongside the original launcher. Preview 21 replaces this download.

[Return to the quick start](README.md) · [Send feedback](https://github.com/DeathRaven21/SC2-x64/issues/new?template=feedback.md)
