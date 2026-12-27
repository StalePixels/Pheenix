/* One pass of the original: ship, shots, one bird, bombs, bursts.
 *
 * Everything is decided by the colours of the cells, as in the original, and
 * in its order. COST adds the time that the original takes for the same path.
 * Faults of the original are kept, and a comment says so. */
#include "rules.h"

#define SHIP    0x46
#define SHIP_LIT 0x07
#define SHOT    0x47
#define TAIL    0x06

#define is_ship(c) ((c) == SHIP || (c) == SHIP_LIT)

/* A screen address of the first line of a cell, and its colour's address. */
static uint16_t cell_of(uint16_t at)
{
    return (uint16_t)((((uint8_t)(at >> 8) & 0x18) >> 3) + 0x58) << 8 | (uint8_t)at;
}

static uint16_t screen_of(uint16_t cell)
{
    return (uint16_t)(uint8_t)(((uint8_t)(cell >> 8) - 0x58) * 8 + 0x40) << 8 | (uint8_t)cell;
}

uint8_t rnd(void)
{
    uint8_t r = rnd_table[(uint8_t)rnd_at];

    COST(J(6ab3,6ab6) + T(670e,6720));
    M(0x65DB) = (uint8_t)rnd_at + 1;
    return r;
}

void colour_run(uint16_t at, uint8_t n, uint8_t colour)
{
    FILL(at, colour, n);
}

/* --- the ship --------------------------------------------------------------*/

static void ship_check(void)
{
    uint8_t row, n;
    uint16_t at;

    if (shield) {
        COST(J(6dcf,6dd2) + J(6c9d,6ca2));
        return;
    }
    COST(J(6dcf,6dd2) + T(6c9d,6ca7) + 2 * (T(6ca7,6cab) + 3 * (T(6cab,6caf) + J(6caf,6cb3) + R(6cbf,6cc2)) + R(6cc2,6cc8)));
    at = ship_at;
    for (row = 2; row; --row) {
        for (n = 3; n; --n) {
            uint8_t c = M(at);
            if (c && !is_ship(c)) {
                dead = 1;
                return;
            }
            ++at;
        }
        at = (at - 3) | 0x20;
    }
}

static void ship_colours(void)
{
    uint8_t colour = SHIP, row, c;
    uint16_t at = ship_at;

    if (dead) {
        COST(J(6f93,6f9a));
        return;
    }
    COST(T(6f93,6faa) + T(6fae,6fb2) + 2 * (T(6fb2,6fc4) + 3 * R(6fc4,6fc8) + T(6fc8,6fce) + R(6fd2,6fdb)));
    if (shield && shield_time & 4)
        colour = SHIP_LIT;
    for (row = 2; row; --row) {
        /* the cell at the left is cleared whatever is in it, a bomb too */
        M((at & 0xFF00) | (uint8_t)(at - 1)) = 0;
        M(at) = colour;
        M(at + 1) = colour;
        M(at + 2) = colour;
        c = M(at + 3);
        if (is_ship(c))
            M(at + 3) = 0;
        at |= 0x20;
    }
}

static void piece(uint16_t at, uint8_t colour, uint8_t ring, uint8_t way)
{
    COST(J(6d4d,6d50) + T(6926,695c) + 8 * R(6962,6968) + T(6968,696a));
    if (at >= CELLS)
        M(at) = colour;
    if (ring < 8)
        rings[ring][way] = colour == 0x40 ? 0 : piece_pic + 1;
    if (++piece_pic == 3)
        piece_pic = 0;
}

/* The pieces go out in five ways. Two rings change at a time: the first gets
 * pieces, and the one outside it is made black. */
