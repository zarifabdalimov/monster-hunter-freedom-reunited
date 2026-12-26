/* The lance of Portable 3rd (its module we03, see CLAUDE.md):
 *  - Triangle and circle together is a sweep, alone or between the thrusts; the charge starts with SELECT, or both while R is held.
 *  - R and circle: the counter stance. A blow on the shield becomes a thrust; without one the thrust comes when R is let go,
 *    a strong one after two seconds.
 *  - In the guard: triangle thrusts, with the stick the hunter runs behind the shield, triangle strikes with it and then thrusts.
 *  - Steps out of the guard, and any attack out of a step.
 * The charge itself, the steps and the guard stay those of the game, which start each other by number; `ours` says which of its
 * attacks (0 to 0x10) are now one of these actions. */
#include "combo.h"
#if MOD_LANCE

enum { BASE = 0x20, TYPE = 3 };
enum { MID, MID2, MID3, DRAW, BOUNCE_MID, SWEEP_MID, SWEEP_MID2, SHIELD_MID, HIT_MID, HOP_MID,
       HIGH, HIGH2, HIGH3, SWEEP_HIGH, SWEEP_HIGH2, WEAK, HIT_HIGH, HOP_HIGH,
       SWEEP, SWEEP_NEXT, SWEEP2, SWEEP3, POKE, FINISH, BOUNCE, REBOUND, WALL, COUNTER, STRONG, ADVANCE, SHIELD, CHARGE, ACTIONS };
enum { L_NONE, L_STAND, L_FIRST, L_SECOND, L_THIRD, L_COUNTERED, L_STRONG, L_SWEEP, L_SWEEP2, L_SWEEP3, L_POKE, L_FINISH, L_REBOUND,
       L_BOUNCE, L_GUARD, L_ADVANCE, L_SHIELD, L_STEP, L_LAST_STEP, LISTS };
enum { WITH_STICK = 1 };
enum { G_CHARGE = 3, G_STOP = 4, G_CHARGE_ON = 14, G_STOP_HIT = 15 };          /* actions of the game that stay */
static const u8 ours[0x11] = { MID, HIGH, POKE, CHARGE, 0, REBOUND, FINISH, BOUNCE, DRAW, MID2, MID3, BOUNCE_MID, HIGH2, HIGH3, 0, 0, WALL };

/* The motions of P3 1:07 to 1:1b lie in the slots 0x27 to 0x3b (new_moves.py). */
#define M(n) ID(0x20 + (n))
enum { THRUST = ID(5), UP = ID(6), GUARD_POSE = 0x3EE };
static const Act acts[ACTIONS] = {
    [MID] = { 0, 0, 0, THRUST, 4, 0, L_FIRST }, [MID2] = { 0, 0, 0, THRUST, 6, 10, L_SECOND }, [MID3] = { 0, 0, 0, THRUST, 6, 10, L_THIRD },
    [DRAW] = { 0x3F2, 2, 0, THRUST, 2, 34, L_FIRST }, [BOUNCE_MID] = { 0, 0, 0, THRUST, 4, 10, L_FIRST },
    [SWEEP_MID] = { M(0x08), 4, 0, THRUST, 0, 16, L_SECOND }, [SWEEP_MID2] = { M(0x08), 4, 0, THRUST, 0, 16, L_THIRD },
    [SHIELD_MID] = { M(0x0D), 4, 0, THRUST, 0, 20, L_FIRST },
    [HIT_MID] = { M(0x1A), 0, 0, THRUST, 0, 20, L_COUNTERED, 40 }, [HOP_MID] = { M(0x18), 0, 0, THRUST, 0, 20, L_COUNTERED, 40 },
    [HIGH] = { 0, 0, 0, UP, 4, 0, L_FIRST }, [HIGH2] = { 0, 0, 0, UP, -6, 10, L_SECOND }, [HIGH3] = { 0, 0, 0, UP, -6, 10, L_THIRD },
    [SWEEP_HIGH] = { M(0x09), 4, 0, UP, 0, 12, L_SECOND }, [SWEEP_HIGH2] = { M(0x09), 4, 0, UP, 0, 12, L_THIRD },
    [WEAK] = { M(0x16), 8, 0, UP, 0, 16, L_COUNTERED, 40, 4 },
    [HIT_HIGH] = { M(0x17), 0, 0, UP, 0, 16, L_COUNTERED, 40 }, [HOP_HIGH] = { M(0x1B), 0, 0, UP, 0, 16, L_COUNTERED, 40 },
    [SWEEP] = { 0, 0, 0, M(0x07), 4, 0, L_SWEEP }, [SWEEP_NEXT] = { 0, 0, 0, M(0x07), 4, 4, L_SWEEP },
    [SWEEP2] = { 0, 0, 0, M(0x07), 4, 4, L_SWEEP2 }, [SWEEP3] = { 0, 0, 0, M(0x07), 4, 4, L_SWEEP3 },
    [POKE] = { 0, 0, 0, ID(0x10), 2, 0, L_POKE }, [FINISH] = { 0, 0, 0, ID(0x0C), 2, 0, L_FINISH, 60 },
    [BOUNCE] = { 0, 0, 0, ID(0x11), 0, 0, L_BOUNCE }, [REBOUND] = { 0, 0, 0, ID(4), 0, 0, L_REBOUND }, [WALL] = { 0, 0, 0, ID(4), 0, 0, L_REBOUND },
    [COUNTER] = { 0, 0, 0, M(0x14), 4, 0, L_NONE }, [STRONG] = { 0, 0, 0, M(0x15), 2, 0, L_STRONG },
    [ADVANCE] = { 0, 0, 0, M(0x11), 4, 0, L_ADVANCE, 40 }, [SHIELD] = { 0, 0, 0, M(0x12), 4, 0, L_SHIELD },
};

