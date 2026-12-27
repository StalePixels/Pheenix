/* Lives, waves, the screens between them, the title and the two loops. */
#include "rules.h"
#include "flow.h"
#include "game/paint.h"

#define CHAR_T (T(6781,6790) + 8 * R(6790,6796) + R(6796,679d) + R(67a3,67a7))
#define TEXT_T(n) (T(6775,677b) + T(677f,6781) + (n) * CHAR_T)

static const uint16_t starts[5] = { 0x65FB, 0x6619, 0x6637, 0x6637, 0x6647 };

static void screen_empty(void)
{
    COST(T(6720,672b) + 0x1AFE * R(672b,672d));
    FILL(CELLS, 0, 768);
    playing = 0;
    paint(P_EMPTY, 0);
}

/* 0x0A turns of DJNZ 256 times, and such. */
static void idle(uint8_t turns)
{
    do {
        COST(256 * R(689a,689c) + R(689c,689f));
        spend();
    } while (--turns);
}

/* --- before a wave ---------------------------------------------------------*/

/* The frame that grows from the centre, then goes. */
static void frame(void)
{
    uint8_t round, n, across, down;

    screen_empty();
    for (round = 0; round != 2; ++round) {
        for (n = 0; n != 12; ++n) {
            across = 9 + 2 * n;
            down = 1 + 2 * n;
            COST(T(690a,690e));
            COSTS(2 * (across + down), T(68a1,68ad) + 8 * R(68ad,68b3) + T(68b3,68b8) + R(68d7,68de));
            paint(P_RING, round ? n | 128 : n);
            idle(10);
        }
        idle(50);
    }
    FILL(CELLS, 0, 768);
    COST(T(6720,672b) + 0x1AFE * R(672b,672d));
}

/* The colours of the mothership's cells: run by run, as the original prints
 * its codes. */
static const uint8_t boss_runs[][4] = {     /* row, column, cells, colour */
    { 4, 15, 2, 0x05 }, { 5, 15, 2, 0x05 }, { 6, 10, 2, 0x06 }, { 6, 12, 8, 0x32 }, { 6, 20, 2, 0x06 },
    { 7, 9, 1, 0x06 }, { 7, 10, 12, 0x31 }, { 7, 22, 1, 0x06 }, { 8, 8, 1, 0x06 }, { 8, 9, 14, 0x31 },
    { 8, 23, 1, 0x06 }, { 9, 7, 18, 0x0F }, { 10, 7, 1, 0x02 }, { 11, 8, 1, 0x02 }, { 12, 9, 2, 0x02 },
    { 13, 11, 10, 0x02 }, { 12, 21, 2, 0x02 }, { 11, 23, 1, 0x02 }, { 10, 24, 1, 0x02 },
    { 7, 15, 2, 0x04 }, { 8, 15, 2, 0x42 }, { 10, 8, 16, 0x10 }, { 11, 9, 14, 0x10 }, { 12, 10, 12, 0x10 }
};

static void boss_on(void)
{
    uint8_t n;
    const uint8_t *r = boss_runs[0];

    for (n = sizeof boss_runs / 4; n; --n, r += 4)
        colour_run(CELLS + ((uint16_t)r[0] << 5) + r[1], r[2], r[3]);
    COST(T(696a,6a23) + 19 * T(677f,6781) + 80 * CHAR_T + 40 * 21);
    belt_turns = 0;
    show |= SHOW_BOSS;
}

/* Score, high score, level and lives, and an empty screen under them. */
static void panel(void)
{
    colour_run(CELLS, 6, 7);
    colour_run(CELLS + 18, 11, 6);
    colour_run(CELLS + 29, 3, 0x44);
    colour_run(CELLS + 6, 12, 0x42);
    FILL(CELLS + 32, 0, 736);
    COST(TEXT_T(20) + (0x2DF + 0xFFF + 56 * 31) * R(672b,672d) + T(681c,6826) + 40 * R(6838,683e));
    show |= SHOW_PANEL;
}

/* The birds that are left get the first starts of the wave's table. */
static void birds_start(void)
{
    uint8_t n = left_over * 2, k;
    uint16_t from = starts[wave];

    for (k = 0; k != n; ++k)
        M(BIRDS + k) = M(from + k);
    memset(looks, LOOK_NONE, sizeof looks);
}

