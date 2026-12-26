/* Runs the moves of the weapons that are tables (combo.h). */
#include "combo.h"
#if MOD_ANY_MOVES

extern s32 func_09A8AF58_game_task(void *);      /* the hunter may start something */
extern void func_09A8BB90_game_task(void *);     /* turn with the stick */
extern s32 func_09A8B550_game_task(void *, s32); /* 1: the blade bounced off, the action of that starts */

extern void func_09C55830(void *, s32, s32);     /* a shout of the hunter at a frame */

/* "the blade hit something": only the next blow clears it. The game's own attacks make theirs at once, ours at a later frame, so without
 * this an attack takes the hit of the one before as its own, starts again and never makes a blow. */
#define HAS_HIT(p) (((u8 *)(p))[0x33D])

typedef struct State { u32 latch; u8 roll, held; } State;
static State states[4];
#define ST(p) (&states[(p)->unk1E6 & 3])

/* A press during the short stop when a blow lands is lost in unk1120: a button that is down now and was not before counts, too. */
static s32 key(Hunter *p) {
    s32 k = *(u32 *)((char *)p + 0x1120), held = *(u32 *)&p->unk480 >> 12 & 3, fresh = held & ~ST(p)->held;
    ST(p)->held = held;
    if (k == 0 && fresh && ((u8 *)p)[0x46A]) k = held == 3 ? 3 : fresh == 1 ? 2 : 1;
    return (k == 1 ? CIR : k == 2 ? TRI : k == 3 ? BOTH : 0) | (p->unk484 & 0x200 ? KEY_R : 0);
}

s32 combo_side(Hunter *p) {
    return (u8)func_09A8B690_game_task(p, 0x800000) == 1 ? 1 : (u8)func_09A8B690_game_task(p, 0x200000) == 1 ? 2 : 0;
}

static s32 fits(const Link *l, s32 k, s32 left, s32 mode) {
    return l->key & k & (ANY | KEY_R) && (!(l->key & LEFT) || left) && (!l->mode || l->mode & mode);
}

void combo_start(const Combo *c, Hunter *p, s32 n) {
    p->unk111C &= ~0x800;
    func_09A8BB90_game_task(p);
    ACTION(p, 1, c->base + n, 4);
}

static void blows(const Combo *c, Hunter *p, s32 id, s32 from, s32 starts) {
    s32 i;
    for (i = 0; i < c->blowCount; i++) {
        const Blow *b = &c->blows[i];
        if (b->action != id || b->frame < from) continue;
        if (starts ? b->frame == from : b->frame > from && PASSES(p, b->frame))
            func_09B62E48_game_task(D_09C18FD0_game_task, p, R_FIRST + b->row, 0);
    }
}

static void main_motion(const Combo *c, Hunter *p, const Act *a, s32 n) {
    p->unk1D5 = 2;
    ST(p)->latch = ST(p)->roll = 0;
    func_088D5C74(p, a->main, a->blend2, a->from);
    func_08865CEC(p, 0);
    blows(c, p, n, a->from, 1);
}

static s32 leave(const Combo *c, Hunter *p, const Exit *e, s32 mode) {
    if (!e->to) return 0;
    if (p->unk484 & 0x4000 && (e->roll || mode)) {
        f32 from = (e->dash && mode ? e->dash : e->roll) - e->early;
        if (AT(p, from) && !AT(p, e->to + 1)) ST(p)->roll = 1;
    }
    if (!ST(p)->roll || (u8)func_09A8AF58_game_task(p) == 0) return 0;
    if (mode && c->dash && e->dash && AT(p, e->dash) && c->dash(p, combo_side(p))) { ST(p)->roll = 0; return 1; }
    if (!e->roll || !AT(p, e->roll)) return 0;
    p->unk484 |= 0x4000;
    ST(p)->roll = 0;
    return func_09A8B000_game_task(p);
}

static s32 follow(const Combo *c, Hunter *p, s32 list) {
    s32 k = key(p), mode = c->mode ? c->mode(p) : 0, i, j = 0, left = combo_side(p) == 1;
    f32 f = p->unk80.unk10[0].unk0;
    for (i = 0; i < c->linkCount; i++) {
        const Link *l = &c->links[i];
        if (l->list != list) continue;
        if (f <= l->to && f >= l->from - l->early && fits(l, k, left, mode)) ST(p)->latch |= 1 << j;
        if (f >= l->from && f <= l->to && ST(p)->latch & 1 << j) { combo_start(c, p, l->action); return 1; }
        j++;
    }
    return leave(c, p, &c->exits[list], mode);
}

void combo_step(const Combo *c, Hunter *p) {
    s32 n = p->unk299 - c->base;
    const Act *a = &c->acts[n];
    if (n < 0 || n >= c->count) { func_09A677F8_game_task(p, 0, 4, 0); return; }
    switch (p->unk1D5) {
    case 0:
        p->unk1D6 = 0; p->unk1D7 = 0; p->unk414 = 0; HAS_HIT(p) = 0;
        p->unk614 |= 0x800;
        p->unk410 |= 8;
        if (a->rest) p->unk468 = a->rest;
        func_09A6F4C0_game_task(p, 0, 1, 0);
        ST(p)->held = 3;
        if (!a->before) { main_motion(c, p, a, n); return; }
        p->unk1D5 = 1;
        func_088D5C74(p, a->before, a->blend, 0);
        func_08865CEC(p, 0);
        blows(c, p, n | EARLY, 0, 1);
        return;
    case 1:
        if (a->cut ? AT(p, a->cut) : !PLAYING(p)) { p->unk1D7 = 0; HAS_HIT(p) = 0; main_motion(c, p, a, n); return; }
        if ((u8)func_09A8B550_game_task(p, c->base + c->bounce) == 1) return;
        blows(c, p, n | EARLY, 0, 0);
        return;
    }
    if (n != c->bounce && (u8)func_09A8B550_game_task(p, c->base + c->bounce) == 1) return;
    if (!PLAYING(p)) { func_09A677F8_game_task(p, 0, 4, 0); return; }
    blows(c, p, n, a->from, 0);
    follow(c, p, a->list);
}

s32 combo_stance(const Combo *c, Hunter *p, s32 list) {
    s32 k = key(p), mode = c->mode ? c->mode(p) : 0, i, left = combo_side(p) == 1;
    for (i = 0; i < c->linkCount; i++)
        if (c->links[i].list == list && fits(&c->links[i], k, left, mode)) { combo_start(c, p, c->links[i].action); return 1; }
    return 0;
}

s32 combo_sounds(const Combo *c, Hunter *p) {
    s32 i, slot = p->unk324 - ID(0), found = 0;
    for (i = 0; i < c->noiseCount; i++) {
        const Noise *s = &c->noises[i];
        if (s->slot != slot) continue;
        found = 1;
        switch (s->kind) {
        case SOUND: func_09C55950(p, s->frame, s->id, 0); break;
        case SWING: if (PASSES(p, s->frame)) func_09C55950(p, s->frame, ANY_OF(c->swing[0], s->id >> 4, c->swing[1], s->id & 15), 0); break;
        case SLIDE: func_09C55E48(p, s->frame, s->id); break;
        case STEP: func_09C55F28(p, s->frame, s->id); break;
        case SHOUT: func_09C55830(p, s->frame, s->id); break;
        }
    }
    return found;
}
#endif
