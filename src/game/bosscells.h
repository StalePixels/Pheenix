/* The cells of the mothership. tools/art/boss.py writes this file.
 * A number is a picture after PIC_BOSS_C000, 8 x 8 pixels. BOSS_NONE has no
 * picture: the dark behind, or the pilot. tools/art/README.md says how to use
 * the tables. Include it in one C file. */
#ifndef BOSSCELLS_H
#define BOSSCELLS_H

#include <stdint.h>

#define BOSS_ROW 4
#define BOSS_COLUMN 7
#define BOSS_ROWS 10
#define BOSS_COLUMNS 18
#define BOSS_BELT_ROW 9
#define BOSS_HULL_ROW 10
#define BOSS_NONE 255

/* The belt: a cell with a window, the two without, and any of them after a hit. */
#define BOSS_BELT_WINDOW 100
#define BOSS_BELT_PLATE1 101
#define BOSS_BELT_PLATE2 102
#define BOSS_BELT_HIT 103

/* Goes over a whole hull cell when the cell under it opens. */
#define BOSS_NOTCH 141

/* The index of the 4 pixels that move up the shaft. */
#define BOSS_PULSE 63

/* The ship with no damage, from BOSS_ROW and BOSS_COLUMN. */
static const uint8_t boss_cells[10][BOSS_COLUMNS] = {
    { 255, 255, 255, 255, 255, 255, 255, 255,   0,   1, 255, 255, 255, 255, 255, 255, 255, 255 },
    { 255, 255, 255, 255, 255, 255, 255, 255,   2,   3, 255, 255, 255, 255, 255, 255, 255, 255 },
    { 255, 255, 255,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15, 255, 255, 255 },
    { 255, 255,  16,  17,  18,  19,  20,  21, 255, 255,  22,  23,  24,  25,  26,  27, 255, 255 },
    { 255,  28,  29,  30,  31,  32,  33,  34, 255, 255,  35,  36,  37,  38,  39,  40,  41, 255 },
    { 100, 101, 102, 100, 101, 102, 100, 101, 102, 100, 101, 102, 100, 101, 102, 100, 101, 102 },
    {  42,  60,  61,  62,  63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  59 },
    { 255,  43,  76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  58, 255 },
    { 255, 255,  44,  45,  90,  91,  92,  93,  94,  95,  96,  97,  98,  99,  56,  57, 255, 255 },
    { 255, 255, 255, 255,  46,  47,  48,  49,  50,  51,  52,  53,  54,  55, 255, 255, 255, 255 }
};

/* The hull after one hit, from BOSS_HULL_ROW. BOSS_NONE opens at the first hit. */
static const uint8_t boss_hit[3][BOSS_COLUMNS] = {
    { 255, 106, 107, 108, 109, 110, 111, 112, 111, 113, 114, 115, 116, 117, 118, 119, 120, 255 },
    { 255, 255, 121, 122, 121, 123, 124, 125, 104, 104, 126, 127, 128, 129, 130, 131, 255, 255 },
    { 255, 255, 255, 104, 132, 104, 133, 134, 135, 136, 137, 138, 139, 140, 105, 255, 255, 255 }
};

#endif
