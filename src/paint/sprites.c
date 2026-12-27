/* Everything that moves, on hardware sprites.
 *
 * The original moves a bird by a cell at each of its turns, a bomb by a cell
 * every fourth pass. Here such a thing slides to its new cell in the time
 * between its last two moves. The patterns of a wave are all in pattern RAM
 * from its start, so nothing loads during play. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "play/rules.h"
#include "game/machine.h"
#include "game/ramps.h"
#include "draw.h"

/* --- patterns --------------------------------------------------------------*/

#define PAT_BIRD    0           /* two for each picture: cells 1, 2 and the tail, then cell 3 */
#define PAT_SHIP    10
#define PAT_BOMB    11          /* 4 */
#define PAT_LEFT    15
#define PAT_RIGHT   16
#define PAT_PIECE   17          /* 3 */
#define PAT_SMALL   20          /* 3 of two */
#define PAT_POINTS  26          /* 100, 150, 200, 250: two each */
#define PAT_SHOT    34
#define PAT_BARRIER 35          /* two, from 8 pixels before the ship */

static uint8_t pattern[256];

static void pattern_clear(void)
{
    memset(pattern, NOTHING, 256);
}

/* A cell of 8 x 8 into quarter `at` of the pattern: 0, 1 above, 2, 3 below. */
static void quarter(uint8_t at, const uint8_t *from)
{
    uint8_t *to = pattern + (at & 1 ? 8 : 0) + (at & 2 ? 128 : 0), n;

    for (n = 8; n; --n) {
        memcpy(to, from, 8);
        to += 16;
        from += 8;
    }
}

static void pattern_send(uint8_t n)
{
    sp_spr_8bpp_pattern_upload(n, 1, pattern);
}

/* Three cells side by side, and one under the middle when tail is not 0. */
static void wide(uint8_t n, uint8_t pic, uint8_t first, uint8_t tail)
{
    pattern_clear();
    quarter(0, pic_at(pic, first));
    quarter(1, pic_at(pic, first + 1));
    if (tail)
        quarter(3, pic_at(pic, tail));
    pattern_send(n);
    pattern_clear();
    quarter(0, pic_at(pic, first + 2));
    pattern_send(n + 1);
}

static void square(uint8_t n, uint8_t pic)
{
    uint8_t k;

    pattern_clear();
    for (k = 0; k != 4; ++k)
        quarter(k, pic_at(pic, k));
    pattern_send(n);
}

static void single(uint8_t n, uint8_t pic)
{
    pattern_clear();
    quarter(0, pic_at(pic, 0));
    pattern_send(n);
}

/* The light barrier: a wall at each side, and what the original's lit top has
 * more than its dark one. It is 24 wide, from 8 before the ship. */
static void barrier(void)
{
    uint8_t part, y, x, b;

    for (part = 0; part != 2; ++part) {
        pattern_clear();
        for (y = 2; y != 16; ++y)
            pattern[(uint8_t)(y << 4) + 7] = SPRITE_BARRIER_LIGHT;
        for (y = 0; y != 3; ++y)
            for (b = 0; b != 2; ++b) {
                uint8_t c = 3 * y + b + 2 * part, bits;
                if (part && b)
                    break;
                bits = M(0x601D + c) & ~M(0x6014 + c);
                for (x = 0; x != 8; ++x, bits <<= 1)
                    if (bits & 0x80)
                        pattern[(uint8_t)(y << 4) + (uint8_t)(b << 3) + x] = SPRITE_BARRIER_LIGHT;
            }
        pattern_send(PAT_BARRIER + part);
    }
}

/* 100, 150, 200, 250 */
static const uint8_t digits[4] = { '1', '1', '2', '2' };

static void points(void)
{
    uint8_t n, k;
    static uint8_t cell[64];

    for (n = 0; n != 4; ++n)
        for (k = 0; k != 3; ++k) {
            if (k != 1)
                pattern_clear();
            glyph(cell, k == 0 ? digits[n] : k == 1 && n & 1 ? '5' : '0', FONT_GAME, SPRITE_RAMP_CYAN, NOTHING);
            quarter(k & 1, cell);
            if (k)
                pattern_send(PAT_POINTS + 2 * n + (k >> 1));
        }
}

/* --- things that slide -----------------------------------------------------*/

typedef struct {
    int16_t x, y;               /* in 1/16 of a pixel */
    int16_t dx, dy;             /* a frame */
    uint8_t n;                  /* frames to go */
    uint8_t to_x, to_y;
    uint8_t on;
} slide_t;

#define SLIDE_BIRDS 0
#define SLIDE_BOMBS 15
#define SLIDE_BOSS  21
#define SLIDES      24
static slide_t slides[SLIDES];
static uint16_t slide_was[SLIDES];      /* the cell that it goes to */

