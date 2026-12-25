/* The Switch Axe: weapon type 11. The game asks for the type of a weapon in many places; the hooks at the end of this file
 * answer for type 11, and everything the hunter does with the drawn weapon is decided here.
 *
 * Axe mode: triangle overhead chop (with the stick: forward chop), circle side slash and then the wild swing, both together
 * rising slash. R changes to the sword, or fills the gauge if it is too low. Sword mode: triangle and circle slashes, both
 * together the elemental discharge, R changes back. The gauge fills slowly in axe mode; every slash of the sword costs some. */
#include "unk_objects.h"
#include "unk_game.h"
#include "unk_nodes.h"
#include "unk_files.h"
#include "unk_player.h"
#include "unk_ui.h"
#include "mod_axe.h"
#include "hook.h"

typedef int s32; typedef unsigned int u32; typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef float f32;
typedef Unk09A652A0 Hunter;

extern Unk089CC438 *D_089CC438;
extern Unk09A4F0C4 *D_09A4F0C4;
extern Unk09A4F0D0 *D_09A4F0D0;
extern Unk09C18FD0 *D_09C18FD0_game_task;
extern void *D_08A62D8C;
extern UnkObj_A *func_088DCEBC(Unk09A4F0C4 *, s32);
extern void func_088D5C74(void *, s32, s32, s32);         /* start a motion: id, blend, frame */
extern u8 func_08864408(f32, void *, s32);                /* the motion is at this frame or later */
extern u8 func_08864348(f32, void *, s32);                /* the motion passes this frame now */
extern void func_09A677F8_game_task(void *, s32, s32, s32);
extern void func_09A6F4C0_game_task(void *, s32, s16, s16);
extern void func_08865CEC(void *, s16);
extern void func_09B62E48_game_task(void *, void *, s32, s32); /* an attack: row of the table, see func_09B674C0 */
extern void func_09C5F6E0(void *, s32, s32, s32);         /* the trail of the blade */
extern s32 func_09A8B000_game_task(void *);               /* roll out of an attack */
extern void func_09A8BB90_game_task(void *);
extern s32 func_09A8AF58_game_task(void *);
extern s32 func_09BAD868_game_task(void *);               /* buttons: 1 triangle, 10 circle, 3 both, 4 R */
extern s32 func_09BAE130_game_task(void *);               /* the blade bounces off */
extern void func_09BADFF8_game_task(void *, s32, s32, s32, s32); /* start an action, turning with the stick */
extern void func_09C56560(void *);
extern void func_09C55950(void *, s32, s32, s32);         /* a sound at a frame of the motion */
extern s32 func_0888553C(void *, s32, s32, s32, s32);

extern void func_09A8ADB8_game_task(UnkObj_A *);
extern void func_09AA8750_game_task(Hunter *, s32);
extern void func_09AA83D8_game_task(Hunter *, s32);
extern void func_09AA5170_game_task(Hunter *, s32, s32);
extern void func_09BADF28_game_task(Hunter *);
extern void func_09BADF78_game_task(Hunter *);
extern void func_09A68EC8_game_task(Hunter *);
extern void func_09A932C0_game_task(char *);
extern void func_09B674C0_game_task(void *, UnkObj_A *, s32, void *);
extern void func_09C4D750(Hunter *);
extern void func_088D3F68(char *);
extern void func_08841100(Unk089CBBEC *);
extern u8 func_0885CD18(void *, u8, u16);
extern u8 func_0885CCE8(void *, s32);
extern void func_0886477C(char **, char *, char *, s32);
extern void func_09AA03E0_lobby_task(void *);
extern void func_09A85510_lobby_task(void *);
extern u8 func_0885CCD0(void *, s32);

typedef struct Axe { u8 ready, sword, shown, held; } Axe;
#define AXE(p) ((Axe *)((char *)(p) + 0x7C4)) /* unused by the game, behind MOD_LABEL of mod.h */
#define GAUGE(p) ((p)->unk1140)               /* the spirit gauge of the long sword, 0 to 100 */
#define NEEDED 30                             /* the gauge must have this much for the sword */
#define ID(n) (0x578 + (n))                   /* motion n of the attacks */
#define DRAWN(p) (((p)->unk410 & 8) != 0)
#define PLAYING(p) ((p)->unk80.unk10[0].unk2C & 1)
#define AT(p, f) func_08864408(f, &(p)->unk80, 0)
#define PASSES(p, f) func_08864348(f, &(p)->unk80, 0)
#define FRAME(p) ((p)->unk80.unk10[0].unk0)
#define ACTION(p, group, n, flags) ((*(void (***)(void *, s32, s32, s32))(p))[0x6C / 4])(p, group, n, flags)

