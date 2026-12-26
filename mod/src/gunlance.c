/* The gunlance of Portable 3rd (its module we09, see CLAUDE.md), all moves:
 *  - Circle after a shell puts one shell back (quick reload), so shells can follow each other without end.
 *  - R and circle in a combo: a charged shell.
 *  - Triangle after two stabs, a down slash in a combo or a quick reload: the slam. Then circle fires all shells at once (full burst),
 *    triangle and circle start wyvern fire.
 * The game's own actions (0 to 0x1D) still start here from a stance, the sheath, a hop or the guard; `ours` says what they are now. */
#include "combo.h"
#if MOD_GUNLANCE

enum { BASE = 0x20 };
enum { STAB, STAB2, STAB3, DRAW, STAB_BACK, SHELL, SHELL_UP, SHELL_AGAIN, HIGH, HIGH_AGAIN, LOW, LOW_AGAIN, UPPER, UPPER2, UPPER3, SLASH_UPPER,
       SLASH_UPPER2, WYVERN, SLASH, SLASH2, SLASH3, RELOAD, RELOAD_FAST, RUN, BOUNCE, RUN_ON, STAB_ON, DRY, DRY_GUARD, SLASH_ON, QUICK, CHARGE,
       SHOT, CHARGE_HIGH, SHOT_HIGH, CHARGE_LOW, SHOT_LOW, CHARGE_LOW2, SLAM, BURST, QUICK_HIGH, QUICK_LOW, SLAM_WYVERN, RUN_SHELL, STAB_SLAM,
       SLASH_SLAM, SLAM_DRY, SLAM_DRY_GUARD, ACTIONS }; /* the numbers of P3 */
enum { L_NONE, L_STAB, L_STAB2, L_STAB3, L_DRAW, L_SHELL, L_HIGH, L_LOW, L_UPPER, L_UPPER2, L_UPPER3, L_SLASH, L_SLASH2, L_SLASH3, L_RUN, L_BOUNCE,
       L_QUICK, L_QUICK_HIGH, L_QUICK_LOW, L_SHOT, L_SHOT_HIGH, L_SHOT_LOW, L_SLAM, LISTS };
enum { LOADED = 1, EMPTY = 2, ROOM = 4, COLD = 8 };    /* it can shell, it cannot, a shell fits in, wyvern fire is not ready */
enum { GAME = 0xFF };                                  /* reload, wyvern fire, the click without shells: the game's own code */
static const u8 ours[0x1E] = { STAB, SHELL, UPPER, GAME, SLASH, GAME, RUN, BOUNCE, GAME, STAB2, STAB3, STAB_BACK, HIGH, LOW, GAME, UPPER2, UPPER3,
    SLASH2, SLASH3, GAME, DRAW, SLASH_UPPER, SLASH_UPPER2, SHELL_UP, SHELL_AGAIN, HIGH_AGAIN, LOW_AGAIN, GAME, STAB_ON, RUN_ON };

