# Map of the original

`Pheenix.tap` is a 48K Spectrum tape by Megadodo Software. `tools/map/map.json` has the place of every byte in it, `tools/map/check.py` decodes them all to `build/map/`, and `tools/map/dis.py` lists the code to `build/map/code.lst`. Addresses here are those of the running game.

## The tape

| Part | In memory |
|---|---|
| a CODE block without data | |
| a block of 550 bytes, a BASIC loader inside the system variables | 0x5C00 |
| the game, 7890 bytes at offset 633 | 0x5FD4 to 0x7EA5 |
| 2 bytes for the frame counter | 0x5C78 |

The digits in the lines of the loader are false: LIST shows 24576 and 30121. The hidden values are 0x5FD4 and 0x7599, and the Spectrum uses those. The game compares the 2 bytes with a constant at the start, and resets when they are wrong. Nothing is packed. There is no loading screen.

`offset in the file = 633 + address - 0x5FD4`

## Formats

- **Cells.** A picture is a row of character cells of 8 bytes each, left to right, then the next row. It is not in rows of pixels. Only the 3 lines over the ship (0x6014, 0x601D) are 3 bytes wide.
- **Birds.** 32 bytes: three cells side by side, then one for under the middle. Neighbours in memory can share bytes that are 0.
- **Characters.** A code `c` is the 8 bytes at 0x6153 + 8c, codes 0x11 to 0x5A. Letters have their ASCII codes. 0x14 to 0x2F are parts of the mothership, 0x3A to 0x40 the burst of a small bird. On the title S chooses this font and G the font of the ROM (0x3C00 + 8c). The title does not name G.
- **Colours are the state.** The game finds what a thing has hit from the attribute of the cell. 0x46 and 0x07 are the ship, 0x47 a shot, 0x06 the tail of a bird, a bomb of the mothership or a bomb of waves 2 and 3, 0x45 a bomb of the other waves, 0 is empty.

## Flow

Title, then attract game, then title again, until S or G is pressed. Then the question for the controls (K Kempston, A AGF, B keyboard), the help page when it is the keyboard, and the level, 1 to 5. Each game starts with 5 lives at wave 0.

The title draws the name brick by brick from the 81 low bytes at 0x658A, then changes the colour of the middle third 56 times. The attract game starts at wave 0 and level 2, with 5 lives, random keys and no sound. Each life that it loses takes it to the next wave. It ends when no life is left.

