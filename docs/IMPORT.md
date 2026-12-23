# Import of your disks

Click **Disks** in the start menu and choose your three ADF files, or drop them on the window. Names and order do not
matter. The disks are only read: they are never changed, uploaded, or run.

These editions work: the original release, PDY, Backlash, Mailman and RNX. Demos, damaged disks and incomplete sets do not.
The menu says what is missing or wrong, and keeps an earlier import until the new one is complete.

RNX has no opening cards and other passwords (`PINKIE..`). Everything else is the same.

The imported game is in `~/.local/share/pinkie/imports` (Linux) or `%APPDATA%\pinkie-reborn\imports` (Windows). Every
import gets a folder of its own, and the newest is used.

## On the command line

```sh
pinkie-import --output "/path/to/new/folder" "disk1.adf" "disk2.adf" "disk3.adf"
```

It is part of the Linux and Windows packages. The folder must not exist yet. On Linux the game finds
`~/.local/share/pinkie/assets` by itself; `pinkie-reborn --assets FOLDER/s1` starts any other one.
