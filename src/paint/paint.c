/* Layer 2: the texts, the panel, the mothership, the stars and the title.
 *
 * The drawing reads the state and never changes it, but for the notes in `show`
 * and `hits`, which it takes away when it has done them. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "layer2/layer2.h"
#include "palette/palette.h"
#include "spooge.h"
#include "play/rules.h"
#include "play/flow.h"
#include "game/bosscells.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/paint.h"
#include "game/ramps.h"
#include "draw.h"

#define SCREEN_PAGE SPO_PAGE_L2
#define CYCLE 240               /* 8 indexes of the title's bricks */
#define RINGS_INDEX 16          /* the screen after the last hit: two for each ring, in palette 1 */

static uint8_t palette[512];    /* `common`, read back from the hardware */

/* The ramp of each colour of the Spectrum. */
static const uint8_t ramps[8] = { 0, RAMP_BLUE, RAMP_RED, RAMP_MAGENTA, RAMP_GREEN, RAMP_CYAN, RAMP_YELLOW, RAMP_WHITE };

/* --- cells -----------------------------------------------------------------*/

void rom_back(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

const uint8_t *pic_at(uint8_t pic, uint8_t cell)
{
    static uint8_t last = 255;
    static pic_t p;
    uint16_t at;

    if (pic != last) {
        pic_t *q = (pic_t *)PIC_SPACE;

        pic_get(pic, q);
        p = *q;
        last = pic;
    }
    at = p.off + ((uint16_t)cell << 6);
    ZXN_WRITE_MMU1(p.page + (uint8_t)(at >> 13));
    return (const uint8_t *)(0x2000 + (at & 0x1FFF));
}

/* The place of a cell in Layer 2, at 0x0000. */
static uint8_t *cell_at(uint8_t row, uint8_t column)
{
    ZXN_WRITE_MMU0(SCREEN_PAGE + (row >> 2));
    return (uint8_t *)((uint16_t)(row & 3) << 11 | (uint8_t)(column << 3));
}

/* 8 x 8 bytes to Layer 2; those that are NOTHING stay as they are. */
static void cell_put(uint8_t *to, const uint8_t *from) __naked __z88dk_callee
{
    (void)to;
    (void)from;
__asm
    pop bc
    pop de                      ; de = to
    pop hl                      ; hl = from
    push bc
    ld a,#227
    ld b,#8
cell_put_row:
    push bc
    ld bc,#8
    defb 0xED,0xB4              ; ldirx
    ld bc,#248
    ex de,hl
    add hl,bc
    ex de,hl
    pop bc
    djnz cell_put_row
    ret
__endasm;
}

static void cell_clear(uint8_t *to)
{
    uint8_t n;

    for (n = 8; n; --n, to += 256)
        memset(to, 0, 8);
}

static void cell_pic(uint8_t row, uint8_t column, uint8_t pic, uint8_t n)
{
    uint8_t *to = cell_at(row, column);
    const uint8_t *from = pic_at(pic, n);

    cell_clear(to);
    cell_put(to, from);
}

void glyph(uint8_t *to, uint8_t code, uint8_t font, uint8_t ramp, uint8_t none)
{
    uint8_t y, x, bits;

    if (font == FONT_GAME && font_at == 0x6153 && code >= 0x11 && code < 0x5B) {
        const uint8_t *from = pic_at(PIC_FONT_CHARS, code - 0x11);
        for (y = 8; y; --y, ++ramp)
            for (x = 8; x; --x)
                *to++ = *from++ != NOTHING ? ramp : none;
    } else {
        const uint8_t *from = (const uint8_t *)ROM_FONT + ((uint16_t)code << 3);
        if (font == FONT_GAME && font_at == 0x6153)
            from = &M(0x6153 + ((uint16_t)code << 3));
        for (y = 8; y; --y, ++ramp)
            for (x = 8, bits = *from++; x; --x, bits <<= 1)
                *to++ = bits & 0x80 ? ramp : none;
    }
}

static uint8_t letter[64];

static void text(uint8_t row, uint8_t column, uint16_t at, uint8_t n, uint8_t colour, uint8_t font)
{
    uint8_t ramp = ramps[colour & 7];

    do {
        glyph(letter, M(at), font, ramp, 0);
        cell_put(cell_at(row, column), letter);
        ++at;
        ++column;
    } while (--n);
}

static void colour_set(uint8_t select, uint8_t index, const uint8_t *from, uint8_t n)
{
    do {
        sp_pal_9bit_set(select, index, *(const uint16_t *)from);
        from += 2;
        ++index;
    } while (--n);
}

/* --- the panel -------------------------------------------------------------*/

static void score(void)
{
    uint8_t n, column = 8;

    text(0, 0, SCORE, 6, 7, FONT_GAME);
    for (n = 1; n != 6; ++n, column += 2)
        if (n < lives)
            cell_pic(0, column, PIC_SHIP_LIFE, 0);
        else
            cell_clear(cell_at(0, column));
}

static void panel(void)
{
    score();
    text(0, 18, TXT_HIGH, 11, 6, FONT_GAME);
    text(0, 29, TXT_PANEL_L, 3, 4, FONT_GAME);
}

/* --- the mothership --------------------------------------------------------*/

/* The belt before its first move, twice side by side. It turns as a whole, so a
 * move is only another start in it. */
#define BELT_WIDTH 144
static uint8_t belt[8][2 * BELT_WIDTH];
static uint8_t belt_time, pilot_was;

static void boss_pic(uint8_t row, uint8_t column, uint8_t n)
{
    if (n == BOSS_NONE)
        cell_clear(cell_at(row, column));
    else
        cell_pic(row, column, PIC_BOSS_C000 + n, 0);
}

/* A cell of the belt that is now in this column, from its colour. */
static void belt_cell(uint8_t column)
{
    uint8_t n = column - BOSS_COLUMN + BOSS_COLUMNS - belt_turns, c, x, *to;
    const uint8_t *from = 0;

    if (n >= BOSS_COLUMNS)
        n -= BOSS_COLUMNS;
    c = M(CELLS + BOSS_BELT_ROW * 32 + column) & 0x4F;
    if (c == 0x0F)
        from = pic_at(PIC_BOSS_C000 + boss_cells[BOSS_BELT_ROW - BOSS_ROW][n], 0);
    else if (c == 0x01)
        /* WORKAROUND(z88dk const-sum-overflow-warning): plain form is without the cast */
        from = pic_at((uint8_t)(PIC_BOSS_C000 + BOSS_BELT_HIT), 0);
    to = belt[0] + (uint8_t)(n << 3);
    for (n = 8; n; --n) {
        for (x = 8; x; --x, ++to) {
            c = from ? *from++ : 0;
            /* transparent is the dark behind the belt */
            if (c == NOTHING)
                c = 0;
            to[0] = c;
            to[BELT_WIDTH] = c;
        }
        to += 2 * BELT_WIDTH - 8;
    }
}

/* 0 to 8 pixels to the left of where its cells are. */
static void belt_put(uint8_t off)
{
    uint8_t y, *to = cell_at(BOSS_BELT_ROW, BOSS_COLUMN);
    const uint8_t *from = belt[0] + off + (belt_turns ? (uint8_t)(BOSS_COLUMNS - belt_turns) << 3 : 0);

    for (y = 8; y; --y, to += 256, from += 2 * BELT_WIDTH)
        memcpy(to, from, BELT_WIDTH);
}

static void boss_all(void)
{
    uint8_t r, c;

    for (r = 0; r != BOSS_ROWS; ++r)
        if (r != BOSS_BELT_ROW - BOSS_ROW)
            for (c = 0; c != BOSS_COLUMNS; ++c)
                if (boss_cells[r][c] != BOSS_NONE)
                    boss_pic(BOSS_ROW + r, BOSS_COLUMN + c, boss_cells[r][c]);
    belt_time = 255;
    pilot_was = 255;
    for (c = BOSS_COLUMN; c != BOSS_COLUMN + BOSS_COLUMNS; ++c)
        belt_cell(c);
    belt_put(0);
}

/* A shot has changed this cell. */
static void boss_cell(uint16_t at)
{
    uint8_t row = (uint8_t)((at - CELLS) >> 5), column = (uint8_t)at & 0x1F, colour = M(at);

    if (row == BOSS_BELT_ROW) {
        /* it can have moved on since */
        for (column = BOSS_COLUMN; column != BOSS_COLUMN + BOSS_COLUMNS; ++column)
            belt_cell(column);
        belt_time = 255;
        return;
    }
    if (row < BOSS_HULL_ROW || row > BOSS_HULL_ROW + 3)
        return;
    if (colour == 0x02) {
        boss_pic(row, column, boss_hit[row - BOSS_HULL_ROW][column - BOSS_COLUMN]);
    } else {
        cell_clear(cell_at(row, column));
        if (M(at - 32) == 0x10)
            /* WORKAROUND(z88dk const-sum-overflow-warning): plain form is without the cast */
            cell_put(cell_at(row - 1, column), pic_at((uint8_t)(PIC_BOSS_C000 + BOSS_NOTCH), 0));
    }
}

/* What moves in it: the belt, the pilot, and the light in the shaft. */
static void boss_moves(void)
{
    uint8_t t = boss_time - 1, c, n;

    if (!boss_time)
        return;
    if (belt_time != t) {
        belt_time = t;
        belt_put(8 - ((t & 3) << 1));
    }
    n = t & 16;
    if (n != pilot_was) {
        pilot_was = n;
        for (c = 0; c != 4; ++c)
            cell_pic(7 + (c >> 1), 15 + (c & 1), n ? PIC_BOSS_PILOT2 : PIC_BOSS_PILOT1, c);
    }
    cell_pic(6, 15, PIC_BOSS_C000 + boss_cells[2][8], 0);
    cell_pic(6, 16, PIC_BOSS_C000 + boss_cells[2][9], 0);
    memset(cell_at(6, 0) + ((uint16_t)(7 - ((t >> 1) & 7)) << 8) + 126, BOSS_PULSE, 4);
}

/* --- the screens -----------------------------------------------------------*/

static uint8_t bricks_colour;

static void empty(void)
{
    sprites_off();
    sp_l2_256_clear(0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 0);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0);
    show = 0;
    hits = 0;
}

