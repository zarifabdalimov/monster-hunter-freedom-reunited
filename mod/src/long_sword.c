/* The long sword of Portable 3rd (its module we07, see CLAUDE.md):
 *  - Spirit roundslash: R after the third spirit slash, with 25 of the gauge. The hunter sheathes the sword in the same move.
 *  - A roundslash that hits raises the level of the sword: white, yellow, red, with 1.05, 1.1, 1.2 times the attack. A level
 *    lasts 300, 180 and 60 seconds, then the one below follows. The line around the gauge shows the level and the time left.
 *  - Side fade slash: triangle and circle after an attack with the stick to the side; circle goes on with the thrust. */
#include "moves.h"
#if MOD_LONG_SWORD

enum { ROUND = 0x20, FADE_LEFT, FADE_RIGHT };             /* our actions; the game has 0 to 0x1F */
enum { M_ROUND = ID(9), M_RIGHT = ID(0xB), M_LEFT = ID(0xC) }; /* free slots of file 3404, see new_moves.py */
enum { R_ROUND = 0xA0, R_FADE, ROWS = 2 };                /* numbers of our rows; the game ends at 0x6D, the axe before 0xA0 */
enum { THRUST = 4, THIRD_SPIRIT = 8, COST = 25 };
enum { K_LEFT = 0x21, K_RIGHT = 0x22, K_ROUND = 0x23, NONE = 0xFF }; /* our kinds of button, next to those of func_09BAD868 */

typedef struct Level { u8 level, raised; s16 left; } Level;
#define LEVEL(p) ((Level *)((char *)(p) + 0x7C4))          /* the place of the axe's own state: a hunter has one weapon */
static const s16 lasts[4] = { 0, 9000, 5400, 1800 };       /* frames */
static const f32 stronger[4] = { 1, 1.05f, 1.1f, 1.2f };

/* Power: P3 has 42 and 24, but its numbers are lower than ours for the same moves (fade slash 24 to 30, last spirit slash 34 to 40) */
#define HIT(from, length, power, gauge, once) { from, length, power, 1, { 0, 0, 0, 0, 40, 2, 0, 0 }, { 0, 0 }, { 0, 1, 1, gauge, 0, 0, 0, once, 6, 0 } }
static Row rows[ROWS] = { HIT(26, 12, 50, 1, 0), HIT(28, 14, 30, 24, 2) };
static void *row_table[2] = { rows, 0 };

static s32 is_long_sword(Hunter *p) { return p->unk1E9 == 0 && p->unk1E8 == 7 && !IS_AXE_MODEL(p->unk534); }

s32 moves_row(Hunter *p, s32 row, void **table) {
    if (row < R_ROUND || row >= R_ROUND + ROWS || !is_long_sword(p)) return row;
    *table = row_table;
    return row - R_ROUND;
}

static void raise(Hunter *p, s32 n) {
    Level *l = LEVEL(p); s32 k = l->level + n;
    l->level = k < 0 ? 0 : k > 3 ? 3 : k;
    l->left = lasts[l->level];
}

void moves_tick(Hunter *p) {
    if (!is_long_sword(p)) return;
    if (LEVEL(p)->level > 3) LEVEL(p)->level = 0;
    if (LEVEL(p)->level && --LEVEL(p)->left <= 0) raise(p, -1);
}

/* the start of a quest and the return to the camp empty the gauge */
extern void func_09A6CF28_game_task(Hunter *);
static void h_reset(Hunter *p);
HOOK("game_task", func_09A6CF28_game_task, h_reset);
static void h_reset(Hunter *p) {
    ORIG(func_09A6CF28_game_task)(p);
    if (is_long_sword(p)) *(u32 *)LEVEL(p) = 0;
}

/* what a hit adds to the gauge: the roundslash adds a level instead */
extern void func_09BAE1F8_game_task(Hunter *, s16);
static void h_fill(Hunter *p, s16 add);
HOOK("game_task", func_09BAE1F8_game_task, h_fill);
static void h_fill(Hunter *p, s16 add) {
    if (add >= 0 && is_long_sword(p) && p->unk298 == 1 && p->unk299 == ROUND) {
        if (!LEVEL(p)->raised) { LEVEL(p)->raised = 1; raise(p, 1); }
        return;
    }
    ORIG(func_09BAE1F8_game_task)(p, add);
}