Before wave 0 a tune of 46 notes plays (0x6C13: HL and E for the ROM's BEEPER). After each note the screen scrolls down one line and two stars come in at the top, at random columns from 1 to 30. Fire ends it, from the third note on.

| Wave | Birds | Colours, wing and body | Table of starts | Bird bombs |
|---|---|---|---|---|
| 0 | 15 small | 0x06, 0x43 | 0x65FB | picture 3 |
| 1 | 15 small | 0x43, 0x04 | 0x6619 | picture 3 |
| 2 | 8 large | 0x41, 0x41 | 0x6637 | pictures 0 to 2 in turn |
| 3 | 8 large | 0x43, 0x43 | 0x6637 | pictures 0 to 2 in turn |
| 4 | 8 small, and the mothership | 0x06, 0x43 | 0x6647 | picture 3 |

Waves 0 to 3 end when the last bird has burst. Wave 4 ends only when the pilot is hit. Then wave 0 comes again, and the delay of a pass gets 1 shorter when it is 4 or more. A frame that grows from the centre comes before waves 2, 3 and 4.

A lost life starts the wave again with the first N birds of its table, where N is how many were left. In wave 4 the mothership keeps its damage.

## A pass

The main loop is at 0x7DF3. In this order: ship, shots, one bird (0x7616), bombs (0x7B67), bursts (0x79B2), end of wave or life (0x7254), delay (0x6890). In wave 4 the mothership is before the bird.

**No interrupt paces the loop.** A pass takes the time of its work, its sounds, and a delay of 256 turns of a DJNZ times D, with D = 10 - 2 x level at the start of a game. Level 5 has no delay. In passes with an odd phase each burst that is not there takes 200 turns of a DJNZ, so those passes are about 25000 T-states longer than the others. At level 5 a pass with an even phase can take less than 3000.

Code, data and stack are all in the 16K that the screen shares, so the beam holds the CPU up while it draws. On average the delay is then about 4240 T-states times D, and not 3328. `tools/map/cost.py` works out the mean time of any range of the code. `src/play/rules.c` names the ranges of each path.

The phase (0x6695) goes 0, 1, 2, 3 and round, one each pass.

### Random numbers

0x670E reads one byte of the ROM and moves on. It keeps only bits 3 to 5 of the high byte of its address, and starts at 0. So it reads the first 256 bytes of the 48K ROM, again and again, and a new game goes on where the last one stopped. NextZXOS has that ROM in `C:/machines/next/48.rom`. The Next's own ROM 3 has other bytes there. Takers: the stars, the dive of a small bird, the direction of a bird, the bombs of the mothership, and the keys of the attract game.

### The ship

- `x = 8 x (column + 1) - shift`, from the low five bits of 0x66ED and from 0x66A6. It moves 1 pixel a pass, from 5 to 240. It is 16 x 16 at row 22.
- It dies when a cell of the 3 x 2 cells from `column` has a colour that is not 0, 0x46 or 0x07. That check runs after the move and once at the start of each pass.
- It gives its colour to its cells after each move, and makes the cells at both sides empty. At the left it does so with whatever is there, a bomb too. At the right only with its own colours.
- At the start of a life the code runs on into the shots. So the phase has one step before the first pass.
- **Barrier.** One key press starts a count at 255, and it goes down 1 a pass. The barrier is on until the count is 127. Then it is off, and it can start again when the count is 0. The ship moves and cannot fire. It shows walls at both sides and an arc on top, 4 passes light and 4 dark. With a sound at each pass: HL = 0xDE + 4 x (count and 7), DE = 4.
- **Fire** needs a new press. A shot starts in the cell over the middle of the ship, when that cell is empty. Wave 0 has 1 shot at a time, the others 4. A shot is 1 pixel wide and 4 high, moves up 4 pixels a pass, and ends at row 1.
- **Death** takes 32 steps, one in each pass with phase 0. Pieces of three pictures go out in five directions from the ship. The steps of a round have distance 1, 3, 5, 7, then 0, 2, 4, 6, and each step makes the ring outside it black. The colour changes every 4 steps, and in the last 4 steps it is black. The cells of the black pieces are not free for a bird.

### Small birds (waves 0, 1 and 4)

One bird has its turn in a pass, in the order of the table, with dead ones too. A bird that arrives moves only in passes with an odd phase. The others wait with it.

- **Arrive.** It moves left or right one cell at each turn, until the low byte of its address is the one in the table of stops (0x6657, 0x6666, 0x6675). A bird that is not there yet keeps the turn, and the next bird starts when it has arrived. At a side of the screen the direction changes.
- **Attack** begins after 20 turns of the last place in the table.
- **Wait.** At its turn a random number of 0xD5 gives the bird a dive of 60 turns. Otherwise it moves sideways, and all birds share the direction, which changes when one is at a side.
- **Dive.** It chooses a direction with a random number and keeps it for 8 turns: 0 down, 7 right, 6 left, 2 and 4 down towards the ship, 1, 3 and 5 up. At the bottom it stays until it chooses another way. When a cell in its way is not free, it stays and chooses again at its next turn. At the last turn it waits until it is in the middle third.

### Large birds (waves 2 and 3)

- They are eggs first and fly level. A bird turns at a side and is then one stage further: egg, open egg, hatched, bird. The attack begins when the first one is a bird.
- In columns 10, 13, 16 and 19 the bird gives the next two birds a turn in the same pass.
- In the attack they move as a diving bird does, and never wait. At the bottom they come in again at row 1.
- Only the tail can be hit. A shot at a wing ends, with a sound of 24 steps.

### Bombs

At most 6. They move one cell down in passes with phase 0, and start only in the attack. The next bird in the table drops one when it is under the first third, less than 8 columns from the ship, and high enough over it. A bird drops up to 4, one after the other, before the next bird has its turn.

### The mothership

- Codes at 0x6538, 0x696A draws it in rows 4 to 13. The pilot is 2 x 2 cells at row 7, column 15, with two pictures that change every 16 passes.
- The belt in row 9, columns 7 to 24, moves one cell to the right every 4 passes, colours too, and comes in again at the left.
- A shot takes one layer of a cell: hull 0x10, then 0x02, then open. A cell of the belt 0x0F, then 0x01, then 0x40. Each gives 5 points.
- A shot through the open belt that meets the cell under the pilot, colour 0x42, wins the wave.
- It drops up to 3 bombs from under its middle. In passes with phase 0 each free one has a chance of 1 in 16 for column 15 and 1 in 16 for column 16.

## Points

| What | Points |
|---|---|
| a cell of the mothership | 5 |
| a small bird | 25, in the bottom third 80 |
| a large bird | 100 |
| a large bird in the attack | 150 in the top third, 200 in the middle third, 250 in the bottom third |
| the pilot | 4000, and 1000 more for each two birds that are left |

One more life comes when the second digit of the six is 1 for the first time in a game. A high score lasts until the Spectrum is off.

## Bursts

At most 6, one step in passes with an odd phase. A small bird has 10 steps with three pictures of the font, and does not show its points. A large bird has 16: the points stand in the middle, and two half circles go out to the sides, one cell a step. The bird counts as gone at the end of its burst.

## Sounds

All are beeper sounds, and the game stops for them. HL and DE are those of the ROM's BEEPER at 0x03B5: DE + 1 periods of 8 x HL + 236 T-states. The speaker goes on almost at once, so the first period has only its second half. Before each step of the shot and of the small bird the speaker is already on.

| Sound | HL | DE | Steps |
|---|---|---|---|
| shot | 0x52, then + 4 | 1 | 22 |
| barrier | 0xDE + 4 x (count and 7) | 4 | 1 a pass |
| small bird hit | 0x64, then + 8, with a click of a growing length before each | 1 | 18 |
| wing hit | 0x122, then + 3 | 1 | 24 |
| large bird bursts | 0xF2 + 8 x step, then + 2 | 2 | 3 at each step of the burst |
| ship dies | one pulse of about 800 T-states | | every other step |
| the pilot is hit | 64 x (n and 15), then + 20 | 2 | 7, for n from 11 down to 1, 16 times |

## Controls

| | Left | Right | Fire | Barrier |
|---|---|---|---|---|
| keyboard | CAPS SHIFT | Z | SPACE | ENTER |
| AGF | 5 | 8 | 0 | 6 |
| Kempston | left | right | fire | down |

## Faults that a player can see

- A hit on the pilot while the ship explodes does not count. The life that is lost clears it, and the wave starts again.
- Large birds that fly level pass through each other and through bursts, and rub out what is under them.
- A bomb of the mothership rubs out the picture of the hull where it passes, and leaves the plain colour.
- When a bird or a burst takes the colour of a shot's cell, the shot looks at the byte that holds its bit, and not at a cell. In wave 4 that can give 5 points.
- Points are for the third of the screen where the burst is, so the same dive can give different points one row apart.
