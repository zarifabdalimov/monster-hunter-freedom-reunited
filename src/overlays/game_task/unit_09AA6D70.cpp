/* unit_09AA6D70: 0x09AA6D70-0x09AA73A8, overlay game_task.ovl (ULES01213)
 *
 * Bounds (hypothesis): one function, func_09AA6D70_game_task.
 */
#include "unk_objects.h"
#include "unk_sound.h"
#include "unk_quest.h"
#include "unk_game.h"
#include "mod.h"
#if MOD_FREE_TOOLS
#include "unk_camera.h"
#include "unk_text.h"
#endif

/* func_09AA6D70_game_task (game_task.ovl, ULES01213): C++ for the virtual
 * calls at vtable +0x6C. */
#pragma optimize_for_size off

typedef int s32;
typedef unsigned int u32;
typedef short s16;
typedef unsigned short u16;
typedef unsigned char u8;
typedef float f32;

typedef struct Vec {
    f32 x, y, z, w;
} __attribute__((aligned(16))) Vec;


extern "C" {

extern Unk089CC438 *D_089CC438;
extern Unk08A62C7C *D_08A62C7C;
extern Unk08A62D8C *D_08A62D8C;

extern s32 func_09AA6B88_game_task(Unk09A652A0 *);
extern s32 func_09AA6C70_game_task(Unk09A652A0 *);
extern s32 func_09A6F390_game_task(Unk09A652A0 *, s16 *, Vec *);
extern u16 func_09AA6A18_game_task(Unk09A652A0 *, f32 *, u16 *, u8 *);
extern void func_09AA73A8_game_task(Unk09A652A0 *, s32);
extern u16 *func_08856884(Unk089CC438 *, s32);
extern s32 func_08883988(Unk08A62D8C *, s32, s32, s32, s32, s32, s32, s32, u8);
extern u16 func_0886CF78(Unk08A62C7C *, Unk09A652A0 *);

static inline void vec_normalize(Vec *v) {
    asm {
        lv.q C000, 0(v)
        vdot.t S010, C000, C000
        vzero.s S011
        vcmp.s ez, S010, S010
        nop
        vrsq.s S010, S010
        vcmovt.s S010, S011, 0
        vpfxd [-1:1],[-1:1],[-1:1],[-1:1]
        vscl.t C000, C000, S010
        sv.q C000, 0(v)
    }
}

/* The compiler's assembler has no syntax for these prefixes and constant. */
#define VPFXS_ABS .word 0xDC000FE4
#define VPFXS_TWO .word 0xDC00F0AA
#define VPFXS_NEG_Y .word 0xDC0200E4
#define VPFXT_ABS .word 0xDD000FE4
#define VPFXT_HALF .word 0xDD00F0FF
#define VPFXD_SAT_Y .word 0xDE000004
#define VFIM_S010_M1 .word 0xDF81BC00

static inline f32 atan2_vfpu(f32 y, f32 x) {
    f32 r;
    f32 *pr = &r;
    f32 *py = &y;
    f32 *px = &x;
    asm {
        .set noreorder
        lv.s S000, 0(py)
        lv.s S001, 0(px)
        vcmp.p es, C000, C000
        bvt 4, special
        vzero.s S002
        vcmp.s ge, S001, S002
        vcst.s S010, VFPU_PI
        vcmovt.s S010, S002, 0
        vcmp.s ez, S000, S000
        bvt 0, done
        vcst.s S002, VFPU_PI_2
        vrcp.s S003, S001
        vmul.s S003, S000, S003
        vcmp.s en, S003, S003
        bvt 0, done
        vmov.s S010, S003
        vcmp.s es, S003, S003
        bvtl 0, quadrant
        vsgn.s S010, S000
        vmul.s S011, S003, S003
        vcmp.s es, S011, S011
        bvt 0, overflow
        vone.s S003
        VPFXS_ABS
        vcmp.s lt, S010, S003
        vadd.s S003, S011, S003
        bvfl 0, steep
        vrcp.s S003, S003
        vrsq.s S003, S003
        vmul.s S010, S010, S003
        b quadrant
        vasin.s S010, S010
    special:
        vcmp.p en, C000, C000
        VFIM_S010_M1
        bvt 4, done
        vrsq.s S010, S010
        vcmp.p ei, C000, C000
        bvt 5, both_inf
        nop
        vi2f.s S000, S000, 0
        VPFXT_HALF
        vadd.s S000, S000, S000
        vsgn.s S000, S000
        vcst.s S002, VFPU_PI_2
        bvt 0, finish
        vone.s S010
        vzero.s S003
        vcmp.s ge, S001, S003
        vcmovt.s S010, S003, 0
        b finish
        vcst.s S002, VFPU_PI
    both_inf:
        vsgn.p C000, C000
        VPFXS_TWO
        vsub.s S010, S010, S001
        b finish
        vcst.s S002, VFPU_PI_4
    overflow:
        vsgn.s S000, S000
        vcst.s S002, VFPU_PI_2
        bvt 0, finish
        vone.s S010
        vsgn.s S011, S001
        b finish
        vsub.s S010, S010, S011
    steep:
        vmul.s S003, S011, S003
        vpfxd [0:1],[0:1],[0:1],[0:1]
        vocp.s S003, S003
        vsqrt.s S003, S003
        vasin.s S003, S003
        vocp.s S010, S003
    quadrant:
        VPFXD_SAT_Y
        VPFXS_NEG_Y
        vsgn.p C000, C000
        vcmp.s ez, S001, S001
        bvt 0, finish
        nop
        VPFXS_TWO
        VPFXT_ABS
        vsub.s S010, S010, S010
    finish:
        VPFXS_ABS
        vmul.s S010, S010, S000
        vmul.s S010, S010, S002
    done:
        sv.s S010, 0(pr)
    }
    return r;
}

static inline f32 vec_yaw(Vec *v) {
    vec_normalize(v);
    return atan2_vfpu(-v->z, v->x);
}

void func_09AA6D70_game_task(Unk09A652A0 *o, s32 a1) {
    s16 kind;
    Vec pos;
    Vec d;
    u16 *e;
    u32 none;
    u16 k;

    if ((s32)(o->unk1E6 == D_089CC438->unk28) == 0) {
        return;
    }
    if (((u8)func_09AA6B88_game_task((Unk09A652A0 *)o) || (u8)func_09AA6C70_game_task((Unk09A652A0 *)o)) && (u8)a1 != 2) {
        return;
    }
    k = func_09A6F390_game_task(o, &kind, &pos);
    none = 0xFFFF;
#if MOD_FREE_TOOLS
    if (MOD_PROMPT(o) != 0 && (u8)a1 != 2) { /* circle; square (2) uses the item as always */
        o->unk694 = MOD_PROMPT(o)->item;
        switch (o->unk694) {
        case 0x91:
            d.x = o->unk200 - pos.x;
            d.y = 0.0f;
            d.z = o->unk208 - pos.z;
            d.w = 0.0f;
            o->unk320 = (u16)(s32)(0.5f + 65536.0f * vec_yaw(&d) / 6.2831855f) - 0x4000;
            o->vfunc_6C(0, 0x51, 0);
            break;
        case 0x95:
            o->vfunc_6C(0, 0x52, 0);
            break;
        default: { /* fishing; a bait that is selected is used */
            u8 b;
            func_09AA6A18_game_task(o, (f32 *)&pos, &o->unk320, &b);
            e = func_08856884(D_089CC438, o->unk648);
            if (*e >= 0x88 && *e <= 0x8F) {
                o->unk694 = *e;
            }
            o->vfunc_6C(0, 0x4F, 0);
            break;
        }
        }
        return;
    }
#endif
    if (k != none) {
        switch (kind) {
        case 0:
            if ((u8)a1 == 2) {
                func_09AA73A8_game_task(o, a1);
                break;
            }
            if (o->unk48C & 0x100) {
                break;
            }
            if ((u8)a1 == 0) {
                o->vfunc_6C(0, 0x47, 0);
            } else {
                o->vfunc_6C(0, 0x5D, 0);
            }
            break;
#if !MOD_FREE_TOOLS
        case 3:
            if ((u8)a1 == 2) {
                e = func_08856884(D_089CC438, o->unk648);
                switch (*e) {
                case 0x90:
                case 0x91:
                case 0x92:
                case 0x4C9:
                    d.x = o->unk200 - pos.x;
                    d.y = 0.0f;
                    d.z = o->unk208 - pos.z;
                    d.w = 0.0f;
                    o->unk320 = (u16)(s32)(0.5f + 65536.0f * vec_yaw(&d) / 6.2831855f) - 0x4000;
                    none = 0xFFFF;
                    o->unk694 = *func_08856884(D_089CC438, o->unk648);
                    o->vfunc_6C(0, 0x51, 0);
                    break;
                case 0x94:
                case 0x95:
                case 0x96:
                case 0x4CA:
                    func_08883988(D_08A62D8C, 0, 0x15, 0, 0, 0, 0, 0, 0);
                    break;
                }
            }
            break;
        case 4:
            if ((u8)a1 == 2) {
                e = func_08856884(D_089CC438, o->unk648);
                switch (*e) {
                case 0x94:
                case 0x95:
                case 0x96:
                case 0x4CA:
                    o->unk694 = *func_08856884(D_089CC438, o->unk648);
                    o->vfunc_6C(0, 0x52, 0);
                    break;
                case 0x90:
                case 0x91:
                case 0x92:
                case 0x4C9:
                    func_08883988(D_08A62D8C, 0, 0x15, 0, 0, 0, 0, 0, 0);
                    break;
                }
            }
            break;
#endif
        default:
            func_09AA73A8_game_task(o, a1);
            break;
        }
    } else {
        func_09AA73A8_game_task(o, a1);
    }
    if ((u8)a1 != 2) {
        u16 r = func_0886CF78(D_08A62C7C, o);
        if (r != none && !(o->unk48C & 0x100)) {
            if ((u8)a1 == 0) {
                switch (r) {
                default:
                    o->vfunc_6C(0, 0x7C, 0);
                    break;
                case 2:
                    o->vfunc_6C(0, 0x4A, 0);
                    break;
                }
            } else {
                switch (r) {
                default:
                    o->vfunc_6C(0, 0x7D, 0);
                    break;
                case 2:
                    o->vfunc_6C(0, 0x60, 0);
                    break;
                }
            }
        }
    }
}

#if MOD_FREE_TOOLS
extern Unk089CBBE4 *D_089CBBE4;
extern Unk08A631A8 *D_08A631A8;
extern void func_08814674(Unk089CBBE4 *, f32 *, f32 *); /* place in the world to pixels */
extern void func_0882E0D0(void *, u16, u16, u16, u16, u16, signed char); /* icon of an item */
extern void func_0882A9DC(void *, u16, u16, s32); /* sprite */
extern s32 func_08890E48(Unk08A631A8 *, char *); /* number of characters */
extern void func_08891474(Unk08A631A8 *, s32, s32, char *, ...); /* text */

#pragma optimize_for_size on
/* Above the hunter: icon of the tool, circle, text. Called by the item box, func_08845A34. */
void mod_label(void *ui, char *p) {
    ModPrompt *prompt = MOD_PROMPT(p);
    Vec v;
    f32 *at = &v.x;
    s32 x, y;

    v = *(Vec *)(p + 0x200);
    at[1] += 200.0f;
    func_08814674(D_089CBBE4, at, at);
    x = (s32)at[0] - 16 - ((func_08890E48(D_08A631A8, prompt->text) * 14) >> 2);
    y = (s32)at[1] - 24;
    func_0882E0D0(ui, prompt->item, x, y, 0x18, 0x18, 0);
    func_0882A9DC(ui, x + 16, y + 12, MOD_CIRCLE);
    func_08891474(D_08A631A8, x + 34, y + 4, prompt->text);
}

/* Fills the unit up to its original size, 8 bytes each. */
#define PAD(n) void mod_pad##n##_09AA6D70(void) {}
PAD(1) PAD(2)
#endif

}
