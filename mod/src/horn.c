/* The hunting horn of Portable 3rd (its module we12, see CLAUDE.md), all moves:
 *  - Each attack puts a note on the staff: triangle the first of the horn, circle and SELECT the second, both buttons the third.
 *  - R swings the horn, the hunter plays, and the song that the last four notes hold takes effect. Without a song the hunter stops.
 *  - R again while playing: one more attack (with the stick to the left or right another one), then the song once more, which strengthens it.
 * The notes, songs and their effects are those of this game (its table, func_09BB11B0), so its list of songs stays true.
 * The game's own actions (4 to 0x27) still start here from the sheath, a roll or R; `ours` says what they are now. */
#include "combo.h"
#if MOD_HORN

enum { BASE = 0x28 };
enum { SMASH, SWING_L, STAB, SWING_R, POUND, BACK, PLAY_POUND, END_FRONT, DRAW_SMASH, PLAY_SMASH, BOUNCE_END, PLAY, PLAY_BACK, BOUNCE, BOUNCE_SWING,
       DRAW_PLAY, DRAW_PLAY2, SMASH_POUND, SWING_STAB, COMBO_POUND, END, END_BACK, PLAY_STAB,
       /* playing again, a short song: from the front (1109), standing (1108), from the back (1110) */
       AGAIN_F, AGAIN_S, AGAIN_B, AGAIN_FL, AGAIN_SL, AGAIN_BL, ENCORE, ENCORE_BACK, AGAIN_FR, AGAIN_SR, AGAIN_BR,
       SPIN_LAST, /* a long song: the attack above, then one more */
       LONG_FL, LONG_SL, LONG_BL, LONG_FR, LONG_SR, LONG_BR, LONG_F, LONG_S, LONG_B,
       SMASH_2, SWING_L_2, SWING_R_2, STAB_2, BACK_2, LAST_R, LAST_L, NONE_33, SWING_L_3, SWING_R_3, STAB_3, BACK_3, ACTIONS }; /* the numbers of P3 */
enum { L_NONE, /* nothing may follow, no roll */ L_STAND, L_BACK, L_POUND, L_SWING_R, L_STAB, L_SWING_L, L_SMASH, L_BOUNCE, LISTS };
static const u8 ours[0x28] = { PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, SWING_R, SWING_L, STAB, STAB, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, END, POUND,
    PLAY, PLAY, PLAY, BOUNCE, DRAW_SMASH, END, END, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, PLAY, STAB, PLAY, BOUNCE_SWING, DRAW_PLAY, PLAY };

/* The motions: N those of P3 that new_moves.py adds, M those of this game, with the number of P3 behind them. */
#define N(n) ID(0x20 + (n))
enum { M_01 = ID(1), M_02 = ID(2), M_03 = ID(3), M_04 = ID(4), M_08 = ID(5), M_09 = ID(6), M_0A = ID(7), M_18 = ID(9), M_19 = ID(0xA), M_0B = ID(0xC),
       M_11 = ID(0xD), M_12 = ID(0xE), M_13 = ID(0xF), M_1A = ID(0x12), M_1B = ID(0x13), M_2B = ID(0x14), M_1C = ID(0x16), M_1D = ID(0x17), M_2C = ID(0x18),
       M_BOUNCE = ID(0x1D), M_1E = ID(0x1E), M_DRAW = 1006 };