static void title_screen(void)
{
    uint8_t n;

    for (n = 0; n != 4; ++n)
        cell_pic(2 + (n >> 1), 15 + (n & 1), PIC_TITLE_BIRD, n);
    text(5, 7, TXT_NAME, 9, 5, FONT_GAME);
    text(5, 17, TXT_NAME + 9, 8, 5, FONT_GAME);
    text(7, 12, TXT_PRESENTS, 8, 3, FONT_ROM);
    text(17, 3, TXT_MAKER, 24, 2, FONT_ROM);
    text(19, 6, TXT_AUTHOR, 19, 4, FONT_ROM);
    text(23, 7, TXT_START, 16, 7, FONT_ROM);
    colour_set(RPC_SELECT_LAYER_2_PALETTE_0, CYCLE, palette + 2 * RAMP_YELLOW, 8);
}

/* A brick has the indexes of the ramp for yellow. Here they are CYCLE and up. */
static void brick(uint8_t n)
{
    uint8_t k, at = M(BRICKS + n);
    const uint8_t *from = pic_at(PIC_TITLE_BRICK, 0);

    for (k = 0; k != 64; ++k)
        letter[k] = from[k] + (CYCLE - RAMP_YELLOW);
    cell_put(cell_at(8 + (at >> 5), at & 0x1F), letter);
}

