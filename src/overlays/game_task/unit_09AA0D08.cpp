/* unit_09AA0D08: 0x09AA0D08-0x09AA14C0, overlay game_task.ovl (ULES01213)
 * Bounds (hypothesis): one function, func_09AA0D08_game_task.
 *
 * C++ for the virtual call at vtable +0x6C. Owns two jump tables:
 * jtbl_09C0CBD0 (8 words, inner switch on mode) and jtbl_09C0CBF0
 * (8 words, switch on mode in the first state). Float constants are
 * stored as their s32 bit patterns (sw, not swc1).
 */
#include "unk_sound.h"
#include "unk_main.h"
#include "unk_quest.h"
#include "unk_ui.h"
#include "unk_objects.h"
#include "unk_game.h"
#include "mod.h"

typedef int s32;
typedef unsigned int u32;
typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef float f32;

extern "C" {

extern Unk089CC438 *D_089CC438;
extern Unk089CBBEC *D_089CBBEC;
extern Unk08A631A0 *D_08A631A0;
extern Unk08A62D90 *D_08A62D90;
extern Unk08A62C7C *D_08A62C7C;

extern s32 func_088268E0(Unk089CBBEC *, u16 *);
extern void func_09A6F4C0_game_task(Unk09A652A0 *, s32, s16, s16);
extern void func_088D5C74(Unk09A652A0 *, s32, s32, s32);
extern u8 func_088D6A1C(Unk09A652A0 *, u8);
extern u8 func_08830728(Unk089CBBEC *, s8, s16, s32);
extern u8 func_0884FA5C(Unk089CC438 *, s32);
extern u16 func_088900C4(Unk08A631A0 *, s32);
extern u8 func_088D6A54(Unk09A652A0 *, u8);
extern s32 func_088D72A4(Unk09A652A0 *, u16, s16, u8);
extern s32 func_09AAA720_game_task(Unk09A652A0 *, u16);
extern void func_0886C218(Unk08A62C7C *, Unk09A652A0 *);
extern u8 func_09AAD138_game_task(Unk09A652A0 *);
extern int func_088966C0(Unk089CBBEC *, u16);
extern void func_088862A8(Unk08A62D90 *, s32);
extern void func_09A677F8_game_task(Unk09A652A0 *, s32, s32, s32);
extern void func_09A99ED8_game_task(Unk09A652A0 *);
extern void func_09A67778_game_task(Unk09A652A0 *, u16, s32, s32);
extern u8 func_08864348(float, UnkObj_A_80 *, s32);

#if MOD_FAST_MINING
void mod_fast_mining(UnkObj_A *p);
#endif

void func_09AA0D08_game_task(Unk09A652A0 *o, s32 mode) {
    UnkObj_A *p = (UnkObj_A *)o;
    s32 n;
    s32 flag;
    u8 ok;
    u8 r;

    if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
        func_088268E0(D_089CBBEC, (u16 *)&p->unk64A);
    }
    p->unk2BA = 2;
    switch (p->unk1D5) {
    case 0:
        p->unk1D5 += 1;
        p->unk1D6 = 0;
        p->unk1D7 = 0;
        p->unk3F4 = 0;
        func_09A6F4C0_game_task(o, 0, 0, 0);
        p->unk414 = 60;
        switch (mode) {
#if MOD_FAST_MINING
        case 2:
            if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
                func_08830728(D_089CBBEC, 0, 10, 0);
            }
        case 0:
        case 1:
        case 6:
        case 7:
        default:
            func_088D5C74(o, 0x195, -14, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                *(s32 *)((char *)p + 0x94) = 0x40266666;
                *(s32 *)((char *)p + 0xD4) = 0x40266666;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
#else
        case 0:
        case 1:
        case 6:
        case 7:
        default:
            func_088D5C74(o, 0x195, -14, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                *(s32 *)((char *)p + 0x94) = 0x40266666;
                *(s32 *)((char *)p + 0xD4) = 0x40266666;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
        case 2:
            if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
                func_08830728(D_089CBBEC, 0, 10, 0);
            }
            func_088D5C74(o, 0x195, -14, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                *(s32 *)((char *)p + 0x94) = 0x40266666;
                *(s32 *)((char *)p + 0xD4) = 0x40266666;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
#endif
        case 3:
            func_088D5C74(o, 0x1A3, -6, 0);
            break;
#if MOD_FAST_MINING
        case 4:
        case 5:
            func_088D5C74(o, mode == 4 ? 0x19F : 0x1A2, 0, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                p->unk414 = 40;
                *(s32 *)((char *)p + 0x94) = 0x40333333;
                *(s32 *)((char *)p + 0xD4) = 0x40333333;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
#else
        case 4:
            func_088D5C74(o, 0x19F, 0, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                p->unk414 = 40;
                *(s32 *)((char *)p + 0x94) = 0x40333333;
                *(s32 *)((char *)p + 0xD4) = 0x40333333;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
        case 5:
            func_088D5C74(o, 0x1A2, 0, 0);
            if (func_088D6A1C(o, 0x8B) == 1) {
                p->unk414 = 40;
                *(s32 *)((char *)p + 0x94) = 0x40333333;
                *(s32 *)((char *)p + 0xD4) = 0x40333333;
            } else {
                *(s32 *)((char *)p + 0x94) = 0x400CCCCD;
                *(s32 *)((char *)p + 0xD4) = 0x400CCCCD;
            }
            break;
#endif
        }
        break;
    case 1:
    default:

            if ((s32)(p->unk1E6 == D_089CC438->unk28) == 1) {
#if MOD_FAST_MINING
                if (mode == 4) {
                    mod_fast_mining(p);
                }
#endif
                if (p->unk414 > 0) {
                    p->unk414 -= 1;
                }
                if (p->unk414 == 0 && p->unk1D6 == 0 &&
                    func_0884FA5C(D_089CC438, 1) == 0) {
                    switch (mode) {
                    case 4:
                    case 5:
#if !MOD_FREE_TOOLS /* the tool can break */
                        switch (p->unk694) {
                        case 0x90:
                            n = 3;
                            break;
                        case 0x4C9:
                            n = 3;
                            break;
                        case 0x91:
                            n = 10;
                            break;
                        case 0x92:
                            n = 15;
                            break;
                        case 0x94:
                            n = 3;
                            break;
                        case 0x4CA:
                            n = 3;
                            break;
                        case 0x95:
                            n = 10;
                            break;
                        case 0x96:
                            n = 15;
                            break;
                        default:
                            return;
                        }
                        flag = 0;
                        if (func_088D6A1C(o, 0x8E) == 1) {
                            if ((func_088900C4(D_08A631A0, 1) & 3) == 0) {
                                flag = 1;
                            }
                        } else if (func_088D6A1C(o, 0x8F) == 1) {
                            if ((func_088900C4(D_08A631A0, 1) & 1) == 0) {
                                flag = 1;
                            }
                        }
                        if (func_088900C4(D_08A631A0, 1) % (u16)n <= flag) {
                            ok = 1;
                            if (func_088D6A1C(o, 0x8C) == 1 &&
                                (func_088900C4(D_08A631A0, 1) & 3) == 0) {
                                ok = 0;
                            } else if (func_088D6A1C(o, 0x8D) == 1 &&
                                       (func_088900C4(D_08A631A0, 1) & 1) == 0) {
                                ok = 0;
                            } else if (func_088D6A54(o, 0xD) &&
                                       (func_088900C4(D_08A631A0, 1) & 3) == 0) {
                                ok = 0;
                            }
                            if ((u8)ok == 1) {
                                func_08830728(D_089CBBEC, 1, 0xE, *(s16 *)((char *)p + 0x694));
                                func_088D72A4(o, p->unk694, -1, 0);
                            }
                        }
#endif
                        p->unk1D6 = func_09AAA720_game_task(o, 0);
                        break;
                    case 0:
                    case 1:
                    case 6:
                    default:
                        p->unk1D6 = func_09AAA720_game_task(o, 0);
                        break;
                    case 7:
                        p->unk1D6 = func_09AAA720_game_task(o, 3);
                        break;
                    case 2:
                        func_0886C218(D_08A62C7C, o);
                        break;
                    case 3:
                        p->unk1D6 = func_09AAA720_game_task(o, 1);
                        break;
                    }
                    r = p->unk1D6;
                    if (r == 2 || r == 3 || (s8)r == -1) {
                        Unk08A62D90 *q = D_08A62D90;
                        q->unk2A = 0x36;
                        q->unk14 |= 0x200;
                        q->unk14 &= ~0x400;
                    }
                    p->unk1D6 = 1;
                    return;
                }
                if (p->unk1D6 == 1) {
                    if (func_09AAD138_game_task((Unk09A652A0 *)o) == 1) {
                        o->vfunc_6C(2, 7, 0);
                    }
                }
                if (p->unk414 == 10 && mode == 3) {
                    func_088966C0(D_089CBBEC, 0xD);
                }
                if (mode != 2 && p->unk414 == 8) {
                    func_088862A8(D_08A62D90, 4);
                }
            }

            if ((p->unk80.unk10[0].unk2C & 1) == 0) {
                if (p->unk1D7 == 0) {
                    switch (mode) {
                    case 0:
                    case 2:
                    case 7:
                        func_09A677F8_game_task(o, 0, 10, 0);
                        return;
                    case 3:
                    case 5:
                        func_09A677F8_game_task(o, 0, 6, 0);
                        return;
                    default:
                        func_09A677F8_game_task(o, 0, 4, 0);
                        return;
                    }
                } else {
                    func_09A99ED8_game_task((Unk09A652A0 *)o);
                    func_09A67778_game_task(o, 5, 9, 0);
                }
            } else {
                if (func_08864348(100.0f, &p->unk80, 0) != 0 && mode == 3 &&
                    func_088D6A1C(o, 0x8B) == 1) {
                    func_088D5C74(o, 0x1A3, -8, 0xE0);
                }
            }
        break;
    }
}

#if MOD_FAST_MINING
#define PAD_PRESSED 0xA000 /* square, circle */

/* A press makes the animation 1.5 times faster (up to three times, 2.2 to 7.4), and what is left of the time
 * until the ore as much shorter. The time does not jump over 8, where the pad shakes. */
void mod_fast_mining(UnkObj_A *p) {
    f32 v = p->unk80.unk10[0].unk4;

    if ((p->unk484 & PAD_PRESSED) && v < 5.0f) {
        v *= 1.5f;
        p->unk80.unk10[0].unk4 = v;
        p->unk80.unk10[1].unk4 = v;
        if (p->unk414 > 8) {
            p->unk414 = p->unk414 * 2 / 3;
            if (p->unk414 < 9) {
                p->unk414 = 9;
            }
        }
    }
}
#endif

#if MOD_FREE_TOOLS
extern void mod_label(void *, char *);
extern u16 func_09AA6A18_game_task(UnkObj_A *, f32 *, u16 *, u8 *);

typedef struct Spot {
    f32 x, y, z, r;
    u16 id, left, kind, pad16; /* left: swings; kind: 3 ore, 4 bugs */
} Spot;
extern Spot *func_08869570(Unk08A62C7C *, u16);

/* The three ModPrompt, as code: the unit has no room for data. The last word is thrown away: the
 * compiler puts it behind the return instruction. Item, count 1, text. */
void mod_text_mine(void) { asm { .word 0x00010091
    .word 0x656E694D
    .word 0
    .word 1 } }
void mod_text_bugs(void) { asm { .word 0x00010095
    .word 0x63746143
    .word 0x75422068
    .word 0x00007367
    .word 1 } }
void mod_text_fish(void) { asm { .word 0x00010088
    .word 0x68736946
    .word 0
    .word 1 } }

/* Every frame, for the player of this console, in the place of func_09AA6A18 (which finds fishing spots) */
u16 mod_prompt(UnkObj_A *p, f32 *pos, u16 *angle, u8 *b) {
    u16 point = func_09AA6A18_game_task(p, pos, angle, b);
    void (*t)(void) = 0;
    Spot *e;
    f32 dx, dy, dz;

    if (p->unk280 != 2 && p->unk298 == 0 && !(p->unk410 & 8) && !(p->unk614 & 1)) { /* no weapon in hand, not choosing an item */
        if (point == 0x17) {
            t = mod_text_fish;
        } else if ((e = func_08869570(D_08A62C7C, p->unk29A)) != 0) {
            for (; e->x != -1.0f; e++) { /* the same test as func_09A6F390 */
                dx = p->unk200 - e->x;
                dy = p->unk204 - e->y;
                dz = p->unk208 - e->z;
                if (e->left != 0 && e->kind >= 3 && dy >= -200.0f && dy < 100.0f && dx * dx + dz * dz <= e->r * e->r) {
                    t = e->kind == 3 ? mod_text_mine : mod_text_bugs;
                    break;
                }
            }
        }
    }
    MOD_PROMPT(p) = (ModPrompt *)t;
    MOD_LABEL(p) = mod_label;
    return point;
}
#endif

#if MOD_FAST_MINING
/* Fills the unit up to its original size, 8 bytes each. */
void mod_pad0_09AA0D08(void) {}
void mod_pad1_09AA0D08(void) {}
void mod_pad2_09AA0D08(void) {}
#if MOD_FREE_TOOLS
void mod_pad3_09AA0D08(void) {}
void mod_pad4_09AA0D08(void) {}
void mod_pad5_09AA0D08(void) {}
void mod_pad6_09AA0D08(void) {}
void mod_pad7_09AA0D08(void) {}
void mod_pad8_09AA0D08(void) {}
void mod_pad9_09AA0D08(void) {}
void mod_pad10_09AA0D08(void) {}
#endif
#endif

}