#define THEN(n) (n) + 1, 0
#define THEN_AT(n, at) (n) + 1, at
static const Act acts[ACTIONS] = {
    [SMASH] = { 0, 0, 0, N(6), 4, 0, L_SMASH, 70 }, [SMASH_2] = { N(0x22), 4, 0, N(6), 0, 22, L_SMASH, 70 }, [DRAW_SMASH] = { M_DRAW, 2, 0, N(6), 0, 36, L_SMASH, 70 },
    [SWING_L] = { 0, 0, 0, M_02, 16 | RUNS, 0, L_SWING_L, 50 }, [SWING_L_2] = { N(0x20), 4, 0, M_02, 0, 14, L_SWING_L, 50 },
    [SWING_L_3] = { N(0x25), 0, 0, M_02, 0, 22, L_SWING_L, 50, 0, N(0x24), 4, 24 },
    [STAB] = { 0, 0, 0, M_04, 4, 0, L_STAB, 30 }, [SWING_STAB] = { 0, 0, 0, M_04, 20 | RUNS, 0, L_STAB, 30 }, [STAB_2] = { N(0x21), 4, 0, M_04, 0, 6, L_STAB, 30 },
    [STAB_3] = { N(0x26), 0, 8, M_04, 6, 6, L_STAB, 30, 0, N(0x24), 4, 34 },
    [SWING_R] = { 0, 0, 0, M_01, 16 | RUNS, 0, L_SWING_R, 50 }, [BOUNCE_SWING] = { M_1E, 4, 0, M_01, 0, 10, L_SWING_R, 50 },
    [SWING_R_2] = { N(0x1F), 4, 0, M_01, 0, 12, L_SWING_R, 50 }, [SWING_R_3] = { N(0x24), 4, 0, M_01, 0, 18, L_SWING_R, 50 },
    [POUND] = { 0, 0, 0, M_03, 4, 0, L_POUND, 60 }, [COMBO_POUND] = { 0, 0, 0, M_03, 16 | RUNS, 0, L_POUND, 60 },
    [SMASH_POUND] = { N(0x26), 4, 0, M_03, 0, 10, L_POUND, 60, 0, N(0x24), 4, 32 },
    [BACK] = { 0, 0, 0, N(7), 16 | RUNS, 0, L_BACK, 60 }, [BACK_2] = { N(0x23), 4, 0, N(7), 0, 30, L_BACK, 60 }, [BACK_3] = { N(0x28), 4, 0, N(7), 0, 8, L_BACK, 60, 0, N(0x24), 4, 26 },
    [END_FRONT] = { M_12, 2, 0, M_11, 0, 26, L_NONE }, [END] = { 0, 0, 0, M_11, 0, 0, L_NONE }, [END_BACK] = { M_13, 2, 0, M_11, 0, 26, L_NONE },
    [BOUNCE] = { 0, 0, 0, M_BOUNCE, 0, 0, L_BOUNCE, 0, 0, 0, 0, 0, THEN(BOUNCE_END) }, [BOUNCE_END] = { 0, 0, 0, M_01, 0, 68, L_NONE },
    /* the attacks before the song sounds again */
    [AGAIN_F] = { N(0x17), 0, 0, N(0x10), 0, 4, L_NONE, 2, 28, M_2B, 4, 0, THEN(ENCORE_BACK) }, [AGAIN_S] = { N(0x17), 4, 0, N(0x10), 0, 4, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE_BACK) },
    [AGAIN_B] = { N(0x17), 0, 0, N(0x10), 0, 4, L_NONE, 2, 24, M_2C, 4, 0, THEN(ENCORE_BACK) },
    [AGAIN_FL] = { M_1B, 4, 0, M_19, 0, 12, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) }, [AGAIN_SL] = { 0, 0, 0, M_19, 4, 0, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) },
    [AGAIN_BL] = { M_1D, 4, 0, M_19, 0, 16, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) }, [AGAIN_FR] = { M_1A, 4, 0, M_18, 0, 14, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) },
    [AGAIN_SR] = { 0, 0, 0, M_18, 4, 0, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) }, [AGAIN_BR] = { M_1C, 4, 0, M_18, 0, 26, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) },
    [LONG_FL] = { N(0x15), 4, 0, N(0x14), 0, 40, L_NONE, 2, 0, 0, 0, 0, THEN_AT(LAST_L, 80) }, [LONG_SL] = { 0, 0, 0, N(0x14), 4, 0, L_NONE, 2, 0, 0, 0, 0, THEN_AT(LAST_L, 80) },
    [LONG_BL] = { N(0x15), 0, 0, N(0x14), 0, 40, L_NONE, 2, 18, N(0x16), 4, 0, THEN_AT(LAST_L, 80) },
    [LONG_FR] = { N(0x15), 4, 0, N(0x14), 0, 40, L_NONE, 2, 0, 0, 0, 0, THEN_AT(LAST_R, 80) }, [LONG_SR] = { 0, 0, 0, N(0x14), 4, 0, L_NONE, 2, 0, 0, 0, 0, THEN_AT(LAST_R, 80) },
    [LONG_BR] = { N(0x15), 0, 0, N(0x14), 0, 40, L_NONE, 2, 18, N(0x16), 4, 0, THEN_AT(LAST_R, 80) },
    [LONG_F] = { N(0x15), 4, 0, N(0x14), 0, 40, L_NONE, 2, 0, 0, 0, 0, THEN(SPIN_LAST) }, [LONG_S] = { 0, 0, 0, N(0x14), 4, 0, L_NONE, 2, 0, 0, 0, 0, THEN(SPIN_LAST) },
    [LONG_B] = { N(0x15), 0, 0, N(0x14), 0, 40, L_NONE, 2, 18, N(0x16), 4, 0, THEN(SPIN_LAST) },
    [LAST_L] = { N(0x2A), 0, 0, M_19, 0, 16, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) }, [LAST_R] = { N(0x29), 0, 0, M_18, 0, 22, L_NONE, 2, 0, 0, 0, 0, THEN(ENCORE) },
    [SPIN_LAST] = { N(0x17), 0, 0, N(0x10), 0, 4, L_NONE, 2, 26, 0, 0, 0, THEN(ENCORE_BACK) },
};

