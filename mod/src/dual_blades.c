/* The dual blades of Portable 3rd (its module we11, see CLAUDE.md), all moves:
 *  - Hits in demon mode fill a gauge. When it is full the hunter keeps a part of that strength without demon mode, the archdemon
 *    mode: longer combos and a short demon dance for a part of the gauge, which also runs out by itself.
 *  - In both modes a dash replaces the roll out of an attack.
 * The game's own actions (0 to 0x14) still start here from the sheath, a roll or R; `ours` says what they are now. */
#include "combo.h"
#if MOD_DUAL_BLADES

enum { BASE = 0x20 };
enum { CUT1, CUT2, CUT3, TURN_R, TURN_L, TURN_R2, TURN_L2, RISE, DRAW, BOUNCE_RISE, LUNGE, ROLL_LUNGE, LUNGE_CUT, DEMON, DEMON_FAST, CALM,
       SPIN_R, SPIN_L, DANCE, DANCE_END, BOUNCE, DASH_LUNGE, FURY, FURY2, ARCH_CUT1, ARCH_CUT2, ARCH_CUT3, ARCH_DANCE, ARCH_SPIN_R, ARCH_SPIN_L,
       DEMON_FURY, DASH, DASH_L, DASH_R, ACTIONS }; /* the order of P3 up to DEMON_FURY */
enum { L_NONE, L_STAND, L_CUT1, L_CUT2, L_CUT3, L_TURN_R, L_TURN_L, L_SPIN, L_SPIN_FAST, L_RISE, L_LUNGE, L_DEMON, L_CALM, L_DANCE, L_ARCH_DANCE,
       L_FURY, L_FURY2, L_DASH, L_BOUNCE, LISTS };
enum { IN_DEMON = 1, IN_ARCH = 2 };
static const u8 ours[0x15] = { CUT1, TURN_R, RISE, TURN_R, DEMON, SPIN_R, DANCE, DANCE_END, BOUNCE, CUT2, CUT3, CUT1, TURN_L, TURN_R, TURN_L, DRAW,
    BOUNCE_RISE, ROLL_LUNGE, CALM, DEMON_FAST, SPIN_L };

/* The motions of P3 1:01 to 1:13 and its dashes 0:14 to 0:16 lie in the slots 0x20 to 0x35 (new_moves.py). */
#define M(n) ID(0x1F + (n))
static const Act acts[ACTIONS] = {
    [CUT1] = { 0, 0, 0, M(0x01), 2, 0, L_CUT1 }, [LUNGE_CUT] = { 0, 0, 0, M(0x01), 2, 0, L_CUT1 }, [ARCH_CUT1] = { 0, 0, 0, M(0x01), 2, 0, L_CUT1 },
    [CUT2] = { 0, 0, 0, M(0x02), 0, 0, L_CUT2 }, [ARCH_CUT2] = { 0, 0, 0, M(0x02), 0, 0, L_CUT2 },
    [CUT3] = { 0, 0, 0, M(0x03), 4, 0, L_CUT3 }, [ARCH_CUT3] = { 0, 0, 0, M(0x03), 4, 0, L_CUT3 },
    [TURN_R] = { 0, 0, 0, M(0x0D), 4, 0, L_TURN_R }, [TURN_L] = { 0, 0, 0, M(0x0C), 4, 0, L_TURN_L },
    [TURN_R2] = { M(0x10), 4, 0, M(0x09), 0, 20, L_SPIN, 70 }, [TURN_L2] = { M(0x11), 6, 0, M(0x08), 0, 20, L_SPIN, 70 },
    [SPIN_R] = { M(0x07), 4, 40, M(0x09), 0, 0, L_SPIN_FAST, 70 }, [SPIN_L] = { M(0x06), 4, 40, M(0x08), 0, 0, L_SPIN_FAST, 70 },
    [ARCH_SPIN_R] = { M(0x07), 4, 40, M(0x09), 0, 0, L_SPIN_FAST, 70 }, [ARCH_SPIN_L] = { M(0x06), 4, 40, M(0x08), 0, 0, L_SPIN_FAST, 70 },
    [RISE] = { 0, 0, 0, M(0x04), 4, 0, L_RISE, 80 }, [DRAW] = { M(0x05), 4, 0, M(0x04), 2, 22, L_RISE, 80 },
    [BOUNCE_RISE] = { 0, 0, 0, M(0x04), 4, 0, L_RISE, 80 },
    [LUNGE] = { 0, 0, 0, M(0x0A), 2, 0, L_LUNGE }, [ROLL_LUNGE] = { 0, 0, 0, M(0x0A), 2, 4, L_LUNGE }, [DASH_LUNGE] = { 0, 0, 0, M(0x0A), 4, 8, L_LUNGE },
    [DEMON] = { 0, 0, 0, 1018, 4, 0, L_DEMON, 2 }, [DEMON_FAST] = { 0, 0, 0, 1018, 4, 10, L_DEMON, 2 }, [CALM] = { 0, 0, 0, 1019, 4, 0, L_CALM },
    [DANCE] = { 0, 0, 0, M(0x0B), 2, 0, L_DANCE, 80 }, [ARCH_DANCE] = { M(0x13), 4, 0, M(0x0B), 0, 78, L_ARCH_DANCE, 80 },
    [DANCE_END] = { 0, 0, 0, ID(0x0C), 0, 0, L_NONE }, [BOUNCE] = { 0, 0, 0, ID(8), 0, 0, L_BOUNCE },
    [FURY] = { 0, 0, 0, M(0x12), 2, 0, L_FURY }, [DEMON_FURY] = { M(0x0F), 4, 0, M(0x12), 0, 10, L_FURY }, [FURY2] = { 0, 0, 0, M(0x0E), 4, 0, L_FURY2 },
    [DASH] = { 0, 0, 0, M(0x14), 2, 0, L_DASH }, [DASH_L] = { 0, 0, 0, M(0x16), 2, 0, L_DASH }, [DASH_R] = { 0, 0, 0, M(0x15), 2, 0, L_DASH },
};

