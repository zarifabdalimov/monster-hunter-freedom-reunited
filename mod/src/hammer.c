/* The hammer of Portable 3rd (its module we02, see CLAUDE.md), all moves:
 *  - Circle, then triangle twice: a swing, a chop and the big upswing. Triangle three times: two chops and the upswing.
 *  - R during a combo starts a charge out of it.
 *  - After the attack of the first charge: circle for a swing, triangle for a side blow, which leads on to both combos. After that of the
 *    second one: a swing. The drawing attack is the side blow, too.
 *  - Triangle during the spin, the third charge while running: upswing in its first two turns, the big one later.
 * The charge itself (actions 3, 4, 0xC to 0xE of the game: levels after 30 and 60 ticks, with walking) is the same in both games, so the
 * game's own stays; `ours` says what its other actions are now. */
#include "combo.h"
#if MOD_HAMMER

enum { BASE = 0x20 };
enum { SWING1, CHOP, SWING_CHOP, CHOP2, CHOP2_END, UPSWING, BOUNCE, DRAW, UP1, UP1_RUN, UP1_BOUNCE, UP2, UP2_RUN, POUND, SPIN_UP, SPIN_UPSWING, SIDE,
       UP1_SWING, SIDE_SWING, UP2_SWING, SIDE_CHOP, TABLES, /* these are tables, the others code */
       SPIN = TABLES, CHARGE_SWING, CHARGE_CHOP, CHARGE_UPSWING, ACTIONS };
enum { L_NONE, L_SWING, L_CHOP, L_SWING_CHOP, L_CHOP2, L_CHOP2_END, L_UPSWING, L_BOUNCE, L_SIDE, L_UP1, L_UP2, L_POUND, L_SPIN_UP, L_SPIN_UPSWING, LISTS };
enum { KEEP = 0xFF };
static const u8 ours[0x14] = { SWING1, CHOP, CHOP2, KEEP, KEEP, SPIN, UP2, POUND, DRAW, SPIN_UPSWING, BOUNCE, SWING_CHOP, KEEP, KEEP, KEEP, UP1, UP1_RUN,
    UP2_RUN, UP1_BOUNCE, UPSWING };

/* Motion 1:n of P3 lies in slot 0x20 + n (new_moves.py), as far as it is new; the others are the same as here. */
#define M(n) ID(0x20 + (n))
enum { M_CHOP = ID(2), M_SPIN_END = ID(4), M_POUND = ID(6), M_BOUNCE = ID(8), M_CHOP2 = ID(0xC), M_STEP = ID(0xD), M_CHARGE = 1007 };
static const Act acts[TABLES] = {
    [SWING1] = { 0, 0, 0, M(0x01), 4, 0, L_SWING, 60 }, [CHOP] = { 0, 0, 0, M_CHOP, 4, 0, L_CHOP, 27 },
    [SWING_CHOP] = { M(0x09), 8, 0, M_CHOP, 0, 16, L_SWING_CHOP, 0, 4 },
    [CHOP2] = { 0, 0, 0, M_CHOP2, 2, 0, L_CHOP2 }, [CHOP2_END] = { 0, 0, 0, M_CHOP, 4, 74, L_CHOP2_END },
    [UPSWING] = { M_STEP, 0, 0, M(0x0B), 0, 32, L_UPSWING, 28 }, [BOUNCE] = { 0, 0, 0, M_BOUNCE, 0, 0, L_BOUNCE },
    [DRAW] = { M(0x1E), 0, 0, M(0x22), 0, 8, L_SIDE, 60 }, [SIDE] = { 0, 0, 0, M(0x22), 4, 0, L_SIDE, 60 },
    [UP1] = { 0, 0, 0, M(0x05), 4, 0, L_UP1, 60 }, [UP1_RUN] = { 0, 0, 0, M(0x05), 4, 0, L_UP1, 60 }, [UP1_BOUNCE] = { 0, 0, 0, M(0x05), 2, 0, L_UP1, 60 },
    [UP2] = { 0, 0, 0, M(0x23), 4, 0, L_UP2, 60 }, [UP2_RUN] = { 0, 0, 0, M(0x23), 4, 0, L_UP2, 60 }, [POUND] = { 0, 0, 0, M_POUND, 2, 0, L_POUND, 60 },
    [SPIN_UP] = { 0, 0, 0, M(0x24), 4, 0, L_SPIN_UP, 60 }, [SPIN_UPSWING] = { 0, 0, 0, M(0x0B), 0, 0, L_SPIN_UPSWING, 28 },
    [UP1_SWING] = { M(0x29), 4, 0, M(0x01), 0, 14, L_SWING, 60 }, [SIDE_SWING] = { M(0x2A), 4, 0, M(0x01), 0, 18, L_SWING, 60 },
    [UP2_SWING] = { M(0x2B), 4, 0, M(0x01), 0, 18, L_SWING, 60, 10 }, [SIDE_CHOP] = { 0, 0, 0, M_CHOP, 6, 18, L_CHOP, 27 },
};

