/* Sounds of Portable 3rd. A hunter has 117 KB for the recordings of weapon and voice, so ours lie in our code (.incbin) and the
 * Head, which says where each recording is, gets their place. Nothing is loaded for them, two hunters may use them at once.
 * - The Switch Axe: 60 KB of its model, which the game loads, and 67 of the weapon type.
 * - The other weapons keep the bank of this game and get a few more numbers (more_sounds.h). */
#include "moves.h"
#include "more_sounds.h"
#if MOD_SWITCH_AXE || MOD_ANY_MOVES
#include "unk_sound.h"

#define MARK 0x53455841
#define OWN (1 << 30) /* a recording in our code */

extern s32 func_08880A70(Unk08A62D8C *, s32, u16 *, u16 *, s32, s32);
extern s32 func_0887FF74(Unk08A62D84 *, s32, u32 **, s32);
extern void func_0887FCD4(Unk08A62D84 *, s32, u16);

#if MOD_SWITCH_AXE
#define TABLE 6658 /* what a number plays; written by mod/tools/switch_axe.py like the Heads */
extern const char axe_recordings[];
asm(".section .data\n.align 6\n.globl axe_recordings\naxe_recordings:\n.incbin \"build/new_files/axe_sound.raw\"\n.align 4\n.text");
#endif

#if MOD_ANY_MOVES
/* Written by mod/tools/new_moves.py, the places count from its start. entries: 32 bytes each, as in the table of the game */
typedef struct More { u32 count, head, size, entries; } More;
extern const More more_sounds[13];
asm(".section .data\n.align 6\n.globl more_sounds\nmore_sounds:\n.incbin \"build/new_files/more_sounds.raw\"\n.align 4\n.text");
#define IN(place) ((char *)more_sounds + (place))
#define FILE_TABLE 0x1257 /* what a number plays, for the hunters */
#define HUNTERS 2         /* slot of the first of the four */
extern u16 D_089A989C[][2]; /* {Head, recordings} of a weapon model */
extern u8 D_08978488[];     /* its type */
extern u16 func_08851F20(Unk089CC438 *, s32); /* weapon model of a hunter */
static const More *more[4]; /* what the slot of a hunter gets */

static const More *more_of(s32 slot, s32 head) {
    s32 model;
    if (slot < HUNTERS || slot >= HUNTERS + 4) return 0;
    model = func_08851F20(D_089CC438, slot - HUNTERS);
    if (model >= MOD_AXE_MODELS || D_089A989C[model][0] != head || !moves_of(D_08978488[model])) return 0; /* in the village the slot holds other sounds */
    return more_sounds[D_08978488[model]].count ? &more_sounds[D_08978488[model]] : 0;
}
#endif

/* loads the banks of a hunter */
static s32 h_load(Unk08A62D8C *o, s32 slot, u16 *heads, u16 *data, s32 table, s32 n);
HOOK("BOOT.BIN", func_08880A70, h_load);
static s32 h_load(Unk08A62D8C *o, s32 slot, u16 *heads, u16 *data, s32 table, s32 n) {
    s32 r;
#if MOD_SWITCH_AXE
    if (heads[0] >= MOD_FILES && heads[0] != 0xFFFF) table = TABLE;
#endif
    r = ORIG(func_08880A70)(o, slot, heads, data, table, n);
#if MOD_ANY_MOVES
    if (r && slot >= HUNTERS && slot < HUNTERS + 4) more[slot - HUNTERS] = table == FILE_TABLE ? more_of(slot, heads[0]) : 0;
#endif
    return r;
}

/* makes one Head of those of weapon and voice; a recording is found at the memory of the slot + its place */
static s32 h_merge(Unk08A62D84 *o, s32 slot, u32 **heads, s32 n);
HOOK("BOOT.BIN", func_0887FF74, h_merge);
static s32 h_merge(Unk08A62D84 *o, s32 slot, u32 **heads, s32 n) {
    Unk08A62D84_18 *s = &o->unk18[slot];
    s32 r = ORIG(func_0887FF74)(o, slot, heads, n);
    char *head = (char *)s->unk0;

#if MOD_SWITCH_AXE
    if (r > 0 && heads[0][3] == MARK) {
        u32 *vagi = (u32 *)(head + *(u32 *)(head + 0x1C)), count = *(u32 *)((char *)heads[0] + heads[0][7] + 8) + 1, i;

        for (i = 0; i < count; i++) if (vagi[4 + 5 * i] & OWN) vagi[4 + 5 * i] += (u32)axe_recordings - s->unk8 - OWN;
    }
#endif
#if MOD_ANY_MOVES
    if (r > 0 && slot >= HUNTERS && slot < HUNTERS + 4 && more[slot - HUNTERS]) {
        const More *m = more[slot - HUNTERS];
        u32 *all[3], *vagi, i, sum = 0;

        if (n != 2 || r + m->size > (u32)(s->unk4 - s->unk0)) { more[slot - HUNTERS] = 0; return r; } /* hunters 3 and 4 have half the room */
        for (i = 0; i < 2; i++) { all[i] = heads[i]; sum += heads[i][4]; }
        all[2] = (u32 *)IN(m->head);
        r = ORIG(func_0887FF74)(o, slot, all, 3);
        vagi = (u32 *)(head + *(u32 *)(head + 0x1C));
        for (i = 0; i <= vagi[2]; i++) if (vagi[4 + 5 * i] & OWN) vagi[4 + 5 * i] += (u32)more_sounds - s->unk8 - OWN - sum; /* the game added the sum */
    }
#endif
    return r;
}

#if MOD_ANY_MOVES
/* the last step of loading: the table of numbers is there, ours go behind */
static void h_table(Unk08A62D84 *o, s32 slot, u16 file);
HOOK("BOOT.BIN", func_0887FCD4, h_table);
static void h_table(Unk08A62D84 *o, s32 slot, u16 file) {
    ORIG(func_0887FCD4)(o, slot, file);
    if (file == FILE_TABLE && slot >= HUNTERS && slot < HUNTERS + 4 && more[slot - HUNTERS]) {
        const More *m = more[slot - HUNTERS];
        u32 *table = (u32 *)o->unk18[slot].unk4, *from = (u32 *)IN(m->entries), i;

        for (i = 0; i < 8 * m->count; i++) table[4 + 8 * MORE_SOUNDS + i] = from[i];
        table[3] = MORE_SOUNDS + m->count; table[2] = 32 * table[3];
    }
}
#endif
#endif