/* The attacks, with the numbers of P3: first frame, length, power, how hard, the hand, .., what a hit adds to the gauge */
enum { SOFT = 0x0A, HARD = 0x1E, LH = 9, RH = 0xA };
#define R(from, length, power, hard, hand, side, frames, c2, gauge) \
    { from, length, power, 1, { 0, 0, 0, 0, hard, 2, hand, 0 }, { 0, 0 }, { 0, 1, c2, gauge, 0, 0, 0, side, frames, 0 } }
static Row rows[] = {
    R(0, 6, 10, SOFT, LH, 2, 4, 2, 10), R(0, 8, 10, SOFT, RH, 2, 6, 2, 10), R(0, 8, 12, SOFT, LH, 0, 8, 2, 10),
    R(0, 8, 12, SOFT, RH, 2, 4, 2, 10), R(0, 12, 14, SOFT, LH, 0, 8, 2, 10), R(0, 12, 14, SOFT, RH, 0, 8, 2, 10),
    R(0, 10, 7, SOFT, LH, 2, 6, 1, 10), R(12, 8, 18, HARD, LH, 0, 0, 1, 10), R(0, 8, 13, SOFT, RH, 0, 8, 2, 10),
    R(0, 10, 7, SOFT, RH, 2, 6, 1, 10), R(0, 6, 7, SOFT, LH, 2, 6, 1, 10), R(0, 6, 7, SOFT, RH, 2, 6, 1, 10),
    R(0, 8, 18, HARD, LH, 0, 8, 2, 5), R(0, 8, 18, HARD, RH, 0, 8, 2, 5), R(0, 6, 16, HARD, RH, 0, 6, 2, 10),
    R(0, 10, 6, HARD, LH, 0, 10, 1, 10), R(0, 12, 8, HARD, RH, 0, 12, 1, 10), R(0, 6, 16, HARD, LH, 0, 6, 2, 10),
    R(0, 10, 6, HARD, RH, 0, 10, 1, 10), R(0, 12, 8, HARD, LH, 0, 12, 1, 10), R(8, 8, 29, HARD, LH, 0, 8, 2, 5),
    R(0, 6, 4, HARD, LH, 0, 6, 1, 5), R(0, 6, 4, HARD, RH, 0, 6, 1, 5), R(0, 8, 30, HARD, LH, 0, 8, 2, 10),
    R(0, 6, 7, SOFT, LH, 2, 6, 1, 10), R(0, 6, 7, SOFT, RH, 2, 6, 1, 10), R(0, 8, 9, SOFT, RH, 2, 6, 1, 10),
    R(0, 12, 12, SOFT, RH, 2, 6, 1, 10), R(0, 8, 10, SOFT, LH, 2, 4, 1, 10), R(0, 12, 13, SOFT, LH, 2, 6, 1, 10),
    R(0, 6, 6, SOFT, RH, 0, 0, 1, 10), R(0, 6, 8, SOFT, LH, 0, 0, 1, 10), R(0, 6, 6, SOFT, LH, 0, 0, 1, 10),
    R(0, 6, 8, SOFT, RH, 0, 0, 1, 10), R(0, 12, 14, SOFT, LH, 0, 0, 1, 10), R(0, 12, 14, SOFT, RH, 0, 0, 1, 10),
    R(0, 8, 18, HARD, RH, 0, 8, 2, 10), R(0, 8, 6, HARD, LH, 0, 8, 1, 10), R(0, 6, 10, HARD, RH, 0, 0, 1, 10),
    R(0, 8, 18, HARD, LH, 0, 8, 2, 10), R(0, 8, 6, HARD, RH, 0, 8, 1, 10), R(0, 6, 10, HARD, LH, 0, 6, 1, 10),
    R(0, 6, 8, HARD, LH, 0, 6, 1, 10), R(0, 6, 8, HARD, RH, 0, 6, 1, 10), R(0, 8, 20, HARD, LH, 0, 8, 2, 10),
    R(0, 8, 20, HARD, RH, 0, 8, 2, 10), R(0, 8, 16, HARD, RH, 0, 8, 2, 10), R(0, 8, 6, HARD, LH, 0, 8, 1, 10),
    R(0, 6, 8, HARD, RH, 0, 0, 1, 10), R(0, 8, 16, HARD, LH, 0, 8, 2, 10), R(0, 8, 6, HARD, RH, 0, 8, 1, 10),
    R(0, 6, 8, HARD, LH, 0, 6, 1, 10), R(0, 6, 18, HARD, RH, 0, 6, 2, 10), R(0, 10, 6, HARD, LH, 0, 10, 1, 10),
    R(0, 12, 10, HARD, RH, 0, 12, 1, 10), R(0, 6, 18, HARD, LH, 0, 6, 2, 10), R(0, 10, 6, HARD, RH, 0, 10, 1, 10),
    R(0, 12, 10, HARD, LH, 0, 12, 1, 10), R(0, 14, 8, SOFT, LH, 0, 6, 1, 10), R(0, 14, 8, SOFT, RH, 0, 6, 1, 10),
};
static const Blow hits[] = {
    { CUT1, 10, 0 }, { CUT1, 20, 8 }, { CUT2, 16, 1 }, { CUT2, 32, 2 }, { CUT3, 12, 3 }, { CUT3, 40, 4 }, { CUT3, 40, 5 },
    { TURN_R, 6, 26 }, { TURN_R, 22, 27 }, { TURN_L, 8, 28 }, { TURN_L, 22, 29 }, { TURN_R2, 24, 14 }, { TURN_R2, 28, 15 },
    { TURN_R2, 38, 16 }, { TURN_L2, 24, 17 }, { TURN_L2, 28, 18 }, { TURN_L2, 38, 19 }, { RISE, 22, 6 }, { RISE, 22, 9 },
    { RISE, 32, 10 }, { RISE, 32, 11 }, { DRAW, 24, 24 }, { DRAW, 24, 25 }, { DRAW, 32, 10 }, { DRAW, 32, 11 },
    { BOUNCE_RISE, 22, 6 }, { BOUNCE_RISE, 22, 9 }, { BOUNCE_RISE, 32, 10 }, { BOUNCE_RISE, 32, 11 }, { LUNGE_CUT, 10, 0 },
    { LUNGE_CUT, 20, 8 }, { SPIN_R | EARLY, 16, 36 }, { SPIN_R | EARLY, 24, 37 }, { SPIN_R | EARLY, 34, 38 }, { SPIN_R, 24, 14 },
    { SPIN_R, 28, 15 }, { SPIN_R, 38, 16 }, { SPIN_L | EARLY, 16, 39 }, { SPIN_L | EARLY, 24, 40 }, { SPIN_L | EARLY, 34, 41 },
    { SPIN_L, 24, 17 }, { SPIN_L, 28, 18 }, { SPIN_L, 38, 19 }, { DANCE, 20, 21 }, { DANCE, 26, 22 }, { DANCE, 50, 22 },
    { DANCE, 54, 21 }, { DANCE, 66, 21 }, { DANCE, 70, 22 }, { DANCE, 82, 22 }, { DANCE, 88, 21 }, { DANCE, 118, 12 },
    { DANCE, 118, 13 }, { FURY, 14, 3 }, { FURY, 34, 4 }, { FURY, 34, 5 }, { FURY2, 16, 30 }, { FURY2, 24, 31 }, { FURY2, 40, 32 },
    { FURY2, 48, 33 }, { FURY2, 76, 34 }, { FURY2, 76, 35 }, { ARCH_CUT1, 10, 0 }, { ARCH_CUT1, 20, 8 }, { ARCH_CUT2, 16, 1 },
    { ARCH_CUT2, 32, 2 }, { ARCH_CUT3, 12, 3 }, { ARCH_CUT3, 40, 4 }, { ARCH_CUT3, 40, 5 }, { ARCH_DANCE, 82, 43 },
    { ARCH_DANCE, 88, 42 }, { ARCH_DANCE, 118, 44 }, { ARCH_DANCE, 118, 45 }, { ARCH_SPIN_R | EARLY, 16, 46 },
    { ARCH_SPIN_R | EARLY, 24, 47 }, { ARCH_SPIN_R | EARLY, 34, 48 }, { ARCH_SPIN_R, 24, 52 }, { ARCH_SPIN_R, 28, 53 },
    { ARCH_SPIN_R, 38, 54 }, { ARCH_SPIN_L | EARLY, 16, 49 }, { ARCH_SPIN_L | EARLY, 24, 50 }, { ARCH_SPIN_L | EARLY, 34, 51 },
    { ARCH_SPIN_L, 24, 55 }, { ARCH_SPIN_L, 28, 56 }, { ARCH_SPIN_L, 38, 57 }, { DEMON_FURY, 14, 3 }, { DEMON_FURY, 34, 4 },
    { DEMON_FURY, 34, 5 },
    { LUNGE, 0, 7 }, { ROLL_LUNGE, 4, 7 }, { DASH_LUNGE, 8, 7 }, { DANCE, 0, 20 },
};