static void ship_burst(void)
{
    uint8_t c, n, column, colour;
    uint16_t at, up;

    if (dead_time == 0x40) {
        dead = 2;
        return;
    }
    if (phase) {
        COST(J(6d00,6d07));
        return;
    }
    if (lives == 1 && !attract) {
        colour_run(CELLS + 14 * 32 + 11, 4, 0x45);
        colour_run(CELLS + 14 * 32 + 17, 4, 0x45);
        show |= SHOW_OVER;
        COST(2 * T(677f,6781) + 8 * (T(6781,6790) + 8 * R(6790,6796) + R(6796,679d) + R(67a3,67a7)));
    }
    COST(T(6d00,6d3a));
    c = dead_time & 7;
    if (!(dead_time & 8))
        ++c;
    dead_time += 2;
    colour = (((uint8_t)(dead_time - 1) ^ 0xFF) & 0x38) >> 3 | 0x40;
    for (n = 2; n; --n) {
        COST(T(6d3a,6d64) + T(6d6c,6d8a) + T(6d8a,6daa));
        COSTS(c, R(6d64,6d69));
        at = ship_at + 0x21;
        M(at) = 0;
        column = (uint8_t)at & 0x1F;
        if (column >= c)
            piece(at - c, colour, c, 0);
        if (column + c < 0x20)
            piece(at + c, colour, c, 1);
        up = at;
        /* at distance 0 the original counts 256 rows up. The piece comes out
         * where it started, and the ROM takes its colour. */
        up -= c ? (uint16_t)c << 5 : 0x2000;
        piece(up, colour, c, 2);
        if (c > 2) {
            uint8_t k = c - 2;
            COSTS(k, R(6d80,6d85) + R(6d9b,6da0));
            if (column + 2 >= c)
                piece(at - (uint16_t)k * 0x21, colour, c, 3);
            if (column + c < 0x22)
                piece(at - (uint16_t)k * 0x1F, colour, c, 4);
        }
        ++c;
        colour = 0x40;
    }
    if (!attract && !(dead_time & 3)) {
        COST(8 * R(6dbb,6dc9) + 36 * R(6dc4,6dc6));
        pulse();
    }
}

/* The attract game has a random byte for the keys, where 0 is down. */
static uint8_t steer(uint8_t what)
{
    if (attract)
        return !(attract_key & (what == LEFT ? 1 : 2));
    return pressed(what);
}

static void ship_move(uint8_t low)
{
    if (steer(LEFT)) {
        if (low == 0xC0 && shift == 3)
            return;
        COST(T(6f43,6f55) + 2 * (T(6f55,6f59) + 8 * (T(6f59,6f5d) + 3 * (J(6f5d,6f65) + R(6f67,6f6a)) + R(6f6a,6f72)) + R(6f72,6f78)) + T(6f78,6f93));
        if (shift == 7) {
            shift = 0;
            --ship_low;
        } else {
            ++shift;
        }
        ship_check();
    } else if (steer(RIGHT)) {
        if (low == 0xDD && !shift)
            return;
        COST(T(6fdd,7004) + 2 * (T(7004,7008) + 8 * (T(7008,700c) + 3 * (J(700c,7016) + R(7018,701b)) + R(701b,7023)) + R(7023,7029)) + T(7029,7030));
        if (!shift) {
            shift = 7;
            ++ship_low;
        } else {
            --shift;
        }
        ship_check();
    }
}

static void ship(void)
{
    uint8_t low;

    COST(J(7df3,7df6) + T(6cee,6cf6));
    if (dead) {
        ship_burst();
        return;
    }
    ship_check();
    low = ship_low;
    COST(T(6dd2,6ddd));
    if (shield_time) {
        if (!(--shield_time & 0x80))
            shield = 0;
        COST(J(6ddd,6de2));
    } else {
        uint8_t go;
        COST(T(6de8,6df6) + T(6e13,6e1b));
        if (attract)
            go = !rnd();
        else
            go = pressed(BARRIER);
        if (go) {
            shield_time = 0xFF;
            shield = 1;
        }
    }
    COST(T(6e20,6e27));
    if (shield) {
        if (!attract)
            beep(0xDE + ((uint8_t)(shield_time & 7) << 2), 5);
        COST(T(6e27,6e4b) + 2 * (T(6e4b,6e7d) + R(6e7d,6e81) + T(6e81,6e85) + 6 * R(6e85,6e8c) + T(6e8c,6e98)
             + 8 * R(6e98,6e9f) + R(6e9f,6eaf)) + T(6eaf,6ecb) + 7 * R(6ebd,6ec4)
             + T(6ee1,6eec) + 3 * (R(6eec,6ef8) + 2 * R(6ef1,6ef3)));
        COSTS(shift, 2 * R(6e7d,6e81) + T(6ecb,6ed1) + 9 * (J(6ed1,6ed9) + R(6edb,6ede)) + R(6ede,6ee1));
    }
    COST(T(6ef8,6f00) + T(6f05,6f0d) + T(6f33,6f40) + J(6f40,6f43));
    ship_move(low);
    ship_colours();
}

/* --- shots -----------------------------------------------------------------*/

