/* The great sword of Portable 3rd (its module we00, see CLAUDE.md):
 *  - Side blow with the flat of the blade: triangle after a charged slash or after the kick. It stuns.
 *  - After it: triangle with the stick to any side holds the strong charge, triangle alone charges once more as usual, circle and
 *    both buttons give the rising slash and the wide slash.
 *  - Strong charge: levels after 25, 50 and 70 frames instead of 30, 60 and 80, and more power.
 *  - Its kick. */
#include "moves.h"
#if MOD_GREAT_SWORD

enum { KICK = 4, RISING = 5, WIDE = 9, CHARGE = 0x13,                /* actions of the game */
       BLOW = 0x20, BLOW_KICK, STRONG, STRONG_SLASH, AGAIN, TO_WIDE, TO_WIDE_R, TO_RISING, TO_RISING_L };
enum { M_KICK = ID(9), M_BLOW = ID(0x20), M_STRONG, M_BLOW_KICK, M_SLASH, M_WIDE, M_RISING, M_WIDE_R, M_RISING_L, M_AGAIN };
enum { R_KICK = R_FIRST, R_BLOW, R_STRONG, ROWS = 6 };
enum { ONLY_CIRCLE = 1, ONLY_TRIANGLE = 2, BOTH = 3 };               /* unk1120 */

/* First frame, length, power as in P3, whose numbers for the old moves are ours. The strongest charge has 100 there and 110 here:
 * the strong one gets 132 for 120. */
#define HIT(from, length, power, kind, a2, a3, a4, a5, a6, a7, more, stun, side, frames) \
    { from, length, power, kind, { 0, 0, a2, a3, a4, a5, a6, a7 }, { 0, 0 }, { 0, more, 5, 0, 0, 0, stun, side, frames, 0 } }
#define SLASH(power, more) HIT(46, 8, power, 1, 0, 0xE0, 0x1E, 2, 0, 0, more, 0, 2, 4)
static Row rows[ROWS] = {
    HIT(12, 6, 2, 1, 0, 0xE0, 0x0A, 1, 1, 8, 1, 0, 0xFF, 0),
    HIT(36, 6, 18, 2, 0x1E, 0x1E, 0x28, 1, 0, 0, 1, 22, 0, 6),
    SLASH(52, 1), SLASH(72, 1), SLASH(90, 1), SLASH(132, 0x1B),
};

typedef struct { f32 x, y, z, w; } __attribute__((aligned(16))) Vec;
extern void func_09C571D0(void *, s32, Vec *, s32);          /* dust where the blade hits the ground */

#define is_great_sword(p) is_type(p, 0)
#define BYTE(p, at) ((u8 *)(p))[at]
#define HALF(p, at) (*(s16 *)((char *)(p) + (at)))
#define WORD(p, at) (*(u32 *)((char *)(p) + (at)))
#define REAL(p, at) (*(f32 *)((char *)(p) + (at)))
#define TIME(p) HALF(p, 0x672)                               /* how long the charge lasts, */
#define LEVEL(p) BYTE(p, 0x60E)                              /* and what it gives */
#define SPEED(p) REAL(p, 0x69C)
#define STUCK(p) ((s8)BYTE(p, 0x558) > 0)

static void begin(Hunter *p, s32 motion, s32 blend, s32 from, s32 row, s32 stamina) {
    p->unk1D5 = 1; p->unk1D6 = 0; p->unk1D7 = 0;
    p->unk614 |= 0x800;
    set_move(p, 0, 1, 0);
    play_motion(p, motion, blend, from);
    set_turn(p, 0);
    if (row) make_attack(D_09C18FD0_game_task, p, row, 0);
    p->unk468 = stamina;
}

/* the blow lands: 1 while the blade sticks; bounces as the game's own attacks do */
static s32 lands(Hunter *p, s32 heavy) {
    if (p->unk1D5 == 2) {
        if (!STUCK(p)) { p->unk1D5 = 3; blade_trail(p, 0x1C, 0, 0); }
        return 1;
    }
    if (!BYTE(p, 0x33D) || p->unk1D7) return 0;
    p->unk1D7 = 1;
    shake_camera(D_089CBBE4, 0, p);
    if ((u8)after_hit(p, heavy) == 1) { p->unk1D5 = 2; shake_camera(D_089CBBE4, heavy ? 1 : 2, p); }
    return 1;
}

static s32 may(Hunter *p, f32 from, f32 to) {
    if (!AT(p, from) || AT(p, to) || !(u8)may_act(p)) return 0;
    roll_out(p); /* roll */
    WORD(p, 0x111C) &= ~0x800;
    turn_with_stick(p);
    return p->unk298 == 1;
}
#define PRESSED(p) WORD(p, 0x1120)

static void kick(Hunter *p) {
    if (p->unk1D5 == 0) { begin(p, M_KICK, 4, 0, R_KICK, 60); return; }
    if (!PLAYING(p)) { end_action(p, 0, 4, 0); return; }
    if (may(p, 24, 48) && PRESSED(p) == ONLY_TRIANGLE) ACTION(p, 1, BLOW_KICK, 4);
}