static const Link links[] = {
    { L_STAND, BOTH, IN_DEMON, DANCE, 0, 0, 0 }, { L_STAND, BOTH, 0, RISE, 0, 0, 0 }, { L_STAND, TRI, IN_DEMON, FURY, 0, 0, 0 },
    { L_STAND, TRI, IN_ARCH, ARCH_CUT1, 0, 0, 0 }, { L_STAND, TRI, 0, CUT1, 0, 0, 0 },
    { L_STAND, CIR | LEFT, IN_DEMON, SPIN_L, 0, 0, 0 }, { L_STAND, CIR, IN_DEMON, SPIN_R, 0, 0, 0 },
    { L_STAND, CIR | LEFT, 0, TURN_L, 0, 0, 0 }, { L_STAND, CIR, 0, TURN_R, 0, 0, 0 },
    { L_CUT1, BOTH, IN_ARCH, ARCH_DANCE, 32, 48, 6 }, { L_CUT1, TRI, IN_ARCH, ARCH_CUT2, 32, 48, 6 },
    { L_CUT1, TRI, 0, CUT2, 32, 48, 6 }, { L_CUT1, CIR | LEFT, 0, TURN_L, 44, 48, 20 }, { L_CUT1, CIR, 0, TURN_R, 44, 48, 20 },
    { L_CUT1, KEY_R, IN_DEMON, CALM, 36, 48, 8 }, { L_CUT1, KEY_R, 0, DEMON_FAST, 36, 48, 8 },
    { L_CUT2, BOTH, IN_ARCH, ARCH_DANCE, 46, 78, 16 }, { L_CUT2, TRI, IN_ARCH, ARCH_CUT3, 46, 52, 14 },
    { L_CUT2, TRI, 0, CUT3, 46, 52, 14 }, { L_CUT2, CIR | LEFT, 0, TURN_L, 52, 78, 10 }, { L_CUT2, CIR, 0, TURN_R, 52, 78, 10 },
    { L_CUT2, KEY_R, IN_DEMON, CALM, 52, 78, 10 }, { L_CUT2, KEY_R, 0, DEMON_FAST, 52, 78, 10 },
    { L_CUT3, BOTH, IN_ARCH, ARCH_DANCE, 70, 98, 14 }, { L_CUT3, CIR | LEFT, 0, TURN_L, 70, 98, 14 },
    { L_CUT3, CIR, 0, TURN_R, 70, 98, 14 }, { L_CUT3, KEY_R, IN_DEMON, CALM, 70, 98, 14 },
    { L_CUT3, KEY_R, 0, DEMON_FAST, 70, 98, 14 },
    { L_TURN_R, BOTH, IN_ARCH, ARCH_DANCE, 40, 60, 2 }, { L_TURN_R, TRI | BOTH, 0, RISE, 40, 60, 0 },
    { L_TURN_R, CIR, IN_ARCH, ARCH_SPIN_R, 40, 60, 0 }, { L_TURN_R, CIR, 0, TURN_R2, 40, 60, 0 },
    { L_TURN_R, KEY_R, IN_DEMON, CALM, 40, 60, 0 }, { L_TURN_R, KEY_R, 0, DEMON_FAST, 40, 60, 0 },
    { L_TURN_L, BOTH, IN_ARCH, ARCH_DANCE, 40, 60, 2 }, { L_TURN_L, TRI | BOTH, 0, RISE, 40, 60, 0 },
    { L_TURN_L, CIR, IN_ARCH, ARCH_SPIN_L, 40, 60, 0 }, { L_TURN_L, CIR, 0, TURN_L2, 40, 60, 0 },
    { L_TURN_L, KEY_R, IN_DEMON, CALM, 40, 60, 0 }, { L_TURN_L, KEY_R, 0, DEMON_FAST, 40, 60, 0 },
    { L_SPIN, KEY_R, IN_DEMON, CALM, 70, 90, 0 }, { L_SPIN, KEY_R, 0, DEMON_FAST, 70, 90, 0 },
    { L_SPIN_FAST, BOTH, IN_DEMON, DANCE, 22, 26, 22 }, { L_SPIN_FAST, BOTH, IN_ARCH, ARCH_DANCE, 22, 26, 22 },
    { L_SPIN_FAST, TRI | BOTH, 0, RISE, 22, 26, 22 }, { L_SPIN_FAST, KEY_R, IN_DEMON, CALM, 22, 26, 22 },
    { L_SPIN_FAST, KEY_R, 0, DEMON_FAST, 22, 26, 22 },
    { L_RISE, TRI, 0, LUNGE, 42, 60, 8 }, { L_RISE, KEY_R, IN_DEMON, CALM, 42, 60, 8 },
    { L_RISE, KEY_R, 0, DEMON_FAST, 42, 60, 8 },
    { L_LUNGE, CIR | LEFT, IN_DEMON, SPIN_L, 26, 60, 0 }, { L_LUNGE, CIR, IN_DEMON, SPIN_R, 26, 60, 0 },
    { L_LUNGE, TRI, IN_DEMON, FURY, 26, 60, 0 }, { L_LUNGE, CIR | LEFT, 0, TURN_L, 26, 60, 0 },
    { L_LUNGE, CIR, 0, TURN_R, 26, 60, 0 }, { L_LUNGE, TRI, 0, LUNGE_CUT, 26, 60, 0 },
    { L_LUNGE, KEY_R, IN_DEMON, CALM, 26, 60, 0 }, { L_LUNGE, KEY_R, 0, DEMON_FAST, 26, 60, 0 },
    { L_DEMON, BOTH, IN_DEMON, DANCE, 50, 255, 10 }, { L_DEMON, CIR | LEFT, IN_DEMON, SPIN_L, 60, 255, 10 },
    { L_DEMON, CIR, IN_DEMON, SPIN_R, 60, 255, 10 }, { L_DEMON, TRI, IN_DEMON, DEMON_FURY, 50, 255, 10 },
    { L_CALM, CIR | LEFT, 0, TURN_L, 40, 255, 0 }, { L_CALM, CIR, 0, TURN_R, 40, 255, 0 },
    { L_CALM, TRI, IN_ARCH, ARCH_CUT1, 40, 255, 0 }, { L_CALM, TRI, 0, CUT1, 40, 255, 0 },
    { L_FURY, BOTH, IN_DEMON, DANCE, 62, 80, 18 }, { L_FURY, CIR | LEFT, IN_DEMON, SPIN_L, 62, 80, 18 },
    { L_FURY, CIR, IN_DEMON, SPIN_R, 62, 80, 18 }, { L_FURY, TRI, IN_DEMON, FURY2, 62, 80, 18 },
    { L_FURY, KEY_R, IN_DEMON, CALM, 62, 100, 18 },
    { L_FURY2, BOTH, IN_DEMON, DANCE, 100, 130, 18 }, { L_FURY2, CIR | LEFT, IN_DEMON, SPIN_L, 100, 130, 18 },
    { L_FURY2, CIR, IN_DEMON, SPIN_R, 100, 130, 18 }, { L_FURY2, CIR | LEFT, 0, TURN_L, 100, 130, 18 },
    { L_FURY2, CIR, 0, TURN_R, 100, 130, 18 }, { L_FURY2, KEY_R, IN_DEMON, CALM, 100, 130, 18 },
    { L_DASH, TRI, 0, DASH_LUNGE, 26, 255, 10 },
    { L_BOUNCE, ANY, 0, BOUNCE_RISE, 32, 50, 18 },
};
static const Exit exits[LISTS] = {
    [L_CUT1] = { 36, 24, 8, 48 }, [L_CUT2] = { 52, 40, 10, 78 }, [L_CUT3] = { 70, 58, 14, 98 }, [L_TURN_R] = { 40, 28, 0, 60 },
    [L_TURN_L] = { 40, 28, 0, 60 }, [L_SPIN] = { 70, 58, 0, 90 }, [L_SPIN_FAST] = { 0, 10, 10, 22 }, [L_RISE] = { 42, 30, 8, 60 },
    [L_LUNGE] = { 26, 18, 0, 60 }, [L_DEMON] = { 0, 38, 0, 255 }, [L_CALM] = { 40, 28, 0, 255 }, [L_DANCE] = { 180, 180, 20, 255 },
    [L_ARCH_DANCE] = { 144, 144, 20, 255 }, [L_FURY] = { 62, 50, 18, 100 }, [L_FURY2] = { 100, 88, 18, 130 }, [L_DASH] = { 0, 32, 4, 255 },
};
static const Noise noises[] = {
    { 0x20, 16, SWING, 0x22 }, { 0x20, 14, SOUND, 4 }, { 0x20, 24, SOUND, 8 }, { 0x20, 12, SLIDE, 3 }, { 0x21, 16, SOUND, 8 },
    { 0x21, 30, SOUND, 5 }, { 0x21, 14, SLIDE, 3 }, { 0x21, 28, SLIDE, 0 }, { 0x21, 54, SLIDE, 3 }, { 0x21, 30, SHOUT, 68 },
    { 0x22, 18, SWING, 0x44 }, { 0x22, 54, SWING, 0x44 }, { 0x22, 16, SOUND, 6 }, { 0x22, 44, SOUND, 5 }, { 0x22, 50, SOUND, 9 },
    { 0x22, 60, SLIDE, 0 }, { 0x22, 124, SLIDE, 3 }, { 0x22, 88, STEP, 1 }, { 0x23, 26, SWING, 0x44 }, { 0x23, 6, SOUND, 1 },
    { 0x23, 10, SOUND, 6 }, { 0x23, 30, SOUND, 9 }, { 0x23, 30, SOUND, 4 }, { 0x23, 24, SLIDE, 3 }, { 0x23, 42, SLIDE, 3 },
    { 0x23, 98, SLIDE, 1 }, { 0x23, 106, SLIDE, 0 }, { 0x23, 64, STEP, 3 }, { 0x23, 98, STEP, 3 }, { 0x24, 2, SOUND, 6 },
    { 0x24, 8, SOUND, 1 }, { 0x24, 24, SLIDE, 0 }, { 0x24, 16, STEP, 3 }, { 0x25, 28, SWING, 0x42 }, { 0x25, 18, SOUND, 5 },
    { 0x25, 30, SOUND, 9 }, { 0x25, 12, SLIDE, 2 }, { 0x25, 36, SLIDE, 2 }, { 0x25, 56, SLIDE, 2 }, { 0x25, 40, SHOUT, 61 },
    { 0x25, 68, SLIDE, 0 }, { 0x25, 56, STEP, 3 }, { 0x26, 28, SWING, 0x42 }, { 0x26, 18, SOUND, 9 }, { 0x26, 34, SOUND, 5 },
    { 0x26, 12, SLIDE, 2 }, { 0x26, 36, SLIDE, 2 }, { 0x26, 56, SLIDE, 2 }, { 0x26, 40, SHOUT, 61 }, { 0x26, 68, SLIDE, 0 },
    { 0x27, 28, SWING, 0x44 }, { 0x27, 24, SOUND, 5 }, { 0x27, 36, SOUND, 9 }, { 0x27, 16, STEP, 3 }, { 0x27, 12, SLIDE, 2 },
    { 0x27, 30, SLIDE, 2 }, { 0x27, 60, SLIDE, 2 }, { 0x27, 44, SHOUT, 63 }, { 0x27, 70, SHOUT, 68 }, { 0x27, 86, SLIDE, 0 },
    { 0x28, 28, SWING, 0x44 }, { 0x28, 24, SOUND, 9 }, { 0x28, 36, SOUND, 5 }, { 0x28, 16, STEP, 3 }, { 0x28, 12, SLIDE, 2 },
    { 0x28, 30, SLIDE, 2 }, { 0x28, 60, SLIDE, 2 }, { 0x28, 44, SHOUT, 63 }, { 0x28, 70, SHOUT, 68 }, { 0x28, 86, SLIDE, 0 },
    { 0x29, 16, SWING, 0x11 }, { 0x29, 4, SLIDE, 3 }, { 0x29, 4, STEP, 3 }, { 0x29, 20, SLIDE, 3 }, { 0x29, 20, STEP, 3 },
    { 0x29, 68, SLIDE, 0 }, { 0x29, 10, SOUND, 5 }, { 0x2A, 26, SWING, 0x22 }, { 0x2A, 54, SWING, 0x22 },
    { 0x2A, 92, SWING, 0x22 }, { 0x2A, 8, SOUND, 8 }, { 0x2A, 26, SOUND, 4 }, { 0x2A, 48, SOUND, 4 }, { 0x2A, 54, SOUND, 8 },
    { 0x2A, 66, SOUND, 8 }, { 0x2A, 72, SOUND, 4 }, { 0x2A, 88, SOUND, 8 }, { 0x2A, 100, SOUND, 4 }, { 0x2A, 118, SOUND, 9 },
    { 0x2A, 114, SOUND, 5 }, { 0x2A, 114, SHOUT, 63 }, { 0x2B, 28, SWING, 0x22 }, { 0x2B, 8, SOUND, 5 }, { 0x2B, 24, SOUND, 9 },
    { 0x2B, 4, SLIDE, 3 }, { 0x2B, 4, STEP, 1 }, { 0x2C, 14, SOUND, 9 }, { 0x2C, 22, SOUND, 4 }, { 0x2C, 30, SOUND, 5 },
    { 0x2C, 10, SLIDE, 3 }, { 0x2C, 26, SLIDE, 0 }, { 0x2C, 30, SHOUT, 68 }, { 0x2C, 10, STEP, 3 }, { 0x2D, 18, SOUND, 8 },
    { 0x2D, 26, SOUND, 5 }, { 0x2D, 42, SOUND, 4 }, { 0x2D, 52, SOUND, 9 }, { 0x2D, 76, SOUND, 5 }, { 0x2D, 76, SOUND, 9 },
    { 0x2D, 80, SHOUT, 63 }, { 0x2D, 40, SLIDE, 3 }, { 0x2D, 84, SLIDE, 0 }, { 0x2D, 162, STEP, 3 }, { 0x2D, 162, SLIDE, 3 },
    { 0x2E, 8, SLIDE, 0 }, { 0x2E, 10, SOUND, 6 }, { 0x31, 34, SWING, 0x22 }, { 0x31, 12, SOUND, 6 }, { 0x31, 30, SOUND, 5 },
    { 0x31, 36, SOUND, 9 }, { 0x31, 8, SLIDE, 0 }, { 0x31, 100, SLIDE, 3 }, { 0x31, 104, STEP, 1 }, { 0x32, 16, SOUND, 5 },
    { 0x32, 18, SOUND, 9 }, { 0x32, 10, SHOUT, 63 }, { 0x32, 16, SLIDE, 3 }, { 0x32, 30, STEP, 3 }, { 0x33, 4, SLIDE, 4 },
    { 0x33, 16, SLIDE, 3 }, { 0x33, 24, SLIDE, 0 }, { 0x33, 8, STEP, 3 }, { 0x34, 4, SLIDE, 4 }, { 0x34, 16, SLIDE, 3 },
    { 0x34, 24, STEP, 0 }, { 0x35, 4, SLIDE, 4 }, { 0x35, 16, SLIDE, 3 }, { 0x35, 24, SLIDE, 0 }, { 0x35, 8, STEP, 3 },
};

