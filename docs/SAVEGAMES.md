# Save and continue

Pinkie Reborn keeps one automatic progress checkpoint. It saves at level entry
and at safe, stationary world-map positions, including progress after completing
a level and purchases after returning from the shop. The main menu shows
**Spielstand fortsetzen** when a valid checkpoint is available.

The checkpoint preserves campaign progress, eggs, upgrades, score, lives, the
parked vehicle and the random seed. Continuing restarts the saved level or
returns to the saved map position. It does not restore a fight or jump midway.
Original passwords remain available.

Starting a new game asks for confirmation when a checkpoint exists. The old
checkpoint is replaced when the new game reaches a save point. Export it first
to keep an independent backup. You can keep any number of exported files.

## Export and import

On desktop, press **F7** in the main menu to export or **F8** to import. Native
file dialogs let you choose a `.pinkiesave` file. Importing makes it available
through **Spielstand fortsetzen**; it does not immediately start the game.

In the browser, use **Export save** and **Import save** on the start page.
**Return to start** returns there. Imported progress and automatic checkpoints
are stored locally in the same browser storage as imported game data. Export a
backup before clearing browser/site data. If browser persistence fails, the page
reports it and offers Retry saving.

The same save format works across native and browser builds. Game disks must be
imported separately. Saves contain progress only, without original game files.
Damaged, truncated and unknown-format files are rejected. A rejected import
preserves the current checkpoint.

Command-line transfer is also supported:

```sh
pinkie --export-save backup.pinkiesave
pinkie --import-save backup.pinkiesave
```

## Automatic pause

Losing window focus, minimizing, or switching away from the browser game pauses
active gameplay and opens its pause menu. Returning does not automatically resume;
choose **Fortsetzen**. Held controls are cleared to prevent unintended movement.
The title menu remains usable without an initial startup pause.