static void hit_cell(uint16_t at)
{
    if (hits < HITS)
        hit_cells[hits++] = at;
}

static void burst_new(uint16_t cell)
{
    uint16_t p = BURSTS;

    COST(T(71ab,71be) + J(77c4,77da));
    while (M(p))
        p += 3;
    M(p) = 1;
    PUT16(p + 1, cell);
}

/* The bird that starts at this cell bursts. */
static void bird_hit(uint16_t cell)
{
    uint16_t p = BIRDS, at = screen_of(cell);
    uint8_t n = 15;

    if (wave & 6)
        n = 8;
    COST(T(717f,7192) + T(719c,71ab));
    do {
        COST(T(7192,7196) + R(7196,719a));
        if (M(p) == (uint8_t)at && (M(p + 1) & 0x7F) == (uint8_t)(at >> 8)) {
            M(p + 1) = 0;
            burst_new(cell);
            return;
        }
        p += 2;
    } while (--n);
}

/* A shot meets a cell. The cell is not always one of the screen: when another
 * thing has taken the colour of a shot, the original looks at the byte that
 * has the bit of the shot. */
static void shot_hit(uint16_t at)
{
    uint8_t c, n;

    COST(J(7134,7137) + T(7159,717b));
    if (!(wave & 2) && M(at) == wing) {
        if (M(at + 1) == body) {
            bird_hit(at);
            return;
        }
        if (M(at - 1) == body) {
            bird_hit(at - 2);
            return;
        }
    }
    c = M(at);
    if (c == TAIL) {
        bird_hit(at - 0x21);
        return;
    }
    if (wave & 2) {
        if (c != 0x43 && c != 0x41 && c != 0x05)
            return;
        if (attract)
            return;
        for (n = 0; n != 24; ++n) {
            COST(T(71db,71eb));
            beep(0x122 + 3 * n, 2);
        }
        return;
    }
    if (wave != 4)
        return;
    if (c == 0x01) {
        M(at) = 0x40;
    } else if (c == 0x0F) {
        M(at) = 0x01;
    } else if (c == 0x02) {
        M(at) = 0;
    } else if (c == 0x10) {
        M(at) = 0x02;
    } else {
        if (c == 0x40 && M(at & ~0x20) == 0x42)
            boss_hit_ = 1;
        return;
    }
    COST(T(71ec,7204) + T(722c,7230) + 8 * R(7230,7236) + T(7236,7245));
    hit_cell(at);
    M(0x652E) = '5';
    points_add();
}

static uint16_t shot_new(uint8_t n)
{
    uint8_t was = fire_was, k;
    uint16_t at;

    COST(T(7058,7060) + T(7069,7077) + T(7085,708e) + T(707f,7085));
    if (attract)
        fire_was = rnd() & 15 ? 0 : 0x10;
    else
        fire_was = pressed(FIRE) ? 0x10 : 0;
    if (fire_was == was || !fire_was)
        return 0;
    COST(T(7091,7099) + T(70b8,70d6) + T(70da,70e1));
    COSTS(shift, R(70d6,70da));
    if (!attract)
        for (k = 0; k != 22; ++k) {
            COST(T(70a1,70b7));
            speaker(21);
            beep(0x52 + 4 * k, 2);
        }
    at = 0x5A00 | (uint8_t)(ship_low - 0x1F);
    if (M(at))
        return 0;
    M(at) = SHOT;
    M(SHOT_BITS + n) = 1 << shift;
    return screen_of(at) | 0x400;
}

static uint16_t shot_move(uint16_t shot, uint8_t n)
{
    uint16_t at = cell_of(shot);

    COST(T(70e7,70fb) + J(70fb,70ff));
    COSTS(n, R(70ec,70ef));
    if (M(at) != SHOT) {
        shot_hit(SHOT_BITS + n);
        return 0;
    }
    if (shot & 0x400) {
        COST(T(70ff,7105) + 4 * R(7105,7109) + T(7109,710c));
        return shot & ~0x400;
    }
    COST(T(710c,710f) + 4 * R(710f,7113) + T(7113,7125) + J(712b,7134));
    M(at) = 0;
    if ((uint16_t)(at - 0x5820) < 32)
        return 0;
    at -= 32;
    if (M(at)) {
        shot_hit(at);
        return 0;
    }
    COST(T(713d,7147));
    M(at) = SHOT;
    return screen_of(at) | 0x400;
}

