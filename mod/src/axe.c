/* The Switch Axe: weapon type 11. The game asks for the type of a weapon in many places; the hooks at the end of this file
 * answer for type 11, and everything the hunter does with the drawn weapon is decided here.
 *
 * Moves, times, power, gauge and the moving parts are those of Portable 3rd (its module we08, see CLAUDE.md), written again for
 * this game. Axe: triangle chop (with the stick forward chop), circle side slash, both rising slash; circle again and again after
 * a rising slash: wild swings. R: sword mode, or it fills the gauge. Sword: triangle cut (stick up: with a step), circle rising
 * cut, both the discharge: a stab, then triangle again and again (stick down and triangle: the blast at once). */
#include "unk_objects.h"
#include "unk_game.h"
#include "unk_nodes.h"
#include "unk_files.h"
#include "unk_player.h"
#include "unk_ui.h"
#include "unk_shop.h"
#include "moves.h"
#include "effects.h"

extern Unk09A4F0C4 *D_09A4F0C4;
extern Unk09A4F0D0 *D_09A4F0D0;
extern UnkObj_A *func_088DCEBC(Unk09A4F0C4 *, s32);
extern void func_09C56560(void *);

extern void func_09A8ADB8_game_task(UnkObj_A *);
extern void func_09AA8750_game_task(Hunter *, s32);
extern void func_09AA83D8_game_task(Hunter *, s32);
extern void func_09AA5170_game_task(Hunter *, s32, s32);
extern void func_09BADF28_game_task(Hunter *);
extern void func_09BADF78_game_task(Hunter *);
extern void func_09A68EC8_game_task(Hunter *);
extern s16 func_09A92128_game_task(Hunter *, s32);        /* the hand that holds the weapon */
extern void func_09A932C0_game_task(char *);
extern void func_09B674C0_game_task(void *, UnkObj_A *, s32, void *);
extern void func_09C4D750(Hunter *);
extern void func_088D3F68(char *);
extern void func_08841100(Unk089CBBEC *);
extern u8 func_0885CD18(void *, u8, u16);
extern u8 func_0885CCE8(void *, s32);
extern void func_0886477C(char **, char *, char *, s32);
extern void func_09AA03E0_lobby_task(Unk09B23698 *), func_09AA2558_lobby_task(Unk09B23698 *), func_09A80A48_lobby_task(Unk09B23698 *);
extern void func_09A85510_lobby_task(void *);
extern u8 func_0885CCD0(void *, s32);

typedef struct Axe { u8 ready, sword, shown, held; } Axe;
#define AXE(p) ((Axe *)((char *)(p) + 0x7C4)) /* unused by the game, behind MOD_LABEL of mod.h */
typedef struct State { u8 list, latch[2], roll, presses, rest, loops, timer, chop; s16 fill; } State; /* of the move that runs now */
static State state[4];
#define ST(p) (&state[(p)->unk1E6 & 3])
#define GAUGE(p) ((p)->unk1140)               /* the spirit gauge of the long sword, 0 to 100 */
#define NEEDED 42                             /* the gauge must have this much for the sword */
#define DRAWN(p) (((p)->unk410 & 8) != 0)
#define FRAME(p) ((p)->unk80.unk10[0].unk0)

/* The game itself starts number 3 when the blade bounces off. Names say how a move begins: CHOP_SLASH is the slash after a chop. */
enum { DRAW, CHOP, SLASH, BOUNCE, RISE, FORWARD, WILD, WILD_ON, WILD_END, WILD_STOP, SLASH_RISE, CHOP_SLASH, FORWARD_SLASH, FORWARD_CHOP, RISE_CHOP,
       WILD_CHOP, WILD_CHOP2, BOUNCE_CHOP, TO_SWORD, RELOAD, SLASH_MORPH,
       CUT, STEP_CUT, FORWARD_MORPH, BOUNCE_CUT, DOUBLE_CUT, DOUBLE_STEP, RISING_CUT, RISING_STEP, DRAW_CUT, DOUBLE, RISING, CUT_RISING, DOUBLE_RISING,
       STAB_RISING, TO_AXE, STAB, RISING_STAB, SHAKE, PULL_OUT, BLAST, BLAST_NOW, ACTIONS, NO = 0xFF };

/* The attacks: rows like those of D_09BFBEF8. First frame and length, power, 1 cut or 2 impact; the rest is that of the long sword. */
#define FIRST 0x70 /* number of our first row; the game has 0x6E */
enum { H_CHOP, H_SLASH, H_RISE, H_FORWARD, H_WILD, H_CUT, H_DOUBLE, H_RISING, H_STAB, H_SHAKE, H_BLAST, H_BLAST_NOW, HITS };
#define HIT(from, length, power, kind, a) { from, length, power, kind, { 0, 0, 0, 0, a, 2, 0, 0 }, { 0, 0 }, { 0, 1, 1, 0x1C, 0, 0, 0, 2, 6, 0 } }
static Row rows[HITS] = {
    [H_CHOP] = HIT(56, 14, 46, 1, 0x28),   [H_SLASH] = HIT(40, 12, 23, 1, 0x28),  [H_RISE] = HIT(28, 22, 32, 1, 0x28),
    [H_FORWARD] = HIT(30, 10, 19, 1, 0x28), [H_WILD] = HIT(0, 10, 24, 1, 0x14),
    [H_CUT] = HIT(38, 12, 32, 1, 0x28),    [H_DOUBLE] = HIT(48, 12, 28, 1, 0x28), [H_RISING] = HIT(20, 14, 28, 1, 0x28),
    [H_STAB] = HIT(78, 6, 28, 2, 0x28),    [H_SHAKE] = HIT(0, 2, 13, 1, 0x28),    [H_BLAST] = HIT(12, 8, 80, 2, 0x28),
    [H_BLAST_NOW] = HIT(12, 8, 50, 2, 0x28),
};
static void *row_table[2] = { rows, 0 };

/* What an action does: a short motion before (0: none), then the main one from a frame on; its attacks; the list of what may
 * follow; the gauge it costs. The mode (axe, sword) changes when the action starts. */