/* The motions 1:1b to 1:25 of P3 have the same numbers here, the hops 0:13 to 0:15 are 0x26 to 0x28 (new_moves.py). */
#define ONE(n, blend, from, list, rest) { 0, 0, 0, ID(n), blend, from, list, rest }
#define TWO(before, blend, n, blend2, from, list, rest) { before, blend, 0, ID(n), blend2, from, list, rest }
static const Act acts[ACTIONS] = {
    [STAB] = ONE(5, 4, 0, L_STAB, 0), [STAB2] = ONE(5, 6, 10, L_STAB2, 0), [STAB3] = ONE(5, 6, 10, L_STAB3, 0),
    [STAB_BACK] = ONE(5, 4, 10, L_STAB, 0), [STAB_ON] = ONE(5, 6, 10, L_STAB, 0), [DRAW] = TWO(1010, 2, 9, 0, 42, L_NONE, 40),
    [SHELL] = ONE(1, 0, 0, L_SHELL, 0), [SHELL_UP] = TWO(ID(0x16), 0, 1, 0, 0, L_SHELL, 0), [SHELL_AGAIN] = ONE(1, -8, 0, L_SHELL, 0),
    [HIGH] = ONE(2, 0, 0, L_HIGH, 0), [HIGH_AGAIN] = TWO(ID(0x18), 4, 2, 0, 0, L_HIGH, 0),
    [LOW] = ONE(3, 0, 0, L_LOW, 0), [LOW_AGAIN] = TWO(ID(0x19), 4, 3, 0, 0, L_LOW, 0),
    [RUN_SHELL] = TWO(ID(0x25), 0, 1, 4, 0, L_SHELL, 0),
    [UPPER] = ONE(0x10, 2, 0, L_UPPER, 0), [UPPER2] = ONE(0x10, 2, 0, L_UPPER2, 0), [UPPER3] = ONE(0x10, 2, 0, L_UPPER3, 0),
    [SLASH_UPPER] = TWO(ID(0x15), 4, 0x10, 0, 8, L_UPPER2, 0), [SLASH_UPPER2] = TWO(ID(0x15), 4, 0x10, 0, 8, L_UPPER3, 0),
    [SLASH] = ONE(6, 4, 10, L_SLASH, 25), [SLASH2] = ONE(6, 4, 20, L_SLASH2, 20), [SLASH3] = ONE(6, 4, 20, L_SLASH3, 20),
    [SLASH_ON] = ONE(6, 4, 20, L_SLASH, 20), [RUN] = ONE(9, 4, 10, L_RUN, 40), [RUN_ON] = ONE(9, 4, 24, L_RUN, 33),
    [BOUNCE] = ONE(0x11, 0, 0, L_BOUNCE, 0),
    [QUICK] = ONE(0x1B, 4, 0, L_QUICK, 2), [QUICK_HIGH] = ONE(0x1B, 4, 0, L_QUICK_HIGH, 2), [QUICK_LOW] = ONE(0x1B, 4, 0, L_QUICK_LOW, 2),
    [CHARGE] = ONE(0x20, 4, 0, L_NONE, 2), [CHARGE_HIGH] = ONE(0x21, 4, 0, L_NONE, 2), [CHARGE_LOW] = ONE(0x22, 4, 0, L_NONE, 2),
    [CHARGE_LOW2] = ONE(0x22, 6, 10, L_NONE, 2),
    [SHOT] = ONE(1, 0, 0, L_SHOT, 0), [SHOT_HIGH] = ONE(2, 0, 0, L_SHOT_HIGH, 0), [SHOT_LOW] = ONE(3, 0, 0, L_SHOT_LOW, 0),
    [SLAM] = ONE(0x1C, 6, 0, L_SLAM, 2), [STAB_SLAM] = TWO(ID(0x1E), 6, 0x1C, 0, 16, L_SLAM, 2),
    [SLASH_SLAM] = TWO(ID(0x1F), 6, 0x1C, 0, 22, L_SLAM, 2), [BURST] = ONE(0x1D, 0, 0, L_NONE, 2),
    [SLAM_DRY] = TWO(ID(0x24), 4, 0xA, 0, 12, L_NONE, 0), [SLAM_DRY_GUARD] = TWO(ID(0x24), 4, 0xA, 0, 12, L_NONE, 0),
};