static void blow(Hunter *p, s32 kicked) {
    if (p->unk1D5 == 0) {
        if (kicked) { begin(p, M_BLOW_KICK, 8, 0, 0, 70); p->unk1D5 = 9; } else begin(p, M_BLOW, 4, 0, R_BLOW, 70);
        return;
    }
    if (p->unk1D5 == 9) { if (!PLAYING(p)) begin(p, M_BLOW, 0, 34, R_BLOW, 70); return; }
    if (!PLAYING(p)) { end_action(p, 0, 4, 0); return; }
    if (lands(p, 0) || !may(p, 56, 80)) return;
    switch (PRESSED(p)) {
    case BOTH: ACTION(p, 1, (u8)stick_side(p, 0x200000) == 1 ? TO_WIDE_R : TO_WIDE, 4); break;
    case ONLY_CIRCLE: ACTION(p, 1, (u8)stick_side(p, 0x800000) == 1 ? TO_RISING_L : TO_RISING, 4); break;
    case ONLY_TRIANGLE: ACTION(p, 1, BYTE(p, 0x49E) ? STRONG : AGAIN, 4); break;
    }
}

/* the time a charge may be held; the skills for faster and slower charging */
static void charge(Hunter *p) {
    p->unk410 |= 8;
    TIME(p) = 0; LEVEL(p) = 0; BYTE(p, 0x1149) = 0;
    p->unk414 = (u8)has_skill(p, 0xD7) == 1 ? 72 : (u8)has_skill(p, 0xD8) == 1 ? 108 : 90;
}

static void strong(Hunter *p) {
    p->unk468 = 2;
    if (p->unk1D5 == 0) { begin(p, M_STRONG, 4, 0, 0, 2); charge(p); return; }
    if (p->unk1E6 != D_089CC438->unk28) return; /* a guest: the other PSP says when */
    if (AT(p, 34)) {
        if (WORD(p, 0x1124) != ONLY_TRIANGLE) p->unk1D6 = 1; /* let go */
        if (!p->unk1D7) { p->unk1D7 = 1; spirit_glow(p, 8, 1.0f); BYTE(p, 0x1149) = 1; }
        if (p->unk1D6 == 0) { SPEED(p) = 0.5f; TIME(p)++; if (--p->unk414 <= 0) p->unk1D6 = 1; }
        else SPEED(p) = 1.0f;
    }
    if (AT(p, 66) && p->unk1D6 == 1) {
        LEVEL(p) = charge_level(p);
        SPEED(p) = 1.0f;
        start_action(p, 1, STRONG_SLASH, 4);
    }
}

static void strong_slash(Hunter *p) {
    if (p->unk1D5 == 0) {
        s32 n = LEVEL(p) > 3 ? 3 : LEVEL(p);
        begin(p, M_SLASH, 4, 0, R_STRONG + n, 70);
        BYTE(p, 0x10F0) = 100 + 10 * n;
        if (n == 3) spirit_glow(p, 4, 1.0f);
        return;
    }
    if (!PLAYING(p)) { end_action(p, 0, 4, 0); return; }
    if (lands(p, 1)) { TIME(p) = 0; LEVEL(p) = 0; return; }
    if (!p->unk1D7 && PASSES(p, 52)) { /* into the ground */
        f32 *at = (f32 *)&p->unk200; Vec v;
        v.x = at[0] + 150 * sine_of(p->unk1F4); v.y = at[1] + 15; v.z = at[2] + 150 * sine_of(p->unk1F4 + 0x4000); v.w = 1;
        if (LEVEL(p) == 3) spirit_glow(p, 0xA, 1.0f); else blade_dust(p, 0, &v, 1);
        shake_camera(D_089CBBE4, 0, p);
    }
    if (AT(p, 80)) { TIME(p) = 0; LEVEL(p) = 0; may(p, 80, 130); }
}

/* a short motion, then an attack of the game from its middle, which goes on as if it had started there */
static void into(Hunter *p, s32 motion, s32 turn, s32 action, s32 state, s32 next, s32 blend, s32 from, s32 row) {
    if (p->unk1D5 == 0) {
        p->unk320 = p->unk1F4 = (u16)(p->unk1F4 + turn);
        begin(p, motion, turn ? 0 : 4, 0, 0, 60);
        if (action == CHARGE) charge(p);
        return;
    }
    if (PLAYING(p)) return;
    begin(p, next, blend, from, row, 60);
    p->unk299 = action; p->unk1D5 = state;
}