enum { DRAW, CHOP, SLASH, BOUNCE, RISE, FORWARD, WILD, DRAW_SLASH, RISE_CHOP, FORWARD_CHOP, CHOP_SLASH, WILD_CHOP, WILD_END, TO_SWORD, RELOAD,
       CUT, DOUBLE_CUT, RISING_CUT, LEFT_CUT, DOUBLE, CUT_DOUBLE, RISING, CUT_RISING, DOUBLE_RISING, LEFT_RISING, LEFT, TO_AXE, RISING_SLASH,
       DISCHARGE, BLAST, ACTIONS, NO = 0xFF };

/* the attacks: rows like those of D_09BFBEF8. First and last frame, power, 1 cut or 2 impact; the rest is that of the long sword */
#define FIRST 0x70 /* number of our first row; the game has 0x6E */
typedef struct Row { u8 from, length, power, kind, a[8]; u8 b[2]; u8 c[10]; } Row;
enum { H_CHOP, H_SLASH, H_RISE, H_FORWARD, H_WILD1, H_WILD2, H_CUT, H_DOUBLE1, H_DOUBLE2, H_RISING, H_LEFT1, H_LEFT2, H_DISCHARGE, H_TICK, H_BLAST, HITS };
#define HIT(from, to, power) { from, (to) - (from), power, 1, { 0, 0, 0, 0, 0x28, 2, 0, 0 }, { 0, 0 }, { 0, 1, 1, 0x1C, 0, 0, 0, 2, 6, 0 } }
static Row rows[HITS] = {
    [H_CHOP] = HIT(50, 62, 40),     [H_SLASH] = HIT(34, 48, 33),    [H_RISE] = HIT(24, 36, 33),     [H_FORWARD] = HIT(22, 34, 24),
    [H_WILD1] = HIT(18, 34, 22),    [H_WILD2] = HIT(62, 76, 22),
    [H_CUT] = HIT(34, 46, 35),      [H_DOUBLE1] = HIT(44, 56, 28),  [H_DOUBLE2] = HIT(58, 70, 33),  [H_RISING] = HIT(18, 32, 28),
    [H_LEFT1] = HIT(68, 80, 30),    [H_LEFT2] = HIT(108, 120, 25),
    [H_DISCHARGE] = HIT(6, 14, 28), [H_TICK] = HIT(0, 8, 10),       [H_BLAST] = HIT(4, 14, 80),
};
static void *row_table[2] = { rows, 0 };

/* what an action does: a short motion before (0: none), then the main one from a frame on; its attacks; from which frame a button
 * counts, when the next action starts, and which one: triangle, circle, both, R */
