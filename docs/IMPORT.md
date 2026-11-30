# Importing your game disks

`pinkie-import` reads your three local ADF files, recognises their order and builds
the game's resources. It never modifies the disks, runs their boot/crack/trainer
code, or uploads them. No Python or emulator is needed for the import.

Original, PDY, Backlash, Mailman and the tested RNX program layouts are supported.
All 22 distinct local disk images pass complete 143-file resource conversion,
including the five RNX disk-1 variants. Demos, damaged disks and incomplete sets
are not supported. Unknown RNX program revisions are reported before any output
folder is installed.

RNX artwork, fonts and sound samples feed the same native gameplay engine.
Missing opening cards are skipped, and optional music uses available tracks from
your selected disks. RNX uses native `PINKIE..` progress passwords because it does
not carry the later edition's password table. Later-edition imports retain their
original passwords and their byte-identical resources.

## Import in the app

Start Pinkie Reborn. If no working game data is found, the import window opens.
Choose your ADFs in the file dialog, together or one at a time, or drag all three
onto the window. Press **Importieren** when all three disks are selected.

The window remains responsive while the game data is converted. After a normal
first import, the main menu opens automatically. If an import fails, correct the
selection and try again. **Leeren** clears the selection; **Abbrechen** or Escape
closes the window.

Use `pinkie --import` to open the assistant again. Each successful graphical
import goes into a new directory. Earlier imports are preserved, and the app
finds the newest saved import on its next launch. Linux stores these under
`$XDG_DATA_HOME/pinkie/imports`, or `~/.local/share/pinkie/imports` by default.

## Command-line import

Choose a **new** output folder whose parent already exists:

```sh
pinkie-import --output "/path/to/new/assets" "disk3.adf" "disk1.adf" "disk2.adf"
```

File names and order do not matter. The importer validates and converts all data
before writing a temporary folder alongside the destination. It renames that
folder into place only after all writes finish. Existing files, folders and
previous imports are refused and preserved. If you want to try another edition,
choose a different output folder.

On Linux, the app automatically searches `$XDG_DATA_HOME/pinkie/assets`, or
`~/.local/share/pinkie/assets` when `XDG_DATA_HOME` is unset. Import there to start
with all worlds, bosses, music and menus available without extra launch options.
The output folder must not already exist. The graphical assistant also recognises
these legacy CLI locations. The Windows build is prepared for CI; the browser version remains in development.

Game disks and converted resources are personal local data and are not included
in the repository or downloadable builds.

Imported data folders now include `s1/engine.bin`, containing the original HUD,
map and boss data read from your disks. If you used an earlier development build,
import your three ADF files again. The assistant preserves previous imports.