/* The attacks, with the numbers of P3 (most are those of this game, too): first frame, length, power, kind, how hard, .., stun; the shape of the
 * hammer is 3, that of the ground around it 4. */
enum { SOFT = 0x0A, HARD = 0x28, HARDEST = 0x32 };
enum { R_SWING, R_CHOP, R_SWING_CHOP, R_CHOP2, R_UPSWING, R_DRAW, R_SIDE, R_UP1, R_UP2, R_POUND, R_GROUND, R_SPIN, R_SPIN2, R_SPIN3, R_SPIN_END, R_SPIN_UP, ROWS };
#define R(from, length, power, kind, big, a2, a3, hard, shape, more, stun, side, frames) \
    { from, length, power, kind, { 0, big, a2, a3, hard, 1, shape, 0 }, { 0, 0 }, { 0, 1, more, 0, 0, 0, stun, side, frames, 0 } }
static Row rows[ROWS] = {
    [R_SWING] = R(22, 8, 15, 1, 0, 0x1E, 0x1E, SOFT, 3, 3, 22, 2, 4), [R_CHOP] = R(52, 8, 42, 1, 0, 0, 0x1E, HARD, 3, 3, 15, 0, 8),
    [R_SWING_CHOP] = R(52, 8, 20, 1, 0, 0, 0x1E, HARD, 3, 3, 15, 0, 8), [R_CHOP2] = R(48, 10, 20, 1, 0, 0, 0x1E, HARD, 3, 3, 15, 4, 4),
    [R_UPSWING] = R(34, 8, 90, 3, 0, 0, 0x1E, HARD, 3, 3, 50, 0, 0), [R_DRAW] = R(16, 6, 20, 3, 0, 0, 0x1E, HARD, 3, 3, 15, 4, 4),
    [R_SIDE] = R(16, 6, 20, 3, 0, 0, 0x1E, HARD, 3, 3, 15, 4, 4), [R_UP1] = R(20, 10, 25, 1, 0, 0, 0x1E, SOFT, 3, 3, 15, 2, 4),
    [R_UP2] = R(16, 12, 40, 3, 0, 0, 0x1E, SOFT, 3, 3, 40, 2, 4), [R_POUND] = R(20, 8, 15, 1, 0, 0, 0x1E, SOFT, 3, 3, 5, 0, 2),
    [R_GROUND] = R(0, 10, 76, 2, 0x10, 0, 0x1E, HARDEST, 4, 3, 27, 0, 6),
    [R_SPIN] = R(6, 8, 20, 1, 0, 0, 0, SOFT, 3, 1, 2, 0, 0), [R_SPIN2] = R(0, 12, 10, 1, 0, 0, 0, SOFT, 3, 1, 2, 0, 0),
    [R_SPIN3] = R(0, 16, 10, 1, 0, 0, 0, SOFT, 3, 1, 2, 0, 0), [R_SPIN_END] = R(12, 8, 40, 2, 0, 0, 0, HARDEST, 3, 1, 20, 0, 4),
    [R_SPIN_UP] = R(30, 10, 60, 1, 0, 0, 0x1E, SOFT, 3, 3, 40, 2, 4),
};
static const Blow hits[] = {
    { SWING1, 0, R_SWING }, { CHOP, 0, R_CHOP }, { SWING_CHOP, 16, R_SWING_CHOP }, { CHOP2, 0, R_CHOP2 }, { UPSWING, 32, R_UPSWING }, { DRAW, 8, R_DRAW },
    { UP1, 0, R_UP1 }, { UP1_RUN, 0, R_UP1 }, { UP1_BOUNCE, 0, R_UP1 }, { UP2, 0, R_UP2 }, { UP2_RUN, 0, R_UP2 }, { POUND, 0, R_POUND }, { POUND, 74, R_GROUND },
    { SPIN_UP, 0, R_SPIN_UP }, { SPIN_UPSWING, 0, R_UPSWING }, { SIDE, 0, R_SIDE }, { UP1_SWING, 14, R_SWING }, { SIDE_SWING, 18, R_SWING },
    { UP2_SWING, 18, R_SWING }, { SIDE_CHOP, 18, R_CHOP },
};

