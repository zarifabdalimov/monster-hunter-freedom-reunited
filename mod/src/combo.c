/* Runs the moves of the weapons that are tables (combo.h). */
#include "combo.h"
#if MOD_ANY_MOVES



/* "the blade hit something": only the next blow clears it. The game's own attacks make theirs at once, ours at a later frame, so without
 * this an attack takes the hit of the one before as its own, starts again and never makes a blow. */
#define HAS_HIT(p) (((u8 *)(p))[0x33D])

typedef struct State { u32 latch; u8 roll, held, runs; } State;
static State states[4];
#define ST(p) (&states[(p)->unk1E6 & 3])

/* A press during the short stop when a blow lands is lost in unk1120: a button that is down now and was not before counts, too. */
static s32 key(Hunter *p) {
    s32 k = *(u32 *)((char *)p + 0x1120), held = *(u32 *)&p->unk480 >> 12 & 3, fresh = held & ~ST(p)->held;
    ST(p)->held = held;
    if (k == 0 && fresh && ((u8 *)p)[0x46A]) k = held == 3 ? 3 : fresh == 1 ? 2 : 1;
    return (k == 1 ? CIR : k == 2 ? TRI : k == 3 ? BOTH : 0) | (p->unk484 & 0x200 ? KEY_R : 0) | (p->unk484 & 1 ? SELECT : 0)
        | (*(u32 *)&p->unk480 & 0x200 ? HELD_R : 0);
}

s32 combo_side(Hunter *p) {
    return (u8)stick_side(p, 0x800000) == 1 ? 1 : (u8)stick_side(p, 0x200000) == 1 ? 2 : 0;
}

/* where the stick points and whether R is held, as bits of a key */
static s32 held(Hunter *p) {
    return (combo_side(p) == 1 ? LEFT : 0) | (*(u32 *)&p->unk480 & 0x200 ? HOLD_R : 0)
        | (p->unk49E >= 0x78 && (u8)stick_ahead(p, 0) == 1 ? AHEAD : 0) | (stick_used(p) > 0 ? TILT : 0);
}

static s32 fits(const Link *l, s32 k, s32 with, s32 mode) {
    return l->key & k & (ANY | KEY_R | HELD_R | SELECT) && !(l->key & (LEFT | AHEAD | HOLD_R | TILT) & ~with) && (!l->mode || l->mode & mode);
}

void combo_start(const Combo *c, Hunter *p, s32 n) {
    p->unk111C &= ~0x800;
    turn_with_stick(p);
    ACTION(p, 1, c->base + n, 4);
}

/* as the attacks of Portable 3rd do: at once, and only so far */
void combo_turn(Hunter *p, s32 most) {
    s32 d;
    if (most <= NO_TURN || (s32)stick_used(p) <= 0) return;
    d = (s16)(p->unk49C + camera_angle(D_089CBBE4) - p->unk1F4);
    most <<= 8;
    p->unk320 = p->unk1F4 = (u16)(p->unk1F4 + (d > most ? most : d < -most ? -most : d));
}

static void blows(const Combo *c, Hunter *p, s32 id, s32 from, s32 starts) {
    s32 i;
    for (i = 0; i < c->blowCount; i++) {
        const Blow *b = &c->blows[i];
        if (b->action != id || b->frame < from) continue;
        if (starts ? b->frame == from : b->frame > from && PASSES(p, b->frame))
            make_attack(D_09C18FD0_game_task, p, R_FIRST + b->row, 0);
    }
}

/* RUNS: this game stops a new motion while it changes from the old one, P3 also has a change during which it runs. An attack starts later by
 * the length of the change (unk334), so it is made here, a frame after the motion took that length. */
static void run_on(const Combo *c, Hunter *p, const Act *a, s32 n) {
    s32 i;
    if (ST(p)->runs == 1) { ST(p)->runs = 2; *(s16 *)((char *)p + 0x334) = 0; blows(c, p, n, a->from, 1); }
    if (!ST(p)->runs || p->unk80.unk10[0].unk2E == 0) { ST(p)->runs = 0; return; }
    for (i = 0; i < 2; i++) p->unk80.unk10[i].unk0 += p->unk80.unk10[i].unk4;
}

s32 combo_runs(Hunter *p) { return ST(p)->runs; }

static void main_motion(const Combo *c, Hunter *p, const Act *a, s32 n) {
    p->unk1D5 = 2;
    ST(p)->latch = ST(p)->roll = 0;
    ST(p)->runs = a->blend2 >= RUNS;
    play_motion(p, a->main, ST(p)->runs ? a->blend2 - RUNS : a->blend2, a->from);
    set_turn(p, 0);
    if (!ST(p)->runs) blows(c, p, n, a->from, 1);
}

static void before_motion(const Combo *c, Hunter *p, const Act *a, s32 n) {
    p->unk1D5 = 1;
    play_motion(p, a->before, a->blend, a->at);
    set_turn(p, 0);
    blows(c, p, n | EARLY, a->at, 1);
}