typedef struct Move { u8 before, motion, from, blend, hit[2], open, go, next[4], cost, trail; } Move;
#define NONE { NO, NO, NO, NO }
static const Move moves[ACTIONS] = {
    [DRAW]         = { 0x0D, 0x01, 50, 4, { H_CHOP, NO },        16, 86,  { RISE, CHOP_SLASH, RISE, TO_SWORD }, 0, 54 },
    [CHOP]         = { 0,    0x01, 0,  4, { H_CHOP, NO },        16, 86,  { RISE, CHOP_SLASH, RISE, TO_SWORD }, 0, 44 },
    [SLASH]        = { 0,    0x02, 0,  4, { H_SLASH, NO },       8, 62,  { CHOP, WILD, RISE, TO_SWORD }, 0, 32 },
    [RISE]         = { 0,    0x03, 0,  6, { H_RISE, NO },        8, 74,  { RISE_CHOP, SLASH, RISE_CHOP, TO_SWORD }, 0, 20 },
    [FORWARD]      = { 0,    0x04, 0,  4, { H_FORWARD, NO },     8, 52,  { FORWARD_CHOP, SLASH, RISE, TO_SWORD }, 0, 18 },
    [WILD]         = { 0,    0x05, 0,  4, { H_WILD1, H_WILD2 },  10, 80,  { WILD_CHOP, WILD, RISE, TO_SWORD }, 0, 16 },
    [DRAW_SLASH]   = { 0x0C, 0x02, 38, 2, { H_SLASH, NO },       8, 62,  { CHOP, WILD, RISE, TO_SWORD }, 0, 40 },
    [RISE_CHOP]    = { 0x0B, 0x01, 52, 2, { H_CHOP, NO },        16, 86,  { RISE, CHOP_SLASH, RISE, TO_SWORD }, 0, 54 },
    [FORWARD_CHOP] = { 0x09, 0x01, 50, 4, { H_CHOP, NO },        16, 86,  { RISE, CHOP_SLASH, RISE, TO_SWORD }, 0, 54 },
    [CHOP_SLASH]   = { 0x0A, 0x02, 36, 2, { H_SLASH, NO },       8, 62,  { CHOP, WILD, RISE, TO_SWORD }, 0, 38 },
    [WILD_CHOP]    = { 0x23, 0x01, 48, 2, { H_CHOP, NO },        16, 86,  { RISE, CHOP_SLASH, RISE, TO_SWORD }, 0, 50 },
    [WILD_END]     = { 0,    0x06, 0,  2, { NO, NO },            0,  30,  NONE, 0, 0 },
    [BOUNCE]       = { 0,    0x07, 0,  2, { NO, NO },            0,  40,  NONE, 0, 0 },
    [TO_SWORD]     = { 0,    0x28, 0,  6, { NO, NO },            8, 76,  { CUT, DOUBLE, DISCHARGE, NO }, 0, 0 },
    [RELOAD]       = { 0x0E, 0x29, 38, 2, { NO, NO },       14, 84,  { CHOP, SLASH, RISE, TO_SWORD }, 0, 0 },
    [CUT]          = { 0,    0x14, 0,  4, { H_CUT, NO },         8, 60,  { CUT_RISING, CUT_DOUBLE, DISCHARGE, TO_AXE }, 8, 26 },
    [DOUBLE_CUT]   = { 0x1E, 0x14, 36, 2, { H_CUT, NO },         8, 60,  { CUT_RISING, CUT_DOUBLE, DISCHARGE, TO_AXE }, 8, 36 },
    [RISING_CUT]   = { 0x20, 0x14, 36, 2, { H_CUT, NO },         8, 60,  { CUT_RISING, CUT_DOUBLE, DISCHARGE, TO_AXE }, 8, 36 },
    [LEFT_CUT]     = { 0x2A, 0x14, 36, 2, { H_CUT, NO },         8, 60,  { CUT_RISING, CUT_DOUBLE, DISCHARGE, TO_AXE }, 8, 36 },
    [DOUBLE]       = { 0,    0x15, 0,  4, { H_DOUBLE1, H_DOUBLE2 }, 8, 74, { DOUBLE_CUT, DOUBLE_RISING, DISCHARGE, TO_AXE }, 12, 40 },
    [CUT_DOUBLE]   = { 0x1A, 0x15, 42, 2, { H_DOUBLE1, H_DOUBLE2 }, 8, 74, { DOUBLE_CUT, DOUBLE_RISING, DISCHARGE, TO_AXE }, 12, 44 },
    [RISING]       = { 0,    0x1D, 0,  4, { H_RISING, NO },      8, 54,  { LEFT, RISING_CUT, DISCHARGE, RISING_SLASH }, 8, 14 },
    [CUT_RISING]   = { 0x1B, 0x1D, 16, 2, { H_RISING, NO },      8, 54,  { LEFT, RISING_CUT, DISCHARGE, RISING_SLASH }, 8, 18 },
    [DOUBLE_RISING] = { 0x1F, 0x1D, 16, 2, { H_RISING, NO },     8, 54,  { LEFT, RISING_CUT, DISCHARGE, RISING_SLASH }, 8, 18 },
    [LEFT_RISING]  = { 0x21, 0x1D, 16, 2, { H_RISING, NO },      8, 54,  { LEFT, RISING_CUT, DISCHARGE, RISING_SLASH }, 8, 18 },
    [LEFT]         = { 0x22, 0x16, 20, 2, { H_LEFT1, H_LEFT2 },  28, 98,  { LEFT_CUT, LEFT_RISING, DISCHARGE, TO_AXE }, 12, 62 },
    [TO_AXE]       = { 0,    0x29, 0,  6, { NO, NO },            8, 90,  { CHOP, SLASH, RISE, NO }, 0, 0 },
    [RISING_SLASH] = { 0x2B, 0x02, 36, 2, { H_SLASH, NO },       8, 62,  { CHOP, WILD, RISE, TO_SWORD }, 0, 38 },
    [DISCHARGE]    = { 0,    0x17, 0,  4, { H_DISCHARGE, NO },   0,  130, NONE, 10, 4 },
    [BLAST]        = { 0,    0x19, 0,  2, { H_BLAST, NO },       0,  186, NONE, 0, 4 },
};

