/* unit_09AA2F78: 0x09AA2F78-0x09AA3228, overlay game_task.ovl (ULES01213)
 *
 * Bounds (hypothesis): one function, func_09AA2F78_game_task.
 */
#include "unk_ui.h"
#include "unk_game.h"
#include "unk_objects.h"
#include "mod.h"

typedef int s32;
typedef short s16;
typedef unsigned short u16;
typedef unsigned char u8;
typedef float f32;

extern Unk089CC438 *D_089CC438;
extern Unk089CBBEC *D_089CBBEC;
extern s32 func_088268E0(Unk089CBBEC *, u16 *);
extern void func_09A6F4C0_game_task(UnkObj_A *obj, s32 arg1, s16 a, s16 b);
extern void func_088D5C74(UnkObj_A *, s32, s32, s32);
extern void func_09A67778_game_task(UnkObj_A *, u16, s32, s32);
extern void func_09A677F8_game_task(UnkObj_A *, s32, s32, s32);
extern u8 func_088D6A1C(UnkObj_A *, u8);
extern u8 func_08864348(float, UnkObj_A_80 *, s32);
extern u8 func_08864408(float, UnkObj_A_80 *, s32);

#if MOD_DRINK_WALK
/* The unit keeps its size (684 bytes): the function below is the original one without its repeated code,
 * which leaves the room for mod_drink_walk. */
extern s32 func_09AA5EB0_game_task(UnkObj_A *);
extern void func_09A8B478_game_task(UnkObj_A *);
extern void func_088D5C2C(UnkObj_A *, s32, s32, s32, s32);

#define ANIM_DRINK 0x196 /* for food too: its own one is 0x1A0 */
#define LEGS_IDLE 1
#define LEGS_WALK 0x31

void mod_drink_walk(UnkObj_A *p);

void func_09AA2F78_game_task(UnkObj_A *p, s32 a1) {
    s32 local = p->unk1E6 == D_089CC438->unk28;
    s32 v; /* a float, as an integer: a float constant would add data to the module */

    if (local) {
        func_088268E0(D_089CBBEC, (u16 *)((char *)p + 0x64A));
    }
    if (p->unk1D5 == 0) {
        p->unk1D5 = 1;
        p->unk1D6 = 0;
        p->unk1D7 = 0;
        func_09A6F4C0_game_task(p, 0, 0, 0);
        func_088D5C74(p, ANIM_DRINK, 4, 0);
        p->unk3F4 = 0;
        return;
    }
    /* track 1, the upper body: the legs may be walking */
    if (!(p->unk80.unk10[1].unk2C & 1)) {
        if (local) {
            func_09A67778_game_task(p, 0, a1 == 0 ? 0x75 : 0x71, 0);
        } else {
            func_09A677F8_game_task(p, 0, 4, 0);
        }
        return;
    }
    /* skill that makes eating longer: goes back a few times */
    if (a1 == 1 && func_088D6A1C(p, 0xAE) == 1 && func_08864348(62.0f, &p->unk80, 1) != 0 && p->unk1D6 < 4) {
        p->unk1D6 = p->unk1D6 + 1;
        p->unk1D7 = 1;
        func_088D5C74(p, ANIM_DRINK, 4, 0x34);
    }
    v = 0x40000000; /* 2.0 */
    if (func_088D6A1C(p, 0xAD) == 1) {
        v = 0x4059999A; /* 3.4 */
    }
    if (local) {
        mod_drink_walk(p);
    }
    *(s32 *)&p->unk69C = v - 0x800000; /* v / 2: func_088D5C7C sets the speed from it while the legs walk */
    *(s32 *)&p->unk80.unk10[0].unk4 = v;
    *(s32 *)&p->unk80.unk10[1].unk4 = v;
}

/* Legs (track 0) from the stick; the upper body goes on drinking or eating. Only for the player of this console. */
void mod_drink_walk(UnkObj_A *p) {
    s32 legs;

    if (func_09AA5EB0_game_task(p) != 0) {
        func_09A8B478_game_task(p); /* turn to the direction of the stick */
        legs = LEGS_WALK;
    } else if (p->unk324 == LEGS_WALK) {
        legs = LEGS_IDLE;
    } else {
        return;
    }
    if (p->unk324 != legs) {
        func_088D5C2C(p, legs, 4, 0, 0);
    }
}

/* Fills the unit up to its original size, 8 bytes each. These 128 bytes are free for more code. */
#define PAD(n) void mod_pad##n##_09AA2F78(void) {}
PAD(0) PAD(1) PAD(2) PAD(3) PAD(4) PAD(5) PAD(6) PAD(7)
PAD(8) PAD(9) PAD(10) PAD(11) PAD(12) PAD(13) PAD(14) PAD(15)
#else
void func_09AA2F78_game_task(UnkObj_A *p, s32 a1) {
    s32 flag;
    s32 v;

    if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
        func_088268E0(D_089CBBEC, (u16 *)((char *)p + 0x64A));
    }
    switch (p->unk1D5) {
    case 0:
        p->unk1D5 = p->unk1D5 + 1;
        p->unk1D6 = 0;
        p->unk1D7 = 0;
        func_09A6F4C0_game_task(p, 0, 0, 0);
        if (a1 != 1) {
            func_088D5C74(p, 0x196, 4, 0);
        } else {
            func_088D5C74(p, 0x1A0, 4, 0);
        }
        p->unk3F4 = 0;
        return;
    case 1:
        break;
    }
    if (!(p->unk80.unk10[0].unk2C & 1)) {
        if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
            if (a1 == 0) {
                func_09A67778_game_task(p, 0, 0x75, 0);
            } else {
                func_09A67778_game_task(p, 0, 0x71, 0);
            }
        } else {
            func_09A677F8_game_task(p, 0, 4, 0);
        }
    } else if (a1 == 1) {
        if ((u8)func_088D6A1C(p, 0xAE) == 1) {
            if ((u8)func_08864348(62.0f, &p->unk80, 0) != 0 && p->unk1D6 < 4) {
                p->unk1D6 = p->unk1D6 + 1;
                p->unk1D7 = 1;
                func_088D5C74(p, 0x1A0, 4, 0x34);
            }
        }
        if ((u8)func_08864408(38.0f, &p->unk80, 0) != 0 && (u8)func_08864408(180.0f, &p->unk80, 0) == 0) {
            flag = 1;
        } else {
            flag = 0;
        }
        if ((u8)flag && (u8)func_088D6A1C(p, 0xAD) == 1) {
            v = 0x40666666;
            *(s32 *)&p->unk80.unk10[0].unk4 = v;
            *(s32 *)((char *)p + 0xD4) = v;
        } else {
            v = 0x40000000;
            *(s32 *)&p->unk80.unk10[0].unk4 = v;
            *(s32 *)((char *)p + 0xD4) = v;
        }
    } else {
        if ((u8)func_088D6A1C(p, 0xAD) == 1) {
            v = 0x4059999A;
            *(s32 *)&p->unk80.unk10[0].unk4 = v;
            *(s32 *)((char *)p + 0xD4) = v;
        } else {
            v = 0x40000000;
            *(s32 *)&p->unk80.unk10[0].unk4 = v;
            *(s32 *)((char *)p + 0xD4) = v;
        }
    }
}
#endif
