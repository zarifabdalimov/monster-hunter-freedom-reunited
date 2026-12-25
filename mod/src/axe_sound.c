/* The sounds of the Switch Axe of Portable 3rd. A hunter has 117 KB for the recordings of weapon and voice, those of the axe
 * alone have 120: they lie in our code (.incbin), and the Head, which the game reads from file 6658, gets their place. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_sound.h"
typedef int s32;
typedef unsigned int u32;
typedef unsigned short u16;

#define HEAD 6658 /* and 6659, 6660: written by mod/tools/switch_axe.py */
#define MARK 0x53455841
#define MODEL 507

extern s32 func_08880A70(Unk08A62D8C *, s32, u16 *, u16 *, s32, s32);
extern s32 func_0887FF74(Unk08A62D84 *, s32, u32 **, s32);
extern const char axe_recordings[];
asm(".section .data\n.align 6\n.globl axe_recordings\naxe_recordings:\n.incbin \"build/new_files/axe_sound.raw\"\n.align 4\n.text");

/* which bank a weapon model has: Head, recordings */
PATCH("BOOT.BIN", bank, 0x089A989C + 4 * MODEL, 4, HEAD | (HEAD + 1) << 16);

/* loads the banks of a hunter; the table of numbers is the same for all but ours */
static s32 h_load(Unk08A62D8C *o, s32 slot, u16 *heads, u16 *data, s32 table, s32 n);
HOOK("BOOT.BIN", func_08880A70, h_load);
static s32 h_load(Unk08A62D8C *o, s32 slot, u16 *heads, u16 *data, s32 table, s32 n) {
    return ORIG(func_08880A70)(o, slot, heads, data, heads[0] == HEAD ? HEAD + 2 : table, n);
}

/* makes one Head of those of weapon and voice; a recording is found at the memory of the slot + its place */
static s32 h_merge(Unk08A62D84 *o, s32 slot, u32 **heads, s32 n);
HOOK("BOOT.BIN", func_0887FF74, h_merge);
static s32 h_merge(Unk08A62D84 *o, s32 slot, u32 **heads, s32 n) {
    s32 r = ORIG(func_0887FF74)(o, slot, heads, n);

    if (r > 0 && heads[0][3] == MARK) {
        char *head = (char *)o->unk18[slot].unk0;
        u32 *vagi = (u32 *)(head + *(u32 *)(head + 0x1C)), count = *(u32 *)((char *)heads[0] + heads[0][7] + 8) + 1, i;

        for (i = 0; i < count; i++) vagi[4 + 5 * i] += (u32)axe_recordings - o->unk18[slot].unk8;
    }
    return r;
}
#endif