static void state_clear(void)
{
    FILL(FLAGS, 0, 0x6D);
    memset(rings, 0, sizeof rings);
    COST(T(7277,7281) + 0x6C * R(672b,672d));
}

static void tune(void)
{
    uint8_t n, k;
    uint16_t at = TUNE;

    screen_empty();
    if (attract)
        return;
#ifdef HOST
    if (no_tune)
        return;
#endif
    COST(0x2FF * R(672b,672d));
    for (n = 0; n != 46; ++n, at += 3) {
        if (n >= 2 && pressed(FIRE))
            break;
        for (k = 0; k != 2; ++k) {
            do
                star_at[k] = rnd() & 0x1F;
            while (!star_at[k] || star_at[k] == 0x1F);
        }
        spend();
        /* the stars move on while the note plays */
        paint(P_STARS, (uint16_t)(((uint32_t)(M(at + 2) + 257) * (4 * M16(at) + 118)) >> 8));
        beep(M16(at), M(at + 2) + 257);
        COST(24 * (T(74fd,7503) + T(7505,7511) + 0xDF * R(7503,7505)) + 14 * 32 * R(7503,7505) + 8 * (T(7521,752a) + 30 * R(752a,752c)) + 2 * (T(7535,7546) + 8 * R(7546,754c)));
        spend();
    }
    screen_empty();
    idle(0);
}

void next_wave(void)
{
    spend();
    state_clear();
    if (wave == 4) {
        wave = 0;
        shot_count = 1;
        tune();
    } else {
        ++wave;
        shot_count = 4;
    }
    left_over = wave & 6 ? 8 : 15;
    birds_start();
    body = 0x43;
    wing = 0x06;
    if (wave == 1)
        body = 0x04, wing = 0x43;
    else if (wave == 2)
        body = wing = 0x41;
    else if (wave == 3)
        wing = 0x43;
    if (wave & 6)
        frame();
    paint(P_CLEAR, 0);
    panel();
    if (wave == 4)
        boss_on();
    ship_start();
    paint(P_WAVE, 0);
    playing = 1;
}

/* --- the last hit ----------------------------------------------------------*/

static void pilot_hit(void)
{
    uint8_t n, k, up;
    uint16_t hl;

    screen_empty();
    M(0x652B) = '4' + (left_over >> 1);
    paint(P_PILOT, 0);
    COST(768 * (T(6b35,6b3a) + 8 * R(6b3a,6b40) + R(6b40,6b46)) + TEXT_T(8) + 4 * 15 * 10 * R(672b,672d));
    points_add();
    for (up = 0; up != 16; ++up) {
        for (n = 11; n; --n) {
            /* the first colour goes down one for each n, and starts again at
             * what the counter was before */
            k = 12 - n;
            paint(P_PILOT_COLOURS, (uint16_t)(k - 1) << 8 | ((uint8_t)(0 - up * 11 - (k - 1)) & 0x3F));
            COSTS(k, T(7396,739c) + T(73aa,73ab) + T(73ba,73c7) + 20 * R(739c,73a0) + R(73a1,73aa) + R(73b0,73ba));
            COSTS(k * (uint8_t)(k + 1), 2 * R(739c,73a0) + R(73a1,73aa) + R(73b0,73ba));
            hl = (uint16_t)((uint8_t)(0 - up * 11 - (k - 1)) & 15) << 6;
            for (k = 0; k != 7; ++k, hl += 20) {
                COST(T(73d6,73e7));
                beep(hl, 3);
            }
            spend();
        }
    }
    screen_empty();
    idle(200);
    if (delay >= 4)
        --delay;
}

/* --- the end of a life or a wave -------------------------------------------*/