/* The attacks of the game, unchanged. The slam has 40 in P3, where the down slash has 28 and here 30. */
enum { R_STAB, R_STAB3, R_UPPER, R_SLASH, R_RUN, R_RUN_ON, R_SLAM };
#define R(from, length, power, frames) { from, length, power, 1, { 0, 0, 0, 0, 0x32, 2, 0xE, 0 }, { 0, 0 }, { 0, 4, 2, 0, 0, 0, 0, 0, frames, 0 } }
static Row rows[] = {
    R(20, 10, 25, 4), R(20, 10, 30, 4), R(10, 4, 18, 2), R(28, 16, 30, 0x10), R(24, 32, 34, 0x20), R(24, 32, 30, 0x20), R(52, 14, 43, 0xC),
};
static const Blow hits[] = {
    { STAB, 0, R_STAB }, { STAB2, 10, R_STAB }, { STAB3, 10, R_STAB3 }, { STAB_BACK, 10, R_STAB }, { STAB_ON, 10, R_STAB }, { DRAW, 42, R_RUN },
    { UPPER, 0, R_UPPER }, { UPPER2, 0, R_UPPER }, { UPPER3, 0, R_UPPER }, { SLASH_UPPER, 8, R_UPPER }, { SLASH_UPPER2, 8, R_UPPER },
    { SLASH, 10, R_SLASH }, { SLASH2, 20, R_SLASH }, { SLASH3, 20, R_SLASH }, { SLASH_ON, 20, R_SLASH }, { RUN, 10, R_RUN },
    { RUN_ON, 24, R_RUN_ON }, { SLAM, 0, R_SLAM }, { STAB_SLAM, 16, R_SLAM }, { SLASH_SLAM, 22, R_SLAM },
};

/* circle: the click if it cannot shell, with R held a charged shell, else a shell */
#define SHELLS(list, charge, shell, from, to, early) \
    { list, CIR, EMPTY, DRY, from, to, early }, { list, CIR | HOLD_R, LOADED, charge, from, to, early }, { list, CIR, LOADED, shell, from, to, early }
