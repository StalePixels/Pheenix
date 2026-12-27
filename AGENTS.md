# Pheenix

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Pheenix.nex`. `make release` builds `build/release/Pheenix.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use; `src/spooge.h` has the ones below.

There is no loading screen in the original, so `place` in `game.cfg` is empty.

## How the game works

`docs/map.md` has the original's rules, and every rule in the code comes from there. Read it before you change `src/play/`.

### Files

| Path | What it is |
|---|---|
| `src/game/start.c` | what is needed once, after the start-up: groups, palettes, random numbers |
| `src/game/state.h` | names for the original's variables and tables |
| `src/game/machine.c`, `sound.asm` | main memory: clock, keys, notes, interrupts |
| `src/play/` | bank 16. `rules.c` is one pass of the original's main loop, `flow.c` the lives, waves, title and questions. `cost.h` is written by `tools/map/cost.py` |
| `src/paint/` | bank 17. `paint.c` is Layer 2, `sprites.c` the hardware sprites |
| `src/game/pages.h` | the page plan of the game |
| `src/game/ramps.h`, `bosscells.h` | written by `tools/art/` |

### State

The state is in pages 24 and 25, which stay at 0x4000 to 0x7FFF during the game, at the original's own addresses. The colours of the character cells at 0x5800 are part of it: the rules find a hit by the colour of a cell. No file call is possible after `game_load`, because the state is where the system variables were.

The rules set the state and never draw. The drawing reads it, and `show`, `hit_cells`, `looks` and the like tell it what has changed.

### Time

The original has no clock: a pass takes as long as its work. Each path in the rules adds the T-states of the original's code to `cost`, with `COST` and the ranges that `tools/map/cost.py` works out. `spend()` lets that time go by, shows a picture for each frame, and leaves pictures out when it is late. A change of a path needs a change of its ranges.

Birds and bombs move a cell at a time in the rules, and slide to the new cell on the screen.

### Sound

Notes go into a ring of 256. CTC channel 0 gives the interrupt for each change of the speaker. `EDGE_TICKS` and `WAIT_TICKS` in `sound.asm` are the time that the interrupt itself needs.

### Random numbers

`random_load` in `start.c` fills a table with the first 256 bytes of `C:/machines/next/48.rom`, or of the Next's ROM 3 when that file cannot be read. The rules read the table round and round, as the original reads its ROM. None of these bytes may be in the source or the NEX.

### Pictures

Every picture is a row of 8 x 8 cells. `tools/map/pictures.py` writes `gfx/pictures.json`: change the program, not the file. The palette `common` is for Layer 2, with indexes 240 to 255 for colours that the program changes, and `sprites` is for the hardware sprites. A text is drawn in a ramp of 8 indexes, one for each row of a letter.

`bosscells.h` has the mothership's cells: undamaged, after a hit, the notch over an open cell, and the belt. The belt's cells move together with their colours. Include it in one C file only.

### Where the picture is not the original's

- A bomb of the mothership does not rub out the hull.
- The second star of the tune is drawn in white from the tape's bits, because its code is a window of the mothership in another place.

### Rules for a change

- Change the rules only to be closer to the original. `test/rules/rules.py` must stay equal in every pass.
- Clear or fill memory with `FILL`, never with a loop that counts an address: zsdcc makes wrong code for that loop.