/* The attacks, with the numbers of P3: first frame, length, power, how it throws, how hard, the part of the horn, how much it stuns, .. */
enum { SOFT = 0x0A, HARD = 0x28, BELL = 0x10, GRIP = 0x11 };
#define H(from, length, power, kind, hard, part, stun, side, frames) \
    { from, length, power, kind, { 0, 0, 0x1E, 0x1E, hard, 1, part, 0 }, { 0, 0 }, { 0, 1, 3, 0, 0, 0, stun, side, frames, 0 } }
static Row rows[] = {
    H(48, 18, 33, 1, HARD, BELL, 20, 4, 18), H(50, 12, 30, 1, HARD, BELL, 20, 2, 8), H(16, 6, 10, 1, SOFT, GRIP, 0, 2, 2), H(28, 14, 30, 1, HARD, BELL, 20, 4, 8),
    H(24, 6, 15, 1, SOFT, BELL, 5, 2, 8), H(26, 32, 45, 1, SOFT, BELL, 25, 4, 32), H(28, 12, 30, 1, HARD, BELL, 15, 4, 8), H(42, 16, 33, 1, HARD, BELL, 22, 0, 16),
    H(28, 12, 27, 1, HARD, BELL, 15, 4, 8), H(42, 10, 20, 2, HARD, BELL, 0, 4, 8), H(26, 32, 40, 3, HARD, BELL, 25, 0, 32), H(24, 30, 35, 1, HARD, BELL, 22, 0, 30),
    H(40, 16, 35, 1, HARD, BELL, 22, 0, 16), H(26, 16, 20, 1, SOFT, BELL, 15, 0, 12), H(42, 20, 35, 1, SOFT, BELL, 22, 4, 12), H(26, 20, 30, 1, SOFT, BELL, 25, 0, 16),
    H(24, 16, 20, 1, SOFT, BELL, 0, 0, 12), H(18, 18, 25, 1, SOFT, BELL, 22, 0, 14),
    { 0, 10, 45, 2, { 0, 0x10, 0, 0x1E, 0x32, 1, 4, 0 }, { 0, 0 }, { 0, 1, 3, 0, 0, 0, 10, 0, 4, 0 } }, /* the wave that the pound makes in the ground */
};
static const Blow hits[] = {
    { SMASH, 0, 0 }, { SMASH_2, 22, 0 }, { DRAW_SMASH, 36, 0 }, { SWING_L, 0, 1 }, { SWING_L_2, 14, 1 }, { SWING_L_3, 22, 1 }, { STAB, 0, 2 }, { SWING_STAB, 0, 2 },
    { STAB_2, 6, 2 }, { STAB_3, 6, 2 }, { SWING_R, 0, 3 }, { SWING_R_3, 18, 3 }, { BOUNCE_SWING, 10, 8 }, { SWING_R_2, 12, 8 }, { POUND, 0, 4 }, { COMBO_POUND, 0, 4 },
    { SMASH_POUND, 10, 4 }, { POUND, 92, 18 }, { COMBO_POUND, 92, 18 }, { SMASH_POUND, 92, 18 }, { BACK, 0, 5 }, { BACK_2, 30, 5 }, { BACK_3, 8, 5 },
    { AGAIN_F | EARLY, 28, 10 }, { AGAIN_S | EARLY, 0, 10 }, { AGAIN_B | EARLY, 24, 10 }, { SPIN_LAST | EARLY, 26, 10 },
    { AGAIN_F, 4, 15 }, { AGAIN_S, 4, 15 }, { AGAIN_B, 4, 15 }, { SPIN_LAST, 4, 15 },
    { AGAIN_FL, 12, 11 }, { AGAIN_SL, 0, 11 }, { AGAIN_BL, 16, 11 }, { LAST_L, 16, 11 }, { AGAIN_FR, 14, 12 }, { AGAIN_SR, 0, 12 }, { AGAIN_BR, 26, 12 }, { LAST_R, 22, 12 },
    { LONG_FL, 40, 7 }, { LONG_SL, 0, 7 }, { LONG_BL, 40, 7 }, { LONG_FR, 40, 7 }, { LONG_SR, 0, 7 }, { LONG_BR, 40, 7 }, { LONG_F, 40, 7 }, { LONG_S, 0, 7 }, { LONG_B, 40, 7 },
};