static const Link links[] = {
    { L_STAB, BOTH, 0, SLASH2, 36, 80, 0 }, { L_STAB, TRI, 0, STAB2, 36, 80, 0 }, SHELLS(L_STAB, CHARGE, SHELL, 36, 80, 0),
    { L_STAB2, BOTH, 0, SLASH3, 36, 80, 0 }, { L_STAB2, TRI, 0, STAB_SLAM, 36, 80, 0 }, SHELLS(L_STAB2, CHARGE, SHELL, 36, 80, 0),
    SHELLS(L_STAB3, CHARGE, SHELL, 36, 80, 0),
    { L_DRAW, CIR, EMPTY, DRY, 38, 38, 0 }, { L_DRAW, CIR | HOLD_R, LOADED, CHARGE, 38, 38, 20 }, { L_DRAW, CIR, LOADED, SHELL_AGAIN, 38, 38, 20 },
    { L_SHELL, BOTH, 0, SLASH_ON, 30, 70, 0 }, { L_SHELL, TRI, 0, STAB_ON, 30, 70, 0 }, { L_SHELL, CIR | HOLD_R, LOADED, CHARGE, 32, 70, 0 },
    { L_SHELL, CIR, ROOM, QUICK, 34, 70, 0 }, { L_SHELL, CIR, EMPTY, DRY, 34, 70, 0 },
    { L_HIGH, TRI | AHEAD, 0, RUN_ON, 40, 70, 0 }, { L_HIGH, TRI, 0, UPPER, 40, 70, 0 }, { L_HIGH, CIR | HOLD_R, LOADED, CHARGE_HIGH, 28, 70, 0 },
    { L_HIGH, CIR, ROOM, QUICK_HIGH, 28, 70, 0 }, { L_HIGH, CIR, EMPTY, DRY, 28, 70, 0 },
    { L_LOW, TRI | AHEAD, 0, RUN_ON, 40, 70, 0 }, { L_LOW, TRI, 0, UPPER, 40, 70, 0 }, { L_LOW, CIR | HOLD_R, LOADED, CHARGE_LOW2, 32, 70, 0 },
    { L_LOW, CIR, ROOM, QUICK_LOW, 38, 70, 0 }, { L_LOW, CIR, EMPTY, DRY, 38, 70, 0 },
    { L_SHOT, BOTH, 0, SLASH_ON, 30, 70, 0 }, { L_SHOT, TRI, 0, STAB_ON, 30, 70, 0 }, { L_SHOT, CIR | HOLD_R, LOADED, CHARGE, 32, 70, 0 },
    { L_SHOT, CIR, ROOM, QUICK, 32, 70, 0 }, { L_SHOT, CIR, EMPTY, DRY, 32, 70, 0 },
    { L_SHOT_HIGH, TRI | AHEAD, 0, RUN_ON, 40, 70, 0 }, { L_SHOT_HIGH, TRI, 0, UPPER, 40, 70, 0 },
    { L_SHOT_HIGH, CIR | HOLD_R, LOADED, CHARGE_HIGH, 28, 70, 0 }, { L_SHOT_HIGH, CIR, ROOM, QUICK_HIGH, 28, 70, 0 },
    { L_SHOT_HIGH, CIR, EMPTY, DRY, 28, 70, 0 },
    { L_SHOT_LOW, TRI | AHEAD, 0, RUN_ON, 40, 70, 0 }, { L_SHOT_LOW, TRI, 0, UPPER, 40, 70, 0 },
    { L_SHOT_LOW, CIR | HOLD_R, LOADED, CHARGE_LOW2, 32, 70, 0 }, { L_SHOT_LOW, CIR, ROOM, QUICK_LOW, 32, 70, 0 },
    { L_SHOT_LOW, CIR, EMPTY, DRY, 32, 70, 0 },
    { L_UPPER, BOTH, 0, SLASH2, 46, 255, 20 }, { L_UPPER, TRI, 0, UPPER2, 46, 255, 20 }, SHELLS(L_UPPER, CHARGE_HIGH, HIGH, 36, 255, 10),
    { L_UPPER2, BOTH, 0, SLASH3, 46, 255, 20 }, { L_UPPER2, TRI, 0, UPPER3, 46, 255, 20 }, SHELLS(L_UPPER2, CHARGE_HIGH, HIGH, 36, 255, 10),
    { L_UPPER3, BOTH, COLD, DRY_GUARD, 46, 255, 20 }, { L_UPPER3, BOTH, 0, WYVERN, 46, 255, 20 }, SHELLS(L_UPPER3, CHARGE_HIGH, HIGH, 36, 255, 10),
    { L_SLASH, TRI, 0, SLASH_UPPER, 48, 74, 8 }, SHELLS(L_SLASH, CHARGE_LOW, LOW, 48, 74, 8),
    { L_SLASH2, TRI, 0, SLASH_SLAM, 78, 82, 30 }, SHELLS(L_SLASH2, CHARGE_LOW, LOW, 48, 74, 8),
    { L_SLASH3, TRI, 0, SLASH_SLAM, 78, 82, 20 }, SHELLS(L_SLASH3, CHARGE_LOW, LOW, 48, 74, 8),
    { L_RUN, TRI, 0, STAB, 78, 100, 0 }, { L_RUN, CIR, EMPTY, DRY, 42, 100, 0 }, { L_RUN, CIR | HOLD_R, LOADED, CHARGE_HIGH, 78, 100, 0 },
    { L_RUN, CIR, LOADED, HIGH, 78, 100, 0 }, { L_RUN, CIR | HOLD_R, LOADED, CHARGE, 42, 42, 20 }, { L_RUN, CIR, LOADED, RUN_SHELL, 42, 42, 20 },
    { L_BOUNCE, ANY, 0, STAB_BACK, 42, 42, 32 },
    { L_QUICK, CIR | HOLD_R, LOADED, CHARGE, 50, 70, 4 }, { L_QUICK, CIR, LOADED, SHELL_AGAIN, 50, 70, 4 }, { L_QUICK, TRI, 0, SLAM, 38, 66, 4 },
    { L_QUICK_HIGH, CIR | HOLD_R, LOADED, CHARGE_HIGH, 50, 70, 4 }, { L_QUICK_HIGH, CIR, LOADED, HIGH_AGAIN, 50, 70, 4 },
    { L_QUICK_HIGH, TRI, 0, SLAM, 38, 66, 4 },
    { L_QUICK_LOW, CIR | HOLD_R, LOADED, CHARGE_LOW2, 50, 70, 4 }, { L_QUICK_LOW, CIR, LOADED, LOW_AGAIN, 50, 70, 4 },
    { L_QUICK_LOW, TRI, 0, SLAM, 38, 66, 4 },
    { L_SLAM, BOTH, COLD, SLAM_DRY_GUARD, 80, 100, 8 }, { L_SLAM, BOTH, 0, SLAM_WYVERN, 80, 100, 8 },
    { L_SLAM, CIR, EMPTY, SLAM_DRY, 100, 104, 20 }, { L_SLAM, CIR, LOADED, BURST, 100, 104, 20 },
};
static const Exit exits[LISTS] = {
    [L_STAB] = { 36, 0, 0, 80 }, [L_STAB2] = { 36, 0, 0, 80 }, [L_STAB3] = { 36, 0, 0, 80 }, [L_RUN] = { 78, 0, 0, 100 },
    [L_UPPER] = { 46, 0, 20, 255 }, [L_UPPER2] = { 46, 0, 20, 255 }, [L_UPPER3] = { 46, 0, 20, 255 }, [L_SLASH] = { 54, 0, 10, 74 },
    [L_SLASH2] = { 54, 0, 10, 74 }, [L_SLASH3] = { 54, 0, 10, 74 }, [L_SHOT] = { 36, 0, 0, 70 }, [L_SHOT_HIGH] = { 40, 0, 0, 70 },
    [L_SHOT_LOW] = { 40, 0, 0, 70 }, [L_SLAM] = { 100, 0, 20, 126 },
};
/* Frames of P3, whose sounds 3, 5, 6, 61, 62 and 65 are 5, 0xB, 0xD, 3, 7 and 0xA here: the same recordings in the banks of the weapons.
 * The others come from P3 (more_sounds.h). */