/* The old thrusts keep their power, which is a little more than in P3 (23 for 20, 28 for 22); the new ones are raised as much. */
enum { R_MID, R_DRAW, R_MID3, R_HIGH, R_HIGH3, R_POKE, R_FINISH, R_STRONG, R_SWEEP, R_SHIELD };
#define R(from, length, power, kind, side, frames) { from, length, power, kind, { 0, 0, 0, 0, 0x32, 3, 5, 0 }, { 0, 0 }, { 0, 4, 2, 0, 0, 0, 0, side, frames, 0 } }
static Row rows[] = {
    R(20, 10, 23, 1, 0, 4), R(36, 10, 28, 1, 4, 6), R(20, 10, 30, 1, 0, 4), R(16, 8, 28, 1, 0, 4), R(16, 8, 30, 1, 0, 4), R(10, 4, 20, 1, 0, 2),
    R(12, 6, 40, 2, 0, 6), R(20, 10, 56, 1, 0, 4), { 32, 16, 22, 1, { 0, 0, 0, 0, 0x32, 3, 5, 0 }, { 0, 0 }, { 0, 1, 2, 0, 0, 0, 0, 2, 4, 0 } },
    { 10, 8, 16, 1, { 0, 0, 0, 0, 0x1E, 2, 7, 0 }, { 0, 0 }, { 0, 1, 2, 0, 0, 0, 0, 0, 2, 0 } }, /* a ball at the shield */
};
/* each attack is made when its motion starts; the row says at which frame it hits */
static const Blow hits[] = {
    { MID, 0, R_MID }, { MID2, 10, R_MID }, { MID3, 10, R_MID3 }, { DRAW | EARLY, 0, R_DRAW }, { BOUNCE_MID, 10, R_MID }, { SWEEP_MID, 16, R_MID },
    { SWEEP_MID2, 16, R_MID3 }, { SHIELD_MID, 20, R_MID }, { HIT_MID, 20, R_MID }, { HOP_MID, 20, R_MID }, { HIGH, 0, R_HIGH }, { HIGH2, 10, R_HIGH },
    { HIGH3, 10, R_HIGH3 }, { SWEEP_HIGH, 12, R_HIGH }, { SWEEP_HIGH2, 12, R_HIGH3 }, { WEAK, 16, R_HIGH }, { HIT_HIGH, 16, R_HIGH },
    { HOP_HIGH, 16, R_HIGH }, { SWEEP, 0, R_SWEEP }, { SWEEP_NEXT, 4, R_SWEEP }, { SWEEP2, 4, R_SWEEP }, { SWEEP3, 4, R_SWEEP }, { POKE, 0, R_POKE },
    { FINISH, 0, R_FINISH }, { STRONG, 0, R_STRONG }, { SHIELD, 0, R_SHIELD },
};

#define CHARGES(list, from, to, early) { list, BOTH | HOLD_R, 0, CHARGE, from, to, early }, { list, SEL, 0, CHARGE, from, to, early }
#define COUNTERS(list, from, to) { list, CIR | HOLD_R, 0, COUNTER, from, to, 0 }
#define THRUSTS(list, both, cir, tri, from, to, early) \
    { list, BOTH, 0, both, from, to, early }, { list, CIR, 0, cir, from, to, early }, { list, TRI, 0, tri, from, to, early }
