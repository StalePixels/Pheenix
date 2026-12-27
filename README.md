# Pheenix Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Pheenix, by M.W. Ward for Megadodo Software, with 256-colour pictures. The game plays as the original does. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/mothership.png" width="256" height="192" alt="The mothership, with holes in its hull"> <img src="docs/screenshots/birds.png" width="256" height="192" alt="Large blue birds over the ship"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title">

## Get the game

The game is on SPUN, the Next's package manager: [Pheenix Enhancer](https://spun.nextbestnetwork.com/catalogue/z21j2t). On a Next with SPUN:

```
.spun get z21j2t
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/z21j2t/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/pheenix](https://www.stalepixels.com/dev/spooge/pheenix/).

The program has nothing of the original in it. It reads the game's data from the original tape file, which must be yours to use.

## Play

Put these two files in one folder on the SD card and open the NEX in the NextZXOS Browser:

- `Pheenix.nex`
- `Pheenix.tap`, 8551 bytes, CRC32 3C9549DA. When it is not there and the Next has WiFi, the program downloads it from the NextBestNetwork server.

Press S on the title. G does the same and gives you the letters of the Spectrum's ROM. Then choose the controls and a level: 1 is the slowest, 5 the fastest.

| | Left | Right | Fire | Barrier |
|---|---|---|---|---|
| keyboard | CAPS SHIFT | Z | SPACE | ENTER |
| AGF joystick | 5 | 8 | 0 | 6 |
| Kempston joystick | left | right | fire | down |

Two waves of small birds come first, then two waves of eggs that hatch into large birds. Hit a large bird from below in the middle: a shot at a wing does nothing. The mothership is last. Shoot through its hull and its moving belt to reach the pilot. The barrier protects the ship for a short time, and then needs the same time again before it is ready.

The birds fly the original's patterns when the card has `C:/machines/next/48.rom`, which NextZXOS puts there. Without that file they fly other ones.

## Build

You need Docker, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Pheenix.nex
make release    build/release/Pheenix.nex
```

## Settings

`game.cfg` has the title, the colours of the start-up screen, the server and the original file. The original has no loading screen. Its comments say what each value is. `make` stops at a wrong one and names it.

The original files are in `original/`, which git ignores. The tools read them there. The build does not need them.

## Pictures

`gfx/pictures.json` says where the pictures and the data of the original are. `tools/masks.py` makes masks from your own versions of the pictures, and `make` adds the masks to the NEX. [gfx/README.md](gfx/README.md) describes both.

`tools/art/all.sh` paints them all again. [tools/art/README.md](tools/art/README.md) describes the programs.

## More

- [docs/map.md](docs/map.md): the original's data and rules.
- [test/README.md](test/README.md): the tests.
- [AGENTS.md](AGENTS.md): how the program works.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
