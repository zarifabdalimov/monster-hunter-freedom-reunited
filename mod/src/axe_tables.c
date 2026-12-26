/* The 71 Switch Axes of Portable 3rd as weapons of this game: records 1151 to 1221, models 553 to 578. The tables of the game are
 * full, so it uses longer copies of them (MOVE), which mod/tools/switch_axe.py writes: model, price, attack, element and the
 * like, what the smith needs, what an axe becomes, sharpness, sounds and names. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_models.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define TABLE(name) extern const u8 axe_##name[]; asm(".section .data\n.align 4\n.globl axe_" #name "\naxe_" #name ":\n.incbin \"build/new_files/axe_" #name ".raw\"\n.align 4\n.text")
TABLE(records);
TABLE(recipes);
TABLE(forge);
TABLE(types);
TABLE(banks);
TABLE(sharp);
TABLE(about);
TABLE(names);
MOVE(records, 0x08959FCC, 24 * MOD_AXE_FIRST, axe_records);
MOVE(recipes, 0x0894F9C4, 28 * MOD_AXE_FIRST, axe_recipes);
MOVE(forge, 0x0894932C, 26 * 817, axe_forge);
MOVE(types, 0x08978488, MOD_AXE_MODELS, axe_types);
MOVE(banks, 0x089A989C, 4 * MOD_AXE_MODELS, axe_banks);
MOVE(about, 0x0899A1FC, 2 * MOD_AXE_FIRST, axe_about);

/* rows of the sharpness of each weapon type; the game has none for type 11 */
static const void *const sharpness[12] = {
    (void *)0x0897900C, (void *)0x0897900C, (void *)0x0897907C, (void *)0x089790EC, (void *)0x0897915C, (void *)0x0897900C,
    (void *)0x089791CC, (void *)0x0897900C, (void *)0x0897907C, (void *)0x089790EC, (void *)0x0897900C, axe_sharp,
};
MOVE(sharpness, 0x0897923C, 4 * 11, sharpness);

/* the texts: list 3 has the names of these weapons, list 4 what they are */
extern char *func_088514AC(void *, int, u16);
static const char *h_text(void *a, int list, u16 n);
HOOK("BOOT.BIN", func_088514AC, h_text);
static const char *h_text(void *a, int list, u16 n) {
    if (list == 3 && n >= MOD_AXE_FIRST && n <= MOD_AXE_FIRST + 71) return (const char *)axe_names + 24 * (n - MOD_AXE_FIRST);
    if (list == 0 && n == 0xFFF1) return "Switch Axe";
    if (list == 4 && n == 0xFFF0) return "An axe that turns into a sword.";
    return ORIG(func_088514AC)(a, list, n);
}

/* the texts of the village have a file of their own */
extern const char *func_09A7B720_lobby_task(void *, int, u16);
static const char *h_lobby_text(void *a, int list, u16 n);
HOOK("lobby_task", func_09A7B720_lobby_task, h_lobby_text);
static const char *h_lobby_text(void *a, int list, u16 n) { return list == 0 && n == 0xFFF1 ? "Switch Axe" : ORIG(func_09A7B720_lobby_task)(a, list, n); }

/* The file of a model. The game has room for 22528 bytes, its largest weapon; ours have up to 23456 and would lose the end, the
 * colours of the texture. All weapons go to the free memory between the heap and our code: the village swaps those of two slots by
 * copying as many bytes as one of them has. */
#define SIZE 0x6000
#define PLACE(player) (0x09DC0000 + SIZE * (player))
extern int func_08866F6C(Unk08A62C5C *, u8, int);
extern int func_088673CC(Unk08A62C5C *, int, u16);
static int h_model(Unk08A62C5C *o, u8 player, int model);
HOOK("BOOT.BIN", func_08866F6C, h_model);
static int h_model(Unk08A62C5C *o, u8 player, int model) {
    int k = player * 8 + 6;

    if (((u8 *)o->unk803D8)[k] == 0) { o->unk80258[k] = PLACE(player); o->unk80318[k] = SIZE; }
    if ((u16)model < MOD_AXE_MODELS) return ORIG(func_08866F6C)(o, player, model);
    if ((func_088673CC(o, MOD_FILES + (u16)model - MOD_AXE_MODELS, k) & 0xFF) != 1) return 0;
    o->unk80408[k] = model + 0xD50; /* the number that the village expects of this model, or it loads it again */
    return 1;
}

/* the shop sells the first of the two families that need no materials of monsters */
PATCH("lobby_task", shop, 0x09B07048, 4, (MOD_AXE_FIRST + 1) << 16 | 5);
PATCH("lobby_task", shop_bone, 0x09B07048 + 64, 4, (MOD_AXE_FIRST + 25) << 16 | 5);
PATCH("lobby_task", shop_end, 0x09B07048 + 68, 4, 0xFFFF);
#endif
