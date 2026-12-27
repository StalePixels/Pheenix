# Tests

All of them need Python 3 and Pinesy. `PHEENIX_ROMS` is the folder that has MAME's `spectrum` ROM set, for the original. `original/Pheenix.tap` must be there, and those of `next/` need `build/release` from `make release`.

| Test | What it does |
|---|---|
| `boot/boot.scn` | with `boot/probe.lua`, `PHEENIX` the full path of the project and `PHEENIX_MAP` the link map: the start-up, from NextZXOS to the game's own code |
| `rules/rules.py` | runs the rules of `src/play` on this computer beside the original in MAME's Spectrum, with the same keys. State, score and the colours of all cells must be the same in every pass, and the time close |
| `rules/bot.py` | looks for a whole game that an automatic player wins, from wave 0 through the pilot to the last life. After it, `rules.py` and `next.py` have the case `whole`, with no poke |
| `next/next.py` | runs the release on the Next beside the same rules |
| `next/sprites.py` | reads sprite memory at every picture and compares it with the state, and the patterns with `art/` |
| `next/sounds.py` | compares each change of the speaker on the Next with the original's |
| `next/start.py` | the random numbers with and without `48.rom` on the card, AGF, Kempston, the font of the ROM, and 60 Hz |

Each takes the names of cases, which are in `rules/rules.py`, or runs its own choice. `rules/original.lua` and `next/next.lua` are the scripts inside the emulator. Their first lines list what they can log: `PHEENIX_CELLS` finds the cell when two runs differ, and `PHEENIX_FRAMES` gives the time that each picture takes.

The tests of `next/` need `PINESY_HARNESS`, the folder of pinesy-harness, and `PINESY_HARNESS_IMAGES`, a folder for the copies of the SD card.

After a change of `src/play/rules.c` or `flow.c` that names other ranges, run `tools/map/cost.py`. `rules.py` does it too.