static const Link links[] = {
    COUNTERS(L_STAND, 0, 0), { L_STAND, SEL, 0, CHARGE, 0, 0, 0 }, THRUSTS(L_STAND, SWEEP, HIGH, MID, 0, 0, 0),
    CHARGES(L_FIRST, 36, 62, 0), COUNTERS(L_FIRST, 36, 62), THRUSTS(L_FIRST, SWEEP2, HIGH2, MID2, 36, 62, 0),
    CHARGES(L_SECOND, 36, 62, 0), COUNTERS(L_SECOND, 36, 62), THRUSTS(L_SECOND, SWEEP3, HIGH3, MID3, 36, 62, 0),
    CHARGES(L_THIRD, 36, 62, 0),
    THRUSTS(L_COUNTERED, SWEEP2, HIGH2, MID2, 36, 62, 0), THRUSTS(L_STRONG, SWEEP2, HIGH2, MID2, 54, 74, 0),
    CHARGES(L_SWEEP, 60, 80, 0), COUNTERS(L_SWEEP, 60, 80), { L_SWEEP, CIR, 0, SWEEP_HIGH, 60, 80, 0 }, { L_SWEEP, TRI, 0, SWEEP_MID, 60, 80, 0 },
    CHARGES(L_SWEEP2, 60, 80, 0), COUNTERS(L_SWEEP2, 60, 80), { L_SWEEP2, CIR, 0, SWEEP_HIGH2, 60, 80, 0 }, { L_SWEEP2, TRI, 0, SWEEP_MID2, 60, 80, 0 },
    CHARGES(L_SWEEP3, 60, 80, 0), CHARGES(L_POKE, 18, 28, 10),
    THRUSTS(L_FINISH, SWEEP_NEXT, HIGH, MID, 72, 102, 0), { L_FINISH, SEL, 0, CHARGE, 72, 102, 0 },
    { L_REBOUND, ANY, 0, FINISH, 84, 86, 84 }, { L_BOUNCE, ANY, 0, BOUNCE_MID, 42, 46, 30 },
    CHARGES(L_GUARD, 0, 0, 0), COUNTERS(L_GUARD, 0, 0), { L_GUARD, TRI | HOLD_R, WITH_STICK, ADVANCE, 0, 0, 0 }, { L_GUARD, TRI | HOLD_R, 0, POKE, 0, 0, 0 },
    { L_ADVANCE, TRI, 0, SHIELD, 36, 46, 20 }, { L_SHIELD, TRI, 0, SHIELD_MID, 32, 52, 0 },
    THRUSTS(L_STEP, SWEEP, HIGH, MID, 34, 255, 12), THRUSTS(L_LAST_STEP, SWEEP, HIGH, MID, 34, 255, 12),
};
static const Exit exits[LISTS] = {
    [L_FIRST] = { 36, 0, 0, 62 }, [L_SECOND] = { 36, 0, 0, 62 }, [L_THIRD] = { 36, 0, 0, 62 }, [L_COUNTERED] = { 36, 0, 0, 62 },
    [L_STRONG] = { 54, 0, 0, 74 }, [L_SWEEP] = { 60, 0, 0, 80 }, [L_SWEEP2] = { 60, 0, 0, 80 }, [L_SWEEP3] = { 60, 0, 0, 80 },
    [L_POKE] = { 18, 0, 10, 28 }, [L_FINISH] = { 72, 0, 0, 102 }, [L_REBOUND] = { 84, 0, 84, 86 }, [L_STEP] = { 34, 0, 12, 254 },
};
/* The recordings are those of the lance here: 1, 3 to 6 are the same sounds as in P3 under other numbers, its own for the shield are missing. */
static const Noise noises[] = {
    { 0x27, 30, SWING, 0x32 }, { 0x27, 2, SOUND, 2 }, { 0x27, 28, SOUND, 6 }, { 0x27, 88, SOUND, 2 }, { 0x27, 126, SOUND, 5 }, { 0x27, 48, STEP, 0 },
    { 0x27, 130, STEP, 3 }, { 0x27, 38, SLIDE, 3 }, { 0x27, 120, SLIDE, 1 }, { 0x27, 128, SLIDE, 1 }, { 0x28, 4, STEP, 0 }, { 0x28, 8, SOUND, 5 },
    { 0x29, 6, SOUND, 5 }, { 0x29, 12, STEP, 0 }, { 0x31, 14, SLIDE, 3 }, { 0x31, 28, SLIDE, 3 }, { 0x31, 56, SLIDE, 3 }, { 0x31, 6, SOUND, 7 },
    { 0x31, 32, SHOUT, 0x44 }, { 0x31, 60, SOUND, 5 }, { 0x31, 16, STEP, 0 }, { 0x31, 50, STEP, 3 }, { 0x32, 8, SWING, 0x44 }, { 0x32, 6, SOUND, 6 },
    { 0x32, 60, SOUND, 5 }, { 0x32, 26, STEP, 0 }, { 0x32, 76, STEP, 3 }, { 0x32, 74, SLIDE, 1 }, { 0x34, 4, SOUND, 2 }, { 0x34, 16, SOUND, 3 },
    { 0x34, 32, SOUND, 5 }, { 0x34, 24, STEP, 3 }, { 0x34, 22, SLIDE, 3 }, { 0x35, 22, SWING, 0x44 }, { 0x35, 4, SOUND, 2 }, { 0x35, 10, SOUND, 6 },
    { 0x35, 22, SOUND, 0x25 }, { 0x35, 108, SOUND, 5 }, { 0x35, 116, SLIDE, 0 }, { 0x35, 120, STEP, 3 }, { 0x36, 10, SOUND, 2 },
    { 0x37, 14, SOUND, 7 }, { 0x37, 6, STEP, 0 }, { 0x3A, 14, SOUND, 7 }, { 0x3A, 6, STEP, 0 }, { 0x38, 14, SOUND, 7 }, { 0x38, 6, SLIDE, 0 },
    { 0x38, 4, STEP, 0 }, { 0x38, 48, STEP, 0 }, { 0x3B, 14, SOUND, 7 }, { 0x3B, 6, SLIDE, 0 }, { 0x3B, 4, STEP, 0 }, { 0x3B, 48, STEP, 0 },
    { 0x39, 4, SWING, 0x22 }, { 0x39, 10, SLIDE, 0 }, { 0x39, 82, SLIDE, 1 }, { 0x39, 18, SOUND, 5 }, { 0x39, 6, STEP, 0 }, { 0x39, 72, STEP, 0 },
};