static void shots(void)
{
    uint8_t n = shot_count;
    uint16_t p = SHOTS, shot;

    COST(T(7030,7040));
    if (phase == 3)
        phase = 0;
    else
        ++phase;
    pass_mark();
    do {
        shot = M16(p);
        COST(T(7040,704a) + T(714e,7158));
        if (M(p + 1)) {
            shot = shot_move(shot, n);
            PUT16(p, shot);
            COST(4 * R(7149,714d));
        } else {
            COST(T(704a,7058));
            if (!dead && !shield) {
                uint16_t at = shot_new(n);
                if (at)
                    PUT16(p, at);
            }
        }
        p += 2;
    } while (--n);
}

/* The ship at its start. The original goes on into the shots, so the phase has
 * one step more here, and a press of fire makes a shot. */
void ship_start(void)
{
    ship_low = 0xCE;
    COST(T(6cc9,6cd1) + 4 * (T(6cd4,6cd8) + 8 * R(6cd8,6cde) + R(6cde,6ce3)));
    ship_colours();
    shots();
}

/* --- the mothership --------------------------------------------------------*/

static void boss(void)
{
    uint8_t n, c, r;
    uint16_t p, at;

    COST(T(6a23,6a47) + T(677f,6781) + 2 * (T(6781,6790) + 8 * R(6790,6796) + R(6796,679d) + R(67a3,67a7)) + T(6a69,6a72));
    M(CELLS + 6 * 32 + 15) = 0x32;
    M(CELLS + 6 * 32 + 16) = 0x32;
    if (!(boss_time & 3)) {
        COST(T(6a47,6a4f) + 8 * (R(6a4f,6a60) + 16 * R(6a56,6a58)) + T(6a60,6a69) + 16 * R(6a66,6a68));
        at = CELLS + 9 * 32 + 24;
        c = M(at);
        for (n = 17; n; --n, --at)
            M(at) = M(at - 1);
        M(at) = c;
        if (++belt_turns == 18)
            belt_turns = 0;
    }
    if (!(boss_time & 15))
        COST(T(6a72,6a81) + 4 * (T(6a84,6a88) + 8 * R(6a88,6a8e) + R(6a8e,6a93)) + 2 * R(6a93,6a99));
    ++boss_time;
    COST(T(6a99,6aa1));
    if (phase)
        return;
    for (n = 3; n; --n) {
        COST(T(6aa1,6ab3) + T(6b25,6b30));
        p = BOSS_BOMBS + 2 * n;
        at = M16(p);
        if (!M(p + 1)) {
            r = rnd() & 15;
            COST(T(6ab6,6ac4));
            if (!r)
                at = CELLS + 10 * 32 + 15;
            else if (r == 3)
                at = CELLS + 10 * 32 + 16;
            else
                continue;
        } else {
            COST(T(6ac9,6ad0) + J(6ae0,6aee));
            if ((M(at) & 0x47) == TAIL) {
                COST(T(6ad0,6adb) + 8 * R(6adb,6adf));
                M(at) &= 0xF8;
            }
            at += 32;
            if (at >= CELLS_LAST)
                at &= 0xFF;
        }
        if (at >> 8) {
            c = M(at);
            if (c == SHIP) {
                if (shield)
                    at &= 0xFF;
                else
                    M(at) = TAIL;
            } else if (c != 2) {
                if (c & 7)
                    at &= 0xFF;
                else
                    M(at) = c + TAIL;
            }
            COST(T(6af2,6b01) + T(6b0d,6b1e) + 8 * R(6b1e,6b24));
        }
        PUT16(p, at);
    }
}

/* --- birds -----------------------------------------------------------------*/

/* The three cells of a bird, and the one under the middle, are empty. */
void bird_off(uint16_t screen)
{
    uint16_t at = cell_of(screen & 0x7FFF);
    uint8_t n;

    COST(T(7564,756c) + 4 * (T(756c,757f) + 8 * R(757f,7583) + R(7583,7588)) + 2 * T(7588,7592));
    for (n = 4; n; --n) {
        uint8_t c = M(at);
        if (!is_ship(c))
            M(at) = 0;
        ++at;
        if (n == 2)
            at += 30;
    }
}

static void bird_on(uint16_t screen, uint8_t left, uint8_t middle, uint8_t right)
{
    uint16_t at = cell_of(screen & 0x7FFF);

    COST(T(75da,75e5) + 3 * (T(75e5,75e9) + 8 * R(75e9,75ef) + R(75ef,75f4)) + T(75f4,760e) + 8 * R(760e,7614) + T(7614,7616));
    M(at) = left;
    M(at + 1) = middle;
    M(at + 2) = right;
    M(at + 33) = TAIL;
}

