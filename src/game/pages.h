/* The game's 8K pages and 16K banks. src/spooge.h has those of the start-up, and
 * gfx/pictures.json gives out 48 to 52. What is not in either list is free. */
#ifndef PAGES_H
#define PAGES_H

#define PAGE_STATE      24      /* 24, 25: the state (state.h), at 0x4000 to 0x7FFF during the game */
#define BANK_PLAY       16      /* pages 32, 33: the rules and the flow */
#define BANK_PAINT      17      /* pages 34, 35: the drawing */
/* 48       the original, region `game`
 * 50 to 52 the finished pictures, group `game` */

/* In the state pages, below the colours. */
#define ROM_FONT        0x4000  /* 1K: the ROM's characters, code 0 first */
#define PIC_SPACE       0x4800  /* the record of a picture */
#define NOTES           0x5000  /* 1K: the ring of the sound (sound.asm) */

#endif