typedef struct Lance { u8 steps, hop; } Lance;                 /* steps in a row; hop: the blow broke the counter stance */
static Lance lances[4];
#define L(p) (&lances[(p)->unk1E6 & 3])
#define IS_STEP(p) ((p)->unk298 == 0 && (p)->unk299 >= 0x6B && (p)->unk299 <= 0x6E)
#define HOLDS_R(p) (*(u32 *)&(p)->unk480 & 0x200)
#define DOES(p, n) ((p)->unk298 == 1 && (p)->unk299 == BASE + (n))

static s32 mode(Hunter *p) { return stick_used(p) ? WITH_STICK : 0; }

/* cross at the end of an attack, or of a step */
static s32 step(Hunter *p) {
    s32 n = IS_STEP(p) ? L(p)->steps + 1 : 0;
    if (DOES(p, REBOUND) || DOES(p, WALL)) { start_action(p, 1, G_STOP, 0); return 1; }
    if ((u8)step_out(p) == 0) return 0;
    L(p)->steps = n;
    return 1;
}

/* a thrust out of the shield is not stopped by what it hits */
static s32 hard(Hunter *p, s32 action) {
    s32 n = p->unk299 - BASE;
    if (n == HIT_MID || n == HOP_MID || n == HIT_HIGH || n == HOP_HIGH || n == SHIELD) return 0;
    return lance_bounced(p, action);
}

static const Combo combo = { BASE, ACTIONS, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits,
    noises, sizeof noises / sizeof *noises, { 0x23, 0x24 }, BOUNCE, mode, 0, step, hard };

/* The charge of the game, with the buttons of P3: triangle or circle thrusts, cross stops. Full speed comes after the first round there. */
static void charge(Hunter *p) {
    if (p->unk1120) p->unk1120 = 2;
    if (p->unk484 & 0x4000) p->unk1120 = 1;
    if (p->unk1D5 == 1 && AT(p, 50)) use_stamina(p, -2);
    if (p->unk1D5 == 2 && p->unk414 > 14) p->unk414 = 14;
}

