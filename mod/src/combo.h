#ifndef COMBO_H
#define COMBO_H
/* Weapons whose moves are tables, as Portable 3rd has them: what an action shows, when it hits, what may follow. */
#include "moves.h"

enum { TRI = 1, CIR = 2, BOTH = 4, KEY_R = 8, ANY = 7, LEFT = 0x10, AHEAD = 0x20, HOLD_R = 0x40 }; /* buttons; and: with the stick to
    the left, far ahead, with R held */
enum { NEVER = 0xFF };

/* An action: a short motion before (0: none) until it ends or until the frame `cut`, then the main one from a frame on; the list of
 * what may follow. rest: how long the stamina waits before it comes back. */
typedef struct Act { s16 before; u8 blend, cut; s16 main; s8 blend2; u8 from, list, rest; } Act; /* blend2 < 0: the hunter stays in place while it blends */
/* an attack at a frame of the main motion, or of the one before (action | EARLY) */
typedef struct Blow { u8 action, frame, row; } Blow;
enum { EARLY = 0x80 };
/* What may follow: the first line that fits counts. The button must come between `from - early` and `to`, the action starts at
 * `from`. mode: bits of which the weapon must have one, 0: always. */
typedef struct Link { u8 list, key, mode, action, from, to, early; } Link;
/* from when the hunter can roll out of a list, and dash if the weapon can (0: not); a cross so many frames before counts, too */
typedef struct Exit { u8 roll, dash, early, to; } Exit;
enum { SOUND, SWING, SLIDE, STEP, SHOUT };                                       /* SWING: one of two, id: chances n << 4 | m */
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
} Combo;

void combo_step(const Combo *c, Hunter *p);                  /* the action that runs, every frame */
s32 combo_follow(const Combo *c, Hunter *p, s32 list);       /* what a button starts now, by a list; 1: something */
s32 combo_stance(const Combo *c, Hunter *p, s32 list);       /* standing or running: what a button starts; 1: something */
s32 combo_sounds(const Combo *c, Hunter *p);
void combo_start(const Combo *c, Hunter *p, s32 n);
s32 combo_side(Hunter *p);                                   /* the stick points to the left 1, to the right 2 of the hunter, or 0 */
#endif