static const Noise noises[] = {
    { 0x1B, 14, SOUND, 5 }, { 0x1B, 14, SLIDE, 2 }, { 0x1B, 16, STEP, 0 }, { 0x1B, 36, SOUND, 7 }, { 0x1B, 36, STEP, 0 }, { 0x1B, 74, SOUND, 5 },
    { 0x1C, 12, SOUND, 3 }, { 0x1C, 18, STEP, 3 }, { 0x1C, 44, SLIDE, 3 }, { 0x1C, 58, SWING, 0x11 }, { 0x1C, 60, SOUND, GUNLANCE_HUNTER_15 }, { 0x1C, 62, SOUND, GUNLANCE_HUNTER_98 },
    { 0x1C, 118, SOUND, 0xB }, { 0x1C, 134, SLIDE, 3 }, { 0x1C, 166, SOUND, 5 }, { 0x1C, 170, STEP, 3 }, { 0x1C, 172, SLIDE, 3 },
    { 0x1D, 4, SOUND, 0x23 }, { 0x1D, 34, SHOUT, 0x45 }, { 0x1D, 54, STEP, 0 }, { 0x1D, 96, SLIDE, 3 }, { 0x1D, 110, SOUND, 5 },
    { 0x1E, 12, SOUND, 3 }, { 0x1F, 12, SOUND, 3 }, { 0x20, 6, SOUND, 5 }, { 0x20, 10, STEP, 0 }, { 0x20, 30, SOUND, 0x1C },
    { 0x21, 6, SOUND, 5 }, { 0x21, 10, STEP, 0 }, { 0x21, 30, SOUND, 0x1C }, { 0x22, 16, SOUND, 5 }, { 0x22, 10, STEP, 0 },
    { 0x22, 30, SOUND, 0x1C }, { 0x23, 14, SLIDE, 3 }, { 0x23, 28, SLIDE, 3 }, { 0x23, 56, SLIDE, 4 }, { 0x23, 6, SOUND, 0xA },
    { 0x23, 32, SOUND, GUNLANCE_HUNTER_8 }, { 0x23, 42, SOUND, 5 }, { 0x23, 42, SOUND, 0x1C }, { 0x23, 16, STEP, 1 }, { 0x23, 50, STEP, 0 },
    { 0x24, 14, SLIDE, 3 }, { 0x24, 28, SLIDE, 3 }, { 0x24, 6, SOUND, 0xA }, { 0x24, 16, STEP, 1 },
    { 0x26, 4, SLIDE, 3 }, { 0x26, 12, SHOUT, 0x43 }, { 0x26, 4, STEP, 0 }, { 0x26, 22, SLIDE, 3 }, { 0x26, 22, STEP, 0 }, { 0x26, 30, SLIDE, 0 },
    { 0x26, 30, STEP, 0 }, { 0x27, 4, SLIDE, 3 }, { 0x27, 12, SHOUT, 0x43 }, { 0x27, 4, STEP, 0 }, { 0x27, 22, SLIDE, 3 }, { 0x27, 22, STEP, 0 },
    { 0x27, 30, SLIDE, 0 }, { 0x27, 30, STEP, 0 }, { 0x28, 4, SLIDE, 3 }, { 0x28, 12, SHOUT, 0x43 }, { 0x28, 4, STEP, 0 }, { 0x28, 26, SLIDE, 3 },
    { 0x28, 26, STEP, 0 }, { 0x28, 30, SLIDE, 0 }, { 0x28, 30, STEP, 0 },
};