/* A cell that a bird goes to. The ship's cells are free for it, but not when
 * the barrier is on. */
static uint8_t closed(uint16_t at)
{
    uint8_t c = M(at);

    COST(J(7882,7888));
    return c && (shield || c != SHIP);
}

static uint8_t bird_fly(uint16_t p, uint16_t old, uint16_t cell, uint8_t wrap);

static uint8_t go_left(uint16_t p, uint16_t old, uint16_t at)
{
    COST(T(7800,780a));
    if (!((uint8_t)at & 0x1F) || M(at + 32) || closed(at - 1))
        return 0;
    return bird_fly(p, old, at - 1, 0);
}

static uint8_t go_right(uint16_t p, uint16_t old, uint16_t at)
{
    COST(T(781f,782e));
    if (((uint8_t)at & 0x1F) == 0x1D || M(at + 34) || closed(at + 3))
        return 0;
    return bird_fly(p, old, at + 1, 0);
}

/* A large bird at the bottom comes in again at row 1. It looks at the cell
 * under its right side and not at the one under its middle. */
static uint8_t go_round(uint16_t p, uint16_t old, uint16_t at)
{
    if (!(wave & 2))
        return 0;
    at = CELLS | (uint8_t)((uint8_t)at - 0xA0);
    COST(T(7861,7871) + 3 * R(7871,7878) + T(7878,7880));
    if (M(at) || M(at + 1) || M(at + 2) || M(at + 34))
        return 0;
    return bird_fly(p, old, at, 1);
}

static uint8_t go_down(uint16_t p, uint16_t old, uint16_t at)
{
    COST(T(7855,785c));
    if ((at & 0xFFE0) == CELLS + 22 * 32)
        return go_round(p, old, at);
    at += 32;
    COST(T(7893,7895) + T(78a4,78a7));
    if (closed(at) || closed(at + 2) || closed(at + 33))
        return 0;
    return bird_fly(p, old, at, 1);
}

static uint8_t go_ship(uint16_t p, uint16_t old, uint16_t at)
{
    uint8_t column = (uint8_t)at & 0x1F, to = (uint8_t)(ship_low + 1) & 0x1F;

    COST(T(78c6,78e4));
    if (to == column)
        return go_down(p, old, at);
    if (to < column) {
        if (!column)
            return go_down(p, old, at);
        if ((at & 0xFFE0) == CELLS + 22 * 32)
            return go_round(p, old, at);
        at += 31;
        if (closed(at) || closed(at + 1) || closed(at + 33))
            return 0;
    } else {
        if (column == 0x1D)
            return go_down(p, old, at);
        if ((at & 0xFFE0) == CELLS + 22 * 32)
            return go_round(p, old, at);
        at += 33;
        if (closed(at + 1) || closed(at + 2) || closed(at + 33))
            return 0;
    }
    return bird_fly(p, old, at, 0);
}

/* The bird is at another cell. Each move changes its picture. Straight down
 * always gives the first one. */
static uint8_t bird_fly(uint16_t p, uint16_t old, uint16_t cell, uint8_t first)
{
    uint16_t at = screen_of(cell);

    COST(J(7965,796d) + T(796d,7979) + T(798d,7991));
    bird_off(old);
    bird_on(at, wing, body, wing);
    if (!first && !(old & 0x8000))
        at |= 0x8000;
    looks[turn] = (uint8_t)(at >> 15);
    PUT16(p, at);
    return 1;
}

/* An egg flies level. At a side it turns, and is one stage further. */
static void egg(uint16_t p, uint16_t bird, uint16_t flag)
{
    uint8_t column = (uint8_t)bird & 0x1F, stage = M(flag);
    uint16_t old = bird;

    COST(T(770c,7728) + T(7728,7731) + T(7747,7758) + T(7758,776a) + T(777e,7782) + T(798d,7991));
    if (column == 0x0A || column == 0x0D || column == 0x10 || column == 0x13)
        extra = 2;
    if (!(bird & 0x8000)) {
        if (column == 0x1D) {
            bird |= 0x8000;
            ++stage;
            --bird;
        } else {
            ++bird;
        }
    } else if (column) {
        --bird;
    } else {
        bird &= 0x7FFF;
        ++stage;
        ++bird;
    }
    M(flag) = stage;
    looks[turn] = stage < 3 ? LOOK_EGG + stage : 0;
    bird_off(old);
    if (stage < 2) {
        bird_on(bird, 0, 5, 5);
    } else if (stage == 2) {
        bird_on(bird, 5, body, 5);
    } else if (stage == 3) {
        attack = 1;
        bird_on(bird, wing, body, wing);
        FILL(FLAGS, 0, 15);
        COST(T(776a,777e) + 14 * R(777c,777e));
    }
    PUT16(p, bird);
}