/* The triangle is the button of a link also together with circle. */
enum { T = TRI | BOTH, A_BIT = 0x10, QUARTER = 0x40 };
static const Link links[] = {
    { L_SWING, HELD_R, 0, CHARGE_SWING, 54, 74, 10, NO_TURN }, { L_SWING, T, 0, SWING_CHOP, 44, 74, 0, A_BIT },
    { L_CHOP, T, 0, CHOP2, 60, 88, 0, NO_TURN },
    { L_SWING_CHOP, HELD_R, 0, CHARGE_CHOP, 60, 88, 0, NO_TURN }, { L_SWING_CHOP, T, 0, UPSWING, 60, 88, 0, A_BIT },
    { L_CHOP2, T, 0, UPSWING, 58, 60, 0, A_BIT },
    { L_CHOP2_END, HELD_R, 0, CHARGE_CHOP, 74, 88, 0, NO_TURN }, { L_CHOP2_END, T, 0, UPSWING, 74, 88, 0, A_BIT },
    { L_UPSWING, HELD_R, 0, CHARGE_UPSWING, 70, 90, 0, NO_TURN },
    { L_BOUNCE, ANY, 0, UP1_BOUNCE, 32, 60, 30, QUARTER },
    { L_SIDE, CIR, 0, SIDE_SWING, 40, 66, 4, NO_TURN }, { L_SIDE, T, 0, SIDE_CHOP, 40, 66, 4, A_BIT },
    { L_UP1, CIR, 0, UP1_SWING, 38, 56, 0, NO_TURN }, { L_UP1, T, 0, SIDE, 38, 56, 0, NO_TURN },
    { L_UP2, ANY, 0, UP2_SWING, 54, 74, 0, A_BIT },
};
static const Exit exits[LISTS] = {
    [L_SWING] = { 44, 0, 0, 74 }, [L_CHOP] = { 80, 0, 0, 108 }, [L_SWING_CHOP] = { 80, 0, 0, 108 }, [L_CHOP2_END] = { 80, 0, 0, 108 },
    [L_UPSWING] = { 102, 0, 0, 122 }, [L_SIDE] = { 40, 0, 4, 66 }, [L_UP1] = { 42, 0, 0, 60 }, [L_UP2] = { 54, 0, 0, 74 }, [L_POUND] = { 98, 0, 0, 138 },
    [L_SPIN_UP] = { 90, 0, 0, 110 }, [L_SPIN_UPSWING] = { 102, 0, 0, 122 },
};
static const Noise noises[] = {
    { 0x21, 4, SOUND, 5 }, { 0x21, 4, STEP, 3 }, { 0x21, 22, SWING, 0x22 }, { 0x21, 18, SOUND, 4 }, { 0x21, 54, SOUND, 5 },
    { 0x21, 20, SLIDE, 3 }, { 0x21, 74, SLIDE, 0 }, { 0x21, 76, STEP, 0 }, { 0x23, 4, SWING, 0x22 }, { 0x23, 16, SOUND, 6 },
    { 0x23, 42, SOUND, 6 }, { 0x23, 4, SLIDE, 3 }, { 0x23, 46, STEP, 3 }, { 0x23, 4, SOUND, 4 }, { 0x23, 32, SOUND, 4 },
    { 0x23, 60, SOUND, 4 }, { 0x25, 14, SWING, 0x22 }, { 0x25, 4, SOUND, 2 }, { 0x25, 14, SOUND, 4 }, { 0x25, 50, SOUND, 5 },
    { 0x25, 52, STEP, 0 }, { 0x25, 42, SLIDE, 3 }, { 0x25, 88, STEP, 3 }, { 0x29, 10, SLIDE, 2 }, { 0x2A, 12, SOUND, 5 },
    { 0x2A, 16, SLIDE, 3 }, { 0x2B, 34, SOUND, 0x25 }, { 0x2B, 4, SOUND, 6 }, { 0x2B, 34, SOUND, 4 }, { 0x2B, 36, SOUND, 15 },
    { 0x2B, 88, SOUND, 5 }, { 0x2B, 138, SOUND, 2 }, { 0x2B, 130, SLIDE, 0 }, { 0x2B, 142, SLIDE, 0 }, { 0x2B, 8, STEP, 0 },
    { 0x2B, 84, STEP, 0 }, { 0x3E, 16, SLIDE, 3 }, { 0x3E, 10, SOUND, 2 }, { 0x3E, 18, STEP, 0 }, { 0x42, 10, SWING, 0x23 },
    { 0x42, 12, SOUND, 4 }, { 0x42, 36, SOUND, 5 }, { 0x42, 34, SLIDE, 0 }, { 0x42, 58, SLIDE, 0 }, { 0x42, 44, STEP, 0 },
    { 0x43, 16, SWING, 0x22 }, { 0x43, 6, SOUND, 4 }, { 0x43, 72, SOUND, 5 }, { 0x43, 14, SLIDE, 3 }, { 0x43, 118, SLIDE, 0 },
    { 0x43, 16, STEP, 0 }, { 0x43, 96, STEP, 0 }, { 0x43, 34, STEP, 3 }, { 0x44, 42, SWING, 0x22 }, { 0x44, 2, SOUND, 5 },
    { 0x44, 28, SOUND, 4 }, { 0x44, 86, SOUND, 2 }, { 0x44, 2, SOUND, 6 }, { 0x44, 84, SLIDE, 0 }, { 0x44, 4, STEP, 0 },
    { 0x44, 86, STEP, 0 }, { 0x48, 10, SOUND, 2 }, { 0x48, 32, SOUND, 5 }, { 0x48, 32, SLIDE, 3 }, { 0x48, 34, STEP, 0 },
    { 0x49, 6, SLIDE, 0 }, { 0x49, 6, SOUND, 5 }, { 0x4A, 4, SOUND, 5 }, { 0x4B, 12, SOUND, 5 }, { 0x4C, 4, SOUND, 5 },
    { 0x4C, 30, SOUND, 2 }, { 0x4C, 32, SLIDE, 3 }, { 0x4C, 44, SLIDE, 2 }, { 0x4C, 34, STEP, 0 },
};
static const Combo combo = { BASE, TABLES, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits, noises,
    sizeof noises / sizeof *noises, { 0x23, 0x24 }, BOUNCE, 0, 0,
    .firm = 1 << UPSWING | 1 << BOUNCE | 1 << UP2 | 1 << UP2_RUN | 1 << POUND | 1 << SPIN_UP | 1 << SPIN_UPSWING };

