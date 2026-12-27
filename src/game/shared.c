/* Main memory: what the rules leave for the drawing. */
#include "play/rules.h"
#include "play/flow.h"
#include "game/paint.h"

uint16_t cost;
uint8_t show, hits;
uint16_t hit_cells[HITS];
uint8_t rings[8][5];
uint8_t looks[15];
uint8_t belt_turns;
uint8_t star_at[2];
uint8_t playing;
uint8_t demo_colour;