/* the attack of the hunter with everything that changes it */
extern void func_088D8ED4(char *);
static void h_power(char *p);
HOOK("BOOT.BIN", func_088D8ED4, h_power);
static void h_power(char *p) {
    u16 *attack = (u16 *)(p + 0x420);
    ORIG(func_088D8ED4)(p);
    if (is_long_sword((Hunter *)p) && LEVEL(p)->level && LEVEL(p)->level < 4) {
        *attack = *attack * stronger[LEVEL(p)->level];
        *(f32 *)(p + 0x380) = *attack / 100.0f;
    }
}

/* What follows an attack. from: which one; kind: the button; probe: only ask whether something follows, the answer comes back
 * as kind when it is time. */
extern s32 func_09BAD8E8_game_task(Hunter *, s32, s32, s32);
static s32 h_follow(Hunter *p, s32 from, s32 kind, s32 probe);
HOOK("game_task", func_09BAD8E8_game_task, h_follow);
static s32 h_follow(Hunter *p, s32 from, s32 kind, s32 probe) {
    kind &= 0xFF;
    if (is_long_sword(p)) {
        if ((probe & 0xFF) == 0) {
            s32 n = kind == K_LEFT ? FADE_LEFT : kind == K_RIGHT ? FADE_RIGHT : kind == K_ROUND ? ROUND : 0;
            if (n) { func_09BADFF8_game_task(p, 1, n, 4, n == ROUND); return NONE; }
        } else if (kind == 3 && from != 3) {
            if ((u8)func_09A8B690_game_task(p, 0x800000) == 1) return K_LEFT;
            if ((u8)func_09A8B690_game_task(p, 0x200000) == 1) return K_RIGHT;
        } else if (kind == 4 && from == THIRD_SPIRIT) return p->unk1140 >= COST ? K_ROUND : NONE;
    }
    return ORIG(func_09BAD8E8_game_task)(p, from, kind, probe);
}

static void begin(Hunter *p, s32 motion, s32 row, s32 stamina) {
    p->unk614 |= 0x800;
    p->unk1D5 = 1;
    p->unk1D6 = 0;
    p->unk1D7 = NONE;
    p->unk414 = 0;
    func_09A6F4C0_game_task(p, 0, 1, 0);
    func_088D5C74(p, motion, 4, 0);
    func_08865CEC(p, 0);
    func_09B62E48_game_task(D_09C18FD0_game_task, p, row, 0);
    p->unk468 = stamina;
}

static void round_slash(Hunter *p) {
    if (p->unk1D5 == 0) {
        begin(p, M_ROUND, R_ROUND, 60);
        LEVEL(p)->raised = 0;
        func_09BAE1F8_game_task(p, -COST);
        func_09CB1C58(p, 0, 1.0f);
        return;
    }
    if (!PLAYING(p)) { func_09A677F8_game_task(p, 0, 4, 0); return; }
    if (PASSES(p, 24)) func_09C5F6E0(p, 8, 6, 0);
    if (AT(p, 128)) p->unk410 &= ~8; /* the sword is in its sheath */
}

/* sin of an angle of 65536, by its series */
static f32 sine(s32 a) {
    f32 x, y;
    a = (s16)a;
    if (a > 0x4000) a = 0x8000 - a; else if (a < -0x4000) a = -0x8000 - a;
    x = a * 9.58738e-5f; y = x * x;
    return x * (1 - y / 6 * (1 - y / 20 * (1 - y / 42)));
}

