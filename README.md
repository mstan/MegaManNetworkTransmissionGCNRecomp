# Mega Man Network Transmission

Single-player GameCube title for [gcnllr](https://github.com/mstan/gcnllr).
The supported disc is the US release, GREE08 revision 0. Select your own
disc image on the launcher Home screen and choose Play.

## Display

Use Mods to choose Fit to screen, a fixed widescreen aspect, or the original
framing. The camera hook adjusts the horizontal field of view and the bounds
used to decide which objects are visible. HP, MP, the equipped chip and the
folder follow the left edge. The Custom gauge and chip details stay near
the center. Fades cover the screen while menus and movies keep their original
proportions. Internal resolution defaults to 2x. Frame interpolation targets
120 fps on Windows and leaves the game's simulation clock alone.

## Developer build

Initialize submodules recursively. Use the toolchain described in the
[engine README](gcnllr/README.md). From this directory, with an original
ISO and a build directory outside the checkout, run

~~~powershell
python gcnllr/tools/title.py --title title.json build --quality release --disc "$disc" --work-root "$work" --jobs 4
python gcnllr/tools/title.py --title title.json package --work-root "$work" --output "$output"
~~~

The engine discovers functions from the verified main executable. There are
no separate REL modules. The disc, generated sources and player data stay
outside version control. Developer reviews use the additional build flag
`--development` and package flag `--purpose review`.

Original title integration code is MIT licensed. See the engine's
[third-party notices](gcnllr/THIRD_PARTY.md) for dependency terms.