static const Link links[] = {
    { L_STAND, KEY_R, 0, PLAY, 0, 0, 0 }, { L_STAND, BOTH | TILT, 0, POUND, 0, 0, 0 }, { L_STAND, BOTH, 0, BACK, 0, 0, 0 }, { L_STAND, TRI | TILT, 0, SMASH, 0, 0, 0 },
    { L_STAND, TRI, 0, SWING_L, 0, 0, 0 }, { L_STAND, CIR, 0, SWING_R, 0, 0, 0 }, { L_STAND, SELECT, 0, STAB, 0, 0, 0 },
    { L_BACK, KEY_R, 0, PLAY_BACK, 74, 84, 74 }, { L_BACK, BOTH, 0, POUND, 120, 255, 50 }, { L_BACK, TRI | TILT, 0, SMASH, 120, 255, 50 },
    { L_BACK, CIR, 0, SWING_R, 120, 255, 50 }, { L_BACK, TRI, 0, SWING_L, 120, 255, 50 }, { L_BACK, SELECT, 0, STAB, 120, 255, 50 },
    { L_POUND, KEY_R, 0, PLAY_POUND, 128, 162, 128 }, { L_POUND, BOTH, 0, BACK_2, 128, 162, 50 }, { L_POUND, TRI | TILT, 0, SMASH_2, 128, 162, 50 },
    { L_POUND, CIR, 0, SWING_R_2, 128, 162, 50 }, { L_POUND, TRI, 0, SWING_L_2, 128, 162, 50 }, { L_POUND, SELECT, 0, STAB_2, 128, 162, 50 },
    { L_SWING_R, KEY_R, 0, PLAY, 82, 104, 82 }, { L_SWING_R, BOTH | TILT, 0, COMBO_POUND, 82, 104, 30 }, { L_SWING_R, BOTH, 0, BACK, 82, 104, 30 },
    { L_SWING_R, TRI | TILT, 0, SMASH, 82, 104, 30 }, { L_SWING_R, TRI, 0, SWING_L, 82, 104, 30 }, { L_SWING_R, SELECT, 0, STAB, 82, 104, 30 },
    { L_SWING_R, CIR, 0, SWING_STAB, 82, 104, 30 },
    { L_STAB, KEY_R, 0, PLAY_STAB, 50, 70, 50 }, { L_STAB, BOTH | TILT, 0, COMBO_POUND, 52, 70, 30 }, { L_STAB, BOTH, 0, BACK, 52, 70, 30 },
    { L_STAB, TRI | TILT, 0, SMASH, 52, 70, 30 }, { L_STAB, TRI, 0, SWING_L, 52, 70, 30 }, { L_STAB, CIR | SELECT, 0, SWING_R, 52, 70, 30 },
    { L_SWING_L, KEY_R, 0, PLAY, 92, 114, 92 }, { L_SWING_L, BOTH | TILT, 0, COMBO_POUND, 92, 114, 30 }, { L_SWING_L, BOTH, 0, BACK, 92, 114, 30 },
    { L_SWING_L, TRI, 0, SMASH, 92, 114, 30 }, { L_SWING_L, CIR, 0, SWING_R, 92, 114, 30 }, { L_SWING_L, SELECT, 0, STAB, 92, 114, 30 },
    { L_SMASH, KEY_R, 0, PLAY_SMASH, 80, 100, 80 }, { L_SMASH, BOTH | TILT, 0, SMASH_POUND, 80, 90, 30 }, { L_SMASH, BOTH, 0, BACK_3, 80, 90, 30 },
    { L_SMASH, CIR, 0, SWING_R_3, 80, 90, 30 }, { L_SMASH, TRI, 0, SWING_L_3, 80, 90, 30 }, { L_SMASH, SELECT, 0, STAB_3, 80, 90, 30 },
    { L_BOUNCE, ANY, 0, BOUNCE_SWING, 32, 50, 30 },
};
static const Exit exits[LISTS] = {
    [L_BACK] = { 100, 0, 0, 254 }, [L_POUND] = { 120, 0, 50, 182 }, [L_SWING_R] = { 74, 0, 0, 254 }, [L_STAB] = { 38, 0, 0, 254 }, [L_SWING_L] = { 82, 0, 30, 114 },
    [L_SMASH] = { 90, 0, 0, 170 },
};
static const Noise noises[] = {
    /* those of the game, here because it plays none while a motion changes (RUNS) */
    { 1, 20, SWING, 0x33 }, { 1, 12, SLIDE, 3 }, { 1, 12, STEP, 0 }, { 1, 70, SLIDE, 0 }, { 1, 4, SOUND, 5 }, { 1, 20, SOUND, 4 }, { 1, 80, SOUND, 2 },
    { 2, 40, SWING, 0x33 }, { 2, 20, SLIDE, 3 }, { 2, 20, STEP, 0 }, { 2, 88, STEP, 0 }, { 2, 2, SOUND, 5 }, { 2, 34, SOUND, 4 }, { 2, 70, SOUND, 2 },
    { 3, 22, MAYBE, 6 }, { 3, 76, SOUND, 0x25 }, { 3, 14, SLIDE, 0 }, { 3, 34, STEP, 3 }, { 3, 74, SLIDE, 3 }, { 3, 74, STEP, 0 }, { 3, 192, SLIDE, 0 }, { 3, 194, STEP, 0 },
    { 3, 2, SOUND, 5 }, { 3, 24, SOUND, 6 }, { 3, 74, SOUND, 4 }, { 3, 84, SOUND, 7 }, { 3, 158, SOUND, 5 }, { 3, 192, SOUND, 2 },
    { 4, 18, MAYBE, 6 }, { 4, 12, SLIDE, 3 }, { 4, 12, STEP, 0 }, { 4, 62, SLIDE, 0 }, { 4, 62, STEP, 0 }, { 4, 14, SOUND, 6 },
    { 0x26, 48, SWING, 0x22 }, { 0x26, 10, SLIDE, 0 }, { 0x26, 12, STEP, 0 }, { 0x26, 62, SLIDE, 3 }, { 0x26, 94, SLIDE, 2 }, { 0x26, 110, SLIDE, 2 },
    { 0x26, 112, STEP, 0 }, { 0x26, 156, SLIDE, 0 }, { 0x26, 158, STEP, 0 }, { 0x26, 4, SOUND, 1 }, { 0x26, 34, SOUND, 4 }, { 0x26, 56, SOUND, 7 },
    { 0x26, 116, SOUND, 2 }, { 0x27, 6, MAYBE, 4 }, { 0x27, 48, SLIDE, 3 }, { 0x27, 48, STEP, 0 }, { 0x27, 74, SLIDE, 2 }, { 0x27, 80, STEP, 0 },
    { 0x27, 86, SLIDE, 2 }, { 0x27, 100, SLIDE, 2 }, { 0x27, 108, STEP, 0 }, { 0x27, 12, SOUND, 1 }, { 0x27, 40, SOUND, 6 }, { 0x27, 50, SOUND, 7 },
    { 0x27, 90, SOUND, 5 }, { 0x27, 120, SOUND, 2 }, { 0x2D, 68, SWING, 0x22 }, { 0x2D, 10, SLIDE, 0 }, { 0x2D, 12, STEP, 0 }, { 0x2D, 62, SLIDE, 3 },
    { 0x2D, 94, SLIDE, 2 }, { 0x2D, 110, SLIDE, 2 }, { 0x2D, 112, STEP, 0 }, { 0x2D, 4, SOUND, 1 }, { 0x2D, 24, SOUND, 4 }, { 0x2D, 34, SOUND, 7 },
    { 0x2D, 70, SOUND, 2 }, { 0x2D, 116, SOUND, 2 }, { 0x2E, 10, SLIDE, 0 }, { 0x2E, 12, STEP, 0 }, { 0x2E, 4, SOUND, 1 }, { 0x2F, 20, SLIDE, 0 },
    { 0x2F, 22, STEP, 0 }, { 0x2F, 64, SLIDE, 3 }, { 0x2F, 64, STEP, 0 }, { 0x2F, 98, SLIDE, 0 }, { 0x2F, 2, SOUND, 5 }, { 0x2F, 26, SOUND, 4 },
    { 0x2F, 56, SOUND, 2 }, { 0x30, 20, SLIDE, 0 }, { 0x30, 22, STEP, 0 }, { 0x30, 64, SLIDE, 3 }, { 0x30, 64, STEP, 0 }, { 0x30, 98, SLIDE, 0 },
    { 0x30, 2, SOUND, 5 }, { 0x30, 30, SOUND, 4 }, { 0x30, 64, SOUND, 4 }, { 0x30, 86, SOUND, 2 }, { 0x34, 40, MAYBE, 6 }, { 0x34, 10, SLIDE, 0 },
    { 0x34, 62, SLIDE, 3 }, { 0x34, 78, SLIDE, 2 }, { 0x34, 80, STEP, 0 }, { 0x34, 102, SLIDE, 0 }, { 0x34, 4, STEP, 0 }, { 0x34, 2, SOUND, 1 },
    { 0x34, 40, SOUND, 6 }, { 0x34, 70, SOUND, 4 }, { 0x35, 2, SOUND, 5 }, { 0x35, 14, SOUND, 4 }, { 0x36, 2, SOUND, 5 }, { 0x36, 14, SOUND, 4 },
    { 0x37, 6, MAYBE, 4 }, { 0x37, 48, SLIDE, 3 }, { 0x37, 48, STEP, 0 }, { 0x37, 74, SLIDE, 2 }, { 0x37, 80, STEP, 0 }, { 0x37, 86, SLIDE, 2 },
    { 0x37, 100, SLIDE, 2 }, { 0x37, 108, STEP, 0 }, { 0x37, 2, SOUND, 1 }, { 0x37, 40, SOUND, 6 }, { 0x37, 50, SOUND, 7 }, { 0x37, 90, SOUND, 5 },
    { 0x37, 120, SOUND, 2 }, { 0x3F, 4, SOUND, 5 }, { 0x3F, 32, SOUND, 2 }, { 0x40, 4, SOUND, 5 }, { 0x40, 32, SOUND, 2 }, { 0x41, 4, SOUND, 5 },
    { 0x42, 4, SOUND, 5 }, { 0x42, 32, SOUND, 2 }, { 0x43, 4, SOUND, 5 }, { 0x44, 4, SOUND, 5 }, { 0x44, 32, SOUND, 2 }, { 0x45, 4, SOUND, 5 },
    { 0x48, 6, SOUND, 2 }, { 0x49, 4, SOUND, 2 }, { 0x49, 32, SOUND, 5 },
};

