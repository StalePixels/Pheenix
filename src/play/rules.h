/* The rules of a pass, and what they ask of the rest of the program. */
#ifndef RULES_H
#define RULES_H

#include "game/state.h"
#include "play/cost.h"

/* The time of the original, in units of 8 T-states of 3.5 MHz. COST adds the
 * time of ranges of its code: T, J and R as tools/map/cost.py says, in eighths
 * of a T-state. */
extern uint16_t cost;
#define T(a, b) (uint32_t)T_##a##_##b
#define J(a, b) (uint32_t)J_##a##_##b
#define R(a, b) (uint32_t)R_##a##_##b
#define COST(t) (cost += (uint16_t)(((t) + 32) >> 6))
/* n times a path, for an n that the compiler does not know. */
#define COSTS(n, t) (cost += (uint16_t)(uint8_t)(n) * (uint16_t)(((t) + 32) >> 6))

/* rules.c */
void pass(void);                /* one turn of the main loop without its delay */
void pass_delay(void);
void points_add(void);          /* the digits at POINTS */
void ship_start(void);
uint8_t rnd(void);
void bird_off(uint16_t screen); /* the cells of a bird are empty */
void colour_run(uint16_t at, uint8_t n, uint8_t colour);

/* flow.c */
void life_or_wave_end(void);
void next_wave(void);

/* What the drawing has to do. The rules set these and never read them. */
#define SHOW_SCORE  0x02
#define SHOW_PANEL  0x04
#define SHOW_BOSS   0x08
#define SHOW_OVER   0x10
extern uint8_t show;
#define HITS 8
extern uint16_t hit_cells[HITS]; /* cells of the mothership that a shot has changed */
extern uint8_t hits;
extern uint8_t belt_turns;     /* cells that the belt has moved, modulo 18 */
extern uint8_t rings[8][5];     /* the pieces of the ship: picture + 1 by distance and way */

#define LOOK_NONE 255           /* it has not moved yet, and nobody sees it */
#define LOOK_EGG 2              /* 0 and 1 are the two pictures of a bird; 2 to 4 the eggs */
extern uint8_t looks[15];

/* main memory, or the test */
enum { LEFT, RIGHT, FIRE, BARRIER };
uint8_t pressed(uint8_t what);
extern uint8_t rnd_table[256];
/* The ROM's BEEPER: the speaker goes on almost at once, so the first period has
 * only its second half. It takes periods * (8 * hl + 236) - (4 * hl + 118) + BEEP_REST
 * T-states. */
#define BEEP_REST 170
void beep(uint16_t hl, uint16_t periods);       /* periods: DE + 1 */
void speaker(uint16_t t);       /* the speaker goes on, and is still on t times 2 T-states later, when beep starts */
void pulse(void);               /* the noise of the ship */
void turn_mark(uint8_t bird);   /* a bird has its turn now */
void pass_mark(void);           /* the original counts a pass here */

#endif