static void keys_screen(void)
{
    text(6, 4, TXT_KEYS, 23, 6, FONT_GAME);
    text(10, 7, TXT_KEYS + 23, 18, 3, FONT_ROM);
    text(12, 7, TXT_KEYS + 41, 13, 3, FONT_ROM);
    text(14, 7, TXT_KEYS + 54, 12, 3, FONT_ROM);
}

static void help_screen(void)
{
    text(5, 9, TXT_HELP, 12, 6, FONT_GAME);
    text(8, 7, TXT_HELP + 12, 20, 3, FONT_GAME);
    text(10, 7, TXT_HELP + 32, 11, 3, FONT_GAME);
    text(12, 7, TXT_HELP + 43, 15, 3, FONT_GAME);
    text(14, 7, TXT_HELP + 58, 15, 3, FONT_GAME);
}

/* The frame before a wave: a ring of the ROM's asterisks, in the colour of
 * the wave, or black. */
static void ring(uint8_t n)
{
    uint8_t off = n & 128, left, right, top, bottom, x, colour;

    n &= 127;
    left = top = 11 - n;
    right = 20 + n;
    bottom = 12 + n;
    colour = wave == 4 ? 3 : wave + 3;
    glyph(letter, '*', FONT_ROM, off ? 0 : ramps[colour & 7], 0);
    if (off)
        memset(letter, 0, 64);
    for (x = left; x <= right; ++x) {
        cell_put(cell_at(top, x), letter);
        cell_put(cell_at(bottom, x), letter);
    }
    for (x = top + 1; x < bottom; ++x) {
        cell_put(cell_at(x, left), letter);
        cell_put(cell_at(x, right), letter);
    }
}