/* also inside of AS_LONG_SWORD, where the type is 7 for a moment */
static s32 is_axe(void *q) { UnkObj_A *p = q; return p->unk1E9 == 0 && (p->unk1E8 == MOD_AXE_TYPE || (p->unk1E8 == 7 && ((Hunter *)q)->unk534 == MOD_AXE_MODEL)); }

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
    func_09A8BB90_game_task(p);
    func_09BADFF8_game_task(p, 1, n, 4, 1);
}

/* the action that a button means now, or NO */
static s32 allowed(Hunter *p, s32 n) {
    if (n == NO) return NO;
    if (n == TO_SWORD && GAUGE(p) < NEEDED) return RELOAD;
    if (moves[n].cost && GAUGE(p) <= 0) return TO_AXE;
    return n;
}

/* The button pressed now, as func_09BAD868 says it. The game loses those of the short stop when a blow lands: a button that is
 * down now and was not in the last frame of the move counts, too. */
static s32 button(Hunter *p) {
    s32 k = func_09BAD868_game_task(p) & 0xFF, held = *(u32 *)&p->unk480 >> 12 & 3, fresh = held & ~AXE(p)->held;

    AXE(p)->held = held;
    if (k != 0 || fresh == 0) return k;
    return held == 3 ? 3 : fresh == 1 ? 1 : 10;
}

static s32 pick(Hunter *p, const Move *m, s32 k) {
    switch (k) {
    case 1: return allowed(p, m->next[0]);
    case 10: return allowed(p, m->next[1]);
    case 3: return allowed(p, m->next[2]);
    case 4: return allowed(p, m->next[3]);
    }
    return NO;
}

static void begin(Hunter *p, const Move *m, s32 n) {
    s32 i;

    func_088D5C74(p, ID(m->motion), m->blend, m->from);
    func_08865CEC(p, 0);
    p->unk1D5 = 2;
    p->unk414 = 0;
    for (i = 0; i < 2; i++) if (m->hit[i] != NO) func_09B62E48_game_task(D_09C18FD0_game_task, p, FIRST + m->hit[i], 0);
    if (m->cost) GAUGE(p) = GAUGE(p) > m->cost ? GAUGE(p) - m->cost : 0;
    switch (n) {
    case TO_SWORD: AXE(p)->sword = 1; break;
    case TO_AXE: case RISING_SLASH: AXE(p)->sword = 0; break;
    case RELOAD: GAUGE(p) = GAUGE(p) < 60 ? 60 : GAUGE(p); break;
    }
}

