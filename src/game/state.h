/* The state of the game, in the original's form and at the original's addresses.
 *
 * Two 8K pages stay at 0x4000 to 0x7FFF. They have the colours of the 24 x 32
 * cells at 0x5800, and at 0x5FD4 a copy of what the tape loads there. So a
 * table, a text or a variable is where docs/map.md says, and a run beside the
 * original compares byte for byte. Nothing runs the code that is in that copy.
 *
 * test/rules compiles this for a computer, with HOST and an array for the RAM.
 */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>
#include <string.h>

#ifdef HOST
extern uint8_t ram[65536];
#define M(a) (ram[(uint16_t)(a)])
#else
#define M(a) (*(uint8_t *)(a))
#endif
#define M16(a) ((uint16_t)(M(a) | (uint16_t)M((a) + 1) << 8))
#define PUT16(a, v) (M(a) = (uint8_t)(v), M((a) + 1) = (uint8_t)((v) >> 8))

/* n bytes from an address. This is not a loop over M(at): zsdcc counts such a
 * loop down to 0 and then takes the counter for the address. */
#define FILL(at, v, n) (memset(&M(at), v, n))

#define CELLS       0x5800      /* a colour for each cell */
#define CELLS_LAST  0x5AFF

/* Texts and tables of the original. */
#define TXT_PRESENTS 0x642B
#define TXT_NAME    0x6435
#define TXT_MAKER   0x6433
#define TXT_AUTHOR  0x644B
#define TXT_START   0x645E
#define TXT_OVER    0x646E
#define TXT_HELP    0x6476
#define TXT_LEVEL   0x64BF
#define TXT_KEYS    0x64D1
#define SCORE       0x6514      /* six digits, and a byte before them */
#define TXT_HIGH    0x651A      /* HIGH, then the high score at 0x651F */
#define HIGH        0x651F
#define TXT_PANEL_L 0x6525
#define LEVEL       0x6527      /* a digit */
#define POINTS      0x6528      /* seven digits, what the next addition adds */
#define TXT_BURST   0x652F      /* three pictures of three characters */
#define BOSS_CODES  0x6538
#define BRICKS      0x658A
#define TUNE        0x6C13

/* Variables. */
#define rnd_at      M16(0x65DB)
#define BIRDS       0x65DD      /* 15 screen addresses; bit 15 is the picture, or the way of an egg */
#define body        M(0x667D)
#define wing        M(0x667E)
#define left_over   M(0x667F)   /* birds that are left */
#define FLAGS       0x6680      /* a byte for each bird: the stage of an egg, or the way and its turns */
#define turn        M(0x668F)
#define attack      M(0x6691)
#define extra       M(0x6692)
#define shield      M(0x6693)
#define shield_time M(0x6694)
#define phase       M(0x6695)
#define fire_was    M(0x6696)
#define SHOTS       0x6697      /* 4 screen addresses */
#define SHOT_BITS   0x669E      /* from the byte after it, the last shot first */
#define piece_pic   M(0x66A3)
#define dead        M(0x66A4)   /* 1 dies, 2 is dead */
#define dead_time   M(0x66A5)
#define shift       M(0x66A6)
#define BOMBS       0x66A7      /* 6 of cell address and picture */
#define bomb_bird   M(0x66B9)
#define bomb_count  M(0x66BA)
#define bomb_pic    M(0x66BB)
#define BOSS_BOMBS  0x66BA      /* 3 cell addresses, from the second one after it */
#define waited      M(0x66C2)
#define way_right   M(0x66C3)
#define DIVES       0x66C4      /* a byte for each bird */
#define boss_hit_   M(0x66D3)
#define boss_time   M(0x66D4)
#define BURSTS      0x66D5      /* 6 of step and cell address */
#define ship_at     M16(0x66ED)
#define ship_low    M(0x66ED)
#define more_life   M(0x66EF)
#define lives       M(0x66F0)
#define wave        M(0x66F1)
#define start_key   M(0x66F2)
#define attract     M(0x66F3)
#define attract_key M(0x66F4)
#define over        M(0x66F5)
#define controls    M(0x66F6)   /* 0 keyboard, 1 AGF, 2 Kempston */
#define font_at     M16(0x6771) /* 0x6153 or 0x3C00, where character 0 is */
#define delay       M(0x6898)
#define shot_count  M(0x703F)

#endif