static s32 leave(const Combo *c, Hunter *p, const Exit *e, s32 mode) {
    if (!e->to) return 0;
    if (p->unk484 & 0x4000 && (e->roll || mode)) {
        f32 from = (e->dash && mode ? e->dash : e->roll) - e->early;
        if (AT(p, from) && !AT(p, e->to + 1)) ST(p)->roll = 1;
    }
    if (!ST(p)->roll || (u8)may_act(p) == 0) return 0;
    if (mode && c->dash && e->dash && AT(p, e->dash) && c->dash(p, combo_side(p))) { ST(p)->roll = 0; return 1; }
    if (!e->roll || !AT(p, e->roll)) return 0;
    p->unk484 |= 0x4000;
    ST(p)->roll = 0;
    return c->hop ? c->hop(p) : roll_out(p);
}

s32 combo_follow(const Combo *c, Hunter *p, s32 list) {
    s32 k = key(p), mode = c->mode ? c->mode(p) : 0, i, j = 0, with = held(p);
    f32 f = p->unk80.unk10[0].unk0;
    for (i = 0; i < c->linkCount; i++) {
        const Link *l = &c->links[i];
        if (l->list != list) continue;
        if (f <= l->to && f >= l->from - l->early && fits(l, k, with, mode)) ST(p)->latch |= 1 << j;
        if (f >= l->from && f <= l->to && ST(p)->latch & 1 << j) {
            if (l->turn) combo_turn(p, l->turn);
            combo_start(c, p, l->action);
            return 1;
        }
        j++;
    }
    return leave(c, p, &c->exits[list], mode);
}

void combo_begin(Hunter *p) { ST(p)->latch = ST(p)->roll = 0; ST(p)->held = 3; }

static s32 bounces(const Combo *c, Hunter *p, s32 n) {
    s32 to = c->base + c->bounce;
    if (n < 32 && c->firm >> n & 1) return 0;
    return (u8)(c->bounced ? c->bounced(p, to) : bounced(p, to)) == 1;
}

void combo_step(const Combo *c, Hunter *p) {
    s32 n = p->unk299 - c->base;
    const Act *a = &c->acts[n];
    if (n < 0 || n >= c->count) { end_action(p, 0, 4, 0); return; }
    switch (p->unk1D5) {
    case 0:
        p->unk1D6 = 0; p->unk1D7 = 0; p->unk414 = 0; HAS_HIT(p) = 0;
        p->unk614 |= 0x800;
        p->unk410 |= 8;
        if (a->rest) p->unk468 = a->rest;
        set_move(p, 0, 1, 0);
        ST(p)->held = 3; ST(p)->runs = 0;
        if (!a->before) { main_motion(c, p, a, n); return; }
        ST(p)->latch = ST(p)->roll = 0;
        if (!a->first) { before_motion(c, p, a, n); return; }
        p->unk1D5 = 3;
        play_motion(p, a->first, a->blend1, 0);
        set_turn(p, 0);
        return;
    case 3:
        if (a->cut1 ? AT(p, a->cut1) : !PLAYING(p)) before_motion(c, p, a, n);
        return;
    case 1:
        if (a->cut ? AT(p, a->cut) : !PLAYING(p)) { p->unk1D7 = 0; HAS_HIT(p) = 0; main_motion(c, p, a, n); return; }
        if (bounces(c, p, n)) return;
        blows(c, p, n | EARLY, a->at, 0);
        return;
    }
    run_on(c, p, a, n);
    if (n != c->bounce && bounces(c, p, n)) return;
    if (a->next && (!PLAYING(p) || (a->when && AT(p, a->when)))) { ACTION(p, 1, c->base + a->next - 1, 6); return; }
    if (!PLAYING(p)) { if (!c->over || !c->over(p, n)) end_action(p, 0, 4, 0); return; }
    blows(c, p, n, a->from, 0);
    combo_follow(c, p, a->list);
}

s32 combo_stance(const Combo *c, Hunter *p, s32 list) {
    s32 k = key(p), mode = c->mode ? c->mode(p) : 0, i, with = held(p);
    for (i = 0; i < c->linkCount; i++)
        if (c->links[i].list == list && fits(&c->links[i], k, with, mode)) { combo_start(c, p, c->links[i].action); return 1; }
    return 0;
}

s32 combo_sounds(const Combo *c, Hunter *p) {
    s32 i, slot = p->unk324 - ID(0), found = 0;
    for (i = 0; i < c->noiseCount; i++) {
        const Noise *s = &c->noises[i];
        if (s->slot != slot) continue;
        found = 1;
        switch (s->kind) {
        case SOUND: sound_at(p, s->frame, s->id, s->id >= MORE_SOUNDS); break; /* 0: the game takes 20 for these numbers, as for a voice */
        case SWING: if (PASSES(p, s->frame)) sound_at(p, s->frame, ANY_OF(c->swing[0], s->id >> 4, c->swing[1], s->id & 15), 0); break;
        case MAYBE: if (PASSES(p, s->frame)) sound_at(p, s->frame, ANY_OF(c->maybe, s->id, c->maybe, 0), 0); break;
        case SLIDE: slide_at(p, s->frame, s->id); break;
        case STEP: step_at(p, s->frame, s->id); break;
        case SHOUT: shout_at(p, s->frame, s->id); break;
        case VOICE: if (PASSES(p, s->frame)) sound_at(p, s->frame, ANY_OF(0x23 + (s->id >> 4), s->id & 15, 0, 0), 0); break;
        }
    }
    return found;
}
#endif
