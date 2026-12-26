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

extern Unk089CC438 *D_089CC438;
extern Unk09C18FD0 *D_09C18FD0_game_task;
extern void *D_08A62D8C;
extern void func_088D5C74(void *, s32, s32, s32);         /* start a motion: id, blend, frame */
extern u8 func_08864408(f32, void *, s32);                /* the motion is at this frame or later */
extern u8 func_08864348(f32, void *, s32);                /* the motion passes this frame now */
extern void func_09A677F8_game_task(void *, s32, s32, s32);
extern void func_09A6F4C0_game_task(void *, s32, s16, s16);
extern void func_08865CEC(void *, s16);
extern void func_09B62E48_game_task(void *, void *, s32, s32); /* an attack: row of the table */
extern void func_09C5F6E0(void *, s32, s32, s32);         /* the trail of the blade */
extern s32 func_09A8B000_game_task(void *);               /* roll out of an attack */
extern s32 func_09A8B690_game_task(void *, u32);          /* the stick points to the left (0x800000) or right (0x200000) of the hunter */
extern void func_09BAE1F8_game_task(Hunter *, s16);       /* add to the spirit gauge */
extern s32 func_09BAE130_game_task(void *);               /* the blade bounces off */
extern void func_09BADFF8_game_task(void *, s32, s32, s32, s32); /* start an action, turning with the stick */
extern void func_09CB1C58(void *, s32, f32);              /* the glow of a spirit slash */
extern void func_09C55950(void *, s32, s32, s32);         /* a sound at a frame of the motion */
extern void func_09C55E48(void *, s32, s32);              /* a foot slides, at a frame */
extern void func_09C55F28(void *, s32, s32);              /* a step at a frame of the motion */
extern s32 func_088D6A1C(void *, s32);                    /* has a skill */
extern s32 func_0888553C(void *, s32, s32, s32, s32);     /* one of two sounds by chance */
extern void func_0882D6F0(Unk089CBBEC *, u16, u16, u16, u16, s32, s32, s32); /* a filled rectangle: x, y, w, h, color */

#define ID(n) (0x578 + (n))                   /* motion n of the attacks */
#define PLAYING(p) ((p)->unk80.unk10[0].unk2C & 1)
#define AT(p, f) func_08864408(f, &(p)->unk80, 0)
#define PASSES(p, f) func_08864348(f, &(p)->unk80, 0)
#define ACTION(p, group, n, flags) ((*(void (***)(void *, s32, s32, s32))(p))[0x6C / 4])(p, group, n, flags)
#define ANY_OF(a, n, b, m) func_0888553C(D_08A62D8C, a, n, b, m)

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
} Weapon;
enum { R_FIRST = 0xA0 };                   /* the rows of the game end at 0x6D, those of the axe before 0xA0 */
extern const Weapon long_sword, great_sword, dual_blades;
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
