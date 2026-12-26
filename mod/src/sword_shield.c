/* The sword and shield of Portable 3rd (its module we01, see CLAUDE.md), all moves:
 *  - Circle: side slash and back slash; with the stick: a blow with the shield and one with its back, which stun.
 *  - The spinning slash is on SELECT, on both buttons in a combo and on circle with the stick back.
 *  - A new jump slash; out of it the lunge (triangle or circle), or an item (R and square) before it is over.
 *  - Triangle in the guard and after a side hop: the lunge at once. A guarded blow of middle strength pushes the hunter back for less time.
 * The game's own actions (0 to 12) still start here from the sheath, the guard and a side hop; `ours` says what they are now. */
#include "combo.h"
#if MOD_SWORD_SHIELD

enum { BASE = 0x20 };
enum { CUT1, CUT2, CUT3, LUNGE_CUT, BASH, BACKFIST, JUMP, DRAW, BOUNCE_JUMP, JUMP_LUNGE, LUNGE, SIDE1, SIDE2, GUARD_SLASH, SPIN, BOUNCE, ACTIONS };
enum { L_NONE, L_STAND, L_CUT1, L_CUT2, L_CUT3, L_BASH, L_BACKFIST, L_SIDE1, L_SIDE2, L_JUMP, L_LUNGE, L_SPIN, L_BOUNCE, LISTS };
enum { STICK = 1, BACK = 2 };                                                    /* how the stick is held */
static const u8 ours[13] = { CUT1, JUMP, SPIN, GUARD_SLASH, LUNGE, BOUNCE, CUT2, CUT3, LUNGE_CUT, DRAW, BOUNCE_JUMP, LUNGE, LUNGE };

/* The motions from 0x12 on are those of P3 (new_moves.py): 1:04 in 0x19, and 1:01, 1:02, 1:06, 2:0d, which differ a little from the old
 * ones, in 0x1A to 0x1D. The others are the same in both games. */
static const Act acts[ACTIONS] = {
    [CUT1] = { 0, 0, 0, ID(0x1A), 4, 0, L_CUT1 }, [LUNGE_CUT] = { 0, 0, 0, ID(0x1A), 2, 10, L_CUT1 }, [CUT2] = { 0, 0, 0, ID(0x1B), 2, 0, L_CUT2 },
    [CUT3] = { 0, 0, 0, ID(3), 2, 0, L_CUT3 }, [BASH] = { 0, 0, 0, ID(0x12), 4, 0, L_BASH }, [BACKFIST] = { 0, 0, 0, ID(0x13), 4, 0, L_BACKFIST },
    [SIDE1] = { 0, 0, 0, ID(0x14), 4, 0, L_SIDE1 }, [SIDE2] = { 0, 0, 0, ID(0x15), 4, 0, L_SIDE2 }, [SPIN] = { 0, 0, 0, ID(5), 4, 0, L_SPIN },
    [JUMP] = { 0, 0, 0, ID(0x19), 4, 0, L_JUMP, 100 }, [DRAW] = { ID(0x1E), 2, 0, ID(0x19), 0, 8, L_JUMP, 100 }, [BOUNCE_JUMP] = { 0, 0, 0, ID(0x19), 4, 0, L_JUMP },
    [JUMP_LUNGE] = { ID(0x18), 4, 0, ID(0x1C), 0, 16, L_LUNGE }, [LUNGE] = { 0, 0, 0, ID(0x1C), 2, 8, L_LUNGE },
    [GUARD_SLASH] = { 0, 0, 0, ID(0x10), 4, 0, L_NONE }, [BOUNCE] = { 0, 0, 0, ID(8), 0, 0, L_BOUNCE },
};

/* The attacks, with the numbers of P3. Its first frame is one of the motion, ours counts from the blow: a motion that starts later has
 * a row of its own. The shield is blunt and stuns. */
enum { SOFT = 0x0A, MIDDLE = 0x1E, HARD = 0x32 };
#define SWORD(from, length, power, kind, hard, side, frames) \
    { from, length, power, kind, { 0, 0, 0, 0, hard, 2, 6, 0 }, { 0, 0 }, { 0, 1, 2, 0, 0, 0, 0, side, frames, 0 } }
#define SHIELD(from, length, power, kind, stun, frames) \
    { from, length, power, kind, { 0, 0, 0, 0, MIDDLE, 1, 7, 0 }, { 0, 0 }, { 0, 1, 2, 0, 0, 0, stun, 0, frames, 0 } }
