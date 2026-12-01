# Widescreen preview

In the F1 picture menu, enable **Widescreen-Level: 16:9**, then save. Original
format remains the default. The command-line equivalent is `--widescreen`.

Normal levels use a 456×256 framebuffer presented at 16:9. The original HUD stays
centred. A separate drawing camera clamps the view to the map edges. All five boss arenas also use widescreen. Maps narrower than 456 pixels, demos,
world maps, shops and ending screens retain the original format. Existing artwork and disk imports need no changes.

## Same scene, wider view

Both captures use the same RNX world, starting state and 160 simulation ticks,
rendered by the verified CI build. Widescreen reveals more existing map geometry.

| Original format | Widescreen 16:9 |
| --- | --- |
| ![Original World 3 scene](screenshots/widescreen-original.png) | ![Wider World 3 scene](screenshots/widescreen-wide.png) |

Simulation camera, activation ranges and object visibility flags retain original
behaviour. Active objects can be drawn in the additional area; inactive enemies
are not activated early, so some can appear at the original activation boundary.

Local validation covers 23 public tests and separate-process replay comparisons
in all five worlds, all five bosses and the ending for both original and RNX
imports (3,520 compared ticks). Recorded simulation traces match between modes.
The Chromium preview also passes live menu toggling, texture recreation, audio,
local import and persisted settings checks. Linux x86_64, ARM64, Windows and browser builds pass
[CI](https://github.com/Baulehrer/pinkie-reborn/actions/runs/46612339620). The actual
CI archive passes the replay comparison; its AppImage produces a 456×256 frame.
The CI HTML passes live switching and persistence checks. Preview packages are
prepared in the unpublished release draft.

Repeat the private-data comparison without full level playthroughs:

```sh
python3 tests/widescreen_runtime_check.py build/public/pinkie /path/to/xdg-data-home
```

Format changes keep the current texture until a replacement is created. A failed
allocation reports failure and preserves the existing texture. Public software-
renderer tests cover allocation failure and repeated 320/456-pixel transitions.

The public `game-viewport` test checks format selection across title, map, shop,
demo, presentation, password notices and ending, including the return to a wide
level. All five bosses are checked for wide output and narrow-map fallback. Death and exit animations keep the normal level
view. These checks use synthetic state and need no original disks.

## Boss arenas

The drawing camera expands each boss arena while translating the background,
boss actors, player and portal by the same horizontal amount. Original camera
motion, shake, collision and boss phases remain untouched. Existing arena tiles
are used; no additional game graphics are bundled.

![Totem arena in widescreen](screenshots/boss-3-widescreen.png)

![Final boss in widescreen](screenshots/boss-5-widescreen.png)