static void action(Hunter *p) {
    s32 n = p->unk299, next, k = button(p);
    const Move *m = &moves[n];

    if (n >= ACTIONS) { func_09A677F8_game_task(p, 0, 4, 0); return; }
    switch (p->unk1D5) {
    case 0:
        /* nobody presses two buttons in the same frame: a move of one button waits three frames for the other one */
        if ((n == CHOP || n == FORWARD || n == SLASH || n == CUT || n == DOUBLE) && p->unk1D6 < 3) {
            p->unk1D6++;
            if ((*(u32 *)&p->unk480 & 0x3000) == 0x3000) start(p, allowed(p, AXE(p)->sword ? DISCHARGE : RISE));
            return;
        }
        p->unk1D6 = 0;
        p->unk614 |= 0x800;
        p->unk410 |= 8;
        p->unk468 = 0x28;
        p->unk1D7 = NO;
        func_09A6F4C0_game_task(p, 0, 1, 0);
        if (m->before == 0) { begin(p, m, n); return; }
        p->unk1D5 = 1;
        func_088D5C74(p, ID(m->before), n == DRAW || n == DRAW_SLASH ? 4 : 2, 0);
        func_08865CEC(p, 0);
        return;
    case 1:
        if ((next = pick(p, m, k)) != NO) p->unk1D7 = next;
        if (!PLAYING(p)) begin(p, m, n);
        return;
    }
    if (n < DISCHARGE && func_09BAE130_game_task(p) == 1) return;
    if (m->trail && PASSES(p, m->trail)) func_09C5F6E0(p, m->motion == 0x02 ? 0x11 : 9, 5, 0);
    if (n == DISCHARGE) {
        /* the blade stays in the monster while triangle is pressed again and again, and the gauge lasts */
        if (FRAME(p) >= 20 && D_089CC438->unk1C % 6 == 0) {
            func_09B62E48_game_task(D_09C18FD0_game_task, p, FIRST + H_TICK, 0);
            GAUGE(p) = GAUGE(p) > 3 ? GAUGE(p) - 3 : 0;
        }
        if (k == 1) p->unk414 = 20;
        else if (p->unk414 > 0) p->unk414--;
        if (!PLAYING(p) || (AT(p, 74) && (p->unk414 == 0 || GAUGE(p) == 0))) start(p, BLAST);
        return;
    }
    if (n == BLAST && PASSES(p, 60)) { AXE(p)->sword = 0; GAUGE(p) = 0; }
    if (!PLAYING(p)) {
        if (n == WILD) ACTION(p, 1, WILD_END, 4);
        else func_09A677F8_game_task(p, 0, 4, 0);
        return;
    }
    if (AT(p, m->open) && (next = pick(p, m, k)) != NO) p->unk1D7 = next; /* the last button counts */
    if (AT(p, m->go)) {
        next = p->unk1D7;
        if (next != NO) start(p, next);
        else func_09A8B000_game_task(p);
    }
}

/* standing or running with the drawn weapon */
static void drawn(Hunter *p, s32 a) {
    s32 n = NO, sword = AXE(p)->sword;

    if (func_09A8AF58_game_task(p) == 0) return;
    switch (func_09BAD868_game_task(p) & 0xFF) {
    case 1: n = sword ? CUT : *(u32 *)&p->unk480 & 0xF00000 ? FORWARD : CHOP; break;
    case 10: n = sword ? DOUBLE : SLASH; break;
    case 3: n = sword ? DISCHARGE : RISE; break;
    case 4: n = sword ? TO_AXE : TO_SWORD; break;
    default:
        if ((p->unk484 & 0x4000) && p->unk55A >= 75) ACTION(p, 0, 0x1C, 4);
        return;
    }
    p->unk111C &= ~0x800;
    start(p, allowed(p, n));
}

/* Where the two blades of the model are. The numbers are those of Portable 3rd (its game_task, func_09D0D3C8): the parts follow the
 * frames of the motion, not a clock. half: turn of the sword blade, 1 is 180 degrees; tilt: of the axe blade, in degrees;
 * z: place on the shaft (the hand is at 0, both start at 133). */
typedef struct Parts { f32 half, x, z, size, tilt, axeX, axeZ; } Parts;
typedef struct Key { f32 time, v[4]; } Key;
#define END 9999
static const Parts asAxe = { 0, 0, 133, 1, 0, 0, 133 }, asSword = { 1, 0, 113, .9f, 0, 8, 0 };
static Parts shown[4];
/* turn, x, z */
static const Key swordOut[] = { { 14, { 0, 0, 133 } }, { 22, { 0, 12, 133 } }, { 46, { 0, 12, 133 } }, { 56, { .25f, 4.5f, 133 } }, { 58, { .5f, 3, 133 } },
    { 60, { .75f, 1.5f, 133 } }, { 62, { 1, 0, 137 } }, { 68, { 1, 0, 100 } }, { 74, { 1, 0, 113 } }, { END } };
static const Key swordIn[] = { { 16, { 1, 0, 113 } }, { 20, { 1, 0, 133 } }, { 26, { 1, 0, 128 } }, { 66, { 1, 0, 133 } }, { 72, { .72f, 0, 133 } },
    { 76, { .43f, 0, 133 } }, { 88, { 0, 0, 133 } }, { END } };