static const Combo combo = { BASE, ACTIONS, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits,
    noises, sizeof noises / sizeof *noises, { 0x23, 0x24 }, BOUNCE, .maybe = 0x26 };

/* Notes and songs. The staff: unk1102 counts the notes, unk1103.. are the last ones, the newest first; the game draws it. */
extern s32 func_09BB0EE0_game_task(Hunter *);                /* 0: the game takes the notes from the staff */
#define songs D_09C0BC38_game_task
#define notes_of D_089B7E18

typedef struct Horn { u8 song, none, time, shook; } Horn;
#define HORN(p) ((Horn *)((char *)(p) + 0x7C4))        /* the place of the axe's own state: a hunter has one weapon */
#define STAFF(p) ((u8 *)(p) + 0x1103)
enum { NOTES = 4, TIME = 75, SOUNDS_AT = 45 };         /* how long the hunter plays; the song takes effect when so many ticks are left */

static s32 h_keep(Hunter *p);
HOOK("game_task", func_09BB0EE0_game_task, h_keep);
static s32 h_keep(Hunter *p) { return is_type(p, 8) ? 3 : ORIG(func_09BB0EE0_game_task)(p); }

static void note(Hunter *p, s32 n) {
    u8 *s = STAFF(p); s32 i;
    for (i = 7; i > 0; i--) s[i] = s[i - 1];
    s[0] = notes_of[p->unk5F5][n];
    p->unk1102++;
    spirit_glow(p, 0xB, 1.0f);
    if (p->unk1E6 == D_089CC438->unk28) menu_sound(0x22);
}