#define TURN_KEPT 0     /* the same bird has the next turn */
#define TURN_OVER 1
#define TURN_MORE 2     /* over, and another bird can have one in this pass */

static uint8_t bird(void)
{
    uint8_t t = turn, high, r, column, last = wave & 4 ? 7 : 14, went;
    uint16_t p = BIRDS + 2 * t, d = DIVES + t, flag = FLAGS + t, at, bird;

    COST(T(7620,7629) + T(762c,763d) + T(764c,7654));
    if (!attack && t == last && ++waited == 0x14)
        attack = 1;
    high = M(p + 1);
    if (!high) {
        COST(T(7656,7662));
        if (t == last)
            attack = 1;
        return TURN_MORE;
    }
    turn_mark(t);
    bird = M16(p);
    at = cell_of(bird & 0x7FFF);
    COST(J(7662,766b));
    if (!(wave & 2) && !((wave & 4) && attack)) {
        COST(T(766b,7681));
        if (!M(d)) {
            COST(T(7681,7687));
            if (attack) {
                r = rnd();
                COST(T(768a,768e));
                if (r == 0xD5) {
                    M(d) = 60;
                    return TURN_OVER;
                }
            } else {
                uint16_t stop = 0x6657;
                COST(T(7692,7699));
                if (!(phase & 1))
                    return TURN_KEPT;
                if (wave == 1)
                    stop = 0x6666;
                else if (wave)
                    stop = 0x6675;
                COST(T(769c,76b7));
                if (M(stop + t) == (uint8_t)bird)
                    return TURN_OVER;
                if (!turn)
                    turn = wave & 6 ? 8 : 15;
                --turn;
                COST(T(76b7,76cb));
            }
            COST(T(76cb,76d9) + T(76e4,76eb));
            column = (uint8_t)at & 0x1F;
            if (!way_right) {
                if (column) {
                    went = go_left(p, bird, at);
                } else {
                    way_right = 1;
                    return TURN_OVER;
                }
            } else if (column != 0x1D) {
                went = go_right(p, bird, at);
            } else {
                way_right = 0;
                return TURN_OVER;
            }
            goto end;
        }
        /* the last turn of a dive waits for the middle third, and only a bird
         * with its first picture is let go */
        if (M(d) != 1 || high == 0x48)
            --M(d);
        COST(T(76f3,76fd));
    }
    COST(T(76fd,770c));
    if (!attack) {
        egg(p, bird, flag);
        return TURN_MORE;
    }
    r = M(flag);
    if (!(r & 0xF0)) {
        r = ((rnd() >> 2) & 7) | 0x80;
        COST(T(7788,7796));
    }
    r -= 0x10;
    M(flag) = r;
    COST(T(7782,7788) + T(7797,77a8) + 3 * R(77a8,77b4) + T(77b4,77c1) + T(77da,77ef));
    if (is_ship(M(at)) || is_ship(M(at + 1)) || is_ship(M(at + 2)) || is_ship(M(at + 33))) {
        burst_new(at);
        M(p + 1) = 0;
        return TURN_OVER;
    }
    switch (r & 7) {
    case 0:
        went = go_down(p, bird, at);
        break;
    case 7:
        went = go_right(p, bird, at);
        break;
    case 6:
        went = go_left(p, bird, at);
        break;
    case 4:
    case 2:
        went = go_ship(p, bird, at);
        break;
    default:
        at -= 32;
        COST(T(77ef,77f5) + 3 * R(77f5,77fc));
        went = 0;
        if (!M(at) && !M(at + 1) && !M(at + 2))
            went = bird_fly(p, bird, at, 0);
    }
end:
    if (!went) {
        COST(T(7844,7855));
        M(flag) &= 15;
    }
    return TURN_MORE;
}

