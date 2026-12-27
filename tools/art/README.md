# The painting programs

They read the original's pixels from `original/` and paint them. The finished pictures are in `art/`, which git ignores because they have the original's shapes. The programs need Pillow.

    tools/art/all.sh            makes everything again: pictures, headers, table, palettes, masks, sheets
    python3 tools/art/sheet.py  the sheets only, in build/art/: the original above the finished picture
    python3 tools/art/mock.py   the scenes only, in build/art/

## Files

- `palette.py`: the colours of both palettes. It writes `src/game/ramps.h`.
- `canvas.py`: puts the cells of a thing together, and writes them as a PNG.
- `sprites.py`: birds, ship, bombs and bursts, in the palette `sprites`.
- `layer2.py`: font, life, title and pilot, in the palette `common`.
- `boss.py`: the mothership. It writes `src/game/bosscells.h`, and `bosscells.json` for `tools/map/pictures.py`.
- `sheet.py` and `mock.py`: pictures to look at.

## Colours

A ramp has 8 colours of one material, from dark to light, with indexes in a row. The ramps of the text go from light to dark, one colour for each row of a letter. Every colour is a Next colour, 3 bits for each channel. Index 227 is transparent, and no other index has its colour.

The letters are painted in index 28. It has the opposite bits of 227, so the mask of the font is one byte again and again and shows no letter.

## Light

The light comes from the upper left. A bird, an egg and the mothership are each shaded as one round thing, and cut into cells after that.

The holes in the head of a large bird are its eyes and its beak. The holes in the face of the pilot are its eyes, and the hole in the ship is its window. Other holes are transparent or a dark line.

## The mothership

`boss.py` follows the instructions of the original's routine at 0x696A to find the code and the colour of each cell. The colour says what a pixel is: dome, window, belt or hull. Cells with the same original and the same paint share a picture.

How a program uses `src/game/bosscells.h`:

- **A number** `n` in the tables is the picture `PIC_BOSS_C000 + n`, 8 x 8 pixels. The pictures are one after the other in the group, 64 bytes each. `BOSS_NONE` is an empty cell, or the pilot's.
- **`boss_cells`** is the ship with no damage: `boss_cells[row - BOSS_ROW][column - BOSS_COLUMN]`. The ship is in rows 4 to 13 and columns 7 to 24.
- **Hull**, colour 0x10: after the first hit, draw `boss_hit[row - BOSS_HULL_ROW][column - BOSS_COLUMN]` on black. After the next hit the cell is black. A cell with colour 0x02 from the start has `BOSS_NONE` there, and is black after its first hit.
- **Notch:** when a hull cell opens and the cell over it still has colour 0x10, draw `BOSS_NOTCH` over that one. Index 0 in it is the hole, and 227 leaves the hull.
- **Belt**, row 9: move the numbers in the row together with the colours. A cell is `BOSS_BELT_WINDOW`, `BOSS_BELT_PLATE1` or `BOSS_BELT_PLATE2`. After the first hit it is `BOSS_BELT_HIT` on black, and then black.
- **Shaft:** the original draws a line of 4 pixels in row 6, from x = 126, which moves up one line every two passes. `BOSS_PULSE` is its index. Draw the cells of columns 15 and 16 again first.