typedef struct Shots { u8 all, fired, still; } Shots;  /* shells of the full burst, the hunter does not travel */
#define SHOTS(p) ((Shots *)((char *)(p) + 0x7C4))      /* the place of the axe's own state: a hunter has one weapon */
#define STILL 0x20000                                  /* flag of an object: its motion does not move it, nor is its model placed */
#define SHELL_KIND(p) ((p)->unk5F5 % 3)                /* 0 normal, 1 long, 2 wide */
#define IS(n, a, b) ((n) >= (a) && (n) <= (b))
#define IS_SHOT(n) ((n) == SHOT || (n) == SHOT_HIGH || (n) == SHOT_LOW)
#define IS_SHELL(n) (IS(n, SHELL, LOW_AGAIN) || IS_SHOT(n) || (n) == RUN_SHELL)
#define IS_CHARGE(n) ((n) == CHARGE || (n) == CHARGE_HIGH || (n) == CHARGE_LOW || (n) == CHARGE_LOW2)
#define IS_QUICK(n) ((n) == QUICK || (n) == QUICK_HIGH || (n) == QUICK_LOW)
#define IS_SLAM(n) ((n) == SLAM || (n) == STAB_SLAM || (n) == SLASH_SLAM)

static s32 mode(Hunter *p) {
    return (p->unk67C && (u8)can_shell(p) ? LOADED : EMPTY) | (p->unk67C < p->unk67D ? ROOM : 0) | (p->unk672 ? COLD : 0);
}
static s32 over(Hunter *p, s32 n) {
    if (IS(n, UPPER, SLASH_UPPER2)) start_action(p, 2, 0xC, 0);
    else if (IS_SHELL(n) || n <= STAB_BACK || n == STAB_ON) end_action(p, 0, 6, 0);
    else return 0;
    return 1;
}
static s32 hop(Hunter *p) { return hop_out(p); }
static s32 bounce(Hunter *p, s32 n) { return bounced_plain(p, n); }
static const Combo combo = { BASE, ACTIONS, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits,
    noises, sizeof noises / sizeof *noises, { 0x25, 0x25 }, BOUNCE, mode, 0, hop, bounce, over };

static void shoot(Hunter *p) { fire_shell(p); shell_sharpness(p); }

extern Unk09D19760 *D_09D19760_game_sub;
static void flash(Hunter *p, s32 smoke, s32 big) {
    Unk09D19760_19030_0 *o;
    shell_smoke(p, smoke);
    shell_flash(p, SHELL_KIND(p) == 1 ? 2 : SHELL_KIND(p) == 2 ? 1 : 0);
    /* it is the second in the list, its size at +0x3C; the one of a charged shell is about 1.7 times as large in P3 */
    o = D_09D19760_game_sub->unk19030.unk0;
    if (big && o && o->unk4 && o->unk4->unk24 == 0 && (Hunter *)o->unk4->unkC == p) *(f32 *)((char *)o->unk4 + 0x3C) *= 1.7f;
}

