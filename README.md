# Mega Man Network Transmission

> [!WARNING]
> **Early preview — playtesters wanted**
>
> This game boots and appears to run well, but hasn’t been tested from start to finish.
>
> We’re sharing the source to show what [gcnllr](https://github.com/mstan/gcnllr) can do and find early playtesters. Build from source or [join RAID](https://discord.gg/Ad9BwSzctP) to request a playtest build.

![Mega Man Network Transmission gameplay](docs/preview/01-firing-the-mega-buster.jpg)

<a href="docs/preview/02-jumping-over-an-enemy.jpg"><img src="docs/preview/02-jumping-over-an-enemy.jpg" width="49%" alt="Mega Man Network Transmission — jumping over an enemy"></a> <a href="docs/preview/03-entering-den-area.jpg"><img src="docs/preview/03-entering-den-area.jpg" width="49%" alt="Mega Man Network Transmission — entering den area"></a>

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

---

<p align="center">
  <sub><b>R.A.I.D. — Retro AI Development</b> · a Discord for AI-assisted retro reverse-engineering, decomp &amp; recomp</sub>
</p>

<p align="center">
  <a href="https://discord.gg/Ad9BwSzctP"><img src=".github/raid-discord.png" alt="Join the Retro AI Development (R.A.I.D.) Discord" width="200"></a>
</p>