/* A thing is at another cell: go there in n frames. A jump shows as one. */
static void slide_to(uint8_t i, uint16_t cell, uint8_t n)
{
    slide_t *s = slides + i;
    int16_t dx, dy;

    slide_was[i] = cell;
    s->to_x = (uint8_t)cell << 3;
    s->to_y = (uint8_t)(cell >> 5) << 3;
    if (s->on && n > 1) {
        if (n > 16)
            n = 16;
        dx = (int16_t)((uint16_t)s->to_x << 4) - s->x;
        dy = (int16_t)((uint16_t)s->to_y << 4) - s->y;
        if (dx < 24 * 16 && dx > -24 * 16 && dy < 24 * 16 && dy > -24 * 16) {
            s->n = n;
            s->dx = dx / (int8_t)n;
            s->dy = dy / (int8_t)n;
            return;
        }
    }
    s->on = 1;
    s->n = 1;
}

/* One frame further. */
static void slide(slide_t *s)
{
    if (!s->n)
        return;
    if (!--s->n) {
        s->x = (int16_t)((uint16_t)s->to_x << 4);
        s->y = (int16_t)((uint16_t)s->to_y << 4);
    } else {
        s->x += s->dx;
        s->y += s->dy;
    }
}

/* --- the list of a frame ---------------------------------------------------*/

#define SPRITES 96
static uint8_t list[SPRITES * 4];
static uint8_t *list_at;
static uint8_t listed, listed_was;

/* x and y are of the picture's own 256 x 192. */
static void put(int16_t x, uint8_t y, uint8_t n)
{
    uint8_t *p = list_at;

    if (listed == SPRITES)
        return;
    ++listed;
    x += 32;
    *p++ = (uint8_t)x;
    *p++ = y + 32;
    *p++ = (uint8_t)(x >> 8) & 1;
    *p++ = 0x80 | n;
    list_at = p;
}

static uint8_t burst_points[6];

static void put_ship(void)
{
    uint8_t n, k, r, x, y;

    if (!dead) {
        x = (uint8_t)(((ship_low & 0x1F) + 1) << 3) - shift;
        if (shield && shield_time & 4) {
            put(x - 8, 176, PAT_BARRIER);
            put(x + 8, 176, PAT_BARRIER + 1);
        }
        put(x, 176, PAT_SHIP);
        return;
    }
    x = (ship_low & 0x1F) + 1;
    for (r = 0; r != 8; ++r)
        for (k = 0; k != 5; ++k) {
            n = rings[r][k];
            if (!n)
                continue;
            y = 23;
            if (k == 2)
                y -= r;
            else if (k > 2)
                y -= r - 2;
            n += PAT_PIECE - 1;
            if (k == 0)
                put((uint8_t)(x - r) << 3, y << 3, n);
            else if (k == 1)
                put((uint8_t)(x + r) << 3, y << 3, n);
            else if (k == 2)
                put((uint16_t)x << 3, y << 3, n);
            else if (k == 3)
                put((uint8_t)(x - r + 2) << 3, y << 3, n);
            else
                put((uint8_t)(x + r - 2) << 3, y << 3, n);
        }
}

static void put_shots(void)
{
    uint8_t n = shot_count, bit, x, h, y;
    uint16_t p = SHOTS;

    do {
        h = M(p + 1);
        if (h) {
            x = (M(p) & 0x1F) << 3;
            for (bit = M(SHOT_BITS + n); !(bit & 0x80); bit <<= 1)
                ++x;
            y = ((h & 0x18) | (M(p) >> 5)) << 3;
            put(x, y + (h & 4) + between, PAT_SHOT);
        }
        p += 2;
    } while (--n);
}

static uint16_t bird_cell(uint8_t i)
{
    uint8_t h = M(BIRDS + 1 + 2 * i);

    return (uint16_t)((h & 0x18) >> 3) << 8 | M(BIRDS + 2 * i);
}

static void put_birds(void)
{
    uint8_t i, look, x;
    uint16_t cell;
    slide_t *s = slides;

    for (i = 0; i != 15; ++i, ++s) {
        look = looks[i];
        if (!M(BIRDS + 1 + 2 * i) || look == LOOK_NONE) {
            s->on = 0;
            continue;
        }
        cell = bird_cell(i);
        if (!s->on || cell != slide_was[i])
            slide_to(i, cell, bird_gap[i]);
        slide(s);
        look <<= 1;
        x = (uint8_t)(s->x >> 4);
        put(x, (uint8_t)(s->y >> 4), PAT_BIRD + look);
        put((int16_t)x + 16, (uint8_t)(s->y >> 4), PAT_BIRD + 1 + look);
    }
}

/* Bombs: n of them, `size` bytes each, cell address first. */
static void put_bombs(uint8_t i, uint16_t p, uint8_t n, uint8_t size)
{
    slide_t *s = slides + i;
    uint16_t cell;

    for (; n; --n, ++i, ++s, p += size) {
        if (!M(p + 1)) {
            s->on = 0;
            continue;
        }
        cell = M16(p) & 0x3FF;
        if (!s->on || cell != slide_was[i])
            slide_to(i, cell, bomb_gap);
        slide(s);
        put((uint8_t)(s->x >> 4), (uint8_t)(s->y >> 4), size == 3 ? PAT_BOMB + (M(p + 2) >> 3) : PAT_BOMB + i - SLIDE_BOSS);
    }
}

