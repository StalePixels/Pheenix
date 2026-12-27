#ifndef FLOW_H
#define FLOW_H

#include <stdint.h>

/* The whole program after the start-up. It does not return. */
void *game_run(void);
/* Its parts, for the test. */
#ifdef HOST
extern uint8_t no_tune;
#endif
void game_start(void);
void game_end(void);
uint8_t demo(void);

extern uint8_t demo_colour;     /* the text over the attract game; 0: none */

/* main memory, or the test */
void spend(void);               /* the time in cost goes by, and the frames with it */
uint8_t key_font(uint8_t *rom); /* S or T is down; T is the font of the ROM */
uint8_t ask_controls(void);
uint8_t ask_level(void);        /* a digit */

#endif
