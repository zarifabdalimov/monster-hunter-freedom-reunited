#ifndef MOVES_H
#define MOVES_H
/* What the new attacks share: functions of the game, macros, rows of attacks. */
#include "unk_objects.h"
#include "unk_game.h"
#include "unk_nodes.h"
#include "unk_files.h"
#include "unk_player.h"
#include "unk_ui.h"
#include "mod_axe.h"
#include "mod_moves.h"
#include "hook.h"

typedef int s32; typedef unsigned int u32; typedef unsigned char u8; typedef signed char s8; typedef short s16; typedef unsigned short u16; typedef float f32;
typedef Unk09A652A0 Hunter;

#include "names.h"


#define ID(n) (0x578 + (n))                   /* motion n of the attacks */
#define PLAYING(p) ((p)->unk80.unk10[0].unk2C & 1)
#define AT(p, f) motion_at(f, &(p)->unk80, 0)
#define PASSES(p, f) motion_passes(f, &(p)->unk80, 0)
#define ACTION(p, group, n, flags) ((*(void (***)(void *, s32, s32, s32))(p))[0x6C / 4])(p, group, n, flags)
#define ANY_OF(a, n, b, m) one_of(D_08A62D8C, a, n, b, m)

/* A row of an attack: first frame, length, power, ..; c[3]: what a hit adds to the spirit gauge */
typedef struct Row { u8 from, length, power, kind, a[8]; u8 b[2]; u8 c[10]; } Row;

/* What a weapon with new moves gives; moves.c has the table of them by type of weapon. Every part may be empty. */
typedef struct Weapon {
    void *rows[2]; s32 count;              /* its attacks: numbers R_FIRST.. of func_09B62E48 */
    void (*tick)(Hunter *p);               /* every frame */
    s32 (*sounds)(Hunter *p);              /* 1: the motion is one of ours */
    s32 (*hand)(Hunter *p, s32 hand);      /* which hand holds the weapon: 0 left, 1 right, 2 the back */
    void (*gauge)(Unk089CBBEC *ui, Hunter *p); /* after the game drew the gauge */
    s32 (*action)(Hunter *p);              /* the attack that runs; 1: it was ours */
    s32 (*drawn)(Hunter *p);               /* standing or running with the drawn weapon; 1: we decide what a button does */
    s32 (*fill)(Hunter *p, s32 add);       /* a hit, or a cost, for the gauge; 1: done */
    void (*reset)(Hunter *p);              /* the start of a quest, the camp */
    s32 bar;                               /* shows the gauge of the long sword */
    s32 (*pushed)(Hunter *p, s32 strong);  /* a guarded blow pushes the hunter back; 1: done */
} Weapon;
enum { R_FIRST = 0xA0 };                   /* the rows of the game end at 0x6D, those of the axe before 0xA0 */
extern const Weapon long_sword, great_sword, dual_blades, gunlance, horn, hammer, lance, sword_shield, bow, bowgun;
s32 moves_of(s32 type);                    /* a type of weapon has new moves */
void pushed_as_before(Hunter *p, s32 strong); /* the push of the game */
s32 is_type(Hunter *p, s32 type);          /* the weapon of the hunter; an axe is none of the old types */
f32 sine_of(s32 angle);                       /* of an angle of 65536 */

/* called by the hooks in axe.c, which own these functions of the game */
s32 moves_row(Hunter *p, s32 row, void **table);
void moves_tick(Hunter *p);
s32 moves_sounds(Hunter *p);
void moves_gauge(Unk089CBBEC *ui);
s32 moves_hand(Hunter *p, s32 hand);
s32 moves_action(Hunter *p);
s32 moves_drawn(Hunter *p);
s32 moves_bar(Hunter *p);

#endif