static Row rows[] = {
    SWORD(16, 6, 14, 1, SOFT, 0, 4), SWORD(6, 6, 14, 1, SOFT, 0, 4), SWORD(6, 8, 13, 1, SOFT, 2, 4), SHIELD(20, 4, 10, 1, 15, 2),
    SWORD(0, 6, 20, 2, MIDDLE, 0, 4), SHIELD(18, 6, 8, 1, 10, 4), SHIELD(14, 4, 14, 2, 15, 2), SWORD(32, 8, 17, 1, HARD, 0, 4),
    SWORD(24, 8, 17, 1, HARD, 0, 4), SWORD(0, 8, 14, 1, MIDDLE, 0, 4), SWORD(8, 8, 14, 1, MIDDLE, 0, 4), SWORD(22, 8, 21, 1, HARD, 0, 4),
    SWORD(8, 6, 17, 1, HARD, 0, 2), SWORD(14, 6, 14, 1, HARD, 0, 2), SWORD(26, 6, 24, 1, HARD, 4, 2),
};
static const Blow hits[] = {
    { CUT1, 0, 0 }, { LUNGE_CUT, 10, 1 }, { CUT2, 0, 2 }, { CUT3, 0, 3 }, { CUT3, 52, 4 }, { BASH, 0, 5 }, { BACKFIST, 0, 6 }, { JUMP, 0, 7 },
    { DRAW, 8, 8 }, { BOUNCE_JUMP, 0, 7 }, { JUMP_LUNGE, 16, 9 }, { LUNGE, 8, 10 }, { SIDE1, 0, 11 }, { SIDE2, 0, 12 }, { GUARD_SLASH, 0, 13 }, { SPIN, 0, 14 },
};

/* The frames of P3. Here an action begins two ticks after it is asked for, there at once: so we ask 4 frames earlier. A press is
 * seen one tick sooner here: the last frame is 2 earlier. */
#define NEXT(list, key, mode, action, from, to, early) { list, key, mode, action, (from) - 4, (to) - 2, (early) - 4 }
#define SPINS(list, from, to, early) NEXT(list, BOTH | SELECT, 0, SPIN, from, to, early), NEXT(list, CIR, BACK, SPIN, from, to, early)
#define CIRCLES(list, from, to, early) NEXT(list, CIR, STICK, BASH, from, to, early), NEXT(list, CIR, 0, SIDE1, from, to, early)
static const Link links[] = {
    { L_STAND, BOTH, 0, JUMP, 0, 0, 0 }, { L_STAND, SELECT, 0, SPIN, 0, 0, 0 }, { L_STAND, CIR, STICK, BASH, 0, 0, 0 },
    { L_STAND, CIR, 0, SIDE1, 0, 0, 0 }, { L_STAND, TRI, 0, CUT1, 0, 0, 0 },
    SPINS(L_CUT1, 24, 40, 10), CIRCLES(L_CUT1, 24, 40, 10), NEXT(L_CUT1, TRI, 0, CUT2, 24, 40, 10),
    SPINS(L_CUT2, 20, 36, 10), CIRCLES(L_CUT2, 20, 36, 10), NEXT(L_CUT2, TRI, 0, CUT3, 20, 36, 10),
    SPINS(L_CUT3, 64, 90, 14), CIRCLES(L_CUT3, 64, 90, 14),
    SPINS(L_BASH, 26, 40, 10), NEXT(L_BASH, CIR, 0, BACKFIST, 26, 40, 10), NEXT(L_BACKFIST, CIR | BOTH | SELECT, 0, SPIN, 40, 60, 10),
    SPINS(L_SIDE1, 28, 40, 10), NEXT(L_SIDE1, CIR, 0, SIDE2, 28, 40, 10), NEXT(L_SIDE2, CIR | BOTH | SELECT, 0, SPIN, 26, 38, 10),
    NEXT(L_JUMP, TRI | CIR, 0, JUMP_LUNGE, 38, 66, 14), NEXT(L_LUNGE, TRI | CIR, 0, LUNGE_CUT, 26, 38, 10), NEXT(L_BOUNCE, ANY, 0, BOUNCE_JUMP, 32, 40, 18),
};
#define ROLL(from, to, early) { (from) - 4, 0, (early) - 4, (to) - 2 }
static const Exit exits[LISTS] = {
    [L_CUT1] = ROLL(24, 46, 10), [L_CUT2] = ROLL(20, 36, 10), [L_CUT3] = ROLL(64, 90, 14), [L_BASH] = ROLL(26, 40, 10), [L_BACKFIST] = ROLL(40, 60, 10),
    [L_SIDE1] = ROLL(28, 46, 10), [L_SIDE2] = ROLL(26, 38, 10), [L_JUMP] = ROLL(38, 66, 14), [L_LUNGE] = ROLL(26, 46, 10), [L_SPIN] = ROLL(40, 70, 4),
};
/* Of the new motions; the old ones keep the sounds of the game. Sounds 0, 1, 2 and 5 of P3 are 4 or 6, 5, 1 and 6 here: the same recordings
 * in the banks of the weapons that both games have. The others come from P3 (more_sounds.h). */