/* the head hits the ground: the camera shakes */
static const struct { u8 action, frame, how; } ground[] = { { CHOP, 56, 2 }, { SWING_CHOP, 56, 2 }, { SIDE_CHOP, 56, 2 }, { CHOP2, 52, 2 }, { UPSWING, 40, 1 },
    { SPIN_UPSWING, 40, 1 }, { POUND, 80, 2 }, { SPIN_UP, 30, 2 } };

/* forward for the first 30 frames, on top of the way of the motion; P3 counts from the frame before */
static void step_in(Hunter *p, f32 speed) {
    if (AT(p, 30)) return;
    speed *= sine_of(0x4000 - (s32)((p->unk80.unk10[0].unk0 - 2.0f) * (0x4000 / 24.0f)));
    ((f32 *)&p->unk200)[0] += speed * sine_of(p->unk1F4);
    ((f32 *)&p->unk200)[2] += speed * sine_of(p->unk1F4 + 0x4000);
}

/* 1 left, 2 right, 0. With the option "relative to the hunter" P3 takes a quarter around each side, this game more. */
static s32 steer(Hunter *p) {
    s32 d;
    if (D_089CC438->unk6ADE4 != 1) return combo_side(p);
    if ((s32)stick_used(p) <= 0) return 0;
    d = (u16)(p->unk49C + camera_angle(D_089CBBE4) - p->unk1F4);
    return d >= 0x2000 && d <= 0x6000 ? 1 : d >= 0xA000 && d <= 0xE000 ? 2 : 0;
}

