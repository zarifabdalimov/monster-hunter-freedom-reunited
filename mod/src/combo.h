#ifndef COMBO_H
#define COMBO_H
/* Weapons whose moves are tables, as Portable 3rd has them: what an action shows, when it hits, what may follow. */
#include "moves.h"
#include "more_sounds.h"

enum { TRI = 1, CIR = 2, BOTH = 4, KEY_R = 8, ANY = 7, LEFT = 0x10, AHEAD = 0x20, HOLD_R = 0x40, HELD_R = 0x80, SELECT = 0x100, TILT = 0x200 }; /* buttons; and: with
    the stick to the left, far ahead, to any side (TILT), with R held. HELD_R: R held is enough, without a button */
enum { NEVER = 0xFF };

/* An action: a short motion before (0: none) until it ends or until the frame `cut`, then the main one from a frame on; the list of
 * what may follow. rest: how long the stamina waits before it comes back. at: the first frame of the motion before.
 * blend2 < 0: the hunter stays in place while it blends; blend2 | RUNS: the frames count from the start, not after the change.
 * These may be left out: first: one more motion before `before`, until its end or `cut1`. next: when the main motion is over, or at its
 * frame `when`, the action next - 1 follows. */
enum { RUNS = 0x100 };
typedef struct Act { s16 before; u8 blend, cut; s16 main, blend2; u8 from, list, rest, at; s16 first; u8 blend1, cut1, next, when; } Act;
/* an attack at a frame of the main motion, or of the one before (action | EARLY) */
typedef struct Blow { u8 action, frame, row; } Blow;
enum { EARLY = 0x80 };
/* What may follow: the first line that fits counts. The button must come between `from - early` and `to`, the action starts at
 * `from`. mode: bits of which the weapon must have one, 0: always. turn: how far it turns to the stick at once, in units of 256 (0x40 is
 * a quarter), NO_TURN: it does not turn at all; 0: as the attacks of this game do. */
typedef struct Link { u8 list; u16 key; u8 mode, action, from, to, early, turn; } Link;
enum { NO_TURN = 1 };
/* from when the hunter can roll out of a list, and dash if the weapon can (0: not); a cross so many frames before counts, too */
typedef struct Exit { u8 roll, dash, early, to; } Exit;
enum { SOUND, SWING, SLIDE, STEP, SHOUT, VOICE, MAYBE };                         /* SWING: one of two, id: chances n << 4 | m, of 8; VOICE: number 0x23 + n, n << 4 | chance of 8;
    MAYBE: one sound, id: its chance of 8 */
typedef struct Noise { u8 slot, frame, kind, id; } Noise;

typedef struct Combo {
    s32 base, count;                       /* number of its first action, how many */
    const Act *acts;
    const Blow *blows; s32 blowCount;
    const Link *links; s32 linkCount;
    const Exit *exits;
    const Noise *noises; s32 noiseCount;
    s32 swing[2];                          /* sounds of SWING */
    s32 bounce;                            /* the action when the blade bounces off */
    s32 (*mode)(Hunter *p);
    s32 (*dash)(Hunter *p, s32 side);      /* start a dash: 1 left, 2 right, 0; 0: it cannot, roll */
    /* may be empty: */
    s32 (*hop)(Hunter *p);                 /* what cross does instead of the roll out of an attack */
    s32 (*bounced)(Hunter *p, s32 action); /* instead of bounced(), which also stops the motion for a moment */
    s32 (*over)(Hunter *p, s32 n);         /* the motion ended; 1: something else than standing started */
    u32 firm;                              /* bit n: action n never bounces off */
    s32 maybe;                             /* sound of MAYBE */
} Combo;

void combo_step(const Combo *c, Hunter *p);                  /* the action that runs, every frame */
s32 combo_follow(const Combo *c, Hunter *p, s32 list);       /* what a button starts now, by a list; 1: something */
void combo_begin(Hunter *p);                                 /* an action of the game begins that calls combo_follow() */
s32 combo_stance(const Combo *c, Hunter *p, s32 list);       /* standing or running: what a button starts; 1: something */
s32 combo_sounds(const Combo *c, Hunter *p);
s32 combo_runs(Hunter *p);                                   /* the main motion runs while it changes (RUNS) */
void combo_start(const Combo *c, Hunter *p, s32 n);
void combo_turn(Hunter *p, s32 most);                        /* to the stick, as Link.turn */
s32 combo_side(Hunter *p);                                   /* the stick points to the left 1, to the right 2 of the hunter, or 0 */
#endif