/* What a shell does is set in its first frame: a charged one is stronger, those of the full burst by their kind, as in P3. */
extern void func_088652DC(char *);
extern void func_09B9C178_game_task(Unk09C18FD0_502C *);
static void h_shell(Unk09C18FD0_502C *o);
HOOK("game_task", func_09B9C178_game_task, h_shell);
static void h_shell(Unk09C18FD0_502C *o) {
    Hunter *p = *(Hunter **)((char *)o + 0x10); s32 n, k;
    ORIG(func_09B9C178_game_task)(o);
    if (!p || !is_type(p, 9) || p->unk298 != 1 || !IS(o->unkD, 1, 3)) return;
    n = p->unk299 - BASE; k = o->unkD - 1;
    if (IS_SHOT(n)) o->unk1E = o->unk1E * (k == 1 ? 145 : 120) / 100;
    if (n == BURST) o->unk1E = o->unk1E * (k == 0 ? 110 : k == 1 ? 90 : 100) / 100;
}

typedef struct Vec { f32 x, y, z, w; } __attribute__((aligned(16))) Vec;
extern void func_09C571D0(void *, s32, Vec *, s32);          /* dust where the blade hits the ground */
static void ground(Hunter *p) {
    f32 *at = (f32 *)&p->unk200; Vec v;
    v.x = at[0] + 170 * sine_of(p->unk1F4); v.y = at[1] + 15; v.z = at[2] + 170 * sine_of(p->unk1F4 + 0x4000); v.w = 1;
    blade_dust(p, 0, &v, 1);
    shake_camera(D_089CBBE4, 0, p);
}

static void burst(Hunter *p, s32 first) {
    Shots *s = SHOTS(p); s32 i;
    if (first) { s->all = p->unk67C; s->fired = 0; p->unk67C = 0; shake_camera(D_089CBBE4, 2, p); }
    for (i = 0; i < 3; i++) if (PASSES(p, 2 + 2 * i)) {
        s32 k;
        if (i != 1) flash(p, i, 0);
        for (k = 0; k < 2 && s->fired < s->all; k++) { shoot(p); s->fired++; }
    }
}

