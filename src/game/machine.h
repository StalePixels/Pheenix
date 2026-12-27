/* Main memory: the clock, the keys and the sound. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* --- for the start ---------------------------------------------------------*/

/* The interrupts. The state pages must be in place. */
void machine_on(void);

/* --- for the drawing -------------------------------------------------------*/

extern volatile uint8_t frames; /* counts in the interrupt */
extern uint8_t frame_no;        /* counts the frames of the original's time */
extern uint8_t bird_gap[15];    /* frames between the last two turns of a bird */
extern uint8_t sixty;          /* the video runs at 60 Hz */
extern uint8_t bomb_gap;        /* and between two moves of a bomb */
extern uint8_t between;         /* quarters of a pass that this frame is before the state */

/* What a test reads: pictures shown, and frames that had none. */
extern uint16_t shown, missed;

#endif