static void put_bursts(void)
{
    uint8_t i, step, column, y, n, x;
    uint16_t p = BURSTS, at;

    for (i = 0; i != 6; ++i, p += 3) {
        step = M(p);
        if (!step) {
            burst_points[i] = 0;
            continue;
        }
        if (step > 1)
            --step;
        at = M16(p + 1);
        column = (uint8_t)at & 0x1F;
        x = column << 3;
        y = (uint8_t)((at - CELLS) >> 5) << 3;
        if (!(wave & 2)) {
            n = PAT_SMALL + (step < 4 ? 0 : step < 7 ? 2 : 4);
        } else {
            /* the half circles go on for half a cell in the pass between two steps */
            uint8_t more = phase & 1 ? 0 : 4;
            if (step < 16) {
                if (step <= column)
                    put((int16_t)(uint8_t)((column - step) << 3) - more, y, PAT_LEFT);
                if (column + 1 + step < 0x1F)
                    put((int16_t)(uint8_t)((column + 1 + step) << 3) + more, y, PAT_RIGHT);
            }
            if (step < 2)
                continue;
            if (!burst_points[i])
                burst_points[i] = PAT_POINTS + (!attack ? 0 : (at >> 8) < 0x59 ? 2 : (at >> 8) == 0x59 ? 4 : 6);
            n = burst_points[i];
        }
        if (y >= 176)
            continue;
        put(x, y, n);
        put((int16_t)x + 16, y, n + 1);
    }
}

void sprites_make(void)
{
    listed = 0;
    list_at = list;
    put_ship();
    put_shots();
    put_bombs(SLIDE_BOMBS, BOMBS, 6, 3);
    if (wave == 4)
        put_bombs(SLIDE_BOSS, BOSS_BOMBS + 2, 3, 2);
    put_bursts();
    put_birds();
}

void sprites_show(void)
{
    const uint8_t *p = list;
    uint8_t n;

    z80_outp(0x303B, 0);
    for (n = listed; n; --n) {
        IO_57 = *p++;
        IO_57 = *p++;
        IO_57 = *p++;
        IO_57 = *p++;
    }
    for (n = listed; n < listed_was; ++n) {
        IO_57 = 0;
        IO_57 = 0;
        IO_57 = 0;
        IO_57 = 0;
    }
    listed_was = listed;
}

void sprites_off(void)
{
    sp_spr_hide_all(0, 0);
    listed = listed_was = 0;
}

/* --- a wave ----------------------------------------------------------------*/

void sprites_wave(void)
{
    static const uint8_t large[2][5] = {
        { PIC_BIRD2_LARGE1, PIC_BIRD2_LARGE2, PIC_BIRD2_EGG1, PIC_BIRD2_EGG2, PIC_BIRD2_HATCH },
        { PIC_BIRD3_LARGE1, PIC_BIRD3_LARGE2, PIC_BIRD3_EGG1, PIC_BIRD3_EGG2, PIC_BIRD3_HATCH }
    };
    uint8_t n;

    if (wave & 2) {
        for (n = 0; n != 5; ++n)
            wide(PAT_BIRD + 2 * n, large[wave - 2][n], 0, 3);
    } else {
        wide(PAT_BIRD, wave == 1 ? PIC_BIRD1_SMALL1 : PIC_BIRD_SMALL1, 0, 3);
        wide(PAT_BIRD + 2, wave == 1 ? PIC_BIRD1_SMALL2 : PIC_BIRD_SMALL2, 0, 3);
    }
    square(PAT_SHIP, PIC_SHIP_SHIP);
    for (n = 0; n != 4; ++n)
        single(PAT_BOMB + n, PIC_BOMB_B0 + n);
    square(PAT_LEFT, PIC_BURST_LEFT);
    square(PAT_RIGHT, PIC_BURST_RIGHT);
    for (n = 0; n != 3; ++n)
        single(PAT_PIECE + n, PIC_BURST_SHIP0 + n);
    /* the first picture of a small burst is one cell, in the middle */
    pattern_clear();
    quarter(1, pic_at(PIC_BURST_SMALL, 0));
    pattern_send(PAT_SMALL);
    pattern_clear();
    pattern_send(PAT_SMALL + 1);
    wide(PAT_SMALL + 2, PIC_BURST_SMALL, 1, 0);
    wide(PAT_SMALL + 4, PIC_BURST_SMALL, 4, 0);
    points();
    pattern_clear();
    for (n = 0; n != 4; ++n)
        pattern[(uint8_t)(n << 4)] = SPRITE_SHOT;
    pattern_send(PAT_SHOT);
    barrier();
    for (n = 0; n != SLIDES; ++n)
        slides[n].on = 0;
    for (n = 0; n != 6; ++n)
        burst_points[n] = 0;
}