static const Noise noises[] = {
    { 0x12, 10, SOUND, SWORD_4 }, { 0x12, 12, SLIDE, 3 }, { 0x12, 64, SLIDE, 0 }, { 0x12, 30, STEP, 3 },
    { 0x13, 16, VOICE, 0x38 }, { 0x13, 10, SOUND, SWORD_61 }, { 0x13, 10, SOUND, SWORD_4 }, { 0x13, 8, SOUND, SWORD_HUNTER_8 }, { 0x13, 12, SLIDE, 3 }, { 0x13, 66, SLIDE, 0 },
    { 0x13, 20, STEP, 0 }, { 0x13, 34, STEP, 3 },
    { 0x14, 18, VOICE, 4 }, { 0x14, 12, SOUND, 6 }, { 0x14, 8, SLIDE, 0 }, { 0x14, 58, SLIDE, 0 }, { 0x14, 34, STEP, 3 },
    { 0x15, 4, VOICE, 0x28 }, { 0x15, 6, SOUND, 5 }, { 0x15, 54, SLIDE, 0 }, { 0x15, 24, STEP, 2 },
    { 0x18, 12, VOICE, 0x14 }, { 0x18, 10, SOUND, 5 }, { 0x18, 12, SLIDE, 3 }, { 0x18, 6, STEP, 2 },
    { 0x19, 26, VOICE, 8 }, { 0x19, 8, SOUND, 6 }, { 0x19, 24, SOUND, 5 }, { 0x19, 36, SOUND, SWORD_HUNTER_13 }, { 0x19, 6, SLIDE, 3 }, { 0x19, 10, SLIDE, 3 }, { 0x19, 28, SLIDE, 3 },
    { 0x19, 34, SLIDE, 3 }, { 0x19, 84, SLIDE, 0 }, { 0x19, 28, STEP, 0 }, { 0x19, 60, STEP, 3 },
    { 0x1A, 16, VOICE, 4 }, { 0x1A, 14, SOUND, 4 }, { 0x1A, 12, SLIDE, 3 }, { 0x1A, 56, SLIDE, 0 }, { 0x1A, 12, STEP, 3 },
    { 0x1B, 4, VOICE, 0x13 }, { 0x1B, 6, SOUND, 4 }, { 0x1B, 12, SLIDE, 0 }, { 0x1B, 50, SLIDE, 0 }, { 0x1B, 54, STEP, 0 },
    { 0x1C, 16, VOICE, 0x14 }, { 0x1C, 10, SOUND, 5 }, { 0x1C, 4, SLIDE, 3 }, { 0x1C, 18, SLIDE, 3 }, { 0x1C, 66, SLIDE, 0 }, { 0x1C, 24, STEP, 3 },
    { 0x1D, 24, SLIDE, 3 }, { 0x1D, 36, SLIDE, 0 }, { 0x1D, 88, SLIDE, 0 }, { 0x1D, 42, STEP, 0 }, { 0x1D, 38, SOUND, SWORD_HUNTER_8 },
    { 0x1E, 4, SOUND, 1 }, { 0x1E, 6, SLIDE, 3 },
};

/* the stick within 30 degrees of straight back; the angle as roll_out has it: 0 is back, 0x8000 forward */
static s32 mode(Hunter *p) {
    s16 a = p->unk49C + 0x4000;
    if (!(*(u32 *)&p->unk480 & 0xF00000)) return 0;
    if (D_089CC438->unk6ADE4 == 1) a -= p->unk1F4 - 0x4000 - camera_angle(D_089CBBE4);
    return a > -0x1555 && a < 0x1555 ? STICK | BACK : STICK;
}