void life_or_wave_end(void)
{
    uint8_t n;
    uint16_t at;

    COST(J(7df3,7df6) + T(7254,7259) + T(730d,7313) + T(7313,7318) + T(7407,740c));
    /* the time of a pass and of what comes now can be more than cost holds */
    spend();
    if (dead == 2) {
        if (wave == 4)
            for (n = 0; n != 8; ++n)
                if (M(BIRDS + 1 + 2 * n) & 0x40)
                    bird_off(M16(BIRDS + 2 * n));
        state_clear();
        FILL(BIRDS, 0, 30);
        birds_start();
            if (!--lives) {
            over = 1;
            return;
        }
        if (attract) {
            next_wave();
            return;
        }
        if (wave != 4) {
            panel();
        } else {
            show |= SHOW_SCORE;
            for (at = CELLS + 10 * 32; at != CELLS + 24 * 32; ++at) {
                n = M(at);
                if (n != 0x02 && n != 0x10)
                    M(at) = n == 0x16 ? 0x10 : 0;
            }
            COST(448 * (T(72e4,72fe) + 8 * R(72fe,7302) + R(7302,7307)));
        }
        ship_start();
        paint(P_WAVE, 0);
    }
    if (dead == 1)
        return;
    if (wave == 4) {
        if (!boss_hit_)
            return;
        pilot_hit();
    } else if (left_over) {
        return;
    }
    next_wave();
}

/* --- the title -------------------------------------------------------------*/

/* S or T starts, and chooses the font. */
static uint8_t start_asked(void)
{
    uint8_t r;

    if (key_font(&r)) {
        PUT16(0x6771, r ? 0x3C00 : 0x6153);
        return 1;
    }
    return 0;
}

/* 256 looks at the keys, `turns` times. */
static uint8_t look(uint8_t turns)
{
    uint8_t asked = 0;

    do {
        cost += (uint16_t)((256 * (R(7d28,7d2d) + J(7e47,7e50) + T(7e55,7e58)) + R(7d2d,7d30)) >> 6);
        spend();
        asked |= start_asked();
    } while (--turns);
    return asked;
}

/* The attract game: from wave 0, with random keys and no sound, until its
 * lives are gone. 1: S or T was pressed. */
uint8_t demo(void)
{
    uint8_t count = 0, asked = 0;

    over = 0;
    attract = 1;
    more_life = 1;
    wave = 4;
    lives = 5;
    M(LEVEL) = '2';
    delay = 6;
    frame();
    next_wave();
    do {
        demo_colour = (count >> 2) & 7;
        if (!demo_colour)
            demo_colour = 1;
        colour_run(CELLS + 32 + 7, 16, demo_colour);
        COST(TEXT_T(16) + T(7d8e,7da1));
        if (!(count & 15))
            attract_key = rnd();
        pass();
        pass_delay();
        COST(T(7dc2,7dd9));
        spend();
        ++count;
        asked = start_asked();
    } while (!asked && !over);
    demo_colour = 0;
    playing = 0;
    return asked;
}

/* The title. 1: S or T was pressed. */
static uint8_t title(void)
{
    uint8_t n, count;

    screen_empty();
    paint(P_TITLE, 0);
    COST(TEXT_T(84));
    for (n = 0; n != 81; ++n) {
        paint(P_BRICK, n);
        if (look(10))
            return 1;
    }
    count = 6;
    for (n = 0; n != 56; ++n) {
        if (++count == 8)
            count = 1;
        paint(P_BRICKS_COLOUR, count);
        if (look(16))
            return 1;
    }
    return 0;
}

/* --- the game --------------------------------------------------------------*/

static void questions(void)
{
    screen_empty();
    paint(P_KEYS, 0);
    controls = ask_controls();
    screen_empty();
    if (!controls)
        paint(P_HELP, 0);
    paint(P_LEVEL, 0);
    M(LEVEL) = ask_level();
    delay = 10 - 2 * (M(LEVEL) - '0');
}

void game_start(void)
{
    over = 0;
    attract = 0;
    more_life = 1;
    wave = 4;
    lives = 5;
    next_wave();
}

void game_end(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        if (M(HIGH + n) != M(SCORE + n))
            break;
    if (n != 6 && M(HIGH + n) < M(SCORE + n))
        for (n = 0; n != 6; ++n)
            M(HIGH + n) = M(SCORE + n);
    FILL(SCORE, '0', 6);
}

void *game_run(void)
{
    uint8_t n;

    for (;;) {
        while (!title() && !demo())
            ;
        questions();
        game_start();
        spend();
        while (!over) {
            pass();
            pass_delay();
            spend();
        }
        for (n = 0; n != 8; ++n)
            idle(0);
        game_end();
    }
}