static void birds(void)
{
    uint8_t end;

    COST(J(7df3,7df6));
    for (;;) {
        COST(T(7616,761d));
        if (wave == 4)
            boss();
        end = bird();
        if (end == TURN_KEPT)
            return;
        COST(T(7991,7997) + T(799e,79b2));
        if (end != TURN_MORE || !extra)
            break;
        --extra;
    }
    if (turn == (wave & 6 ? 7 : 14))
        turn = 0;
    else
        ++turn;
}

/* --- bombs -----------------------------------------------------------------*/

/* A bird over the ship lets a bomb go. Gives its cell, or 0. */
static uint16_t bomb_new(uint16_t p)
{
    uint16_t at, b;
    uint8_t column, to;

    COST(T(7b80,7b9c) + T(7ba1,7baf));
    if (!bomb_count) {
        if (bomb_bird == (wave & 6 ? 14 : 28))
            bomb_bird = 0xFE;
        bomb_bird += 2;
    }
    b = BIRDS + bomb_bird;
    if (!M(b + 1)) {
        bomb_count = 0;
        return 0;
    }
    COST(J(7bb7,7bbf));
    at = cell_of(M16(b) & 0x7FFF);
    if ((at >> 8) == 0x58)
        return 0;
    COST(T(7bbf,7bd0));
    column = (uint8_t)at & 0x1F;
    to = ship_low & 0x1F;
    if ((uint8_t)(to >= column ? to - column : column - to) >= 8)
        return 0;
    COST(T(7bd7,7bec));
    at += 0x41;
    if (at >= (shield ? 0x5AC0 : 0x5AE0))
        return 0;
    COST(T(7bec,7c18));
    if (++bomb_count == 4)
        bomb_count = 0;
    column = 24;
    if (wave & 2) {
        if (++bomb_pic == 3)
            bomb_pic = 0;
        column = bomb_pic * 8;
    }
    M(p + 2) = column;
    return at;
}

static void bombs(void)
{
    uint16_t p = BOMBS, at;
    uint8_t n, c;

    COST(J(7df3,7df6) + T(7b67,7b71));
    if (!attack || phase)
        return;
    for (n = 6; n; --n, p += 3) {
        COST(T(7b76,7b80) + T(7c76,7c81));
        at = M16(p);
        if (!M(p + 1)) {
            if (dead)
                continue;
            at = bomb_new(p);
            /* the low byte of a bomb that is not there is of no use to anything,
             * and the original writes back what it found there */
            if (!at)
                continue;
        } else {
            c = M(at);
            if (is_ship(c)) {
                M(p + 1) = 0;
                continue;
            }
            COST(T(7c18,7c2f) + 8 * R(7c2f,7c33) + T(7c33,7c41));
            M(at) = 0;
            at += 32;
            if (at >= 0x5B00) {
                PUT16(p, at & 0xFF);
                continue;
            }
        }
        COST(T(7c41,7c45));
        if (closed(at)) {
            PUT16(p, at & 0xFF);
            continue;
        }
        COST(T(7c54,7c6f) + 8 * R(7c6f,7c75));
        M(at) = wave & 2 ? TAIL : 0x45;
        PUT16(p, at);
    }
}

/* --- bursts ----------------------------------------------------------------*/

static uint8_t low_row(uint16_t at)
{
    return at >= CELLS + 22 * 32;
}

/* 2 x 2 cells: those with one colour get another. */
static void half(uint16_t at, uint8_t from, uint8_t to)
{
    uint8_t n;

    COST(T(6845,685e) + 2 * R(685e,6862) + 4 * R(6862,6869) + 2 * R(6885,688e));
    for (n = 4; n; --n) {
        if (M(at) == from) {
            M(at) = to;
            COST(T(6869,6871) + 8 * R(6871,6877));
        }
        ++at;
        if (n == 3)
            at += 30;
    }
}

static void text3(uint16_t at, uint8_t colour)
{
    COST(T(7a82,7a92) + T(677f,6781) + 3 * (T(6781,6790) + 8 * R(6790,6796) + R(6796,679d) + R(67a3,67a7)));
    if (!low_row(at))
        colour_run(at, 3, colour);
}

static void burst_small(uint16_t at, uint8_t step)
{
    uint8_t colour;

    if (step == 1)
        bird_off(screen_of(at));
    if (step == 4) {
        if ((at >> 8) == 0x5A) {
            M(0x652D) = '8';
        } else {
            M(0x652D) = '2';
            M(0x652E) = '5';
        }
        points_add();
    }
    if (step < 4)
        colour = 0x47;
    else if (step < 7)
        colour = 0x45;
    else if (step < 9)
        colour = 0x44;
    else
        colour = 0x03;
    text3(at, colour);
}