static const Combo combo = { BASE, ACTIONS, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits,
    noises, sizeof noises / sizeof *noises, { 0x23, 0x24 }, BOUNCE, mode, 0 };

/* R and square after the jump slash use the item, as in the guard, with the weapon in the hand */
#define WANTS_ITEM(p) (((u8 *)(p))[0x7C4])                    /* the place of the axe's own state: a hunter has one weapon */
static s32 item(Hunter *p) {
    if (AT(p, 24) && p->unk1120 == 4) WANTS_ITEM(p) = 1;
    if (!WANTS_ITEM(p) || !AT(p, 48) || AT(p, 77)) return 0;
    WANTS_ITEM(p) = 0;
    use_tool(p, 2);
    use_item(p, 0);
    p->unk674 |= 1;
    return p->unk298 != 1;
}

typedef struct { f32 x, y, z, w; } __attribute__((aligned(16))) Vec;
extern void func_09C571D0(void *, s32, Vec *, s32);
/* the blade of the jump slash hits the ground */
static void dust(Hunter *p) {
    f32 *at = (f32 *)&p->unk200; Vec v;
    v.x = at[0] + 80 * sine_of(p->unk1F4); v.y = at[1] + 15; v.z = at[2] + 80 * sine_of(p->unk1F4 + 0x4000); v.w = 1;
    blade_dust(p, 0, &v, 1);
}

static s32 action(Hunter *p) {
    s32 n, first = p->unk1D5 == 0;
    if (p->unk299 < sizeof ours) p->unk299 = BASE + ours[p->unk299];
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    if (first) WANTS_ITEM(p) = 0;
    if (n == GUARD_SLASH && !first && !PLAYING(p)) { start_action(p, 2, 12, 0); return 1; } /* back to the guard */
    if (acts[n].list == L_JUMP && p->unk1D5 == 2 && item(p)) return 1;
    if (acts[n].list == L_JUMP && p->unk324 == ID(0x19) && PASSES(p, 36)) dust(p);
    combo_step(&combo, p);
    if (n == BOUNCE && first) shake_camera(D_089CBBE4, 0, p);
    return 1;
}

/* standing or running with the drawn weapon */
static s32 drawn(Hunter *p) {
    if ((u8)may_act(p) == 0) return 1;
    if (combo_stance(&combo, p, L_STAND)) { if (p->unk299 == BASE + BASH) face_stick(p); return 1; }
    if (p->unk484 & 0x4000 && p->unk55A >= 75) ACTION(p, 0, 0x1C, 4);
    return 1;
}

/* Triangle in a side hop: from frame 32 on, not from 10, and the lunge starts two ticks sooner than the game does it. unk1D6: 1 pressed,
 * 2 with the stick to the left, 3 to the right: the lunge goes 45 degrees to that side. */
static void tick(Hunter *p) {
    if (p->unk298 != 0 || p->unk1D5 == 0 || p->unk1D6 == 0 || (p->unk324 != 1012 && p->unk324 != 1013)) return;
    if (!AT(p, 32)) { p->unk1D6 = 0; return; }
    if (!AT(p, 38) || AT(p, 42)) return;
    if (p->unk1D6 != 1) p->unk1F4 = p->unk320 = p->unk1F4 + (p->unk1D6 == 2 ? 0x2000 : -0x2000);
    combo_start(&combo, p, LUNGE);
}

/* A guarded blow pushes the hunter back, strength 0 of 0 and 1: the game plays the long motion from its middle and slides the hunter, P3
 * has a motion for it, which moves by itself. */
static s32 pushed(Hunter *p, s32 strong) {
    if (strong) return 0;
    if (p->unk1D5 == 0) { pushed_as_before(p, 0); play_motion(p, ID(0x1D), 0, 0); }
    else if (!PLAYING(p)) end_action(p, 0, 4, 0);
    return 1;
}

static s32 sounds(Hunter *p) { return combo_sounds(&combo, p); }

const Weapon sword_shield = { { rows, 0 }, sizeof rows / sizeof *rows, tick, sounds, 0, 0, action, drawn, .pushed = pushed };
#endif
