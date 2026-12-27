/* Main memory: from the end of the start-up to the start of the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include <z80.h>

#include "mem/mem.h"
#include "spooge.h"
#include "play/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/paint.h"
#include "game/start.h"

#define FIRST 0x5FD4            /* where the tape's code starts */

/* The random numbers are the start of a 48K Spectrum's ROM. NextZXOS has that
 * file on its card, drive C. Without it they are the start of ROM 3, the BASIC
 * that is in the Next: it is another version, with another order. */
static void random_load(void)
{
    uint8_t h;
    uint16_t n = 0;

    errno = 0;
    h = esx_f_open("C:/machines/next/48.rom", ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (!errno) {
        n = esx_f_read(h, rnd_table, 256);
        esx_f_close(h);
    }
    if (n != 256)
        memcpy(rnd_table, (const uint8_t *)0x0000, 256);
}

void game_load(void)
{
    load_group(GROUP_GAME);
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);

    /* ROM 3 for its first bytes and its characters */
    ZXN_NEXTREG(REG_SPECTRUM_128K_MAPPING, 0x03);
    random_load();

    /* no more file calls: the state takes the place of the system variables */
    ZXN_WRITE_MMU2(PAGE_STATE);
    ZXN_WRITE_MMU3(PAGE_STATE + 1);
    memset((void *)0x4000, 0, 0x4000);
    memcpy((void *)ROM_FONT, (const void *)0x3C00, 0x400);
    sp_mmu_slot_map(7, DATA_GAME);
    memcpy((void *)FIRST, SP_PTR(0xE000), LEN_ALL);
    sp_mmu_slot_map(7, 1);

    machine_on();
    paint(P_START, 0);
}
