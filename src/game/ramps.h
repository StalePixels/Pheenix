/* Indexes of the palettes. tools/art/palette.py writes this file.
 * A ramp is the first of 8 indexes in a row, one for each row of a letter
 * from the top. RAMP_ is in the palette `common`, SPRITE_ in `sprites`. */
#ifndef RAMPS_H
#define RAMPS_H

#define RAMP_WHITE 168
#define RAMP_YELLOW 176
#define RAMP_RED 184
#define RAMP_GREEN 192
#define RAMP_CYAN 200
#define RAMP_BLUE 208
#define RAMP_MAGENTA 216

#define SPRITE_RAMP_YELLOW 168
#define SPRITE_RAMP_WHITE 176
#define SPRITE_RAMP_CYAN 184

#define SPRITE_SHOT 224
#define SPRITE_BARRIER_LIGHT 225
#define SPRITE_BARRIER_DARK 226

#endif
