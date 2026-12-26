/* The icons of the Switch Axe. mod/tools/switch_axe.py draws them into the free half of the second sheet of file 5355. Fifteen
 * functions read the table of sprites D_089391A8 (12 bytes each), which has no room behind it. Ours lie further on, in the empty recipes
 * of the unused weapons 734 and 735: the distance is 0x24B3 sprites, so a number reaches them from everywhere. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_ui.h"
typedef int s32;
typedef unsigned char u8;
typedef unsigned short u16;

enum { LARGE = 0x24B3, SMALL }; /* menus, lists; the third one: beside the name of a hunter */
#define SPRITE(name, n, u, v, w, h)                                                      \
    PATCH("BOOT.BIN", name##_place, 0x089391A8 + 12 * (n), 4, (u) | (v) << 16);          \
    PATCH("BOOT.BIN", name##_size, 0x089391A8 + 12 * (n) + 4, 4, (w) | (h) << 16);       \
    PATCH("BOOT.BIN", name##_sheet, 0x089391A8 + 12 * (n) + 8, 4, 0x8001 | 11 << 16) /* 11: palette */
SPRITE(large, 0x24B3, 0, 72, 24, 24);
SPRITE(small, 0x24B4, 24, 72, 16, 16);
SPRITE(hud, 0x24B5, 40, 72, 12, 16);
PATCH("BOOT.BIN", hud_icon, 0x0893AE68 + 22, 2, 0x24B5);

extern const struct { u16 model; u8 rest[22]; } axe_records[]; /* axe_tables.c */
extern s32 func_0883029C(Unk089CBBEC *, u8 *, s32);

/* the icon of a piece of equipment {-, kind, record}; small: the one for lists */
static s32 h_icon(Unk089CBBEC *ui, u8 *item, s32 small);
HOOK("BOOT.BIN", func_0883029C, h_icon);
static s32 h_icon(Unk089CBBEC *ui, u8 *item, s32 small) {
    u16 id = *(u16 *)(item + 2);

    if (item[1] == 5 && id <= 0x5DC && IS_AXE_MODEL(axe_records[id].model)) return (u8)small ? SMALL : LARGE;
    return ORIG(func_0883029C)(ui, item, small);
}
#endif