/* --- the stars of the tune -------------------------------------------------*/

static uint16_t star_step, star_part;   /* pixels a frame, in 1/256, and what is over */
static uint8_t star_lines;              /* lines of this row to come */
static uint8_t star_top;                /* the line of Layer 2 that is at the top */

/* The screen goes down a line, and the next line of the two stars comes in. */
static void star_line(void)
{
    uint8_t k, *to, bits;

    --star_lines;
    star_top = star_top ? star_top - 1 : 191;
    ZXN_WRITE_MMU0(SCREEN_PAGE + (star_top >> 5));
    to = (uint8_t *)((uint16_t)(star_top & 31) << 8);
    memset(to, 0, 256);
    memcpy(to + (uint8_t)(star_at[0] << 3), pic_at(PIC_TITLE_STAR, 0) + (uint8_t)(star_lines << 3), 8);
    /* the second star is a character that the mothership has too, where it has
     * another picture */
    bits = M(0x624B + star_lines);
    for (k = star_at[1] << 3; bits; ++k, bits <<= 1)
        if (bits & 0x80)
            to[k] = RAMP_WHITE + star_lines;
    for (k = 0; ++k; )
        if (to[k] == NOTHING)
            to[k] = 0;
}

static void stars_make(void)
{
    star_part += star_step;
    while (star_lines && star_part >= 256) {
        star_part -= 256;
        star_line();
    }
}

static void stars_new(uint16_t n)
{
    static uint8_t next[2];
    uint8_t a = star_at[0], b = star_at[1];

    if (star_step) {
        /* the end of the row before this one */
        star_at[0] = next[0];
        star_at[1] = next[1];
        while (star_lines)
            star_line();
        star_at[0] = a;
        star_at[1] = b;
    } else {
        star_top = 0;
    }
    next[0] = a;
    next[1] = b;
    star_lines = 8;
    star_part = 0;
    /* a frame is 138 times 512 T-states at 50 Hz, 118 at 60 Hz */
    star_step = (uint16_t)((uint32_t)8 * 256 * (sixty ? 118 : 138) / n);
}

/* --- after the last hit ----------------------------------------------------*/

static void pilot_screen(void)
{
    uint8_t n, row, column, ring_, y, x, bits;
    static uint8_t cells[11][64];

    for (n = 0; n != 11; ++n)
        for (y = 0; y != 8; ++y)
            for (x = 0, bits = M(0x61DB + y); x != 8; ++x, bits <<= 1)
                cells[n][(uint8_t)(y << 3) + x] = RINGS_INDEX + 2 * n + (bits & 0x80 ? 0 : 1);
    /* palette 1 is `common` with a pair of colours for each ring, black now */
    for (n = 0; ; ) {
        sp_pal_9bit_set(RPC_SELECT_LAYER_2_PALETTE_1, n, (uint8_t)(n - RINGS_INDEX) < 22 ? 0 : *(uint16_t *)(palette + 2 * (uint16_t)n));
        if (!++n)
            break;
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_ENABLE_LAYER_2_PALETTE_1);
    for (row = 0; row != 24; ++row)
        for (column = 0; column != 32; ++column) {
            /* the ring of a cell: how far it is outside columns 11 to 20 and rows 11, 12 */
            ring_ = column < 11 ? 11 - column : column > 20 ? column - 20 : 0;
            y = row < 11 ? 11 - row : row > 12 ? row - 12 : 0;
            if (y > ring_)
                ring_ = y;
            if (ring_)
                cell_put(cell_at(row, column), cells[ring_ - 1]);
        }
    /* the points stand across two rows */
    for (n = 0; n != 4; ++n) {
        glyph(letter, M(0x652B + n), FONT_GAME, RAMP_CYAN, 0);
        for (y = 0; y != 8; ++y)
            memcpy(cell_at(y < 4 ? 11 : 12, 14 + n) + ((uint16_t)((y + 4) & 7) << 8), letter + (uint8_t)(y << 3), 8);
    }
}