/* The third charge while running: 4 or 5 turns, the stick steers. Triangle works at frame 44 of a turn. */
static void spin(Hunter *p) {
    s32 side;
    switch (p->unk1D5) {
    case 0:
        p->unk1D5 = 1; p->unk1D7 = 0; p->unk414 = 0;
        p->unk1D6 = p->unk60E + 2 > 5 ? 5 : p->unk60E + 2;
        play_motion(p, M(0x03), 6, 0);
        p->unk320 = p->unk1F4;
        make_attack(D_09C18FD0_game_task, p, R_FIRST + R_SPIN, 0);
        set_move(p, 0, 1, 0);
        p->unk468 = 60;
        return;
    case 1:
        p->unk468 = 2;
        side = steer(p);
        if (side) p->unk320 = p->unk1F4 = (u16)(p->unk1F4 + (side == 1 ? 0xC0 : -0xC0));
        if (p->unk1120 & 2) p->unk1D7 = 1; /* also together with circle */
        if (PASSES(p, 26)) make_attack(D_09C18FD0_game_task, p, R_FIRST + R_SPIN2, 0);
        if (PASSES(p, 52)) make_attack(D_09C18FD0_game_task, p, R_FIRST + R_SPIN3, 0);
        if (!PASSES(p, 44)) return;
        if (p->unk1D7) {
            combo_turn(p, A_BIT);
            combo_start(&combo, p, p->unk414 < 2 ? SPIN_UP : SPIN_UPSWING);
            return;
        }
        p->unk414++;
        if (--p->unk1D6 > 0) return;
        p->unk1D5 = 2;
        play_motion(p, M_SPIN_END, 0, 0);
        p->unk322 += 3;
        make_attack(D_09C18FD0_game_task, p, R_FIRST + R_SPIN_END, 0);
        p->unk111C &= ~0x800;
        return;
    }
    p->unk468 = 2;
    if (PASSES(p, 38)) shake_camera(D_089CBBE4, 1, p);
    if (!PLAYING(p)) end_action(p, 0, 6, 0);
}

/* A charge out of a combo: its own first motion, then the game's charge from where the time starts to count. */
static void charge(Hunter *p, s32 motion) {
    if (p->unk1D5 == 0) {
        p->unk1D5 = 1; p->unk414 = 0;
        p->unk410 |= 8;
        if (p->unk1138) { p->unk1138 = 0; end_effect(p, 4); }
        set_move(p, 0, 1, 0);
        play_motion(p, motion, 4, 0);
        *(s16 *)((char *)p + 0x672) = 0; p->unk60E = 0;
        p->unk468 = 60;
        return;
    }
    if (PLAYING(p)) return;
    p->unk299 = 3; p->unk1D5 = 3;
    play_motion(p, M_CHARGE, 0, 0);
    hammer_glow(p, 6, 0, 2, 0, 4.0f);
    p->unk468 = 1;
}

static s32 action(Hunter *p) {
    s32 n, i;
    if (p->unk299 < sizeof ours && ours[p->unk299] != KEEP) p->unk299 = BASE + ours[p->unk299];
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    switch (n) {
    case SPIN: spin(p); return 1;
    case CHARGE_SWING: charge(p, M(0x0A)); return 1;
    case CHARGE_CHOP: charge(p, M(0x28)); return 1;
    case CHARGE_UPSWING: charge(p, M(0x2C)); return 1;
    case CHOP2: /* goes on into the end of the first chop */
        if (p->unk1D5 == 2 && !PLAYING(p)) { p->unk299 = BASE + (n = CHOP2_END); p->unk1D5 = 0; }
        break;
    }
    combo_step(&combo, p);
    if (p->unk298 != 1 || p->unk299 != BASE + n || p->unk1D5 != 2) return 1;
    for (i = 0; i < sizeof ground / sizeof *ground; i++) if (ground[i].action == n && PASSES(p, ground[i].frame)) shake_camera(D_089CBBE4, ground[i].how, p);
    if (n == UP1_RUN || n == UP2) step_in(p, 18); else if (n == UP2_RUN) step_in(p, 27);
    return 1;
}

/* standing or running with the drawn hammer: triangle and circle together are a triangle, the rest is as it was */
static s32 drawn(Hunter *p) {
    if (p->unk1120 != 3 || (u8)may_act(p) == 0) return 0;
    combo_start(&combo, p, CHOP);
    return 1;
}

/* sounds, and the dust that this game shows with its own versions of the spin and the big upswing (by the number of the motion, func_09C45100) */
static s32 sounds(Hunter *p) {
    s32 m = p->unk80.unk10[0].unk0;
    if (p->unk324 == M(0x03) && m >= 10 && m < 66 && !(D_089CC438->unk1C & 3)) small_dust(p, 2, 0xD);
    if (p->unk324 == M(0x0B) && PASSES(p, 34)) { ground_dust(1.2f, p, 0xA, 0xC, 0, 0); small_dust(p, 0xA, 0x1F); }
    return combo_sounds(&combo, p);
}

const Weapon hammer = { { rows, 0 }, ROWS, 0, sounds, 0, 0, action, drawn };
#endif