extern void func_08812F90(void *, s32, void *);        /* shake the camera */
extern void *D_089CBBE4;
extern void func_09C6B460(void *, s32);
extern void func_09C557E8(void *);                     /* the sound of a roll */
extern void func_09A8B618_game_task(void *, s32);      /* nothing can hit the hunter for so many ticks (skills change it) */
extern void func_09A6A498_game_task(void *, s32);      /* stamina of a roll */
extern void func_09A8B478_game_task(void *);           /* look where the stick points */
extern s32 func_09AA5EB0_game_task(void *);            /* the stick is in use */
extern s32 func_09A8AF58_game_task(void *);

typedef struct Dual { u8 arch, time; } Dual;
#define DUAL(p) ((Dual *)((char *)(p) + 0x7C4))        /* the place of the axe's own state: a hunter has one weapon */
#define GAUGE(p) ((p)->unk1140)
#define IS_DEMON(p) (((p)->unk410 & 0x10) != 0)

static void fill(Hunter *p, s32 n) {
    n += GAUGE(p);
    GAUGE(p) = n < 0 ? 0 : n > 100 ? 100 : n;
    if (GAUGE(p) == 0) DUAL(p)->arch = 0;
    if (GAUGE(p) == 100) DUAL(p)->arch = 1;
}

