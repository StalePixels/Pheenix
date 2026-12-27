/* Inside bank paint. */
#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>
#include "disk/pics.h"

#define NOTHING 227             /* the transparent index of every picture */

/* The finished pictures are at 0x2000, a page at a time, and the part of Layer 2
 * that is drawn on is at 0x0000. The ROM comes back with rom_back(). */
const uint8_t *pic_at(uint8_t pic, uint8_t cell);       /* 64 bytes: a cell of 8 x 8 */
void rom_back(void);

/* A character as 64 bytes, with `none` where there is no ink. font: the font of the game's own
 * texts, as S and G chose it, or the ROM's. */
#define FONT_GAME 0
#define FONT_ROM 1
void glyph(uint8_t *to, uint8_t code, uint8_t font, uint8_t ramp, uint8_t none);

/* sprites.c */
void sprites_wave(void);        /* the patterns of the wave; nothing moves yet */
void sprites_make(void);
void sprites_show(void);
void sprites_off(void);

#endif