static const Key swordInFast[] = { { 18, { 1, 0, 113 } }, { 24, { .53f, 0, 133 } }, { 32, { 0, 0, 133 } }, { END } };
/* size, tilt, x, z */
static const Key axeBack[] = { { 14, { 1, 0, 0, 133 } }, { 22, { 1, 0, -7, 114 } }, { 38, { .9f, 0, 8, 0 } }, { 46, { .9f, -27, 8, 0 } }, { 62, { .9f, -27, 8, 0 } },
    { 68, { .9f, 0, 8, 4 } }, { 74, { .9f, 0, 8, 0 } }, { END } };
static const Key axeOut[] = { { 16, { .9f, 0, 8, 0 } }, { 20, { .9f, -31, 2, 5 } }, { 26, { .9f, -31, 8, 0 } }, { 66, { .9f, -31, 8, 0 } }, { 72, { .9f, 0, 8, 0 } },
    { 88, { 1, 0, 0, 133 } }, { END } };
static const Key axeOutFast[] = { { 10, { .9f, 0, 8, 0 } }, { 18, { .9f, -30, 8, 0 } }, { 24, { .93f, 0, 6, 15 } }, { 38, { 1, 0, 0, 133 } }, { END } };

static void curve(const Key *k, f32 t, f32 *out, s32 n) {
    f32 u = 0;
    s32 i;

    while (k[1].time < END && t >= k[1].time) k++;
    if (k[1].time < END && t > k[0].time) u = (t - k[0].time) / (k[1].time - k[0].time);
    for (i = 0; i < n; i++) out[i] = u == 0 ? k[0].v[i] : k[0].v[i] + (k[1].v[i] - k[0].v[i]) * u;
}

static void parts(Hunter *p) {
    Parts to = AXE(p)->sword ? asSword : asAxe;
    f32 *a = (f32 *)&shown[p->unk1E6 & 3], *b = (f32 *)&to, t = FRAME(p);
    const Key *sword = 0, *axe = 0;
    s32 i;

    if (DRAWN(p)) switch (p->unk324 - 0x578) {
    case 0x28: if (p->unk299 == TO_SWORD) { sword = swordOut; axe = axeBack; } break;
    case 0x29: if (p->unk299 == TO_AXE) { sword = swordIn; axe = axeOut; } break; /* not RELOAD */
    case 0x2B: sword = swordInFast; axe = axeOutFast; break;
    }
    if (sword) { curve(sword, t, a, 3); curve(axe, t, a + 3, 4); }
    else for (i = 0; i < 7; i++) a[i] += (b[i] - a[i]) * (AXE(p)->shown ? .4f : 1); /* a move that was cut short, or the end of the discharge */
}

/* every frame */
static void tick(Hunter *p) {
    Axe *a = AXE(p);

    if (!a->ready) { a->ready = 1; a->sword = 0; GAUGE(p) = 100; }
    if (!DRAWN(p)) a->sword = 0; /* the hunter always draws the axe */
    if (!a->sword && GAUGE(p) < 100 && D_089CC438->unk1C % 10 == 0) GAUGE(p)++;
    parts(p);
    stance(p, a->sword);
}

static void sounds(Hunter *p) {
    s32 n = p->unk324 - 0x578, i, k;

    func_09C56560(p);
    if (n < 0 || n >= 0x30) return;
    if (n == 0x28 || n == 0x29) { func_09C55950(p, 14, 8, 0); func_09C55950(p, 34, 6, 0); func_09C55950(p, 48, 3, 0); return; }
    for (i = 0; i < ACTIONS; i++) if (moves[i].motion == n && moves[i].before == 0) break;
    if (i == ACTIONS) return;
    for (k = 0; k < 2; k++) if (moves[i].hit[k] != NO) {
        s32 f = rows[moves[i].hit[k]].from & ~1;
        if (k == 0) func_09C55950(p, f + 2, func_0888553C(D_08A62D8C, 0x23, 4, 0x24, 2), 0);
        func_09C55950(p, f, n == 0x16 || n == 0x14 || n == 0x15 ? 5 : 4, 0);
        if (n == 1) func_09C55950(p, f + 12, 7, 0);
    }
}