/* a hit; only demon mode fills the gauge */
static s32 hit(Hunter *p, s32 add) {
    if (IS_DEMON(p)) {
        if ((u8)func_088D6A1C(p, 0xD7) == 1) add = add * 6 / 5; else if ((u8)func_088D6A1C(p, 0xD8) == 1) add = add * 4 / 5;
        fill(p, add);
    }
    return 1;
}

static void reset(Hunter *p) { DUAL(p)->arch = DUAL(p)->time = 0; GAUGE(p) = 0; }

static void tick(Hunter *p) {
    Dual *d = DUAL(p);
    if (d->arch > 1) d->arch = 0;
    if (GAUGE(p) <= 0) d->arch = 0;
    if (IS_DEMON(p)) d->time = 0;
    else if (++d->time >= 60) { d->time = 0; if (GAUGE(p) > 0) fill(p, -2); }
}

static s32 mode(Hunter *p) { return (IS_DEMON(p) ? IN_DEMON : 0) | (DUAL(p)->arch == 1 ? IN_ARCH : 0); }
static s32 dash(Hunter *p, s32 side);

static const Combo combo = { BASE, ACTIONS, acts, hits, sizeof hits / sizeof *hits, links, sizeof links / sizeof *links, exits,
    noises, sizeof noises / sizeof *noises, { 0x23, 0x24 }, BOUNCE, mode, dash };

