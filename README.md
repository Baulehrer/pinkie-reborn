# Pinkie Reborn

The Amiga platform game *Pinkie* from 1994, on the computers of today. Rescue 150 dinosaur eggs in five worlds, on foot
and in all kinds of vehicles.

![Start menu](docs/screenshots/start-menu.png)

| | |
|---|---|
| ![World 1](docs/screenshots/game-1.png) | ![The robots in blue](docs/screenshots/game-2.png) |
| ![With the look Retro Plus](docs/screenshots/game-3.png) | ![The menu in the game](docs/screenshots/game-menu.png) |

## Features

- The complete game with all levels, bosses, shops, the original title and the passwords.
- Start menu and a menu in the running game, with keyboard, mouse or gamepad, in English and German.
- Five looks: Original, Retro, Retro Plus (a curved television), Enhanced and Enhanced Plus, always at the full
  resolution of your screen.
- Original 4:3, whole pixels, or [widescreen 16:9](docs/WIDESCREEN.md) that shows more of the levels and boss arenas.
- Three slots that [save by themselves](docs/SAVEGAMES.md), and continue where you stopped.
- An optional list of the rescued eggs on the map. All keys and buttons can be changed.
- Written anew, not emulated, and compared with the original program.

## Download

All packages are on the [releases page](../../releases).

| System | Package |
|---|---|
| Windows 10 or newer | `windows-x86_64-setup.exe` (installer) or `windows-x86_64-portable.zip` |
| Linux | `linux-x86_64.AppImage`: make it executable and start it, or `linux-x86_64.tar.xz` |
| Linux on ARM64, for example Raspberry Pi | `linux-arm64.AppImage` or `linux-arm64.tar.xz` |
| macOS 11 or newer | `macos-preview.zip`: a preview, so far only tested on the virtual Macs of GitHub |
| Browser | `web.html`: one file for a current Firefox, Chrome or Edge |

The programs are not signed, so Windows and macOS warn about them. On Windows choose **More info**, then **Run anyway**;
on macOS allow the program under **System Settings → Privacy & Security**.

The browser version needs no installation and no server: open the file and play. Settings, saved games and imported files
stay in your browser, nothing is uploaded.

## Your disks

Original game data is **not included**. You need your own set of the three Pinkie disks as ADF files.

Click **Disks** in the start menu or drop the files on the window. Names and order do not matter. The original release and
the known variants work, see [the import](docs/IMPORT.md). Your files are never changed.

## Controls

| | Keyboard | Gamepad |
|---|---|---|
| Move | Left, right | D-pad or left stick |
| Jump, up | Up or Space | B, D-pad or left stick |
| Down | Down | D-pad or left stick |
| Fire | Left Ctrl or left Alt | A |
| Confirm | Enter | X |
| Get in or out on the map | Space or Tab | Back |
| Shop | S |  |
| Restart | R | Y |
| Give up the attempt | Q |  |
| Pause | P |  |
| Menu | Esc | Start |
| Next look, fullscreen | F10, F11 | |

Everything can be changed in the menu under **Controls**.

## Build it yourself

You need CMake 3.20 and a compiler for C++20.

```sh
cmake -B build -DREBORN_STATIC=ON
cmake --build build --parallel
build/pinkie-reborn
```

More in [docs/BUILDING.md](docs/BUILDING.md).

## Licence

The port's own code is under the [MIT licence](LICENSE). The original game, its data and the pictures of it in the
screenshots belong to their owners and are not covered by it. Fonts and libraries keep their own free licences.

## More Reborn ports

[Enemy Reborn](https://github.com/Baulehrer/enemy-reborn) ·
[Hillsea Lido Reborn](https://github.com/Baulehrer/hillsea-lido-reborn) ·
[Slamtilt Reborn](https://github.com/Baulehrer/slamtilt-reborn) ·
[Universal Warrior Reborn](https://github.com/Baulehrer/universal-warrior-reborn) ·
[Reborn Kit](https://github.com/Baulehrer/reborn-kit)