/* The model has three parts: bone 1 is the shaft in the hand, 2 the axe blade, 3 the sword blade. The axe blade slides back to
 * the hand; the sword blade lies folded with its point to the hand, and turns around while it slides forward. The matrices are
 * those that the graphics chip gets: 4 rows of 4, which contain the scale of the model (x, y, z at 0x10 of its header). */
#define MARK 0x41584521
#define PIVOT 133 /* the blades turn around this place of the shaft (z), and lie there in the file */
static f32 root(f32 x) { f32 y; asm("sqrt.s %0, %1" : "=f"(y) : "f"(x)); return y; }

/* s, c: sine and cosine of the turn in the plane of the blade; size: of its width and length */
static void place(char *bones, s32 bone, f32 *scale, f32 s, f32 c, f32 size, f32 x, f32 z) {
    f32 *m = (f32 *)(bones + 0x250 + 0x50), *o = (f32 *)(bones + bone * 0x250 + 0x50);
    s32 i;

    for (i = 0; i < 16; i++) o[i] = m[i];
    for (i = 0; i < 3; i++) {
        f32 ax = m[i] / scale[0], az = m[8 + i] / scale[2], bx = (c * ax - s * az) * size, bz = (s * ax + c * az) * size;
        o[i] = bx * scale[0];
        o[8 + i] = bz * scale[2];
        o[12 + i] = m[12 + i] + z * az + x * ax - PIVOT * bz;
    }
}

/* the sine of 0 to 180 degrees (0 to 1), close enough for a blade */
static f32 sine(f32 half) { f32 q = half * (1 - half); return 16 * q / (5 - 4 * q); }

static void draw(char **part, char *mdl, char *ctx, s32 mesh);
HOOK("BOOT.BIN", func_0886477C, draw);
static void draw(char **part, char *mdl, char *ctx, s32 mesh) {
    if (*(u32 *)(part[0] + 0x3C) == MARK) {
        char *bones = *(char **)(mdl + 0x110);
        const Parts *k = &asAxe;
        f32 s, c;
        s32 i;

        for (i = 0; i < 4; i++) {
            UnkObj_A *p = func_088DCEBC(D_09A4F0C4, i);
            if (p != 0 && (char *)part == (char *)p + 0xF60 && is_axe(p)) k = &shown[i];
        }
        s = k->tilt * .0174533f;
        place(bones, 2, (f32 *)(part[0] + 0x10), s, root(1 - s * s), k->size, k->axeX, k->axeZ);
        s = sine(k->half);
        c = root(s < 1 ? 1 - s * s : 0);
        place(bones, 3, (f32 *)(part[0] + 0x10), -s, k->half > .5f ? -c : c, 1, k->x, k->z);
    }
    ORIG(func_0886477C)(part, mdl, ctx, mesh);
}

/* ---- where the game asks for the type ---- */

#define AS_LONG_SWORD(p, call) do { u8 *t = &((UnkObj_A *)(p))->unk1E8, old = *t; if (old == MOD_AXE_TYPE) *t = 7; call; if (old == MOD_AXE_TYPE) *t = old; } while (0)

static void h_action(UnkObj_A *p);
HOOK("game_task", func_09A8ADB8_game_task, h_action);
static void h_action(UnkObj_A *p) {
    if (is_axe(p) && p->unk299 != 0x63) action((Hunter *)p);
    else ORIG(func_09A8ADB8_game_task)(p);
}

static void h_drawn(Hunter *p, s32 a);
HOOK("game_task", func_09AA8750_game_task, h_drawn);
static void h_drawn(Hunter *p, s32 a) {
    if (is_axe(p)) drawn(p, a);
    else ORIG(func_09AA8750_game_task)(p, a);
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
    if (p->unk534 != MOD_AXE_MODEL) { ORIG(func_09BADF28_game_task)(p); return; }
    p->unk111C |= 0x800;
    func_09A8BB90_game_task(p);
    ACTION(p, 1, DRAW, 4);
}

static void h_draw_special(Hunter *p);
HOOK("game_task", func_09BADF78_game_task, h_draw_special);
static void h_draw_special(Hunter *p) {
    if (p->unk534 != MOD_AXE_MODEL) { ORIG(func_09BADF78_game_task)(p); return; }
    func_09A8BB90_game_task(p);
    ACTION(p, 1, allowed(p, TO_SWORD), 4);
}