static s32 action(Hunter *p) {
    s32 n, first = p->unk1D5 == 0, step = p->unk1D5;
    if (p->unk299 < sizeof ours) {
        if (ours[p->unk299] == GAME) return 0;
        p->unk299 = BASE + ours[p->unk299];
    }
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    if (n == RELOAD || n == WYVERN || n == DRY || n == DRY_GUARD) { /* from a list of ours */
        p->unk299 = n == RELOAD ? 5 : n == WYVERN ? 3 : n == DRY ? 0xE : 0x13;
        return 0;
    }
    if (n == SLAM_WYVERN) { /* as from the guard, with another start */
        wyvern_fire(p);
        if (first) play_motion(p, ID(0x23), 4, 0);
        return 1;
    }
    if (!IS(n, STAB, STAB_BACK) && !IS(n, UPPER, SLASH_UPPER2) && !IS(n, SLASH, SLASH3) && n != RUN && n != RUN_ON && n != STAB_ON && n != SLASH_ON)
        ((u8 *)p)[0x33D] = 0; /* the other moves of P3 do not bounce off */
    combo_step(&combo, p);
    if (p->unk298 != 1 || p->unk299 != BASE + n) return 1;
    if (IS_SHELL(n)) {
        s32 high = n == HIGH || n == HIGH_AGAIN || n == SHOT_HIGH, low = n == LOW || n == LOW_AGAIN || n == SHOT_LOW;
        if (first) { p->unk1D7 = 0; if (p->unk67C) p->unk67C--; }
        /* once, when the main motion starts, or when it is blended in */
        if (p->unk1D5 == 2 && !SHOTS(p)->fired && (n != SHELL_AGAIN || (!first && p->unk80.unk10[0].unk2E == 0))) { SHOTS(p)->fired = 1; shoot(p); }
        if (SHOTS(p)->fired == 1 && !first && AT(p, 2)) { SHOTS(p)->fired = 2; flash(p, high ? 1 : low ? 2 : 0, IS_SHOT(n)); }
        if (IS_SHOT(n) && AT(p, 14)) {
            p->unk69C = 1.25f;
            if (!first) { SHOTS(p)->still = 1; p->unk288 |= STILL; place_model((char *)p); }
        }
        if (!IS_SHOT(n) && AT(p, 60) && *(u32 *)&p->unk480 & 0x200) start_action(p, 2, 3, 0);
        return 1;
    }
    if (IS_CHARGE(n)) {
        p->unk468 = 2;
        if (!first && PASSES(p, 30)) wyvern_glow(p);
        if (!first && ++p->unk414 >= 28) {
            p->unk468 = 30;
            combo_start(&combo, p, n == CHARGE ? SHOT : n == CHARGE_HIGH ? SHOT_HIGH : SHOT_LOW);
        }
        return 1;
    }
    if (IS_QUICK(n)) {
        p->unk468 = 2;
        if (first && p->unk67C < p->unk67D) p->unk67C++;
        if (PASSES(p, 34)) reload_effect(p, 3);
        if (AT(p, 70) && *(u32 *)&p->unk480 & 0x200) start_action(p, 2, 3, 0);
        return 1;
    }
    if (IS_SLAM(n)) { p->unk468 = 2; if (p->unk1D5 == 2 && PASSES(p, 60)) ground(p); return 1; }
    if (n == BURST) { p->unk468 = 2; burst(p, first); return 1; }
    switch (n) {
    case BOUNCE: if (first) shake_camera(D_089CBBE4, 0, p); break;
    case STAB_BACK: if (first) p->unk111C |= 0x1000; break;
    case DRAW:
        if (p->unk1D5 == 1) { combo_follow(&combo, p, L_DRAW); return 1; }
        if (step == 1) { p->unk111C &= ~0x800; return 1; }
        /* fall through */
    case RUN: case RUN_ON:
        if (!first && !AT(p, 44)) { ((f32 *)&p->unk200)[0] += 4 * sine_of(p->unk1F4); ((f32 *)&p->unk200)[2] += 4 * sine_of(p->unk1F4 + 0x4000); }
        break;
    }
    return 1;
}

/* A hop out of the slam has a motion of its own: the weapon is still in the ground. */
static void tick(Hunter *p) {
    if (SHOTS(p)->still && (p->unk298 != 1 || !IS_SHOT(p->unk299 - BASE))) { SHOTS(p)->still = 0; p->unk288 &= ~STILL; }
    if (p->unk298 == 0 && p->unk460 == 1 && IS_SLAM(p->unk461 - BASE) && p->unk1D5 == 1 && IS(p->unk299, 0x6B, 0x6E) && IS(p->unk324, 0x3F6, 0x3F8))
        play_motion(p, ID(0x26) + p->unk324 - 0x3F6, 2, 0);
    if (p->unk298 != 1 || !IS_SHELL(p->unk299 - BASE) || p->unk1D5 == 0) if (p->unk299 - BASE != BURST) SHOTS(p)->fired = 0;
}

static s32 sounds(Hunter *p) {
    if (p->unk324 == ID(0x1D)) { /* one blast for each shell, four at most */
        s32 n = SHOTS(p)->all;
        sound_at(p, 8, 0xD, 0);
        if (n >= 5) sound_at(p, 12, GUNLANCE_68, 1); else if (n >= 2) sound_at(p, 12, 0xD, 0);
        if (n >= 5) sound_at(p, 14, 0xD, 0);
        if (n >= 3) sound_at(p, 16, 0xD, 0);
    }
    if (p->unk324 == ID(8)) sound_at(p, 10, GUNLANCE_71, 1); /* wyvern fire: one more than in this game, which plays its own, too */
    return combo_sounds(&combo, p);
}

const Weapon gunlance = { { rows, 0 }, sizeof rows / sizeof *rows, tick, sounds, 0, 0, action };
#endif
