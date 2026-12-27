/* The rules of src/play on this computer, for test/rules/rules.py.
 *
 *   host TAPE ROM LEVEL PASSES [KEYS [POKES]]
 *
 * ROM is a 48K Spectrum's, for the random numbers. KEYS and POKES are as in
 * original.lua. A line has the same fields as there, with the time in T-states.
 *
 * PHEENIX_BOT=N plays by itself: it wins the pilot, then stands still until the
 * game is over. N changes how it plays. At the end it writes its keys, in the
 * form of KEYS, to the file PHEENIX_BOT_KEYS. bot.py looks for a game that wins.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "play/rules.h"
#include "play/flow.h"
#include "game/paint.h"

uint8_t ram[65536], rnd_table[256], no_tune;
static unsigned long long now;
static long passes, pass_n;
static const char *keys = "", *pokes = "";
static char down[8] = "-";
static int marks[15];

static void key_at(long p)
{
    const char *s = keys;
    long at;
    char k[8];
    int n;

    while (sscanf(s, " %ld:%7s%n", &at, k, &n) == 2) {
        if (at == p)
            strcpy(down, k);
        s += n;
    }
}

static void poke_at(long p)
{
    const char *s = pokes;
    long at;
    unsigned a, v;
    int n;

    while (sscanf(s, " %ld:%x=%x%n", &at, &a, &v, &n) == 3) {
        if (at == p)
            ram[a] = v;
        s += n;
    }
}

/* A player that shoots at what is over it, goes round what falls, and uses the
 * barrier when that is too late. */
static int bot_wins, bot_n;
static FILE *bot_file;

static void bot(void)
{
    static int way, hold, last_wave;
    static char was[8] = "-";
    int column = (ram[0x66ED] & 31) + 1, row, c, i, near = 99, aim = 0, risk = 0, left = 0, right = 0;
    int boss = wave == 4;
    char k[8] = "", *w = k;

    if (!bot_file || pass_n < 2)        /* KEYS has the key that ends the tune */
        return;
    if (last_wave == 4 && !wave)
        bot_wins = 1;
    last_wave = wave;
    if (!bot_wins) {
        for (i = 0; i < 9; ++i) {       /* bombs, those of the mothership last */
            int at = i < 6 ? 0x66A7 + 3 * i : 0x66BC + 2 * (i - 6);
            if (i > 5 && !boss)
                break;
            if (!ram[at + 1])
                continue;
            row = (M16(at) - 0x5800) >> 5, c = ram[at] & 31;
            if (row < 15 || c < column - 2 || c > column + 3)
                continue;
            risk |= row > 18 && c >= column - 1 && c <= column + 2 ? 2 : 1;
            if (c <= column) ++left; else ++right;
        }
        for (i = 0; i < 15; ++i) {
            int screen = M16(BIRDS + 2 * i) & 0x7FFF;
            if (screen < 0x4000)
                continue;
            row = (screen >> 8 & 0x18) + (screen >> 5 & 7), c = (screen & 31) + 1;
            if (row > 15 && c >= column - 4 && c <= column + 5) {
                risk |= row > 17 && c >= column - 3 && c <= column + 4 ? 2 : 1;
                if (c <= column) ++left; else ++right;
            }
            if (abs(c - column) < abs(near))
                near = c - column;
        }
        if (boss && bot_n % 4)
            near = 15 - column;
        aim = near;
        if (hold)
            --hold;
        else if (risk) {
            way = left > right ? 1 : right > left ? -1 : way ? way : 1;
            if (column < 3) way = 1;
            if (column > 27) way = -1;
            hold = 5;
        } else {
            way = aim > 0 ? 1 : aim < 0 ? -1 : 0;
            hold = rand() % 4;
        }
        if (way)
            *w++ = way > 0 ? 'R' : 'L';
        if (pass_n & 1)
            *w++ = 'F';
        if (risk & 2 && !ram[0x6694])
            *w++ = 'B';
    }
    if (w == k)
        *w++ = '-';
    *w = 0;
    if (strcmp(k, was)) {
        fprintf(bot_file, "%ld:%s ", pass_n, k);
        strcpy(was, k);
    }
    strcpy(down, k);
}

static void hex(int a, int b)
{
    for (; a <= b; ++a)
        printf("%02x", ram[a]);
    putchar(' ');
}

void pass_mark(void)
{
    unsigned h = 0;
    int a;

    if (attract && !getenv("PHEENIX_DEMO"))
        exit(0);
    printf("%ld %llu ", pass_n, now + 8ull * cost);
    hex(0x65DB, 0x65FA);
    hex(0x667D, 0x66F6);
    hex(0x6513, 0x6519);
    for (a = 0x5800; a <= 0x5AFF; ++a)
        h = h * 31 + ram[a];
    printf("%08x\n", h);
    if (getenv("PHEENIX_CELLS") && pass_n == atol(getenv("PHEENIX_CELLS")))
        for (a = 0x5800; a <= 0x5AFF; a += 32) {
            printf("C ");
            hex(a, a + 31);
            putchar('\n');
        }
    poke_at(pass_n);
    if (++pass_n > passes)
        exit(0);
    key_at(pass_n);
    bot();
}

uint8_t pressed(uint8_t what)
{
    return strchr(down, "LRFB"[what]) != 0;
}

void beep(uint16_t hl, uint16_t periods)
{
    now += (unsigned long long)(2 * periods - 1) * (4 * hl + 118) + BEEP_REST;
}

void spend(void)
{
    now += 8ull * cost;
    cost = 0;
}

void speaker(uint16_t t) { (void)t; }
void pulse(void) {}
void turn_mark(uint8_t bird) { ++marks[bird]; }
void paint(uint8_t what, uint16_t n) { (void)what; (void)n; }
uint8_t key_font(uint8_t *rom) { *rom = 0; return 0; }
uint8_t ask_controls(void) { return 0; }
uint8_t ask_level(void) { return '1'; }

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");

    if (argc < 5 || !f || fseek(f, 633, SEEK_SET) || fread(ram + 0x5FD4, 1, 7890, f) != 7890)
        return 1;
    fclose(f);
    f = fopen(argv[2], "rb");
    if (!f || fread(rnd_table, 1, 256, f) != 256)
        return 1;
    M(LEVEL) = argv[3][0];
    delay = 10 - 2 * (argv[3][0] - '0');
    controls = 0;
    passes = atol(argv[4]);
    if (argc > 5)
        keys = argv[5];
    if (argc > 6)
        pokes = argv[6];
    key_at(0);
    if (getenv("PHEENIX_BOT")) {
        bot_n = atoi(getenv("PHEENIX_BOT"));
        srand(bot_n);
        bot_file = fopen(getenv("PHEENIX_BOT_KEYS"), "w");
    }
    no_tune = !getenv("PHEENIX_TUNE");
    if (getenv("PHEENIX_DEMO"))
        return demo();
    game_start();
    for (;;) {
        pass();
        pass_delay();
        spend();
        if (over) {
            game_end();
            fprintf(stderr, "%s after %ld passes\n", bot_wins ? "won" : "lost", pass_n);
            printf("H ");
            hex(0x6513, 0x6524);
            exit(0);
        }
    }
}
