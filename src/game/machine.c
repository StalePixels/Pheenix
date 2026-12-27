/* The clock, the keys, and the sound of the rules.
 *
 * The rules add up the time of the original in `cost`. spend() lets that time
 * go by: for each frame that is over, it shows a picture and waits for the
 * interrupt. When the program is late, it leaves out pictures and not time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "play/rules.h"
#include "play/flow.h"
#include "game/pages.h"
#include "game/paint.h"
#include "game/machine.h"

/* A frame in units of 8 T-states of 3.5 MHz: the lines of the Next's own video
 * timing at 3.5 MHz. */
#define FRAME_50 8863           /* 311 lines of 228 T-states */
#define FRAME_60 7524           /* 264 lines of 228 T-states */

volatile uint8_t frames;
uint8_t sixty, frame_no, bird_gap[15], bomb_gap, between;
uint16_t shown, missed;
uint8_t rnd_table[256];

static uint16_t frame_time, clock;
static uint8_t seen, bird_time[15], bomb_time;

/* --- the interrupts --------------------------------------------------------*/

/* 32-byte aligned, inside this. */
static uint8_t vectors[63];
void frame_isr(void);
void note_isr(void);

void machine_on(void)
{
    uint8_t *v = (uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0);

    sp_irq_im2_on(v, 0);
    intrinsic_di();
    *(uint16_t *)(v + 22) = (uint16_t)frame_isr;
    *(uint16_t *)(v + 6) = (uint16_t)note_isr;  /* CTC channel 0 */
    ZXN_NEXTREG(REG_INTERRUPT_ENABLE_1, 0x01);
    sixty = sp_video_is_60hz();
    frame_time = sixty ? FRAME_60 : FRAME_50;
    intrinsic_ei();
}

/* --- time ------------------------------------------------------------------*/

static void frame_over(void)
{
    ++frame_no;
    ++seen;
    if ((int8_t)(frames - seen) >= 0) {
        /* late: this frame has begun already */
        ++missed;
        if ((uint8_t)(frames - seen) > 12)
            seen = frames;
        return;
    }
    paint(P_MAKE, 0);
    /* the interrupt can have come while the picture was made */
    while ((int8_t)(frames - seen) < 0)
        ;
    paint(P_SHOW, 0);
    ++shown;
}

static uint16_t after_sound;    /* the time since the last sound ended, without what is in cost */
static uint16_t cost_then;      /* cost at the end of the last sound */

void spend(void)
{
    uint16_t c = cost, to, quarter = cost >> 2, rest;

    rest = c - cost_then;
    after_sound = after_sound + rest < rest ? 0xFFFF : after_sound + rest;
    cost_then = 0;
    cost = 0;
    for (;;) {
        to = frame_time - clock;
        if (c < to)
            break;
        c -= to;
        clock = 0;
        rest = c;
        for (between = 0; between != 3 && rest > quarter; ++between)
            rest -= quarter;
        frame_over();
    }
    clock += c;
}

void turn_mark(uint8_t bird)
{
    bird_gap[bird] = frame_no - bird_time[bird];
    bird_time[bird] = frame_no;
}

void pass_mark(void)
{
    if (!phase) {
        bomb_gap = frame_no - bomb_time;
        bomb_time = frame_no;
    }
}

/* --- sound -----------------------------------------------------------------*/

/* A note in the ring: wait `ticks`, then the speaker changes, `edges` times. With
 * no edges it is a pause. A tick is 2 T-states of 3.5 MHz, 16 of 28 MHz. */
#define notes ((uint8_t *)NOTES)        /* 256 low bytes of ticks, 256 high, then edges */
extern volatile uint8_t note_in, note_out, note_busy;
void note_start(void);          /* sound.asm */

static uint16_t held;

static void note(uint16_t ticks, uint16_t edges)
{
    uint8_t *p = notes + note_in;

    p[0] = (uint8_t)ticks;
    p[256] = (uint8_t)(ticks >> 8);
    p[512] = (uint8_t)edges;
    p[768] = (uint8_t)(edges >> 8);
    ++note_in;
}

/* The time from the end of the last sound to this one. After a silence it is
 * the time from the start of this frame. */
static uint16_t pause(void)
{
    uint16_t t = cost - cost_then;

    if (note_busy)
        t = t + after_sound < t ? 0xFFFF : t + after_sound;
    else
        t = cost + clock;
    after_sound = 0;
    return t > 16000 ? 64000 : t << 2;
}

static void note_end(void)
{
    cost_then = cost;
    if (!note_busy)
        note_start();
}

void beep(uint16_t hl, uint16_t periods)
{
    uint16_t half = 2 * hl + 59, edges = 2 * periods - 1;

    if (held) {
        /* the speaker is on already: the first change is down */
        note(held + BEEP_REST / 2 + half, 1);
        note(half, edges - 1);
        held = 0;
    } else {
        note(pause() + BEEP_REST / 2, 1);
        note(half, edges);
    }
    if (edges < 6) {
        cost += ((uint16_t)((uint8_t)edges * half) >> 2) + BEEP_REST / 8;
    } else {
        uint32_t t = ((uint32_t)edges * half >> 2) + BEEP_REST / 8;
        while (t > 0x4000) {
            cost += 0x4000;
            t -= 0x4000;
            note_end();
            spend();
        }
        cost += (uint16_t)t;
    }
    note_end();
}

void speaker(uint16_t t)
{
    note(pause(), 1);
    cost_then = cost;
    held = t;
}

void pulse(void)
{
    note(pause(), 1);
    note(400, 1);
    note_end();
}

/* --- keys ------------------------------------------------------------------*/

#define row(high) ((uint8_t)~z80_inp((uint16_t)(high) << 8 | 0xFE))
#define kempston() (z80_inp(0x001F))

static const uint8_t keyboard[4][2] = { { 0xFE, 0x01 }, { 0xFE, 0x02 }, { 0x7F, 0x01 }, { 0xBF, 0x01 } };
static const uint8_t agf[4][2] = { { 0xF7, 0x10 }, { 0xEF, 0x04 }, { 0xEF, 0x01 }, { 0xEF, 0x10 } };
static const uint8_t stick[4] = { 0x02, 0x01, 0x10, 0x04 };

uint8_t pressed(uint8_t what)
{
    const uint8_t *k;

    if (controls == 2) {
        uint8_t v = kempston();
        /* both ways at once is no way */
        if (what < 2 && (v & 3) == 3)
            return 0;
        return v & stick[what];
    }
    k = controls ? agf[what] : keyboard[what];
    return row(k[0]) & k[1];
}

/* The original looks at S and at G. */
uint8_t key_font(uint8_t *rom)
{
    uint8_t v = row(0xFD);

    *rom = !(v & 0x02);
    return v & 0x12;
}

static void still(void)
{
    cost = frame_time;
    spend();
}

uint8_t ask_controls(void)
{
    for (;;) {
        if (row(0xBF) & 0x04)
            return 2;
        if (row(0xFD) & 0x01)
            return 1;
        if (row(0x7F) & 0x10)
            return 0;
        still();
    }
}

uint8_t ask_level(void)
{
    uint8_t v, n;

    for (;;) {
        v = row(0xF7) & 0x1F;
        for (n = '1'; v; ++n, v >>= 1)
            if (v & 1)
                return n;
        still();
    }
}

/* --- the bank of the drawing -----------------------------------------------*/

void paint(uint8_t what, uint16_t n)
{
    static paint_t p;

    p.what = what;
    p.n = n;
    sp_far16_ptr(paint_entry, &p, SP_BANK16(BANK_PAINT));
}