static void fade(Hunter *p, s32 side) { /* 1 left, -1 right */
    if (p->unk1D5 == 0) { begin(p, side > 0 ? M_LEFT : M_RIGHT, R_FADE, 60); return; }
    if (!PLAYING(p)) { func_09A677F8_game_task(p, 0, 4, 0); return; }
    if ((u8)func_09BAE130_game_task(p) == 1) return;
    if (PASSES(p, 24)) func_09C5F6E0(p, 0x11, 5, 0);
    if (AT(p, 38) && !AT(p, 70)) { /* further to the side than the motion, still looking at the same place */
        s32 a = p->unk320 = p->unk1F4 = (u16)(p->unk1F4 - 364 * side);
        ((f32 *)&p->unk200)[0] += 10 * side * sine(a + 0x4000);
        ((f32 *)&p->unk200)[2] -= 10 * side * sine(a);
    }
    if (p->unk1D7 == NONE && AT(p, 70) && !AT(p, 94) && *(u32 *)&p->unk484 & 0x2000) p->unk1D7 = THRUST;
    if (AT(p, 80) && p->unk1D7 == THRUST) { func_09BADFF8_game_task(p, 1, THRUST, 4, 1); return; }
    if (AT(p, 80)) func_09A8B000_game_task(p);
}

extern void func_09BAAEF8_game_task(Hunter *);
static void h_action(Hunter *p);
HOOK("game_task", func_09BAAEF8_game_task, h_action);
static void h_action(Hunter *p) {
    switch (is_long_sword(p) ? p->unk299 : 0) {
    case ROUND: round_slash(p); break;
    case FADE_LEFT: fade(p, 1); break;
    case FADE_RIGHT: fade(p, -1); break;
    default: ORIG(func_09BAAEF8_game_task)(p);
    }
}

/* Frames of P3; its sounds 7, 1, 5, 4 of the sword are 4, 2, 6, 8 here. Not here: two of its common sounds (67, 68). */
s32 moves_sounds(Hunter *p) {
    if (!is_long_sword(p)) return 0;
    switch (p->unk324) {
    case M_ROUND:
        func_09C55950(p, 28, ANY_OF(0x25, 4, 0x25, 4), 0);
        func_09C55950(p, 8, 4, 0);
        func_09C55950(p, 32, 2, 0);
        func_09C55950(p, 60, 6, 0);
        func_09C55950(p, 84, 8, 0);
        func_09C55950(p, 126, 3, 0);
        func_09C55E48(p, 10, 3);
        func_09C55E48(p, 32, 3);
        func_09C55E48(p, 78, 3);
        func_09C55E48(p, 132, 3);
        func_09C55F28(p, 10, 0);
        return 1;
    case M_LEFT:
    case M_RIGHT:
        func_09C55950(p, 26, ANY_OF(0x23, 2, 0x24, 2), 0);
        func_09C55950(p, 4, 8, 0);
        func_09C55950(p, 8, 4, 0);
        func_09C55E48(p, 18, 0);
        func_09C55E48(p, 64, 2);
        func_09C55E48(p, 72, 2);
        func_09C55F28(p, 70, 0);
        return 1;
    }
    return 0;
}

/* The left hand puts the sword into its sheath. While the motion blends in, the right one has it. */
s32 moves_hand(Hunter *p, s32 hand) {
    if (!is_long_sword(p) || p->unk324 != M_ROUND) return hand;
    return AT(p, 128) ? 2 : p->unk80.unk10[0].unk2E != 1 && AT(p, 58) ? 0 : 1;
}

void moves_gauge(Unk089CBBEC *ui) {
    static const u8 color[4][3] = { { 0 }, { 0xF0, 0xF0, 0xF0 }, { 0xF8, 0xD0, 0x20 }, { 0xF8, 0x20, 0x20 } };
    Hunter *p = (Hunter *)ui->unk530; Level *l = LEVEL(p); s32 w;
    if (ui->unk1194 & 0x10 || !is_long_sword(p) || l->level == 0 || l->level > 3) return;
    w = 1 + l->left * 95 / lasts[l->level];
    func_0882D6F0(ui, 0x42, 0x2D, w, 1, color[l->level][0], color[l->level][1], color[l->level][2]);
    func_0882D6F0(ui, 0x42, 0x30, w, 1, color[l->level][0], color[l->level][1], color[l->level][2]);
}

#else
s32 moves_row(Hunter *p, s32 row, void **table) { return row; }
void moves_tick(Hunter *p) {}
s32 moves_sounds(Hunter *p) { return 0; }
s32 moves_hand(Hunter *p, s32 hand) { return hand; }
void moves_gauge(Unk089CBBEC *ui) {}
#endif
