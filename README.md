# Pinkie Reborn 1.0

A native port of the 1994 Amiga platform game **Pinkie**, with its colourful worlds, original artwork and music.

Enjoy modern display options and screen effects, adjustable sound, remappable keyboard controls and gamepad support. The original adventure remains at the heart of the game.

![Pinkie Reborn main menu](docs/screenshots/main-menu.png)

![World 3](docs/screenshots/world-3.png)

[More screenshots](docs/screenshots/)

## Your game disks

Original game data is **not included**. You need your own complete set of three Pinkie ADF disks.

The disk reader recognises disk order automatically and has been checked against the local collection of original, crack and trainer variants. On first launch, select your disks or drop them into the import window. A [command-line importer](docs/IMPORT.md) is also available. Tested original, crack and trainer editions, including RNX, are supported.

## Releases

Builds for Linux, Windows and the browser are produced by
[GitHub Actions](https://github.com/Baulehrer/pinkie-reborn/actions/workflows/native-builds.yml).
Packaged releases appear on the [Releases page](https://github.com/Baulehrer/pinkie-reborn/releases).

Linux offers an AppImage and portable archives; Windows offers a portable ZIP
and installer. The [browser version](docs/BROWSER.md) is a single HTML file:
import your disks, then play. Your game data stays on your device.

Optional [16:9 widescreen](docs/WIDESCREEN.md) shows more of normal levels while
keeping the original simulation. All five boss arenas are included; special screens retain their original format.

![World 3 in widescreen](docs/screenshots/widescreen-wide.png)

## Save and continue

Three adventure slots keep your progress separate, with automatic checkpoints
and a previous-save backup. Choose a slot under **Spielstaende** in the main menu. Choose **Spielstand fortsetzen**
to continue. [Export/import](docs/SAVEGAMES.md) moves saves between desktop and browser.
Gameplay pauses when the game loses focus; choose **Fortsetzen** to resume.
The pause menu also offers optional egg tracking on the world map and control
help showing your current key or gamepad bindings.

## Controls

Use the in-game options to customise your keyboard, choose a controller and adjust picture and sound settings.

## License

The port's own code is available under the [MIT license](LICENSE). Original game data belongs to its respective rights holders and is not covered by that license. Bundled third-party resources retain their own licenses.
