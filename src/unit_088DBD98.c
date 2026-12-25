/* unit_088DBD98: 0x088DBD98-0x088DBE28 (ULES01213)
 *
 * Bounds (hypothesis): 1 function between func_088DBBBC and unit_088DBE28.
 */
#include "unk_empty.h"
#include "unk_files.h"
#include "unk_player.h"
#include "unk_game.h"
#include "mod_axe.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;

extern Unk089CC438 *D_089CC438;
extern Unk08A62C54 *D_08A62C54;
extern Unk09A4F0D0 *D_09A4F0D0;
extern u16 D_089B6540[];

#if MOD_SWITCH_AXE
extern s32 func_08851F20(Unk089CC438 *, s32); /* u16; as s32 it needs one instruction less here */
#else
extern u16 func_08851F20(Unk089CC438 *, s32);
#endif
extern u8 func_0885CCD0(Unk08A62C54 *, s32);
extern void func_088DDBD8(Unk09A4F0D0 *, s32, u16, s32);

void func_088DBD98(Unk09A4F0C4 *arg0, s32 arg1) {
    Unk089CC438 *g = D_089CC438;

    if (*(u8 *)((char *)g + arg1 * 0x8C + 0x30) != 0) {
#if MOD_SWITCH_AXE
        /* The original size leaves no room: the addresses of D_08978488 and D_089B6540 as numbers save instructions. */
        s32 m = func_08851F20((Unk089CC438 *)g, arg1);
        s32 type = 11; /* its own motions, the last element of D_089B6540 */
        if (m != MOD_AXE_MODEL) type = ((u8 *)0x08980000 + m)[-0x7B78];
        func_088DDBD8(D_09A4F0D0, arg1 + 1, ((u16 *)0x089B0000 + type)[0x6540 / 2], 0);
#else
        func_088DDBD8(D_09A4F0D0, arg1 + 1, D_089B6540[(u8) func_0885CCD0(D_08A62C54, func_08851F20((Unk089CC438 *)g, arg1))], 0);
#endif
    }
}