static void clear(Hunter *p) { s32 i; p->unk1102 = 0; for (i = 0; i < 8; i++) STAFF(p)[i] = 0; }

/* its notes, without "not this one" at the end */
static s32 length(s32 song) { s32 n = 0; u8 *s = songs[song]; while (n < NOTES && s[n] && !(s[n] & 0x80)) n++; return n; }

/* the song in the last four notes: up to two newer ones may follow it; -1: none */
static s32 find(Hunter *p) {
    s32 newer, i, k;
    for (newer = 0; newer < 3; newer++) for (i = 0; i < 0x2F; i++) {
        if (length(i) > NOTES - newer) continue;
        for (k = 0; k + newer < NOTES; k++) {
            u8 want = songs[i][k], is = STAFF(p)[k + newer];
            if (want && (want & 0x80 ? (want & 0x7F) == is : want != is)) break;
        }
        if (k + newer == NOTES) return i;
    }
    return -1;
}

/* A swing, then the song. stop: the frame at which a swing without a song ends, 0: its end. */
enum { FRONT, STAND, BEHIND };
typedef struct Play { u8 action; s16 swing; u8 row, stop; s16 main; u8 side; } Play;
static const Play plays[] = {
    { PLAY_POUND, N(0xE), 0, 90, M_09, FRONT }, { PLAY, M_0B, 15, 0, M_08, STAND }, { PLAY_BACK, N(0x10), 16, 0, M_0A, BEHIND }, { PLAY_STAB, N(0xF), 18, 0, M_0A, BEHIND },
    { PLAY_SMASH, N(0xD), 14, 0, M_09, FRONT }, { DRAW_PLAY, M_0B, 15, 0, M_08, STAND }, { DRAW_PLAY2, M_0B, 15, 0, M_08, STAND },
    { ENCORE, 0, 0, 0, M_08, STAND }, { ENCORE_BACK, 0, 0, 0, M_0A, BEHIND },
};
static const u8 ends[] = { END_FRONT, END, END_BACK };
static const u8 again[2][3][3] = { /* short or long song, how the hunter plays, stick: none, left, right */
    { { AGAIN_F, AGAIN_FL, AGAIN_FR }, { AGAIN_S, AGAIN_SL, AGAIN_SR }, { AGAIN_B, AGAIN_BL, AGAIN_BR } },
    { { LONG_F, LONG_FL, LONG_FR }, { LONG_S, LONG_SL, LONG_SR }, { LONG_B, LONG_BL, LONG_BR } } };