static s32 dash(Hunter *p, s32 side) {
    if (p->unk55A < 75) return 0;
    if (p->unk1D5 == 0 || p->unk298 == 0) if (func_09AA5EB0_game_task(p)) func_09A8B478_game_task(p);
    combo_start(&combo, p, DASH + side);
    return 1;
}

/* 8 a tick to its side, for 12 frames, on top of the way of the motion */
static void dashes(Hunter *p, s32 side) {
    s32 a = p->unk1F4 + (side == 1 ? 0x4000 : side == 2 ? -0x4000 : 0);
    if (AT(p, 12)) return;
    ((f32 *)&p->unk200)[0] += 8 * sine_of(a);
    ((f32 *)&p->unk200)[2] += 8 * sine_of(a + 0x4000);
}

static s32 action(Hunter *p) {
    s32 n, first = p->unk1D5 == 0;
    if (p->unk299 < sizeof ours) p->unk299 = BASE + ours[p->unk299];
    n = p->unk299 - BASE;
    if (n < 0 || n >= ACTIONS) return 0;
    combo_step(&combo, p);
    if (p->unk298 != 1 || p->unk299 != BASE + n) return 1;
    if (first) switch (n) {
    case DEMON: case DEMON_FAST:
        if (p->unk1138) { p->unk1138 = 0; func_09C6B460(p, 4); }
        func_09A6F4C0_game_task(p, 0, 0, 0);
        p->unk410 |= 0x10;
        break;
    case CALM: p->unk410 &= ~0x10; break;
    case BOUNCE: func_08812F90(D_089CBBE4, 0, p); break;
    case ARCH_SPIN_R: case ARCH_SPIN_L: if (!IS_DEMON(p)) fill(p, -12); break;
    case ARCH_DANCE: if (!IS_DEMON(p)) fill(p, -20); break;
    case DASH: case DASH_L: case DASH_R:
        if (p->unk1138) { p->unk1138 = 0; func_09C6B460(p, 4); }
        func_09A6F4C0_game_task(p, 0, 0, 0);
        func_09A8B618_game_task(p, 6);
        func_09A6A498_game_task(p, -75);
        func_09C557E8(p);
        if (!IS_DEMON(p)) fill(p, -8);
        break;
    }
    if (n == DEMON || n == DEMON_FAST) p->unk468 = 2;
    if (n >= DASH) dashes(p, n - DASH);
    if (n == DANCE && PASSES(p, 58) && p->unk5F2 < 2) ACTION(p, 1, BASE + DANCE_END, 4); /* the blades are blunt */
    return 1;
}

/* standing or running with the drawn weapon */
static s32 drawn(Hunter *p) {
    if ((u8)func_09A8AF58_game_task(p) == 0) return 1;
    if (combo_stance(&combo, p, L_STAND)) return 1;
    if (p->unk484 & 0x4000 && p->unk55A >= 75 && !(mode(p) && dash(p, 0))) ACTION(p, 0, 0x1C, 4);
    return 1;
}

static s32 sounds(Hunter *p) { return combo_sounds(&combo, p); }

/* the bar of the long sword's gauge; a line around it says archdemon mode */
static void gauge(Unk089CBBEC *ui, Hunter *p) {
    if (ui->unk1194 & 0x10 || DUAL(p)->arch != 1) return;
    func_0882D6F0(ui, 0x42, 0x2D, 0x60, 1, 0xF8, 0x40, 0xF8);
    func_0882D6F0(ui, 0x42, 0x30, 0x60, 1, 0xF8, 0x40, 0xF8);
}

const Weapon dual_blades = { { rows, 0 }, sizeof rows / sizeof *rows, tick, sounds, 0, gauge, action, drawn, hit, reset, 1 };
#endif
