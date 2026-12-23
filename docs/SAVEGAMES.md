# Saved games

Pinkie Reborn saves by itself, when a level begins and on the map when nothing moves. That covers the level, eggs, upgrades,
score, lives, the parked vehicle and the state of chance. **Continue** in the start menu begins the saved level again, or
goes back to the place on the map. A fight or a jump in the middle of a level is not saved. The passwords of the original
work, too.

There are three slots. Choose the one for your next game in the start menu under **Game**. **Saved games** in the menu of the
running game shows all three, loads them, and copies your progress to another one. **State before the last save** undoes the last save of the slot in use.

## Take a game with you

Saved games are the same in all versions, also in the browser. On the command line:

```sh
pinkie-reborn --export-save backup.pinkiesave
pinkie-reborn --import-save backup.pinkiesave
```

In the browser, **Download the saved game** is on the info page of the start menu. A `.pinkiesave` file can also be dropped on the window. It holds only your progress and nothing of the original game. A
damaged file is refused, and your current game stays as it is.

## Eggs on the map

With **Egg list on the map** under **Game** the map lists the ten levels of the world. Every place stands for one egg: **O**
is rescued, **-** is still missing.