static void h_timers(Hunter *p);
HOOK("game_task", func_09A68EC8_game_task, h_timers);
static void h_timers(Hunter *p) {
    ORIG(func_09A68EC8_game_task)(p);
    if (is_axe(p)) tick(p);
}

static void h_attack(void *o, UnkObj_A *p, s32 row, void *table);
HOOK("game_task", func_09B674C0_game_task, h_attack);
static void h_attack(void *o, UnkObj_A *p, s32 row, void *table) {
    if (row >= FIRST && row < FIRST + HITS && is_axe(p)) { row -= FIRST; table = row_table; }
    ORIG(func_09B674C0_game_task)(o, p, row, table);
}

/* Where an attack hits: parts {bone, 1 capsule or 0 ball, .., radius, from, to}, ends with bone -1. Those of the game follow the
 * blade closely; the discharge is wider, because the hunter holds the blade up. */
typedef struct Shape { s16 bone, kind; f32 pad[2], radius, from[3], to[3]; } Shape;
static Shape burst[2] = { { 14, 1, { 0, 0 }, 110, { 0, 0, 20 }, { 0, 0, 230 } }, { -1, -1 } };
extern void func_09B68318_game_task(Unk09C18FD0_502C *);
static void h_shape(Unk09C18FD0_502C *o);
HOOK("game_task", func_09B68318_game_task, h_shape);
static void h_shape(Unk09C18FD0_502C *o) {
    ORIG(func_09B68318_game_task)(o);
    if (o->unkD >= FIRST + H_DISCHARGE && o->unkD <= FIRST + H_BLAST) *(Shape **)&o->unk34 = burst;
}

static void h_sounds(Hunter *p);
HOOK("game_sub", func_09C4D750, h_sounds);
static void h_sounds(Hunter *p) {
    if (is_axe(p) && p->unk324 >= 0x578) sounds(p);
    else AS_LONG_SWORD(p, ORIG(func_09C4D750)(p));
}

/* the tables with the place of the weapon in the hand and on the back have no row for type 11 */
static void h_weapon(char *p);
HOOK("game_task", func_09A932C0_game_task, h_weapon);
static void h_weapon(char *p) { AS_LONG_SWORD(p, ORIG(func_09A932C0_game_task)(p)); }

static void h_weapon_village(char *p);
HOOK("BOOT.BIN", func_088D3F68, h_weapon_village);
static void h_weapon_village(char *p) { AS_LONG_SWORD(p, ORIG(func_088D3F68)(p)); }

static void h_gauge(Unk089CBBEC *ui);
HOOK("BOOT.BIN", func_08841100, h_gauge);
static void h_gauge(Unk089CBBEC *ui) { AS_LONG_SWORD(ui->unk530, ORIG(func_08841100)(ui)); }

/* menus: names and numbers of a weapon type; they show the axe among the long swords */
static u8 h_menu(void *a, u8 kind, u16 id);
HOOK("BOOT.BIN", func_0885CD18, h_menu);
static u8 h_menu(void *a, u8 kind, u16 id) { u8 t = ORIG(func_0885CD18)(a, kind, id); return t == MOD_AXE_TYPE && kind == 5 ? 7 : t; }

static u8 h_menu2(void *a, s32 item);
HOOK("BOOT.BIN", func_0885CCE8, h_menu2);
static u8 h_menu2(void *a, s32 item) { u8 t = ORIG(func_0885CCE8)(a, item); return t == MOD_AXE_TYPE ? 7 : t; }

static s32 in_shop;
static u8 h_type(void *a, s32 model);
HOOK("BOOT.BIN", func_0885CCD0, h_type);
static u8 h_type(void *a, s32 model) { u8 t = ORIG(func_0885CCD0)(a, model); return in_shop && t == MOD_AXE_TYPE ? 7 : t; }

static void h_shop(void *a);
HOOK("lobby_task", func_09AA03E0_lobby_task, h_shop);
static void h_shop(void *a) { in_shop = 1; ORIG(func_09AA03E0_lobby_task)(a); in_shop = 0; }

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
PATCH("BOOT.BIN", icon, 0x0893AE68 + 22, 2, 0x0181);