/* 1: the stick points to the left of the hunter, 2: right; P3 takes 45 degrees around each side, combo_side() more */
static s32 side(Hunter *p) {
    u16 d;
    if (D_089CC438->unk6ADE4 != 1) return combo_side(p);
    if (stick_used(p) <= 0) return 0;
    d = *(u16 *)((char *)p + 0x49C) + 0x8000 - (p->unk1F4 - camera_angle(D_089CBBE4));
    return d >= 0x2000 && d <= 0x6000 ? 2 : d >= 0xA000 && d <= 0xE000 ? 1 : 0;
}

static void swing(Hunter *p, s16 motion, s32 blend, s32 from, s32 row) {
    play_motion(p, motion, blend, from);
    set_turn(p, 0);
    if (row) make_attack(D_09C18FD0_game_task, p, R_FIRST + row - 1, 0);
}

static void play(Hunter *p, const Play *w) {
    Horn *h = HORN(p); s32 song;
    p->unk468 = 2;
    switch (p->unk1D5) {
    case 0:
        p->unk1D6 = p->unk1D7 = 0; p->unk414 = 0; ((u8 *)p)[0x33D] = 0;
        p->unk614 |= 0x800;
        p->unk410 |= 8;
        if (p->unk1138) { p->unk1138 = 0; end_effect(p, 4); }
        set_move(p, 0, 1, 0);
        h->time = TIME; h->none = 0;
        if (!w->swing) break;
        song = find(p);
        if (song < 0) h->none = 1; else h->song = song;
        p->unk1D5 = w->action == PLAY_POUND ? 1 : 2;
        swing(p, w->swing, 4, 0, w->row);
        return;
    case 1:
        if (PLAYING(p)) return;
        p->unk1D5 = 2;
        swing(p, N(0xD), 0, 26, 14);
        return;
    case 2:
        if (h->none) {
            if (!PLAYING(p) || (w->stop && AT(p, w->stop))) ACTION(p, 1, BASE + ends[w->side], 4);
            return;
        }
        if (PLAYING(p)) return;
        break;
    default:
        h->time--;
        if (h->time == SOUNDS_AT) {
            p->unk5F1 = h->song;
            song_effect(p, h->song, 0);
            p->unk111C |= 0x4000;
            clear(p);
        }
        if (h->time == 0) { ACTION(p, 1, BASE + ends[w->side], 4); return; }
        if (h->time > SOUNDS_AT || (u8)may_act(p) == 0) return;
        if (w->swing && p->unk484 & 0x200) combo_start(&combo, p, again[length(h->song) >= 3][w->side][side(p)]);
        else roll_out(p);
        return;
    }
    p->unk1D5 = 3;
    play_motion(p, w->main, 0, 0);
    set_turn(p, 0);
}