static uint16_t spectrum_colour(uint8_t c)
{
    return (c & 2 ? 6 << 5 : 0) | (c & 4 ? 6 << 2 : 0) | (c & 1 ? 3 : 0);
}

static void pilot_colours(uint16_t n)
{
    uint8_t last = (uint8_t)(n >> 8), c = (uint8_t)n, k;

    for (k = 0; k <= last; ++k, ++c) {
        sp_pal_9bit_set(RPC_SELECT_LAYER_2_PALETTE_1, RINGS_INDEX + 2 * k, spectrum_colour(c & 7));
        sp_pal_9bit_set(RPC_SELECT_LAYER_2_PALETTE_1, RINGS_INDEX + 1 + 2 * k, spectrum_colour((c >> 3) & 7));
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_ENABLE_LAYER_2_PALETTE_1);
}

/* --- a frame of play -------------------------------------------------------*/

static uint8_t demo_was;

static void screen_show(void)
{
    uint8_t n;

    if (show & SHOW_PANEL)
        panel();
    else if (show & SHOW_SCORE)
        score();
    if (show & SHOW_BOSS)
        boss_all();
    if (show & SHOW_OVER) {
        text(14, 11, TXT_OVER, 4, 5, FONT_GAME);
        text(14, 17, TXT_OVER + 4, 4, 5, FONT_GAME);
    }
    show = 0;
    for (n = 0; n != hits; ++n)
        boss_cell(hit_cells[n]);
    hits = 0;
    if (wave == 4)
        boss_moves();
    if (demo_colour != demo_was) {
        demo_was = demo_colour;
        if (demo_colour)
            text(1, 7, TXT_START, 16, demo_colour, FONT_ROM);
    }
}

void *paint_entry(void *request)
{
    paint_t *p = request;
    uint8_t n = (uint8_t)p->n;

    switch (p->what) {
    case P_MAKE:
        /* the last picture of a game stays */
        if (playing && !over)
            sprites_make();
        break;
    case P_SHOW:
        if (playing) {
            if (!over) {
                sprites_show();
                screen_show();
            }
        } else if (star_step) {
            stars_make();
            ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, star_top);
        }
        break;
    case P_START:
        sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_0, 0, palette, 0);
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
        empty();
        sp_l2_show();
        break;
    case P_EMPTY:
        star_step = 0;
        demo_was = 0;
        empty();
        break;
    case P_TITLE:
        title_screen();
        bricks_colour = 6;
        break;
    case P_BRICK:
        brick(n);
        break;
    case P_BRICKS_COLOUR:
        colour_set(RPC_SELECT_LAYER_2_PALETTE_0, CYCLE, palette + 2 * (uint16_t)ramps[n], 8);
        break;
    case P_KEYS:
        keys_screen();
        break;
    case P_HELP:
        help_screen();
        break;
    case P_LEVEL:
        text(20, 7, TXT_LEVEL, 18, 7, FONT_GAME);
        break;
    case P_RING:
        ring(n);
        break;
    case P_STARS:
        stars_new(p->n);
        break;
    case P_CLEAR:
        sp_l2_256_clear(0);
        demo_was = 0;
        break;
    case P_WAVE:
        sprites_wave();
        break;
    case P_PILOT:
        pilot_screen();
        break;
    case P_PILOT_COLOURS:
        pilot_colours(p->n);
        break;
    }
    rom_back();
    return 0;
}
