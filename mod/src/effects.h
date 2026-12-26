#ifndef EFFECTS_H
#define EFFECTS_H
/* Effects of Portable 3rd, mod/src/effects.c. All of it is empty without MOD_AXE_EFFECTS. */
typedef struct Effect Effect;
enum { FOLLOWS, AT_START, AT_SPAWN }; /* a particle stays on the bone; keeps the place the bone had when the effect began, or the particle itself */
/* An effect of the set, on a bone. place: from the bone; turn: degrees; color: 0xAABBGGRR for all of it, 0: its own; end: ticks until it
 * ends (0: by itself, -1: when effect_stop() is called), fade: ticks it takes to fade then. */
Effect *effect_start(Hunter *p, s32 number, s32 bone, s32 how, const f32 *place, const f32 *turn, u32 color, s32 end, s32 fade);
void effect_stop(Hunter *p, s32 fade);
void effects_tick(Hunter *p);  /* every frame, for each hunter */
void axe_effects(Hunter *p);   /* mod/src/axe_effects.c: starts those of the axe */
#endif