enum { L_NONE, L_AXE, L_SWORD, L_CHOP, L_RISE, L_FORWARD, L_SLASH, L_WILD, L_WILD_ON, L_CUT, L_DOUBLE, L_RISING, L_STAB, L_PULL_OUT, L_BLAST, L_BOUNCE, L_BOUNCE_SWORD, LISTS };
typedef struct Move { u8 before, blend, start, motion, blend2, from, hit[2], list, sword, cost; } Move;
#define ONE(h) { h, NO }
static const Move moves[ACTIONS] = {
    [DRAW]          = { 0x0C, 2, 0, 0x02, 0, 38, ONE(H_SLASH),   L_SLASH, 0, 0 },
    [CHOP]          = { 0,    0, 0, 0x01, 4, 0,  ONE(H_CHOP),    L_CHOP, 0, 0 },
    [FORWARD_CHOP]  = { 0x09, 4, 0, 0x01, 0, 52, ONE(H_CHOP),    L_CHOP, 0, 0 },
    [RISE_CHOP]     = { 0x0B, 4, 0, 0x01, 0, 52, ONE(H_CHOP),    L_CHOP, 0, 0 },
    [WILD_CHOP]     = { 0x23, 2, 0, 0x01, 0, 50, ONE(H_CHOP),    L_CHOP, 0, 0 },
    [WILD_CHOP2]    = { 0x24, 2, 0, 0x01, 0, 54, ONE(H_CHOP),    L_CHOP, 0, 0 },
    [BOUNCE_CHOP]   = { 0x0D, 2, 0, 0x01, 0, 54, ONE(H_CHOP),    L_CHOP, 0, 0 },
    [SLASH]         = { 0,    0, 0, 0x02, 4, 0,  ONE(H_SLASH),   L_SLASH, 0, 0 },
    [CHOP_SLASH]    = { 0x0A, 4, 6, 0x02, 0, 38, ONE(H_SLASH),   L_SLASH, 0, 0 },
    [FORWARD_SLASH] = { 0x0A, 4, 0, 0x02, 0, 38, ONE(H_SLASH),   L_SLASH, 0, 0 },
    [SLASH_MORPH]   = { 0x2B, 6, 0, 0x02, 0, 38, ONE(H_SLASH),   L_SLASH, 0, 0 },
    [RISE]          = { 0,    0, 0, 0x03, 4, 0,  ONE(H_RISE),    L_RISE, 0, 0 },
    [SLASH_RISE]    = { 0,    0, 0, 0x03, 4, 4,  ONE(H_RISE),    L_RISE, 0, 0 },
    [FORWARD]       = { 0,    0, 0, 0x04, 4, 0,  ONE(H_FORWARD), L_FORWARD, 0, 0 },
    /* the motion goes on from frame 90 and comes back to frame 24, behind its start: the swings have no seam */
    [WILD]          = { 0,    0, 0, 0x05, 4, 0,  ONE(NO),        L_WILD, 0, 0 },
    [WILD_ON]       = { 0,    0, 0, 0x05, 0, 90, ONE(NO),        L_WILD_ON, 0, 0 },
    [WILD_END]      = { 0,    0, 0, 0x06, 8, 0,  ONE(NO),        L_NONE, 0, 0 },
    [WILD_STOP]     = { 0,    0, 0, 0x07, 8, 0,  ONE(NO),        L_NONE, 0, 0 },
    [BOUNCE]        = { 0,    0, 0, 0x2C, 2, 0,  ONE(NO),        L_BOUNCE, 0, 0 }, /* 0x2D with the sword */
    [TO_SWORD]      = { 0,    0, 0, 0x28, 4, 0,  ONE(NO),        L_NONE, 1, 0 },
    [RELOAD]        = { 0x0E, 4, 0, 0x29, 0, 40, ONE(NO),        L_NONE, 0, 0 },
    [CUT]           = { 0,    0, 0, 0x14, 4, 0,  ONE(H_CUT),     L_CUT, 1, 4 },
    [STEP_CUT]      = { 0,    0, 0, 0x14, 4, 0,  ONE(H_CUT),     L_CUT, 1, 4 },
    [FORWARD_MORPH] = { 0x2A, 6, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [DRAW_CUT]      = { 0x2A, 6, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [BOUNCE_CUT]    = { 0x1C, 2, 0, 0x14, 0, 32, ONE(H_CUT),     L_CUT, 1, 4 },
    [DOUBLE_CUT]    = { 0x1E, 2, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [DOUBLE_STEP]   = { 0x1E, 2, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [RISING_CUT]    = { 0x20, 4, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [RISING_STEP]   = { 0x20, 4, 0, 0x14, 0, 38, ONE(H_CUT),     L_CUT, 1, 4 },
    [DOUBLE]        = { 0x1A, 2, 0, 0x15, 0, 44, ONE(H_DOUBLE),  L_DOUBLE, 1, 4 },
    [RISING]        = { 0,    0, 0, 0x1D, 4, 0,  ONE(H_RISING),  L_RISING, 1, 4 },
    [CUT_RISING]    = { 0x1B, 2, 0, 0x1D, 0, 18, ONE(H_RISING),  L_RISING, 1, 4 },
    [DOUBLE_RISING] = { 0x1F, 2, 0, 0x1D, 0, 18, ONE(H_RISING),  L_RISING, 1, 4 },
    [STAB_RISING]   = { 0x21, 4, 0, 0x1D, 0, 18, ONE(H_RISING),  L_RISING, 1, 4 },
    [TO_AXE]        = { 0,    0, 0, 0x29, 4, 0,  ONE(NO),        L_NONE, 0, 0 },
    [STAB]          = { 0,    0, 0, 0x16, 6, 0,  ONE(H_STAB),    L_STAB, 1, 11 },
    [RISING_STAB]   = { 0x22, 4, 0, 0x16, 0, 22, ONE(H_STAB),    L_STAB, 1, 11 },
    [SHAKE]         = { 0,    0, 0, 0x17, 10, 0, ONE(H_SHAKE),   L_NONE, 1, 3 },
    [PULL_OUT]      = { 0,    0, 0, 0x16, 4, 90, ONE(NO),        L_PULL_OUT, 1, 0 },
    [BLAST]         = { 0,    0, 0, 0x19, 2, 0,  ONE(H_BLAST),   L_BLAST, 0, 20 },
    [BLAST_NOW]     = { 0,    0, 0, 0x19, 2, 0,  ONE(H_BLAST_NOW), L_BLAST, 0, 20 },
};

/* What may follow: the first line that fits counts. The button must come between `from - early` and `to`, the action starts at
 * `from`. Moves of the sword need some gauge. */
enum { TRI = 1, CIR = 2, BOTH = 4, R = 8, ANY = 7, STICK = 0x10, UP = 0x20, DOWN = 0x40, LOW = 0x80 };
typedef struct Next { u8 list, key, move, from, to, early; } Next;
#define ALWAYS 0, 255, 0
static const Next nexts[] = {
    { L_AXE, R | LOW, RELOAD, ALWAYS }, { L_AXE, R, TO_SWORD, ALWAYS }, { L_AXE, CIR, SLASH, ALWAYS }, { L_AXE, BOTH, RISE, ALWAYS },
    { L_AXE, TRI | STICK, FORWARD, ALWAYS }, { L_AXE, TRI, CHOP, ALWAYS },
    { L_SWORD, R, TO_AXE, ALWAYS }, { L_SWORD, BOTH, STAB, ALWAYS }, { L_SWORD, TRI | UP, STEP_CUT, ALWAYS }, { L_SWORD, TRI, CUT, ALWAYS },
    { L_SWORD, CIR, RISING, ALWAYS },
    { L_CHOP, ANY, CHOP_SLASH, 80, 100, 0 },
    { L_RISE, CIR, WILD, 58, 68, 20 }, { L_RISE, TRI | BOTH, RISE_CHOP, 74, 94, 0 },
    { L_FORWARD, R | LOW, RELOAD, 48, 78, 0 }, { L_FORWARD, R, FORWARD_MORPH, 48, 78, 0 }, { L_FORWARD, CIR, FORWARD_SLASH, 48, 78, 0 },
    { L_FORWARD, TRI | BOTH, FORWARD_CHOP, 48, 78, 0 },
    { L_SLASH, TRI | STICK, FORWARD, 60, 80, 0 }, { L_SLASH, TRI | BOTH, SLASH_RISE, 60, 80, 0 },
    { L_WILD, TRI | BOTH, WILD_CHOP2, 40, 42, 40 }, { L_WILD, TRI | BOTH, WILD_CHOP, 78, 80, 38 },
    { L_CUT, BOTH, STAB, 56, 84, 0 }, { L_CUT, TRI, DOUBLE, 56, 84, 0 }, { L_CUT, CIR, CUT_RISING, 56, 84, 0 },
    { L_DOUBLE, BOTH, STAB, 66, 96, 0 }, { L_DOUBLE, TRI | UP, DOUBLE_STEP, 66, 96, 0 }, { L_DOUBLE, TRI, DOUBLE_CUT, 66, 96, 0 },
    { L_DOUBLE, CIR, DOUBLE_RISING, 82, 96, 16 },
    { L_RISING, BOTH, RISING_STAB, 40, 58, 10 }, { L_RISING, R, SLASH_MORPH, 40, 58, 10 }, { L_RISING, TRI | UP, RISING_STEP, 40, 58, 10 },
    { L_RISING, TRI | CIR, RISING_CUT, 40, 58, 10 },
    { L_STAB, TRI, SHAKE, 82, 102, 0 }, { L_STAB, CIR, STAB_RISING, 126, 140, 20 }, { L_PULL_OUT, CIR, STAB_RISING, 126, 140, 20 },
    { L_BOUNCE, ANY, BOUNCE_CHOP, 18, 30, 16 }, { L_BOUNCE_SWORD, ANY, BOUNCE_CUT, 18, 30, 16 },
};
#define NEXTS (sizeof nexts / sizeof *nexts)
/* from which frame the hunter can roll out of a move; a cross 10 (20) frames before counts, too */
static const u8 rolls[LISTS] = { [L_CHOP] = 80, [L_RISE] = 74, [L_FORWARD] = 64, [L_SLASH] = 60, [L_WILD] = 88, [L_WILD_ON] = 88, [L_CUT] = 56,
    [L_DOUBLE] = 80, [L_RISING] = 50, [L_STAB] = 126, [L_PULL_OUT] = 126, [L_BLAST] = 160 };

/* also inside of AS_LONG_SWORD, where the type is 7 for a moment */
static s32 is_axe(void *q) { UnkObj_A *p = q; return p->unk1E9 == 0 && (p->unk1E8 == MOD_AXE_TYPE || (p->unk1E8 == 7 && IS_AXE_MODEL(((Hunter *)q)->unk534))); }

/* The stance and the run of the sword have motions of their own: entries 0x30 to 0x33 of the first two tables in the file of the
 * motions are the stance and the run of each mode, copied to the numbers that the game uses. */
static void stance(Hunter *p, s32 sword) {
    char *file = (char *)D_09A4F0D0->unk0[p->unk1E6 + 1].unk4;
    s32 k;

    if (AXE(p)->shown == sword + 1 || file == 0) return;
    AXE(p)->shown = sword + 1;
    for (k = 0; k < 2; k++) {
        u32 *t = (u32 *)(file + ((u32 *)file)[2 * k + 1]);
        t[1] = t[0x30 + 2 * sword];
        t[4] = t[0x31 + 2 * sword];
    }
}

static void start(Hunter *p, s32 n) {
    turn_with_stick(p);
    start_turning(p, 1, n, 4, 1);
}

/* The button pressed now, as func_09BAD868 says it, in our bits. The game loses those of the short stop when a blow lands: a
 * button that is down now and was not in the last frame of the move counts, too. */
static s32 button(Hunter *p) {
    s32 k = buttons_pressed(p) & 0xFF, held = *(u32 *)&p->unk480 >> 12 & 3, fresh = held & ~AXE(p)->held;

    AXE(p)->held = held;
    if (k == 0 && fresh != 0) k = held == 3 ? 3 : fresh == 1 ? 1 : 10;
    return k == 1 ? TRI : k == 10 ? CIR : k == 3 ? BOTH : k == 4 ? R : 0;
}

static s32 stick(Hunter *p) {
    u32 b = *(u32 *)&p->unk480;
    return (b & 0xF00000 ? STICK : 0) | (b & 0x100000 ? UP : 0) | (b & 0x400000 ? DOWN : 0);
}

static s32 fits(Hunter *p, const Next *n, s32 k) {
    if ((n->key & k & (ANY | R)) == 0) return 0;
    if (n->key & LOW && GAUGE(p) >= NEEDED) return 0;
    return ((n->key & (STICK | UP | DOWN)) & ~stick(p)) == 0;
}

static s32 ready(Hunter *p, s32 n) { return moves[n].cost && GAUGE(p) <= 0 ? TO_AXE : n; }

/* the action that a button means at the frame f of a list, or NO; a button that comes too early is kept in the latch */
static s32 pick(Hunter *p, s32 list, s32 k, f32 f) {
    State *st = ST(p);
    s32 i, j = 0;

    for (i = 0; i < NEXTS; i++) {
        const Next *n = &nexts[i];
        if (n->list != list) continue;
        if (f <= n->to && f >= n->from - n->early && fits(p, n, k)) st->latch[j >> 3] |= 1 << (j & 7);
        if (f >= n->from && f <= n->to && st->latch[j >> 3] & 1 << (j & 7)) return ready(p, n->move);
        j++;
    }
    return NO;
}

static void fill(Hunter *p, s32 n) { n += GAUGE(p); GAUGE(p) = n < 0 ? 0 : n > 100 ? 100 : n; }

static void hit(Hunter *p, s32 row) { make_attack(D_09C18FD0_game_task, p, FIRST + row, 0); }

static void begin(Hunter *p, const Move *m, s32 n) {
    s32 i, motion = n == BOUNCE && AXE(p)->sword ? 0x2D : m->motion;

    if (n != SHAKE || p->unk324 != ID(0x17)) play_motion(p, ID(motion), m->blend2, m->from);
    set_turn(p, 0);
    p->unk1D5 = 2;
    for (i = 0; i < 2; i++) if (m->hit[i] != NO) hit(p, m->hit[i]);
}

/* sine of an angle of the game, 65536 for a full turn */
static f32 turn(s32 a) {
    f32 x, y;
    a &= 0xFFFF;
    x = (a & 0x7FFF) / 32768.f;
    y = 16 * x * (1 - x) / (5 - 4 * x * (1 - x));
    return a & 0x8000 ? -y : y;
}

static s32 between(Hunter *p, s32 slot, f32 a, f32 b) { return p->unk324 == ID(slot) && FRAME(p) >= a && FRAME(p) <= b; }

/* the cuts with a step go forward */
static void step(Hunter *p) {
    if (between(p, 0x1E, 18, 26) || between(p, 0x20, 30, 38) || between(p, 0x14, 28, 36)) {
        f32 *at = (f32 *)&p->unk200;
        at[0] += 28 * turn(p->unk1F4);
        at[2] += 28 * turn(p->unk1F4 + 0x4000);
    }
}

/* how often a button was pressed */
static void count(State *st, s32 yes) {
    if (st->rest > 0) st->rest--;
    if (yes && st->rest == 0) { st->rest = 3; st->presses++; }
}

static void action(Hunter *p) {
    s32 n = p->unk299, next, k = button(p), i;
    State *st = ST(p);
    const Move *m = &moves[n];

    if (n >= ACTIONS) { end_action(p, 0, 4, 0); return; }
    switch (p->unk1D5) {
    case 0:
        /* nobody presses two buttons in the same frame: a move of one button waits three frames for the other one */
        if ((n == CHOP || n == FORWARD || n == SLASH || n == CUT || n == STEP_CUT || n == RISING || n == DOUBLE || n == CUT_RISING ||
             n == DOUBLE_CUT || n == DOUBLE_STEP || n == RISING_CUT || n == RISING_STEP) && p->unk1D6 < 3) {
            p->unk1D6++;
            if ((*(u32 *)&p->unk480 & 0x3000) == 0x3000)
                start(p, ready(p, n == RISING_CUT || n == RISING_STEP ? RISING_STAB : AXE(p)->sword ? STAB : RISE));
            return;
        }
        p->unk1D6 = 0;
        p->unk614 |= 0x800;
        p->unk410 |= 8;
        p->unk468 = 0x28;
        set_move(p, 0, 1, 0);
        if (n != SHAKE) st->loops = 0;
        st->list = n == BOUNCE && AXE(p)->sword ? L_BOUNCE_SWORD : m->list;
        st->latch[0] = st->latch[1] = st->roll = st->presses = st->rest = st->chop = 0;
        if (n <= WILD_ON && n >= WILD) ((u8 *)p)[0x33D] = 0; /* its first blow comes later */
        if (n != BOUNCE) AXE(p)->sword = m->sword;
        if (n == RELOAD) fill(p, 40);
        fill(p, -m->cost);
        if (n == TO_AXE || n >= BLAST) st->fill = 150;
        if (m->before == 0) { begin(p, m, n); return; }
        p->unk1D5 = 1;
        play_motion(p, ID(m->before), m->blend, m->start);
        set_turn(p, 0);
        return;
    case 1:
        if (n == DOUBLE_STEP || n == RISING_STEP) step(p);
        if (!PLAYING(p)) begin(p, m, n);
        return;
    }
    /* as in Portable 3rd (0x9E49E70 of we08) nothing stops the sword as long as it is yellow or better; the stab never bounces */
    if (!(n >= STAB && n <= BLAST_NOW) && n != BOUNCE && !(AXE(p)->sword && ((UnkObj_A *)p)->unk5F2 > 1) && bounce_off(p) == 1) return;
    if (n == STEP_CUT) step(p);
    for (i = 0; i < 2; i++) if (m->hit[i] != NO && n != SHAKE && n < BLAST) {
        s32 f = rows[m->hit[i]].from - 8;
        if (PASSES(p, f < m->from ? m->from + 2 : f)) blade_trail(p, m->motion == 0x02 ? 0x11 : 9, 5, 0);
    }

    switch (n) {
    case SHAKE:
        /* the blade stays in the monster while triangle is pressed four times in a second and the gauge lasts */
        if (p->unk1D6 == 0) { p->unk1D6 = 1; st->timer = 30; st->loops++; }
        count(st, k == TRI);
        if (k == TRI && stick(p) & DOWN && AT(p, 20)) { start(p, BLAST_NOW); return; }
        if (--st->timer == 10 || st->timer == 20) hit(p, H_SHAKE);
        if (st->timer == 0) start(p, st->presses < 4 || GAUGE(p) <= 0 ? PULL_OUT : st->loops < 2 ? SHAKE : BLAST);
        return;
    case WILD: case WILD_ON:
        count(st, k == CIR);
        if (n == WILD_ON && k & (TRI | BOTH)) st->chop = 1; /* kept until the next swing */
        if (st->chop && PASSES(p, 40)) { start(p, WILD_CHOP2); return; }
        if (PASSES(p, 26) || PASSES(p, 64)) blade_trail(p, 9, 5, 0);
        if (PASSES(p, 34) || PASSES(p, 72)) hit(p, H_WILD);
        if (PASSES(p, 56) || PASSES(p, 88)) add_stamina(p, -50);
        if (FRAME(p) < 80) st->loops = 1; /* it started at 90, which does not count */
        if (n == WILD ? AT(p, 90) : PASSES(p, 90) && st->loops) {
            if (st->presses < 5 || p->unk55A <= 0) { ACTION(p, 1, WILD_END, 4); return; }
            if (n == WILD) { ACTION(p, 1, WILD_ON, 4); return; }
            st->presses = st->rest = 0;
        }
        if (n == WILD_ON && p->unk55A <= 0) { ACTION(p, 1, AT(p, 38) && !AT(p, 74) ? WILD_STOP : WILD_END, 4); return; }
        break;
    }
    if (n != WILD_ON && !PLAYING(p)) { /* a motion that goes round is "over" for a frame, too */
        end_action(p, 0, 4, 0);
        return;
    }
    if ((next = pick(p, st->list, k, FRAME(p))) != NO) { start(p, next); return; }
    if ((i = rolls[st->list]) != 0) {
        if (p->unk484 & 0x4000 && AT(p, i - (i > 100 ? 20 : 10))) st->roll = 1;
        if (AT(p, i)) {
            if (st->roll) p->unk484 |= 0x4000;
            if (roll_out(p) == 0) st->roll = 0;
        }
    }
}

/* standing or running with the drawn weapon */
static void drawn(Hunter *p, s32 a) {
    s32 n, i, k;

    if (may_act(p) == 0) return;
    k = buttons_pressed(p) & 0xFF;
    if (k == 0) {
        if ((p->unk484 & 0x4000) && p->unk55A >= 75) ACTION(p, 0, 0x1C, 4);
        return;
    }
    k = k == 1 ? TRI : k == 10 ? CIR : k == 3 ? BOTH : R;
    for (i = 0; i < NEXTS; i++) if (nexts[i].list == (AXE(p)->sword ? L_SWORD : L_AXE) && fits(p, &nexts[i], k)) {
        n = nexts[i].move;
        p->unk111C &= ~0x800;
        start(p, ready(p, n));
        return;
    }
}

/* Where the parts of the model are. The numbers are those of Portable 3rd (its game_task, 0x09D0D3C8): the parts follow the frames
 * of the motion, not a clock. There are kinds of axes, which differ in the places of their parts; the curves are those of the
 * first kind, and a key between two places of it lies between the same two of the other. turn: of the sword blade, tilt: of the
 * axe blade, in degrees; x, z: places on the shaft (the hand is at 0); shaft: how far it is pushed in, 1 on the back; grow, lean:
 * length and turn of an extra part that hangs on the sword blade. */
typedef struct Parts { f32 turn, x, z, size, tilt, axeX, axeZ, shaft, grow, lean; } Parts;
#define PARTS 10
typedef struct Key { f32 time, v[4]; } Key;
#define END 9999
/* as an axe, as a sword, on the back */
static const Parts poses[5][3] = {
    { { 0, 0, 133, 1, 0, 0, 133, 0, 1, 0 }, { -180, 0, 113, .9f, 0, 8, 0, 0, 3, 0 }, { -10, 5, 80, .9f, 0, 8, 0, 1, 1, 0 } },
    { { 0, -3, 168, 1, 0, 0, 133, 0, 1, 0 }, { 0, -3, 168, .8f, 0, 8, 0, 0, 2.5f, 0 }, { 0, -3, 132, .8f, 0, 8, 0, 1, 1, 0 } }, /* a wheel that grows */
    { { 0, 0, 133, 1, 0, 0, 100, 0, 1, 0 }, { -180, -10, 165, .9f, 0, 8, 0, 0, 1, 0 }, { 0, 5, 68, .9f, 0, 8, 0, 1, 1, 0 } }, /* the cat */
    { { 0, 0, 133, 1, 0, 0, 133, 0, 1, 0 }, { -180, 0, 115, .9f, 0, 8, 0, 0, 1.5f, 90 }, { -10, 5, 80, .9f, 0, 8, 0, 1, 1, 0 } }, /* Akantor */
    { { 0, 0, 133, 1, 0, 0, 133, 0, 1, 0 }, { -90, 4, 123, .9f, 0, 4, 58, 0, 3, 0 }, { 85, -3, 86, .9f, 0, 4, 58, 1, 1, 0 } }, /* a scythe */
};
enum { WHEEL = 1, TURNS = 3 };
typedef struct Model { u8 kind, half, axeZ, z, extraZ; s8 x; } Model; /* half: the axe blade tilts half as far; the places are those in the file */
static const Model plain = { 0, 0, 133, 133, 0, 0 };
static const Model *model(s32 n) {
    static const Model tail = { 0, 0, 133, 133, 20, 0 }, wheel = { WHEEL, 0, 133, 168, 0, -3 }, cat = { 2, 0, 100, 133, 0, 0 }, turns = { TURNS, 0, 133, 133, 0, 0 },
        stiff = { 0, 1, 133, 133, 0, 0 }, scythe = { 4, 0, 133, 133, 0, 0 };

    switch (n - MOD_AXE_MODELS) {
    case 10: return &tail;
    case 14: return &wheel;
    case 15: return &cat;
    case 17: return &turns;
    case 19: case 22: return &stiff;
    case 20: return &scythe;
    }
    return &plain;
}
static struct { Parts at; const Model *model; } shown[4];
/* the sword blade: turn, x (parts of those of the kind), z */
static const Key swordOut[] = { { 14, { 0, 0, 133 } }, { 22, { 0, 2.4f, 133 } }, { 46, { 0, 2.4f, 133 } }, { 56, { 0.25f, 0.9f, 133 } },
    { 58, { 0.5f, 0.6f, 133 } }, { 60, { 0.75f, 0.3f, 133 } }, { 62, { 1, 0, 137 } }, { 68, { 1, 0, 100 } }, { 74, { 1, 0, 113 } }, { END } };
static const Key swordOutFast[] = { { 20, { 0, 0, 133 } }, { 30, { 1, 0, 113 } }, { END } };
static const Key swordIn[] = { { 16, { 1, 0, 113 } }, { 20, { 1, 0, 133 } }, { 26, { 1, 0, 128 } }, { 66, { 1, 0, 133 } },
    { 72, { 0.717f, 0, 133 } }, { 76, { 0.428f, 0, 133 } }, { 88, { 0, 0, 133 } }, { END } };
static const Key swordInFast[] = { { 18, { 1, 0, 113 } }, { 24, { 0.533f, 0, 133 } }, { 32, { 0, 0, 133 } }, { END } };
static const Key swordBlast[] = { { 50, { 1, 0, 113 } }, { 56, { 1, 0, 133 } }, { 68, { 0.867f, 0, 133 } }, { 92, { 0, 0, 133 } }, { END } };
static const Key swordDraw[] = { { 26, { 1, 1, 80 } }, { 54, { 0, 0, 133 } }, { END } };
static const Key swordDrawFast[] = { { 16, { 1, 1, 80 } }, { 34, { 0, 0, 133 } }, { END } };
static const Key swordFold[] = { { 10, { 0, 0, 133 } }, { 30, { 1, 1, 80 } }, { END } };
static const Key swordStays[] = { { 0, { 1, 0, 113 } }, { END } };
/* this one has degrees and places, not parts of those of the kind */
static const Key swordFoldBack[] = { { 10, { -180, 0, 113 } }, { 16, { -180, 5, 135 } }, { 36, { -180, 5, 135 } }, { 42, { -10, 5, 80 } }, { END } };
/* the axe blade: size, tilt, x (part), z */
static const Key axeBack[] = { { 14, { 1, 0, 0, 133 } }, { 22, { 1, 0, -0.875f, 114 } }, { 38, { 0.9f, 0, 1, 0 } }, { 46, { 0.9f, -27, 1, 0 } },
    { 62, { 0.9f, -27, 1, 0 } }, { 68, { 0.9f, 0, 1, 4 } }, { 74, { 0.9f, 0, 1, 0 } }, { END } };
static const Key axeBackFast[] = { { 8, { 1, 0, 0, 133 } }, { 20, { 0.9f, -24, 1, 0 } }, { 30, { 0.9f, -24, 1, 0 } }, { 38, { 0.9f, 0, 1, 0 } },
    { END } };
static const Key axeOut[] = { { 16, { 0.9f, 0, 1, 0 } }, { 20, { 0.9f, -31, 0.25f, 5 } }, { 26, { 0.9f, -31, 1, 0 } }, { 66, { 0.9f, -31, 1, 0 } },
    { 72, { 0.9f, 0, 1, 0 } }, { 88, { 1, 0, 0, 133 } }, { END } };
static const Key axeOutFast[] = { { 10, { 0.9f, 0, 1, 0 } }, { 18, { 0.9f, -30, 1, 0 } }, { 24, { 0.93f, 0, 0.75f, 15 } },
    { 38, { 1, 0, 0, 133 } }, { END } };
static const Key axeStab[] = { { 22, { 0.9f, 0, 1, 0 } }, { 28, { 0.9f, -33, 0.75f, -5 } }, { 34, { 0.9f, -27, 0.75f, -8 } },
    { 116, { 0.9f, -27, 0.75f, -8 } }, { 124, { 0.9f, 0, 1, 0 } }, { END } };
static const Key axeBlast[] = { { 76, { 0.9f, -27, 0.75f, -8 } }, { 84, { 0.9f, 0, 0.75f, -8 } }, { 104, { 1, 0, 0, 133 } },
    { 110, { 1, 0, 0, 137 } }, { 116, { 1, 0, 0, 133 } }, { END } };
static const Key axeDraw[] = { { 26, { 0.9f, 0, 1, 0 } }, { 54, { 1, 0, 0, 133 } }, { END } };
static const Key axeDrawFast[] = { { 16, { 0.9f, 0, 1, 0 } }, { 34, { 1, 0, 0, 133 } }, { END } };
static const Key axeFold[] = { { 10, { 1, 0, 0, 133 } }, { 16, { 1, 0, 0, 113 } }, { 26, { 0.9f, 0, 1, -7 } }, { 30, { 0.9f, 0, 1, 0 } }, { END } };
static const Key axeFoldBack[] = { { 10, { 0.9f, 0, 1, 0 } }, { 16, { 0.9f, -24, 1, 0 } }, { 22, { 0.9f, -24, 1, 0 } }, { 30, { 0.9f, 0, 1, 0 } },
    { END } };
/* the extra part: how much it has grown, turn */
static const Key extraOutFast[] = { { 20, { 0, 0 } }, { 30, { 1, 90 } }, { END } };
static const Key extraInFast[] = { { 18, { 1, 90 } }, { 24, { 0, 48 } }, { 42, { 0, 0 } }, { END } };
static const Key extraBlast[] = { { 0, { 1, 90 } }, { 8, { 0, 0 } }, { END } };
static const Key extraStays[] = { { 0, { 1, 90 } }, { END } };
static const Key extraOut[] = { { 62, { 0 } }, { 68, { 1 } }, { END } };
static const Key extraIn[] = { { 20, { 1 } }, { 26, { 0 } }, { END } };
static const Key extraFold[] = { { 10, { 1 } }, { 16, { 0 } }, { END } };
/* of the kind that has a part which turns */
static const Key extraOutTurn[] = { { 46, { 0, 0 } }, { 56, { 0, 20 } }, { 58, { 0.4f, 45 } }, { 60, { 0.4f, 45 } }, { 62, { 0.6f, 90 } },
    { 68, { 1, 90 } }, { END } };
static const Key extraInTurn[] = { { 66, { 1, 90 } }, { 72, { 0.4f, 65 } }, { 76, { 0, 38 } }, { 88, { 0, 0 } }, { END } };
static const Key extraFoldTurn[] = { { 36, { 1, 90 } }, { 42, { 0, 0 } }, { END } };
static const Key shaftOut[] = { { 0, { 1 } }, { 4, { 0 } }, { END } }, shaftOutFast[] = { { 0, { 1 } }, { 2, { 0 } }, { END } }, shaftIn[] = { { 90, { 0 } }, { 98, { 1 } }, { END } };

/* a place of the first kind (its three are c0 > c1 >= c2) between those of another kind, as the original calculates it */
static f32 among(f32 z, f32 c0, f32 c1, f32 c2, f32 k0, f32 k1, f32 k2) {
    if (z == c1) return k1;
    if (z >= c0) return z - c0 + k0;
    if (z <= c2) return c2 - z + k2;
    return z > c1 ? k1 + z / c0 * (k0 - k1) : k2 + z / c1 * (k1 - k2);
}

enum { SWORD, SWORD_FOLDS, SWORD_PLACES, AXE_BLADE, REST };
static void key(const f32 *v, f32 *out, s32 n, s32 what, const Parts *k) {
    s32 i;

    for (i = 0; i < n; i++) out[i] = v[i];
    if (what == AXE_BLADE) { out[2] *= k[1].axeX; out[3] = among(v[3], 133, 0, 0, k[0].axeZ, k[1].axeZ, k[1].axeZ); if (v[3] == 0) out[3] = k[1].axeZ; }
    if (what > SWORD_PLACES) return;
    out[2] = among(v[2], 133, 113, 80, k[0].z, k[1].z, k[2].z);
    if (what == SWORD_PLACES) { out[0] = v[0] == -180 ? k[1].turn : k[2].turn; out[1] = v[1] == 0 ? k[1].x : k[2].x; }
    else { out[0] *= k[what == SWORD ? 1 : 2].turn; out[1] *= k[2].x; }
}

static void curve(const Key *c, f32 t, f32 *out, s32 n, s32 what, const Parts *k) {
    f32 u = 0, next[4];
    s32 i;

    while (c[1].time < END && t >= c[1].time) c++;
    if (c[1].time < END && t > c[0].time) u = (t - c[0].time) / (c[1].time - c[0].time);
    key(c[0].v, out, n, what, k);
    if (u == 0) return;
    key(c[1].v, next, n, what, k);
    for (i = 0; i < n; i++) out[i] += (next[i] - out[i]) * u;
}

#define SHEATHES(p) ((p)->unk324 == 1003 || (p)->unk324 == 1005)
static void parts(Hunter *p) {
    const Model *m = shown[p->unk1E6 & 3].model = model(p->unk534);
    const Parts *k = poses[m->kind];
    Parts to = k[!DRAWN(p) ? 2 : AXE(p)->sword ? 1 : 0];
    f32 *a = (f32 *)&shown[p->unk1E6 & 3].at, *b = (f32 *)&to, t = FRAME(p), e[2] = { 0, 0 };
    const Key *sword = 0, *axe = 0, *shaft = 0, *extra = 0;
    s32 i, now = 0, what = SWORD, turns = m->kind == TURNS;

    switch (p->unk324) {
    case 1002: sword = swordDraw; axe = axeDraw; shaft = shaftOut; what = SWORD_FOLDS; break;
    case 1003: case 1005: shaft = shaftIn;
        if (AXE(p)->sword) { sword = swordFoldBack; axe = axeFoldBack; extra = turns ? extraFoldTurn : extraFold; what = SWORD_PLACES; }
        else { sword = swordFold; axe = axeFold; what = SWORD_FOLDS; }
        break;
    case ID(0x0C): sword = swordDrawFast; axe = axeDrawFast; shaft = shaftOutFast; what = SWORD_FOLDS; break;
    case ID(0x16): sword = swordStays; axe = axeStab; extra = extraStays; break;
    case ID(0x17): to.x = 0; to.size = .92f; to.tilt = -24.63f; to.axeX *= .75f; to.axeZ = -8; now = 1; break;
    case ID(0x19): sword = swordBlast; axe = axeBlast; extra = extraBlast; break;
    case ID(0x28): sword = swordOut; axe = axeBack; extra = turns ? extraOutTurn : extraOut; break;
    case ID(0x29): if (p->unk299 == TO_AXE) { sword = swordIn; axe = axeOut; extra = turns ? extraInTurn : extraIn; } break; /* not RELOAD */
    case ID(0x2A): sword = swordOutFast; axe = axeBackFast; extra = extraOutFast; break;
    case ID(0x2B): sword = swordInFast; axe = axeOutFast; extra = extraInFast; break;
    }
    if (shaft) curve(shaft, t, &to.shaft, 1, REST, k);
    if (sword) {
        curve(sword, t, &to.turn, 3, what, k);
        curve(axe, t, &to.size, 4, AXE_BLADE, k);
        if (extra) curve(extra, t, e, 2, REST, k);
        to.grow = 1 + e[0] * (k[1].grow - 1);
        to.lean = e[1] * k[1].lean / 90;
    }
    if (m->half) to.tilt *= .5f;
    for (i = 0; i < PARTS; i++) a[i] += (b[i] - a[i]) * (!AXE(p)->shown || (i == 7 ? shaft != 0 : sword != 0 || now) ? 1 : .4f); /* .4: a move that was cut short */
}

/* every frame */
static void tick(Hunter *p) {
    Axe *a = AXE(p);
    State *st = ST(p);

    if (!a->ready) { a->ready = 1; a->sword = 0; GAUGE(p) = 100; }
    if (!DRAWN(p) && !SHEATHES(p)) a->sword = 0; /* the hunter always draws the axe */
    if (a->sword && DRAWN(p)) { if (st->fill <= 0) st->fill = 150; }
    else if (--st->fill <= 0) { st->fill = 150; fill(p, 5); }
    parts(p);
    stance(p, a->sword);
}

/* The sounds of each motion: slot (0x82, 0x83, 0x85: draw, sheathe, sheathe while running), frame, number of the sound in
 * Portable 3rd, or a shout of the hunter or a step. */
enum { VOICE = 0xFE, STEP = 0xFF };
typedef struct Sound { u8 slot, frame, id; } Sound;
static const Sound schedule[] = {
    /* 01 */ { 0x01, 56, STEP }, { 0x01, 60, 9 }, { 0x01, 62, VOICE }, { 0x01, 138, 2 }, { 0x01, 168, STEP },
    /* 02 */ { 0x02, 4, 2 }, { 0x02, 30, STEP }, { 0x02, 32, 9 }, { 0x02, 36, VOICE }, { 0x02, 90, 2 }, { 0x02, 114, STEP },
    /* 03 */ { 0x03, 6, 2 }, { 0x03, 22, 9 }, { 0x03, 24, VOICE }, { 0x03, 54, STEP }, { 0x03, 106, 2 }, { 0x03, 132, 11 }, { 0x03, 146, 12 },
    /* 04 */ { 0x04, 4, 2 }, { 0x04, 8, STEP }, { 0x04, 22, 9 }, { 0x04, 28, VOICE }, { 0x04, 28, STEP }, { 0x04, 88, 2 }, { 0x04, 114, STEP },
    /* 05 */ { 0x05, 4, 2 }, { 0x05, 12, 9 }, { 0x05, 30, VOICE }, { 0x05, 58, 9 }, { 0x05, 70, VOICE }, { 0x05, 100, 9 },
    /* 06 */ { 0x06, 8, 2 }, { 0x06, 32, 10 }, { 0x06, 52, STEP },
    /* 07 */ { 0x07, 4, 2 }, { 0x07, 10, 10 }, { 0x07, 28, STEP },
    /* 09 */ { 0x09, 4, 2 }, { 0x09, 10, 10 }, { 0x09, 30, 9 },
    /* 0A */ { 0x0A, 10, 2 }, { 0x0A, 10, 10 }, { 0x0A, 30, STEP }, { 0x0A, 32, 9 }, { 0x0A, 36, VOICE },
    /* 0B */ { 0x0B, 4, 2 }, { 0x0B, 10, 10 }, { 0x0B, 40, 9 },
    /* 0C */ { 0x0C, 4, 2 }, { 0x0C, 6, 64 }, { 0x0C, 10, 10 }, { 0x0C, 12, 3 }, { 0x0C, 30, STEP }, { 0x0C, 36, VOICE }, { 0x0C, 36, 5 },
    /* 0D */ { 0x0D, 4, 2 }, { 0x0D, 10, STEP }, { 0x0D, 38, 9 },
    /* 0E */ { 0x0E, 54, 64 }, { 0x0E, 84, 63 },
    /* 14 */ { 0x14, 4, 2 }, { 0x14, 34, VOICE }, { 0x14, 36, 8 }, { 0x14, 40, STEP }, { 0x14, 80, 2 }, { 0x14, 110, STEP },
    /* 15 */ { 0x15, 12, 2 }, { 0x15, 46, 8 }, { 0x15, 48, VOICE }, { 0x15, 82, STEP }, { 0x15, 92, 2 }, { 0x15, 112, STEP },
    /* 16 */ { 0x16, 4, 2 }, { 0x16, 20, 64 }, { 0x16, 24, STEP }, { 0x16, 26, 1 }, { 0x16, 34, 70 }, { 0x16, 74, VOICE }, { 0x16, 74, 4 }, { 0x16, 76, STEP }, { 0x16, 78, 7 }, { 0x16, 90, 60 }, { 0x16, 110, VOICE }, { 0x16, 110, 7 }, { 0x16, 114, 60 }, { 0x16,
        120, 1 }, { 0x16, 146, 2 }, { 0x16, 168, 8 }, { 0x16, 172, STEP },
    /* 17 */ { 0x17, 4, 2 }, { 0x17, 20, 71 },
    /* 19 */ { 0x19, 2, 60 }, { 0x19, 4, 61 }, { 0x19, 40, STEP }, { 0x19, 42, 8 }, { 0x19, 64, 62 }, { 0x19, 66, 4 }, { 0x19, 82, 3 },
        { 0x19, 104, 5 }, { 0x19, 134, 2 }, { 0x19, 158, STEP }, { 0x19, 168, 64 }, { 0x19, 172, 12 },
    /* 1A */ { 0x1A, 4, 2 },
    /* 1B */ { 0x1B, 4, 2 }, { 0x1B, 30, VOICE }, { 0x1B, 32, 8 },
    /* 1C */ { 0x1C, 4, 2 },
    /* 1D */ { 0x1D, 4, 2 }, { 0x1D, 16, 8 }, { 0x1D, 42, STEP }, { 0x1D, 62, 2 }, { 0x1D, 98, STEP },
    /* 1E */ { 0x1E, 10, 2 }, { 0x1E, 22, VOICE }, { 0x1E, 22, 8 },
    /* 1F */ { 0x1F, 4, 2 }, { 0x1F, 12, 8 },
    /* 20 */ { 0x20, 8, 2 }, { 0x20, 34, VOICE }, { 0x20, 36, 8 },
    /* 21 */ { 0x21, 12, 2 }, { 0x21, 24, 8 },
    /* 22 */ { 0x22, 4, 2 }, { 0x22, 20, 64 },
    /* 23 */ { 0x23, 4, 2 }, { 0x23, 18, 10 },
    /* 24 */ { 0x24, 4, 2 }, { 0x24, 18, 10 },
    /* 28 */ { 0x28, 6, 64 }, { 0x28, 14, 1 }, { 0x28, 22, 2 }, { 0x28, 30, 3 }, { 0x28, 42, 4 }, { 0x28, 52, 7 }, { 0x28, 58, STEP },
    /* 29 */ { 0x29, 8, 62 }, { 0x29, 12, 64 }, { 0x29, 16, 1 }, { 0x29, 44, 2 }, { 0x29, 68, 4 }, { 0x29, 72, 3 }, { 0x29, 90, 5 },
    /* 2A */ { 0x2A, 4, 2 }, { 0x2A, 16, 64 }, { 0x2A, 18, 3 }, { 0x2A, 28, 4 }, { 0x2A, 42, VOICE }, { 0x2A, 42, 8 },
    /* 2B */ { 0x2B, 8, 2 }, { 0x2B, 16, 62 }, { 0x2B, 20, 1 }, { 0x2B, 24, 4 }, { 0x2B, 26, 3 }, { 0x2B, 34, 5 }, { 0x2B, 36, 9 }, {
        0x2B, 40, VOICE }, { 0x2B, 40, STEP },
    /* 2C */ { 0x2C, 24, STEP }, { 0x2C, 38, 2 }, { 0x2C, 42, STEP },
    /* 2D */ { 0x2D, 14, STEP }, { 0x2D, 24, STEP }, { 0x2D, 52, 2 }, { 0x2D, 94, STEP },
    /* 82 */ { 0x82, 10, 2 }, { 0x82, 20, 9 }, { 0x82, 24, 3 }, { 0x82, 52, STEP }, { 0x82, 58, 5 },
    /* 83 */ { 0x83, 6, 64 }, { 0x83, 8, 3 }, { 0x83, 22, 1 }, { 0x83, 42, 2 }, { 0x83, 56, 6 }, { 0x83, 82, STEP },
    /* 85 */ { 0x85, 6, 64 }, { 0x85, 8, 3 }, { 0x85, 22, 1 }, { 0x85, 38, STEP }, { 0x85, 42, 2 }, { 0x85, 58, 6 }, { 0x85, 76, STEP },
        { 0x85, 98, STEP },
};

/* the numbers of P3 lie behind those of the voices, mod/tools/sound.py */
#define P3_SOUND 0x30

static void sounds(Hunter *p) {
    s32 slot = p->unk324 >= ID(0) ? p->unk324 - ID(0) : 0x80 + p->unk324 - 1000, i;

    func_09C56560(p);
    for (i = 0; i < sizeof schedule / sizeof *schedule; i++) if (schedule[i].slot == slot) {
        const Sound *s = &schedule[i];
        if (s->id == VOICE) sound_at(p, s->frame, one_of(D_08A62D8C, 0x23, 4, 0x24, 2), 0);
        else if (s->id == STEP) step_at(p, s->frame, 0);
        else sound_at(p, s->frame, s->id + P3_SOUND, 1);
    }
}

/* The model has parts: bone 1 is the grip in the hand, 0 the shaft, 2 the axe blade, 3 the sword blade, 4 the extra part. The axe
 * blade slides back to the hand; the sword blade lies folded with its point to the hand, and turns around while it slides forward.
 * The matrices are those that the graphics chip gets: 4 rows of 4, which contain the scale of the model (x, y, z at 0x10 of its
 * header). */
#define MARK 0x41584522 /* - 1: the model of older save states, which has no extra part */

/* close enough for a blade: -180 to 270 degrees */
static f32 sine(f32 d) {
    f32 h, q;

    if (d > 180) d -= 360;
    h = (d < 0 ? -d : d) / 180;
    q = h * (1 - h);
    q = 16 * q / (5 - 4 * q);
    return d < 0 ? -q : q;
}

/* a place in the plane of the blades: x and z of a point p are xx * p.x + xz * p.z + x, zx * p.x + zz * p.z + z */
typedef struct Plane { f32 xx, xz, zx, zz, x, z, y; } Plane;
static void turned(Plane *o, f32 x, f32 z, f32 degrees, f32 wide, f32 thick, f32 lengthy) {
    f32 s = sine(degrees), c = sine(degrees + 90);
    o->xx = c * wide; o->xz = s * lengthy; o->zx = -s * wide; o->zz = c * lengthy; o->x = x; o->z = z; o->y = thick;
}
static void inside(Plane *o, const Plane *a, const Plane *b) {
    o->xx = a->xx * b->xx + a->xz * b->zx; o->xz = a->xx * b->xz + a->xz * b->zz;
    o->zx = a->zx * b->xx + a->zz * b->zx; o->zz = a->zx * b->xz + a->zz * b->zz;
    o->x = a->xx * b->x + a->xz * b->z + a->x; o->z = a->zx * b->x + a->zz * b->z + a->z; o->y = a->y * b->y;
}

/* px, pz: where the part turns, in the file */
static void place(char *bones, s32 bone, const f32 *scale, const Plane *a, f32 px, f32 pz) {
    f32 *m = (f32 *)(bones + 0x250 + 0x50), *o = (f32 *)(bones + bone * 0x250 + 0x50), x = a->x - a->xx * px - a->xz * pz, z = a->z - a->zx * px - a->zz * pz;
    s32 i;

    for (i = 0; i < 16; i++) o[i] = m[i];
    for (i = 0; i < 3; i++) {
        f32 ax = m[i] / scale[0], az = m[8 + i] / scale[2];
        o[i] = (a->xx * ax + a->zx * az) * scale[0];
        o[4 + i] = m[4 + i] * a->y;
        o[8 + i] = (a->xz * ax + a->zz * az) * scale[2];
        o[12 + i] = m[12 + i] + x * ax + z * az;
    }
}

static void draw(char **part, char *mdl, char *ctx, s32 mesh);
HOOK("BOOT.BIN", func_0886477C, draw);
static void draw(char **part, char *mdl, char *ctx, s32 mesh) {
    if ((*(u32 *)(part[0] + 0x3C) | 3) == (MARK | 3)) {
        char *bones = *(char **)(mdl + 0x110);
        const f32 *scale = (const f32 *)(part[0] + 0x10);
        const Model *m = &plain;
        const Parts *k = 0;
        Plane blade, extra, both;
        s32 i;

        for (i = 0; i < 4; i++) {
            UnkObj_A *p = func_088DCEBC(D_09A4F0C4, i);
            if (p != 0 && (char *)part == (char *)p + 0xF60 && is_axe(p)) { k = &shown[i].at; m = model(((Hunter *)p)->unk534); }
        }
        if (k == 0) k = &poses[m->kind][2];
        turned(&blade, k->axeX, k->axeZ, k->tilt, k->size, 1, k->size);
        place(bones, 2, scale, &blade, 0, m->axeZ);
        turned(&blade, k->x, k->z, k->turn, 1, 1, 1);
        place(bones, 3, scale, &blade, m->x, m->z);
        i = m->kind == WHEEL;
        turned(&extra, 0, m->extraZ, k->lean, i ? k->grow : 1, i ? k->grow : 1, 1);
        extra.zx *= k->grow; extra.zz *= k->grow; /* along the sword blade, also when it is turned */
        inside(&both, &blade, &extra);
        if (*(u32 *)(part[0] + 0x3C) == MARK) place(bones, 4, scale, &both, m->x, m->z + m->extraZ);
        turned(&blade, 0, 100 * k->shaft, 0, 1, 1, 1);
        place(bones, 0, scale, &blade, 0, 0);
    }
    ORIG(func_0886477C)(part, mdl, ctx, mesh);
}

/* ---- where the game asks for the type ---- */

#define AS_LONG_SWORD(p, call) do { u8 *t = &((UnkObj_A *)(p))->unk1E8, old = *t; if (old == MOD_AXE_TYPE) *t = 7; call; if (old == MOD_AXE_TYPE) *t = old; } while (0)

static void h_action(UnkObj_A *p);
HOOK("game_task", func_09A8ADB8_game_task, h_action);
static void h_action(UnkObj_A *p) {
    if (is_axe(p) && p->unk299 != 0x63) action((Hunter *)p);
    else if (!moves_action((Hunter *)p)) ORIG(func_09A8ADB8_game_task)(p);
}

static void h_drawn(Hunter *p, s32 a);
HOOK("game_task", func_09AA8750_game_task, h_drawn);
static void h_drawn(Hunter *p, s32 a) {
    if (is_axe(p)) drawn(p, a);
    else if (!moves_drawn(p)) ORIG(func_09AA8750_game_task)(p, a);
}

/* with the weapon on the back; an attack that draws it goes on in the next two */
static void h_sheathed(Hunter *p, s32 a, s32 b);
HOOK("game_task", func_09AA5170_game_task, h_sheathed);
static void h_sheathed(Hunter *p, s32 a, s32 b) { AS_LONG_SWORD(p, ORIG(func_09AA5170_game_task)(p, a, b)); }

static void h_right(Hunter *p, s32 a);
HOOK("game_task", func_09AA83D8_game_task, h_right);
static void h_right(Hunter *p, s32 a) { AS_LONG_SWORD(p, ORIG(func_09AA83D8_game_task)(p, a)); }

static void h_draw_attack(Hunter *p);
HOOK("game_task", func_09BADF28_game_task, h_draw_attack);
static void h_draw_attack(Hunter *p) {
    if (!IS_AXE_MODEL(p->unk534)) { ORIG(func_09BADF28_game_task)(p); return; }
    p->unk111C |= 0x800;
    turn_with_stick(p);
    ACTION(p, 1, DRAW, 4);
}

static void h_draw_special(Hunter *p);
HOOK("game_task", func_09BADF78_game_task, h_draw_special);
static void h_draw_special(Hunter *p) {
    if (!IS_AXE_MODEL(p->unk534)) { ORIG(func_09BADF78_game_task)(p); return; }
    turn_with_stick(p);
    ACTION(p, 1, GAUGE(p) < NEEDED ? RELOAD : DRAW_CUT, 4);
}

static void h_timers(Hunter *p);
HOOK("game_task", func_09A68EC8_game_task, h_timers);
static void h_timers(Hunter *p) {
    ORIG(func_09A68EC8_game_task)(p);
    if (is_axe(p)) { tick(p); axe_effects(p); } else moves_tick(p);
    effects_tick(p);
}

static void h_attack(void *o, UnkObj_A *p, s32 row, void *table);
HOOK("game_task", func_09B674C0_game_task, h_attack);
static void h_attack(void *o, UnkObj_A *p, s32 row, void *table) {
    if (row >= FIRST && row < FIRST + HITS && is_axe(p)) { row -= FIRST; table = row_table; }
    else row = moves_row((Hunter *)p, row, &table);
    ORIG(func_09B674C0_game_task)(o, p, row, table);
}

/* Where an attack hits: parts {bone, 1 capsule or 0 ball, .., radius, from, to}, ends with bone -1. As in Portable 3rd; the blast
 * is a ball in front of the hunter there; here the blade gets a wide range. */
typedef struct Shape { s16 bone, kind; f32 pad[2], radius, from[3], to[3]; } Shape;
#define SHAPE(name, r, x, y, a, b) static Shape name[2] = { { 14, 1, { 0, 0 }, r, { x, y, a }, { 0, 0, b } }, { -1, -1 } }
SHAPE(axe_shape, 52, 0, 0, 60, 260);
SHAPE(sword_shape, 52, 0, 0, 50, 220);
SHAPE(stab_shape, 52, -38, -27, 0, 200);
SHAPE(blast_shape, 110, 0, 0, 20, 230);
extern void func_09B68318_game_task(Unk09C18FD0_502C *);
extern s16 func_088DA740(UnkObj_A *, u16, s16); /* a value of an element or a status, with the skills for it */

/* The phial of the hunter's axe, in the numbers of Portable 3rd (enum below). The game copies the byte +0x13 of the record to +0x5F5. */
s32 axe_phial(Hunter *p) { return ((u8 *)p)[0x5F5]; }
enum { POWER, ELEMENT, PARALYSIS, DRAGON, EXHAUST, POISON };
extern const u8 axe_records[]; /* axe_tables.c */

/* What the phial does with a blow of the sword or of the discharge, as 0x9CEC59C of the game_task of Portable 3rd: power 1.2 times the
 * power of the blow; element 1.25 times the element or status that it has; the others put their own in place of it. That is the hidden
 * value of the axe (+0x17 of the record, only the phial brings it out), or 1. A status comes with every third blow, as with any weapon.
 * Exhaust: 5 for the stun there, too. The fatigue it brings is left out, the monsters of this game never get tired. */
static void charge(Unk09C18FD0_502C *o, Hunter *p) {
    s32 kind = axe_phial(p), third = ((UnkObj_A *)p)->unk322 % 3 == 0, flag = kind == DRAGON ? 0x100 : kind == PARALYSIS ? 4 : 2, v;

    switch (kind) {
    case POWER: o->unk1E = (o->unk1E * 12 + 5) / 10; return;
    case ELEMENT: if (o->unk28 & 0x1F7) { v = o->unk2A * 5 / 4; o->unk2A = v > 255 ? 255 : v; } return;
    case EXHAUST: if (third) { o->unk28 &= ~7; if (!(o->unk28 & 0x1F0)) o->unk2A = 0; o->unk30 = 5; } return;
    case DRAGON: o->unk28 &= ~0x1F7; break;
    case PARALYSIS: case POISON: if (!third) return; o->unk28 &= ~7; break;
    default: return;
    }
    v = func_088DA740((UnkObj_A *)p, flag, axe_records[24 * ((UnkObj_A *)p)->unk4EA + 0x17]);
    o->unk28 |= flag;
    o->unk2A = v < 1 ? 1 : v;
}
static void h_shape(Unk09C18FD0_502C *o);
HOOK("game_task", func_09B68318_game_task, h_shape);
static void h_shape(Unk09C18FD0_502C *o) {
    s32 n = o->unkD - FIRST;
    ORIG(func_09B68318_game_task)(o);
    if (n >= H_CUT && n < HITS) charge(o, (Hunter *)func_088DCEBC(D_09A4F0C4, o->unk15));
    if (n >= 0 && n < HITS) *(Shape **)&o->unk34 = n <= H_WILD ? axe_shape : n <= H_RISING ? sword_shape : n <= H_SHAKE ? stab_shape : blast_shape;
}

static void h_sounds(Hunter *p);
HOOK("game_sub", func_09C4D750, h_sounds);
static void h_sounds(Hunter *p) {
    if (is_axe(p) && (p->unk324 >= ID(0) || p->unk324 == 1002 || SHEATHES(p))) sounds(p);
    else if (moves_sounds(p)) func_09C56560(p);
    else AS_LONG_SWORD(p, ORIG(func_09C4D750)(p));
}

/* Which hand holds the axe, as in Portable 3rd (0x9E4A884 of we08): it goes to the left one to draw, to sheathe and for the discharge. */
enum { LEFT, RIGHT, BACK };
static s16 h_hand(Hunter *p, s32 part);
HOOK("game_task", func_09A92128_game_task, h_hand);
static s16 h_hand(Hunter *p, s32 part) {
    s32 over = p->unk80.unk10[0].unk2E == 1;

    if (!is_axe(p)) return moves_hand(p, ORIG(func_09A92128_game_task)(p, part));
    switch (p->unk324) {
    case 1002: return over ? BACK : AT(p, 56) ? RIGHT : AT(p, 4) ? LEFT : BACK;
    case 1003: case 1005: return AT(p, 90) ? BACK : AT(p, 32) ? LEFT : RIGHT;
    case ID(0x0C): return over ? BACK : AT(p, 32) ? RIGHT : AT(p, 4) ? LEFT : BACK; /* 30 and 2 in Portable 3rd: here the pose is drawn a frame later */
    case ID(0x16): return AT(p, 34) && !AT(p, 110) ? LEFT : RIGHT;
    case ID(0x17): return LEFT;
    case ID(0x19): return AT(p, 50) ? RIGHT : LEFT;
    }
    return DRAWN(p) ? RIGHT : BACK;
}

/* Where it is in the hand and on the back {place, turn}, also of Portable 3rd. The tables of the game have no row for type 11,
 * so the row of the long sword is ours while the axe is drawn. */
typedef struct Hold { f32 v[6]; } Hold;
static const Hold inLeft = { { -12, -1, 5, -.1571f, -.192f, .0349f } }, inLeftStab = { { -23, 6, 21, -.0087f, -.6632f, -.4712f } },
    inRight = { { 10, -1, 65, 0, 0, 3.1416f } }, onBack = { { -38, -22, -25, 1.6057f, -.0698f, 2.1293f } };
typedef struct Bone4 { f32 m[16]; } Bone4;
#define LEFTS ((Hold *)0x089AD418)
#define RIGHTS ((Hold *)0x089AD520)
#define BACKS ((Hold *)0x089AD628)
static void hold(char *o, void (*show)(char *), s32 village) {
    Hunter *p = (Hunter *)o;
    char *bones = *(char **)(o + 0x190);
    Bone4 *waist = (Bone4 *)(bones + 0x1560), *chest = (Bone4 *)(bones + 0x17B0), kept;
    Hold a = LEFTS[7], b = RIGHTS[7], c = BACKS[7];
    s32 m = p->unk324, back = village || *(s16 *)(o + 0x7F2) == BACK;

    if (((UnkObj_A *)o)->unk1E8 != MOD_AXE_TYPE) { show(o); return; }
    LEFTS[7] = m == ID(0x0C) || m == ID(0x16) || m == ID(0x17) || m == ID(0x19) ? inLeftStab : inLeft;
    RIGHTS[7] = inRight;
    BACKS[7] = onBack;
    if (back) { kept = *chest; *chest = *waist; } /* it hangs on the waist, the long sword on the chest */
    AS_LONG_SWORD(p, show(o));
    if (back) *chest = kept;
    LEFTS[7] = a; RIGHTS[7] = b; BACKS[7] = c;
}

static void h_weapon(char *p);
HOOK("game_task", func_09A932C0_game_task, h_weapon);
static void h_weapon_village(char *p);
HOOK("BOOT.BIN", func_088D3F68, h_weapon_village);
static void h_weapon(char *p) { hold(p, ORIG(func_09A932C0_game_task), 0); }
static void h_weapon_village(char *o) {
    Hunter *p = (Hunter *)o;

    if (is_axe(p)) { /* parts() runs only in quests */
        s32 i = p->unk1E6 & 3;
        shown[i].model = model(p->unk534);
        shown[i].at = poses[shown[i].model->kind][2];
    }
    hold(o, ORIG(func_088D3F68), 1);
}

static void h_gauge(Unk089CBBEC *ui);
HOOK("BOOT.BIN", func_08841100, h_gauge);
static void h_gauge(Unk089CBBEC *ui) {
    u8 *t = &((UnkObj_A *)ui->unk530)->unk1E8, old = *t;
    if (old == MOD_AXE_TYPE || moves_bar((Hunter *)ui->unk530)) *t = 7;
    ORIG(func_08841100)(ui);
    *t = old;
    moves_gauge(ui);
}

/* menus: names and numbers of a weapon type; most take the axe for a long sword, those of the lists and the names know it */
static s32 in_smith;
static u8 h_menu(void *a, u8 kind, u16 id);
HOOK("BOOT.BIN", func_0885CD18, h_menu);
static u8 h_menu(void *a, u8 kind, u16 id) {
    u32 from = (u32)__builtin_return_address(0);
    u8 t = ORIG(func_0885CD18)(a, kind, id);

    if (t != MOD_AXE_TYPE || kind != 5 || in_smith) return t;
    if (from == 0x09AE8B18 || from == 0x0881B3B0) return t; /* the order of the item box, the name of the type */
    /* these five want the number that the attack is multiplied with, for the eye only: the item (two), the status in a quest, in the village (two) */
    return from == 0x0881EF78 || from == 0x0881EFA4 || from == 0x0881B08C || from == 0x09AEB408 || from == 0x09AEBAF0 ? t : 7;
}
/* times 5.4, as the series has it for this weapon (long sword 4.8); Portable 3rd itself shows the bare number for every weapon */
PATCH("BOOT.BIN", times, 0x0893ABBC + 4 * MOD_AXE_TYPE, 4, 540);

/* The panel of a weapon says which phial an axe has, as in Portable 3rd (its texts 0x2E0 to 0x2E5), beside the attack, where a gunlance has its shells. */
extern void func_088232A0(Unk089CBBEC *, u8 *, s16, u16, u8 *);
extern void func_08892148(void *, s16, s16, s8, const char *, ...);
extern void *D_08A631A8;
static void h_element(Unk089CBBEC *ui, u8 *item, s16 x, u16 y, u8 *other);
HOOK("BOOT.BIN", func_088232A0, h_element);
static void h_element(Unk089CBBEC *ui, u8 *item, s16 x, u16 y, u8 *other) {
    static const char *const names[] = { "Power Phial", "Elemental Phial", "Paralysis Phial", "Dragon Phial", "Exhaust Phial", "Poison Phial" };
    u32 n = *(u16 *)(item + 2);

    ORIG(func_088232A0)(ui, item, x, y, other);
    if (item[1] != 5 || n > 0x5DC || !IS_AXE_MODEL(*(const u16 *)(axe_records + 24 * n)) || (n = axe_records[24 * n + 0x13]) > POISON) return;
    func_08892148(D_08A631A8, x + 0x70, y - 0x20, 0, "%s", names[n]);
}

static u8 h_menu2(void *a, s32 item);
HOOK("BOOT.BIN", func_0885CCE8, h_menu2);
static u8 h_menu2(void *a, s32 item) { u8 t = ORIG(func_0885CCE8)(a, item); return t == MOD_AXE_TYPE ? 7 : t; }

/* The shop and the smith: a sixth category behind the five of the game. A category is a text (ids at 0x09B04E28, the sixth was empty) and two weapon
 * types (0x09B078F0); from the fifth on the game takes it for the guns, so ours is shown to it as the first one with other types. */
extern u16 D_09B04E28_lobby_task[];
extern s8 D_09B078F0_lobby_task[];
PATCH("lobby_task", category, 0x09B04E28 + 10, 2, 0xFFF1); /* "Switch Axe", h_text and h_lobby_text in axe_tables.c */
PATCH("BOOT.BIN", type_name, 0x089AC8AC + 2 * MOD_AXE_TYPE, 2, 0xFFF1);
PATCH("lobby_task", box_order, 0x09B0B0F8 + 4 * MOD_AXE_TYPE, 4, 0x0B000000); /* behind the gunlances */

static void h_tabs(Unk09B23698 *o);
HOOK("lobby_task", func_09A80A48_lobby_task, h_tabs);
static void h_tabs(Unk09B23698 *o) {
    if (o->unkC == D_09B04E28_lobby_task) o->unk27 = 6;
    ORIG(func_09A80A48_lobby_task)(o);
}

static void category(Unk09B23698 *o, void (*fill)(Unk09B23698 *)) {
    s8 *t = D_09B078F0_lobby_task, a = t[0], b = t[1], n = o->unk26;
    if (n == 5 && o->unk25 == 0) { o->unk26 = 0; t[0] = t[1] = MOD_AXE_TYPE; }
    fill(o);
    o->unk26 = n; t[0] = a; t[1] = b;
}
static void h_shop(Unk09B23698 *o);
HOOK("lobby_task", func_09AA03E0_lobby_task, h_shop);
static void h_shop(Unk09B23698 *o) { category(o, ORIG(func_09AA03E0_lobby_task)); }

static void h_smith(Unk09B23698 *o);
HOOK("lobby_task", func_09AA2558_lobby_task, h_smith);
static void h_smith(Unk09B23698 *o) { in_smith = 1; category(o, ORIG(func_09AA2558_lobby_task)); in_smith = 0; }

static s32 in_shop; /* the hunter in the window that tries a weapon on */
static u8 h_type(void *a, s32 model);
HOOK("BOOT.BIN", func_0885CCD0, h_type);
static u8 h_type(void *a, s32 model) { u8 t = ORIG(func_0885CCD0)(a, model); return in_shop && t == MOD_AXE_TYPE ? 7 : t; }

static void h_preview(void *a);
HOOK("lobby_task", func_09A85510_lobby_task, h_preview);
static void h_preview(void *a) { in_shop = 1; ORIG(func_09A85510_lobby_task)(a); in_shop = 0; }

/* row 11 of tables that have one: how the hunter draws, sheathes and holds it, the same as the long sword */
PATCH("BOOT.BIN", hold, 0x089314FC + 22, 2, 0x0100);
PATCH("game_task", stop, 0x09BB7700 + 11, 1, 4);
PATCH("game_task", draw_end, 0x09BB7710 + 22, 2, 0x0602);
PATCH("game_task", sheathe_end, 0x09BB7728 + 22, 2, 0x0800);
PATCH("game_task", sheathe_run, 0x09BB7740 + 66, 4, 0x000003ED);
PATCH("game_task", sheathe_run_end, 0x09BB7740 + 70, 2, 4);
PATCH("game_task", colour, 0x09BB74F0 + 22, 2, 0x64);
