/* What the drawing does when the rules, the menus or the title ask for it. */
#ifndef PAINT_H
#define PAINT_H

#include <stdint.h>

enum {
    P_START,        /* once: the colours, Layer 2 on */
    P_EMPTY,        /* an empty screen, no sprites, the colours of `common` */
    P_TITLE,        /* the title without its name */
    P_BRICK,        /* brick n of the name */
    P_BRICKS_COLOUR, /* all bricks in colour n */
    P_KEYS,         /* the question for the controls */
    P_HELP,
    P_LEVEL,
    P_RING,         /* ring n of the frame before a wave; 128: the ring goes */
    P_STARS,        /* two stars come in at the top, at the columns in star_at, in n times
                     * 512 T-states */
    P_CLEAR,        /* an empty Layer 2 */
    P_WAVE,         /* the birds of the wave, and play starts */
    P_PILOT,        /* the screen after the last hit */
    P_MAKE,         /* everything for the next frame of play */
    P_SHOW,         /* the frame has begun: show it */
    P_PILOT_COLOURS /* rings 0 to n >> 8, the first in colour n & 63, each next one up */
};

typedef struct {
    uint8_t what;
    uint16_t n;
} paint_t;

/* Bank paint. The request is in main memory. */
void *paint_entry(void *request);

/* Main memory: calls the bank. */
void paint(uint8_t what, uint16_t n);
extern uint8_t star_at[2];
/* The things of the state are on the screen. */
extern uint8_t playing;

#endif