static s32 action(Hunter *p) {
    s32 n = p->unk299, first = p->unk1D5 == 0;
    if (n == BASE + CHARGE) n = p->unk299 = G_CHARGE;
    if (n == G_CHARGE || n == G_CHARGE_ON) { charge(p); return 0; }
    if (n == G_STOP || n == G_STOP_HIT) return 0;
    if (n < sizeof ours) p->unk299 = BASE + ours[n];
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    if (first && n != FINISH) p->unk111C &= ~0x20;
    if (n == SHIELD) { p->unk10F0 = 0; p->unk10F1 = 100; }                   /* it cuts nothing */
    if (p->unk1D5 == 3) {                                                    /* the guard after a thrust */
        if (++p->unk414 > 10) start_action(p, 2, 0xC, 0);
        return 1;
    }
    if (p->unk1D5 == 2 && !PLAYING(p)) switch (n) {
    case POKE: p->unk1D5 = 3; p->unk414 = 0; play_motion(p, GUARD_POSE, 2, 0); set_flags(p, 0x8000); return 1;
    case ADVANCE: start_action(p, 2, 0xC, 0); return 1;
    case REBOUND: start_action(p, 1, G_CHARGE_ON, 0); return 1;
    case WALL: start_action(p, 1, G_STOP, 0); return 1;
    }
    combo_step(&combo, p);
    if (!DOES(p, n)) return 1;
    switch (n) {
    case COUNTER:
        if (first) { set_flags(p, 0x8000); break; }
        p->unk414++;
        if (!HOLDS_R(p)) p->unk1D6 = 1;
        if (p->unk1D6 && PASSES(p, 40)) combo_start(&combo, p, WEAK); /* later it is too late: the strong one comes */
        else if (p->unk414 >= 60) combo_start(&combo, p, STRONG);
        break;
    case ADVANCE: if (first) { set_flags(p, 0x8000); roll_stamina(p, -75); } break;
    case REBOUND: case WALL: if (first) p->unk33C = p->unk396 = 0; else use_stamina(p, -2); break;
    case BOUNCE: if (first) shake_camera(D_089CBBE4, 0, p); break;
    }
    return 1;
}

/* standing or running with the drawn weapon */
static s32 drawn(Hunter *p) {
    if ((u8)may_act(p) == 0) return 1;
    p->unk111C &= ~0x820;
    if (combo_stance(&combo, p, L_STAND)) return 1;
    turn_with_stick(p);
    if (p->unk484 & 0x4000 && p->unk55A >= 75) { L(p)->steps = 0; ACTION(p, 0, 0x6D, 4); }
    return 1;
}

/* What a button starts in the guard. While the shield is still going up (motion 0x3ED) only the counter stance answers. */
static void guard(Hunter *p) {
    if ((u8)may_act(p) == 0) return;
    if (p->unk324 == 0x3ED) { if (HOLDS_R(p) && p->unk1120 == 1) combo_start(&combo, p, COUNTER); return; }
    if (combo_stance(&combo, p, L_GUARD)) return;
    if (p->unk484 & 0x4000 && p->unk55A >= 75) { L(p)->steps = 0; ACTION(p, 0, 0x6D, 4); }
    else if (stick_used(p) && p->unk324 != 0x3F3) start_action(p, 0, 7, 4);
}
extern void func_09AA8F10_game_task(Hunter *);
static void h_guard(Hunter *p);
HOOK("game_task", func_09AA8F10_game_task, h_guard);
static void h_guard(Hunter *p) { if (is_type(p, TYPE)) guard(p); else ORIG(func_09AA8F10_game_task)(p); }

/* Holding the guard: the game looks at the buttons only after 0x12, P3 from the start, and lets go two frames earlier. */
extern void func_09A8DB90_game_task(Hunter *, s32);
static void h_guards(Hunter *p, s32 a);
HOOK("game_task", func_09A8DB90_game_task, h_guards);
static void h_guards(Hunter *p, s32 a) {
    s32 n = p->unk299, first = p->unk1D5 == 0, up = p->unk324 == GUARD_POSE; f32 f = p->unk80.unk10[0].unk0;
    ORIG(func_09A8DB90_game_task)(p, a);
    if (!is_type(p, TYPE)) return;
    if (first) { if (up && a) play_motion(p, GUARD_POSE, 0, f); return; }    /* the pose goes on */
    if (p->unk298 != 2 || p->unk299 != n || p->unk3F4 > 0x12) return;
    if (HOLDS_R(p)) guard(p); else if (p->unk3F4 > 0x10) start_action(p, 2, 8, 0);
}

