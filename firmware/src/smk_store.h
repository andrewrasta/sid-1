/* SPDX-License-Identifier: GPL-3.0-only
 * Ported to the M-Vave SMK-37 by andrii.tsyhanok (ra5ta). */
/* SID-1's flash data on the M-Vave SMK-37 (BOARD_SMK37; platform.c includes this instead of its FM-1 lines).
 * On the FM-1 the settings sit at 0xFC000 and the library / kit at 0xA7000..0xB0000: on the SMK 0xFC000 is the
 * protected USR area (stock resources, kept for the way back to stock) and 0xAF000 is the owner tag, so they move
 * into the store window FL_DATA 0x9D000..0xBAFFF (the stock VM):
 *   0x9D000          settings (4 KiB), the same sector format as on the FM-1
 *   0x9E000..0xA1FFF patch library (12 KiB) + parts setup at 0xA1000 (4 KiB)
 *   0xA2000..0xA6FFF sample kit (20 KiB)
 *   0xAF000          owner tag "SMK37DATA" + SID1_DATA_FAMILY: another firmware's data here is cleared, never parsed
 * The rest of FL_DATA and all of USRFLASH (0xC2000..0xEAFFF, the stock key / knob mapping) stay untouched.
 * Calibration (0xC1000), BT pairing, USR and key_mac are never in reach: FL_RANGE_OK below is the app's allow-list,
 * and the RAM flash driver also refuses every protected range on its own (FL_GUARD, fm1_flash_map.h). */
#pragma once
#include <stdint.h>

#define SETTINGS_AT 0x0009D000u                 /* one 4 KiB sector */
#define STORE_AT 0x0009E000u                    /* the patch library (3 sectors) + parts setup (last sector, 0xA1000) */
#define STORE_LEN (16u * 1024u)
#define KIT_AT 0x000A2000u                      /* the sample kit, after the library (to 0xA7000) */
#define KIT_LEN (20u * 1024u)
#define OWNER_AT 0x000AF000u                    /* the store's owner tag (the kit's place for it) */
#ifndef SID1_DATA_FAMILY
#define SID1_DATA_FAMILY "SID1"                 /* (tools/build.py sets it: SMK_DATA_FAMILY) */
#endif
#define FL_RANGE_OK(off, n) (FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, SETTINGS_AT, SETTINGS_AT + 0x1000u) || \
                             FL_IN(off, n, STORE_AT, STORE_AT + STORE_LEN) || FL_IN(off, n, KIT_AT, KIT_AT + KIT_LEN) || \
                             FL_IN(off, n, OWNER_AT, OWNER_AT + 0x1000u))
#include "fm1_flash_map.h"

#if !BOARD_SMK37
#error "smk_store.h is the SMK-37 layout (BOARD_SMK37)"
#endif
_Static_assert(SETTINGS_AT >= FL_DATA_LO && SETTINGS_AT + 0x1000u <= STORE_AT, "SMK store: settings outside FL_DATA");
_Static_assert(STORE_AT + STORE_LEN <= KIT_AT && KIT_AT + KIT_LEN <= OWNER_AT, "SMK store: library/kit outside FL_DATA");
_Static_assert(OWNER_AT + 0x1000u <= FL_DATA_HI, "SMK store: the owner tag outside FL_DATA");
_Static_assert(FL_WIN_SAFE(SETTINGS_AT, OWNER_AT + 0x1000u), "SMK store: overlaps a protected range");
_Static_assert(OWNER_AT + 0x1000u <= FL_OTA_LO && FL_OTA_HI <= FL_CAL_LO, "SMK store: below the update area and BTIF");
_Static_assert(OWNER_AT + 0x1000u <= 0xC2000u, "SMK store: never in USRFLASH (the stock mapping)");
_Static_assert(sizeof SID1_DATA_FAMILY - 1u >= 1u && sizeof SID1_DATA_FAMILY - 1u <= 7u, "SMK store: family 1..7 characters");

/* the 16-byte owner tag: "SMK37DATA" + the family, zero padded (a 7-letter family fills it, no NUL) */
static void smk_owner_tag(uint8_t tag[16])
{
    static const char FAM[] = SID1_DATA_FAMILY;
    uint32_t i;
    for (i = 0; i < 16u; i++)
        tag[i] = i < 9u ? (uint8_t)"SMK37DATA"[i] : i - 9u < sizeof FAM - 1u ? (uint8_t)FAM[i - 9u] : 0u;
}
