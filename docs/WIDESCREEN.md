# Widescreen preview

In the F1 picture menu, enable **Widescreen-Level: 16:9**, then save. Original
format remains the default. The command-line equivalent is `--widescreen`.

Normal levels use a 456×256 framebuffer presented at 16:9. The original HUD stays
centred. A separate drawing camera clamps the view to the map edges. Maps narrower
than 456 pixels, bosses, demos, world maps, shops and ending screens retain the
original format. Existing artwork and disk imports need no changes.

Simulation camera, activation ranges and object visibility flags retain original
behaviour. Active objects can be drawn in the additional area; inactive enemies
are not activated early, so some can appear at the original activation boundary.

Local validation covers 21 public tests and separate-process replay comparisons
in three RNX worlds, the final boss and the ending (160 ticks each). Recorded
simulation traces match between modes. Complete cross-platform and browser
validation is still pending; release packages have not been refreshed yet.