/* The steps: attacks, and up to three in a row. The game's own test of the buttons there sees none. */
extern void func_09AA4170_game_task(Hunter *, s32);
static void h_step(Hunter *p, s32 way);
HOOK("game_task", func_09AA4170_game_task, h_step);
static void h_step(Hunter *p, s32 way) {
    s32 first = p->unk1D5 == 0, button = p->unk1120, cross = p->unk484 & 0x4000;
    if (!is_type(p, TYPE)) { ORIG(func_09AA4170_game_task)(p, way); return; }
    p->unk1120 = 0; p->unk484 &= ~0x4000;
    ORIG(func_09AA4170_game_task)(p, way);
    p->unk1120 = button; p->unk484 |= cross;
    if (!IS_STEP(p)) return;
    if (first) combo_begin(p); else combo_follow(&combo, p, L(p)->steps < 2 && way != 3 ? L_STEP : L_LAST_STEP);
}

/* A blow on the shield. The counter stance and the run behind the shield have their own answer; the limits are those of the lance. */
extern void func_09A6CA90_game_task(Hunter *);
static void h_guarded(Hunter *p);
HOOK("game_task", func_09A6CA90_game_task, h_guarded);
static void h_guarded(Hunter *p) {
    s32 v = *(u8 *)&p->unk3CC, counter = DOES(p, COUNTER);
    if (is_type(p, TYPE)) L(p)->hop = 0;
    if (!is_type(p, TYPE) || !(counter || DOES(p, ADVANCE))) { ORIG(func_09A6CA90_game_task)(p); return; }
    v += (u8)has_skill(p, 0x29) == 1 ? -20 : (u8)has_skill(p, 0x28) == 1 ? -10 : (u8)has_skill(p, 0x2A) == 1 ? 10 : (u8)has_skill(p, 0x2B) == 1 ? 20 : 0;
    if (v >= 50) { L(p)->hop = counter; ACTION(p, 2, 0xA, 0xC); }
    else if (counter) {
        s32 stick = stick_used(p) >= 2;
        ACTION(p, 1, BASE + (v >= 40 ? stick ? HOP_MID : HOP_HIGH : stick ? HIT_MID : HIT_HIGH), 0xC);
    }
    roll_stamina(p, v >= 40 ? -180 : v >= 15 ? -100 : -75);
}

/* A strong blow pushes the hunter back: slower and longer than here, and out of the counter stance with a motion of its own.
 * all: the motion once, else it jumps to its end in two places (without a blend, or he would be put back by what the motion had travelled). */
extern void func_09A8D1C0_game_task(Hunter *, s32);
static void h_pushed(Hunter *p, s32 all);
HOOK("game_task", func_09A8D1C0_game_task, h_pushed);
static void h_pushed(Hunter *p, s32 all) {
    enum { PUSHED = 0x587 };
    f32 f = p->unk80.unk10[0].unk0, z = 0;
    if (!is_type(p, TYPE)) { ORIG(func_09A8D1C0_game_task)(p, all); return; }
    if (p->unk1D5 == 0) {
        ORIG(func_09A8D1C0_game_task)(p, all);
        p->unk1D6 = p->unk1D7 = 0;
        set_move(p, 0, 0, 0);
        play_motion(p, all && L(p)->hop ? M(0x19) : PUSHED, 0, 0);
        L(p)->hop = 0;
        return;
    }
    if (all && !AT(p, 90)) z = -10 * sine_of(0x4000 - (s32)(f / 104 * 0x4000));
    if (!all && !AT(p, 30)) z = -15 * sine_of(0x4000 - (s32)(f / 32 * 0x4000));
    ((f32 *)&p->unk200)[0] += z * sine_of(p->unk1F4); ((f32 *)&p->unk200)[2] += z * sine_of(p->unk1F4 + 0x4000);
    if (!PLAYING(p)) start_action(p, 2, 0xC, 0);
    else if (!all && !p->unk1D6 && AT(p, 34)) { p->unk1D6 = 1; play_motion(p, PUSHED, 0, 0x32); }
    else if (!all && !p->unk1D7 && AT(p, 60)) { p->unk1D7 = 1; play_motion(p, PUSHED, 0, 0x54); }
}

static s32 sounds(Hunter *p) { return combo_sounds(&combo, p); }

const Weapon lance = { { rows, 0 }, sizeof rows / sizeof *rows, 0, sounds, 0, 0, action, drawn };
#endif