extern void func_09BA09E0_game_task(Hunter *);
static void h_action(Hunter *p);
HOOK("game_task", func_09BA09E0_game_task, h_action);
static void h_action(Hunter *p) {
    switch (is_great_sword(p) ? p->unk299 : 0) {
    case KICK: kick(p); break;
    case BLOW: blow(p, 0); break;
    case BLOW_KICK: blow(p, 1); break;
    case STRONG: strong(p); break;
    case STRONG_SLASH: strong_slash(p); break;
    case AGAIN: into(p, M_AGAIN, 0, CHARGE, 2, ID(1), 0, 16, 0); break;
    case TO_WIDE: into(p, M_WIDE, 0, WIDE, 1, ID(7), 2, 64, 1); break;
    case TO_WIDE_R: into(p, M_WIDE_R, -0x2000, WIDE, 1, ID(7), 2, 64, 1); break;
    case TO_RISING: into(p, M_RISING, 0, RISING, 1, ID(6), 2, 26, 2); break;
    case TO_RISING_L: into(p, M_RISING_L, 0x2000, RISING, 1, ID(6), 2, 26, 2); break;
    default: ORIG(func_09BA09E0_game_task)(p);
    }
}

/* what follows an attack of the game, in its frames; 3 and 4: the slash without and with a charge */
extern void func_09BA2D68_game_task(Hunter *, s32);
static void h_follow(Hunter *p, s32 from);
HOOK("game_task", func_09BA2D68_game_task, h_follow);
static void h_follow(Hunter *p, s32 from) {
    if ((from == 3 || from == 4) && is_great_sword(p) && PRESSED(p) == ONLY_TRIANGLE && (u8)may_act(p)) {
        turn_with_stick(p);
        ACTION(p, 1, BLOW, 4);
        return;
    }
    ORIG(func_09BA2D68_game_task)(p, from);
}

/* the strong charge reaches its levels after 25, 50 and 70 frames */
static u8 h_level(Hunter *p);
static s32 glows; /* the glow of the strong charge asks, see h_glow */
HOOK("BOOT.BIN", func_088D1BA8, h_level);
static u8 h_level(Hunter *p) {
    s16 t = TIME(p); u8 r;
    if ((p->unk324 != M_STRONG && !glows) || !is_great_sword(p)) return ORIG(func_088D1BA8)(p);
    TIME(p) = t <= 50 ? t * 6 / 5 : t + 10;
    r = ORIG(func_088D1BA8)(p);
    TIME(p) = t;
    return r;
}

/* the glow of a charge ends when the motion is none of the game's charges */
typedef struct Glow { u8 pad0[0xC]; Hunter *of; u8 pad10[0x14]; u8 kind; } Glow;
extern void func_09CB4458(Glow *);
static void h_glow(Glow *o);
HOOK("game_sub", func_09CB4458, h_glow);
static void h_glow(Glow *o) {
    Hunter *p = o->kind == 8 ? o->of : 0;
    if (!p || p->unk324 != M_STRONG || !is_great_sword(p)) { ORIG(func_09CB4458)(o); return; }
    p->unk324 = ID(1); glows = 1;
    ORIG(func_09CB4458)(o);
    p->unk324 = M_STRONG; glows = 0;
}

/* Frames of P3; its sounds 3, 1, 2, 0 and 70 are 4, 5, 1, 2 and 7 here. */
static s32 sounds(Hunter *p) {
    switch (p->unk324) {
    case M_KICK:
        sound_at(p, 12, ANY_OF(0x23, 3, 0x24, 1), 0);
        sound_at(p, 52, 1, 0);
        slide_at(p, 48, 0);
        step_at(p, 20, 3);
        return 1;
    case M_BLOW:
        sound_at(p, 36, ANY_OF(0x23, 3, 0x24, 3), 0);
        sound_at(p, 8, 1, 0);
        sound_at(p, 20, 5, 0);
        sound_at(p, 96, 1, 0);
        return 1;
    case M_BLOW_KICK:
        sound_at(p, 4, 1, 0);
        slide_at(p, 8, 0);
        return 1;
    case M_STRONG:
        sound_at(p, 4, 4, 0);
        sound_at(p, 20, 2, 0);
        slide_at(p, 28, 0);
        step_at(p, 34, 3);
        return 1;
    case M_SLASH:
        sound_at(p, 42, ANY_OF(0x25, 3, 0x24, 2), 0);
        sound_at(p, 22, 5, 0);
        sound_at(p, 48, 7, 0);
        sound_at(p, 160, 1, 0);
        slide_at(p, 176, 1);
        step_at(p, 82, 3);
        return 1;
    case M_WIDE:
    case M_WIDE_R:
        sound_at(p, 8, 4, 0);
        sound_at(p, 48, 5, 0);
        slide_at(p, 44, 2);
        return 1;
    case M_RISING:
    case M_RISING_L:
        sound_at(p, 30, 5, 0);
        slide_at(p, 24, 0);
        step_at(p, 26, 3);
        return 1;
    case M_AGAIN:
        sound_at(p, 8, 4, 0);
        slide_at(p, 16, 2);
        step_at(p, 16, 3);
        return 1;
    }
    return 0;
}

const Weapon great_sword = { { rows, 0 }, ROWS, 0, sounds, 0, 0 };
#endif