/* the ground shakes when the horn comes down */
static const struct { s16 motion; u8 frame; } shakes[] = { { N(6), 58 }, { M_03, 90 }, { N(7), 56 }, { N(0x17), 52 }, { M_19, 50 }, { M_18, 46 } };

static s32 action(Hunter *p) {
    s32 n, i, first = p->unk1D5 == 0;
    if (p->unk299 < sizeof ours) p->unk299 = BASE + ours[p->unk299];
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    if (first) {
        HORN(p)->shook = 0;
        switch (n) {
        case SMASH: case SMASH_2: case DRAW_SMASH: case SWING_L: case SWING_L_2: case SWING_L_3: note(p, 0); break;
        case STAB: case SWING_STAB: case STAB_2: case STAB_3: case SWING_R: case SWING_R_2: case SWING_R_3: case BOUNCE_SWING: note(p, 1); break;
        case POUND: case COMBO_POUND: case SMASH_POUND: case BACK: case BACK_2: case BACK_3: note(p, 2); break;
        case END: case END_FRONT: case END_BACK: clear(p); break;
        case BOUNCE: shake_camera(D_089CBBE4, 0, p); break;
        }
    }
    for (i = 0; i < sizeof plays / sizeof *plays; i++) if (plays[i].action == n) break;
    if (i < sizeof plays / sizeof *plays) play(p, &plays[i]); else combo_step(&combo, p);
    if (p->unk298 != 1 || p->unk299 != BASE + n) return 1;
    if (((u8 *)p)[0x33D] && !HORN(p)->shook) { HORN(p)->shook = 1; shake_camera(D_089CBBE4, 0, p); }
    for (i = 0; i < sizeof shakes / sizeof *shakes; i++) if (p->unk324 == shakes[i].motion && PASSES(p, shakes[i].frame)) shake_camera(D_089CBBE4, shakes[i].motion == M_03 ? 2 : 0, p);
    return 1;
}

/* standing or running with the drawn weapon */
static s32 drawn(Hunter *p) {
    if ((u8)may_act(p) == 0) return 1;
    if (combo_stance(&combo, p, L_STAND)) return 1;
    if (p->unk484 & 0x4000 && p->unk55A >= 75) ACTION(p, 0, 0x1C, 4);
    return 1;
}

/* the draw attack has the motion of P3, but this game's swing sounds too early for the smash behind it */
static s32 sounds(Hunter *p) {
    if (p->unk324 != M_DRAW) {
        s8 change = p->unk80.unk10[0].unk2E; s32 r;
        if (combo_runs(p)) p->unk80.unk10[0].unk2E = 0; /* or no frame "passes" */
        r = combo_sounds(&combo, p);
        p->unk80.unk10[0].unk2E = change;
        return r;
    }
    slide_at(p, 16, 3); step_at(p, 52, 0); sound_at(p, 20, 4, 0);
    return 1;
}

static s32 hand(Hunter *p, s32 hand) {
    if (p->unk80.unk10[0].unk2E == 1) return hand;
    switch (p->unk324) {
    case M_DRAW: return AT(p, 14) ? 1 : AT(p, 4) ? 0 : 2;
    case M_04: return AT(p, 52) ? 1 : 0;
    }
    return hand;
}

const Weapon horn = { { rows, 0 }, sizeof rows / sizeof *rows, 0, sounds, hand, 0, action, drawn };
#endif