static void burst_large(uint16_t at, uint8_t step)
{
    uint8_t column = (uint8_t)at & 0x1F, k;
    uint16_t to;

    if (step == 1) {
        bird_off(screen_of(at));
        M(at + 1) = 1;
    } else if (step == 2) {
        M(0x652C) = '1';
        if (attack) {
            if ((at >> 8) >= 0x59)
                M(0x652C) = '2';
            if ((at >> 8) != 0x59)
                M(0x652D) = '5';
        }
        text3(at, 0x45);
        points_add();
    }
    k = (column + 1) & 0x1F;
    if (k >= step) {
        to = (at & 0xFF00) | (uint8_t)((uint8_t)at - step + 1);
        half(to, 2, 0);
        if (k != step && step != 16)
            half((to & 0xFF00) | (uint8_t)(to - 1), 0, 2);
    }
    if (k + step < 0x20) {
        to = (at & 0xFF00) | (uint8_t)((uint8_t)at + 1 + step);
        half(to - 1, 2, 0);
        if (k + step != 0x1F && step != 16)
            half(to, 0, 2);
    }
}

static void bursts(void)
{
    uint16_t p = BURSTS, at;
    uint8_t n, k, step;

    COST(J(7df3,7df6) + T(79b2,79bd));
    if (!(phase & 1))
        return;
    for (n = 6; n; --n, p += 3) {
        step = M(p);
        if (!step) {
            COST(T(79bd,79c4) + 200 * R(79c4,79c6) + T(79c6,79ca) + T(7b5f,7b66));
            continue;
        }
        COST(J(79bd,79c1) + T(79ca,79da) + T(7a1f,7a35) + T(7b30,7b40) + T(7b5e,7b66));
        if (!attract) {
            if (wave & 2) {
                for (k = 0; k != 3; ++k) {
                    COST(T(79e7,79f6));
                    beep(0xF2 + ((uint16_t)step << 3) + 2 * k, 3);
                }
            } else if (step == 1) {
                for (k = 18; k; --k) {
                    uint8_t clicks = 100 - 2 * k;
                    COST(T(7a02,7a0c) + T(7a10,7a1f));
                    COSTS(clicks, R(7a0c,7a10));
                    speaker(clicks * (uint8_t)(R(7a0c,7a10) >> 4));
                    beep(0x64 + ((uint16_t)(18 - k) << 3), 2);
                }
            }
        }
        at = M16(p + 1);
        if (wave & 2)
            burst_large(at, step);
        else
            burst_small(at, step);
        M(p) = ++step;
        if (step == (wave & 2 ? 17 : 11)) {
            M(p) = 0;
            text3(at, 0);
            --left_over;
        }
    }
}

/* --- points ----------------------------------------------------------------*/

void points_add(void)
{
    uint8_t n, c;
    uint16_t to = SCORE + 5, from = POINTS + 6;

    COST(T(67b6,67cb) + T(67dd,67eb) + 6 * R(67e4,67e6) + T(67a9,67b5) + T(677f,6781)
         + 6 * (T(6781,6790) + 8 * R(6790,6796) + R(6796,679d) + R(67a3,67a7))
         + T(681c,6826) + 5 * (T(6826,6838) + 8 * R(6838,683e) + R(683e,6844)));
    if (!attract) {
        COST(6 * R(67cb,67dd));
        for (n = 6; n; --n) {
            c = M(from) + M(to) - '0';
            if (c > '9') {
                c -= 10;
                ++M(to - 1);
            }
            M(to) = c;
            --from;
            --to;
        }
    }
    FILL(POINTS, '0', 7);
    if (M(SCORE + 1) == '1' && more_life) {
        --more_life;
        ++lives;
    }
    colour_run(CELLS, 6, 7);
    show |= SHOW_SCORE;
}

/* --- the pass --------------------------------------------------------------*/

void pass(void)
{
    ship();
    if (dead != 2)
        shots();
    birds();
    bombs();
    bursts();
    life_or_wave_end();
}

void pass_delay(void)
{
    COST(3 * J(7df3,7df6) + T(7e05,7e09) + T(6890,6896));
    if (M(LEVEL) != '5')
        COSTS(delay, 256 * R(689a,689c) + R(689c,689f));
}
