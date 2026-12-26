/* The bow of Portable 3rd (its module we10, see CLAUDE.md). Its arrows fly and hurt as here; new is the arc shot: circle while a charge
 * of the third level or more is held shoots one arrow high into the air, which bursts where it comes down. How it bursts belongs to the
 * bow: a blast, a column that hits five times, or five columns one after the other. The rest are small differences in what may follow. */
#include "moves.h"
#if MOD_BOW

enum { SHOT = 0, MELEE = 3, MELEE2 = 4, WALK_CHARGE = 6, RUSH = 0xD, QUICK = 0xE, LOAD = 0x11, ARC = 0x15 }; /* actions of group 1; ARC is ours */
enum { M_ARC = ID(0x15) };               /* P3 1:16, see new_moves.py */
enum { TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000 };
enum { BLAST, FOCUS, WIDE };

typedef struct Vec { f32 x, y, z, w; } __attribute__((aligned(16))) Vec;
typedef Unk09C18FD0_502C Shot;
/* what an arrow keeps behind the members that all shots have */
typedef struct Arrow { u8 b0, b1, pad2[2]; f32 power, unk8; u8 coating, level, passed, skill; s16 kind; u16 flags; u16 element; u8 value, luck; } Arrow;
#define ARROW(o) ((Arrow *)((char *)(o) + 0xE0))
#define MEMBER(o, at, type) (*(type *)((char *)(o) + (at)))

extern u8 func_09BB6A68_game_task(Hunter *);
#define charge_of_bow func_09BB6A68_game_task            /* its level, 0 to 3 */
extern void func_09BB6C40_game_task(Hunter *);
#define coating_of_shot func_09BB6C40_game_task
extern u16 func_088D7AD8(Hunter *, u16, u8);
#define next_coating func_088D7AD8
extern void func_088D8000(Hunter *);
#define coating_changed func_088D8000
extern void func_09B8D7F0_game_task(Shot *);
#define end_arrow func_09B8D7F0_game_task
extern s32 D_09C05D18_game_task[];       /* shapes of the game's arrows */
extern void *D_09D1A060;
extern void func_09B8C358_game_task(), func_09B67168_game_task(), func_09B671B0_game_task(), func_09B8CF60_game_task(), func_09B8F0F8_game_task(), func_09B68150_game_task(),
    func_09B672D8_game_task(), func_09B67320_game_task(), func_09B67330_game_task(), func_09B8C9F8_game_task(), func_09B671A8_game_task();

/* ---- which bow has which arc ---- */

typedef struct Bow { u16 model; char pad2[0xE]; u8 charge; char pad11[0xB]; } Bow;
extern Bow D_08960B9C[];                 /* the ranged weapons */
extern s8 D_08978E38[][4];               /* for each kind of charge what the four levels shoot: 0-4 rapid, 5-9 spread, 10-14 pierce */

/* P3 writes the arc into the record of a bow, this game has no such place. The bows that both games have, by model, keep theirs: */
static const u16 known[][2] = { { 304, WIDE }, { 121, WIDE }, /* Hunter's Bow, Hunter's Power Bow (Stoutbow) */ { 432, WIDE }, /* Hidden, Midnight */
    { 443, WIDE }, /* Ukanlos */ { 232, FOCUS }, /* Queen Blaster */ { 310, FOCUS }, { 508, FOCUS }, /* Diablos */ { 384, BLAST }, /* Tigrex */ { 385, BLAST } /* Akantor */ };
/* The others are our choice: the arc that most bows of P3 have whose first three levels shoot mostly the same way. */
static s32 arc_of(Hunter *p) {
    const Bow *b = &D_08960B9C[p->unk4EA]; u32 i; s32 n[3] = { 0, 0, 0 };
    for (i = 0; i < sizeof known / sizeof *known; i++) if (known[i][0] == b->model) return known[i][1];
    for (i = 0; i < 3; i++) { s32 k = D_08978E38[b->charge][i]; if (k >= 0 && k < 15) n[k / 5]++; }
    return n[1] > 1 || n[2] > 1 ? FOCUS : WIDE;
}

/* ---- the arrow and its burst: a class of shots like the game's arrows ---- */

/* rows of P3: how long, power, how hard, KO */
#define R(power, kind, hard, ko) { 1, 0x63, power, kind, { 0, 0, 0, 0xE0, hard, 1, 0, 2 }, { 0, 0 }, { 0, 0x0C, 0, 0, 0, 0, ko, 0, 0, 0 } }
static Row rows[] = { R(6, 1, 0x0A, 0), R(35, 2, 0x28, 20), R(7, 1, 0x0A, 4), R(7, 1, 0x0A, 3), R(7, 1, 0x0A, 3), R(7, 1, 0x0A, 3), R(7, 1, 0x0A, 3), R(7, 1, 0x0A, 3) };
static Row *table = rows;

typedef struct Shape { s16 id, kind; s32 pad4[2]; f32 radius, from[3], to[3]; } Shape;
#define AT_PLACE(kind, r, x, z, high) { { 0x7F, kind, { 0, 0 }, r, { x, 0, z }, { x, high, z } }, { -1 } }
static const Shape shapes[7][2] = { AT_PLACE(0, 250, 0, 0, 0), AT_PLACE(1, 150, 0, 0, 1000), AT_PLACE(1, 300, 0, 0, 800),
    AT_PLACE(1, 200, 300, 0, 800), AT_PLACE(1, 200, -300, 0, 800), AT_PLACE(1, 200, 0, 300, 800), AT_PLACE(1, 200, 0, -300, 800) };
static const u8 lives[7][2] = { { 8, 1 }, { 20, 5 }, { 3, 1 }, { 3, 1 }, { 3, 1 }, { 3, 1 }, { 3, 1 } }; /* frames, hits */
static const f32 lift[4] = { 0, 0.0005f, 0.001f, 0.0015f };

static void state(Shot *o, s32 method) { o->unk78[0] = 0; o->unk78[1] = method; o->unk78[2] = 0; } /* the member of the table that runs next */
enum { S_UPDATE = 0x24, S_END = 0x28 };

static void turn(f32 *v, s32 pitch, s32 yaw) {
    f32 s = sine_of(pitch), c = sine_of(pitch + 0x4000), y = c * v[1] - s * v[2], z = s * v[1] + c * v[2], x = v[0];
    s = sine_of(yaw); c = sine_of(yaw + 0x4000);
    v[0] = c * x + s * z; v[1] = y; v[2] = c * z - s * x;
}

static void sound_here(Shot *o, s32 id, s32 far) {
    if (o->unk18 == D_089CC438->unk6AF0E) sound_in_world(D_08A62D8C, 1, id, 0, o->unkD8 | 0xA0, 0, o->unk40, far, 0, 0, 0);
}

static void attack(Shot *o, s32 row) {
    load_attack(o, (void *)o->unk10, row, &table);
    arrow_strength(o); /* level of the charge, element, coating */
}

static void arc_start(Shot *o) {
    Hunter *p = (Hunter *)o->unk10; f32 *at = o->unk40, *v = o->unkA0, hand[3] = { -20.0f, 118.3f, -31.2f }, tip[3] = { 0, 0.12f, 58.7f }; s32 i;

    attack(o, 0);
    set_shot_flags(o, o->unk28 & 7 ? 0x1009 : 0x1019);
    ARROW(o)->power = o->unk1E;
    o->unk34 = (s32)D_09C05D18_game_task[0]; o->unk38 = 0; /* the shape of an arrow */
    o->unkC2 = 0;
    o->unk90[0] = MEMBER(p, 0x1F0, s32) + (s32)(MEMBER(p, 0x67E, s8) * 7 * (65536 / 360.0f / 100)) + 0xCF82; /* 68 degrees up, a little more or less with the aim */
    o->unk90[1] = p->unk1F4; o->unk66 = p->unk1F4;
    turn(hand, 0, p->unk1F4); turn(tip, o->unk90[0], o->unk90[1]);
    for (i = 0; i < 3; i++) at[i] = (&p->unk200)[i] + hand[i] + tip[i];
    MEMBER(o, 0xF4, f32) = p->unk204;
    v[0] = v[1] = 0; v[2] = 129.0f; turn(v, o->unk90[0], o->unk90[1]);
    o->unkB0[0] = o->unkB0[2] = 0; o->unkB0[1] = -6.0f;
    for (i = 0; i < 4; i++) o->unk50[i] = at[i];
    if (!(o->unk84 = new_drawn(D_09C18FD0_game_task))) { delete_shot(o); return; }
    o->unk84->unk30 = (s32)o; o->unk84->unk34[0] = 0; o->unk84->unk34[1] = 0x10; o->unk84->unk34[2] = 0;
    set_shot_voice(o);
    state(o, S_UPDATE);
}

static void fly(Shot *o) {
    f32 *at = o->unk40, *v = o->unkA0, up[3] = { 0, 0, 0 }, ground; s32 i;

    for (i = 0; i < 4; i++) o->unk50[i] = at[i];
    o->unk1D = 0x63;
    up[1] = __builtin_sqrtf(v[0] * v[0] + v[2] * v[2]) * lift[ARROW(o)->level & 3];
    turn(up, o->unk90[0], o->unk90[1]);
    for (i = 0; i < 3; i++) v[i] += up[i];
    move_shot(o);
    if (v[1] < 0 && MEMBER(o, 0xF4, f32) - at[1] > 1000) { v[1] = 0; state(o, S_END); } /* over an edge: it is gone, no burst */
    else {
        ground = ground_height(D_09D1A060, at, 0);
        if (at[1] <= ground) {
            if (ground - at[1] < 200) at[1] = ground; else for (i = 0; i < 3; i++) at[i] = o->unk50[i]; /* a wall, not the ground */
            o->unk1D = 0; state(o, S_END);
        }
    }
    if (o->unk84) { for (i = 0; i < 4; i++) ((f32 *)o->unk84)[8 + i] = at[i]; o->unk84->unk4 &= ~4; }
}

static void arc_update(Shot *o) {
    if (o->unk3C) { o->unk14 = 0; o->unkA0[1] = 0; state(o, S_END); return; } /* something shot it down */
    if (++o->unkC2 > 150) { o->unkA0[1] = 0; state(o, S_END); return; }
    if (o->unkC2 == 25) sound_here(o, 0x8D, 0xE); /* it falls */
    fly(o);
}

/* the arrow hits something: a blast goes on to the ground, the others burst there */
static void arc_hit(Shot *o) {
    if (o->unkC2 >= 150) o->unkA0[1] = 0;
    o->unkC2++; state(o, S_UPDATE); fly(o);
    if (ARROW(o)->b1 != BLAST) state(o, S_END);
}

static void burst(Shot *parent, s32 kind);
static void arc_end(Shot *o) {
    if (o->unkA0[1] < 0) burst(o, ARROW(o)->b1);
    end_arrow(o);
}

static void burst_attack(Shot *o) { attack(o, 1 + o->unkD); o->unk34 = (s32)shapes[o->unkD]; o->unk38 = 0; }

static void burst_start(Shot *o) {
    o->unkC2 = 0; o->unkC4 = 0; o->unk8A = 0;
    set_shot_flags(o, 0x1008);
    burst_attack(o); set_shot_voice(o); state(o, S_UPDATE);
}

static void burst_update(Shot *o) {
    s32 kind = o->unkD, n = (s16)o->unkC2++;

    if (kind == BLAST) { if (n == 0) { explosion(o->unk40, 0, 2.0f); sound_here(o, 0x4F, 0x11); } }
    else {
        Vec at; const f32 *place = shapes[kind][0].from; s32 i;
        if (kind == FOCUS ? n % 3 == 0 : n == 0) {
            for (i = 0; i < 2; i++) { /* the dust of a column */
                at.x = o->unk40[0] + place[0]; at.y = o->unk40[1] + 350 + 350 * i; at.z = o->unk40[2] + place[2]; at.w = 0;
                dust_cloud(0, 1, 0x1E, 0, 1.0f, &at);
            }
            sound_here(o, 0x46, 1);
        }
    }
    if (n + 1 > lives[kind][0]) { state(o, S_END); return; }
    if (o->unkC4 && --o->unkC4 == 0) burst_attack(o); /* a new blow */
}

static void burst_hit(Shot *o) {
    if (++o->unk8A >= lives[o->unkD][1]) { state(o, S_END); return; }
    o->unk14 = 0; o->unkC4 = 4; state(o, S_UPDATE); burst_update(o);
}

static void burst_end(Shot *o) { /* the columns of the wide arc come one after the other */
    if (o->unkD >= WIDE && o->unkD < 6) burst(o, o->unkD + 1);
    end_arrow(o);
}

/* The tables of both kinds: destructor, .., draw, into the list of what is drawn, coating, .., start +20, update +24, end +28, hit +2C, .., deflected +34, delete +38 */
#define TABLE(draw, queue, start, update, end, hit) { 0, 0, (void *)func_09B8C358_game_task, (void *)func_09B67168_game_task, (void *)(draw), (void *)(queue), \
    (void *)func_09B8F0F8_game_task, (void *)func_09B68150_game_task, start, update, end, hit, (void *)func_09B672D8_game_task, end, (void *)delete_shot, \
    (void *)func_09B67320_game_task, (void *)func_09B67330_game_task }
static void *arc_class[] = TABLE(func_09B8C9F8_game_task, func_09B8CF60_game_task, arc_start, arc_update, arc_end, arc_hit);
static void *burst_class[] = TABLE(func_09B671A8_game_task, func_09B671B0_game_task, burst_start, burst_update, burst_end, burst_hit);

/* the game makes an arrow, we make it one of ours; 0: no memory */
static Shot *shoot(Hunter *p, s32 kind) {
    Unk09C18FD0 *all = D_09C18FD0_game_task; s32 n = all->unk5034, luck = 0; s16 s = weapon_value(p, 8); Shot *o;
    static const s16 status[3] = { 0, 3, 3 }; /* how strong a coating is: the numbers of rapid 1 and rapid 4, which P3 has for arcs */

    if (s < 0) { if (p->unk322 % 100 < -s) luck = 2; } else if (p->unk322 % 100 < s) luck = 1;
    make_arrow(0, p, 0, 15, 0, luck, status[kind]);
    if (all->unk5034 == n) return 0;
    o = all->unk502C; o->unk0 = arc_class;
    ARROW(o)->flags &= ~0x38; ARROW(o)->skill = 3; ARROW(o)->b1 = kind; /* no skill for normal, pierce or spread shots */
    return o;
}

static void burst(Shot *from, s32 kind) {
    Unk09C18FD0 *all = D_09C18FD0_game_task; s32 n = all->unk5034, i; Shot *o; char *a, *b;

    make_arrow(0, (void *)from->unk10, 0, 15, 0, 0, 0);
    if (all->unk5034 == n) return;
    o = all->unk502C; o->unk0 = burst_class; o->unkD = kind; o->unk18 = from->unk18; o->unk66 = from->unk66;
    a = (char *)ARROW(o); b = (char *)ARROW(from);
    for (i = 0; i < 0x20; i++) a[i] = b[i];
    for (i = 0; i < 4; i++) o->unk40[i] = o->unk50[i] = from->unk40[i];
    if (kind == FOCUS || kind == WIDE) o->unk40[1] -= 300;
    for (i = 0; i < 4; i++) o->unk50[i] = o->unk40[i];
}

/* ---- the hunter ---- */

static s32 between(Hunter *p, f32 from, f32 to) { return AT(p, from) && !AT(p, to); }
static s32 mine(Hunter *p) { return p->unk1E6 == D_089CC438->unk28; }
#define WAITS(p) MEMBER(p, 0x7C4, u8) /* triangle and circle together were pressed early enough for the coating that follows */
#define EARLY(p) MEMBER(p, 0x7C5, u8) /* the same for circle during a charge: P3 takes it up to two frames before the level is reached */

static void use_coating(Hunter *p) { /* as func_09BB4F80 does for every shot */
    u8 k = p->unk5F6;
    if (k == 0xFF) return;
    if (mine(p)) {
        if (!endless_items(D_089CC438, 1)) remove_item(p, D_089CC438->unk6AEA6[k].unk0, -1, 0);
        if (k == p->unk686 && D_089CC438->unk6AEA6[k].unk2 <= 0) {
            p->unk686 = next_coating(p, 0x18, 2); p->unk646 = D_089CC438->unk6AEA6[p->unk686].unk2; coating_changed(p);
        }
    }
    p->unk642 = p->unk646; p->unk645 = p->unk67D; p->unk644 = p->unk67C; p->unk10FF = p->unk5F6;
}

static void arc(Hunter *p) {
    if (p->unk564) p->unk564 = 5;
    if (p->unk1D5 == 0) {
        p->unk1D5 = 1; p->unk1D7 = 0xFF;
        set_move(p, 0, 1, 0); play_motion(p, M_ARC, 0, 0);
        MEMBER(p, 0x1A8, u8) = MEMBER(p, 0x1A9, u8) = 0; /* no aiming up or down by the pose */
    } else if (PASSES(p, 18.0f)) {
        shoot(p, arc_of(p)); p->unk672 = 0; use_coating(p);
    } else if (!PLAYING(p)) { MEMBER(p, 0x67E, s8) = 0; start_action(p, 1, 7, 5); } /* the aim is level again, as in P3; a normal shot keeps it */
}

/* a coating from a frame on; the press counts `early` frames before it. An action asked for here shows a tick later, so we ask two frames ahead. */
static s32 load_now(Hunter *p, f32 from, f32 early) {
    if (!AT(p, from - 2 - early)) { WAITS(p) = 0; return 0; }
    if (p->unk1120 == 3) WAITS(p) = 1;
    if (!WAITS(p) || !AT(p, from - 2) || D_089CC438->unk6AEA6[p->unk686].unk0 == 0x80 || p->unk5F6 != 0xFF) return 0;
    WAITS(p) = 0; start_action(p, 1, LOAD, 4); return 1;
}

static s32 action(Hunter *p) {
    s32 n = p->unk299, held = *(s32 *)&p->unk480;

    if (n == ARC) { arc(p); return 1; }
    if (!mine(p)) return 0;
    switch (n) {
    case 1: case 9: case 0xB: case 0xF: case 0x13: case 0x14: case WALK_CHARGE:
        if (!p->unk1D5 || !(held & TRIANGLE) || p->unk55A <= 0) break;
        if (p->unk484 & CIRCLE) EARLY(p) = 3;
        if (EARLY(p) && EARLY(p)-- && charge_of_bow(p) >= 2 && (n == WALK_CHARGE || (p->unk1D5 == 2 && AT(p, 40.0f)))) {
            coating_of_shot(p); start_action(p, 1, ARC, 5); return 1;
        }
        if (p->unk1124 == 3) p->unk1124 = 2; /* circle does nothing before the third level; the game would let go of the string */
        break;
    case SHOT: case QUICK:
        if (!p->unk1D5 || !PLAYING(p)) break;
        if (load_now(p, n == SHOT ? 40.0f : 22.0f, 20.0f)) return 1;
        if (AT(p, n == SHOT ? 38.0f : 20.0f) && !(p->unk484 & CROSS) && p->unk1124 != 2 && stick_used(p)) { start_action(p, 0, 3, 0); return 1; }
        break;
    case MELEE: case RUSH:
        if (p->unk1D5 != 2 || !PLAYING(p)) break;
        if (p->unk1D6 == 0xFF && between(p, 34.0f, 64.0f) && p->unk1120 == 1 && p->unk564 == 0 && !(p->unk614 & 0x1000)) { coating_of_shot(p); start_action(p, 1, MELEE2, 4); return 1; }
        if (load_now(p, 106.0f, 10.0f)) return 1;
        if (n == RUSH && between(p, 50.0f, 52.0f)) { const f32 *m = (const f32 *)p->unk10; p->unk200 += 3 * m[8]; p->unk208 += 3 * m[10]; } /* P3 goes on for a frame more */
        break;
    case MELEE2:
        if (p->unk1D5 && PLAYING(p) && load_now(p, 110.0f, 10.0f)) return 1;
        break;
    }
    return 0;
}

/* The game draws the arrow on the string by the number of the motion: 0x3F1 has it all the time. Ours has it until it is shot. */
extern void func_09A97138_game_task(Hunter *);
static void h_in_hand(Hunter *p);
HOOK("game_task", func_09A97138_game_task, h_in_hand);
static void h_in_hand(Hunter *p) {
    s32 arc = p->unk324 == M_ARC && is_type(p, 10);
    if (arc && AT(p, 18.0f)) return;
    if (arc) p->unk324 = 0x3F1;
    ORIG(func_09A97138_game_task)(p);
    if (arc) p->unk324 = M_ARC;
}

static s32 sounds(Hunter *p) {
    if (p->unk324 != M_ARC) return 0;
    sound_at(p, 10, 0xC, 0); sound_at(p, 14, 0x11, 0);
    slide_at(p, 18, 2); step_at(p, 18, 0); slide_at(p, 90, 2); step_at(p, 90, 0);
    return 1;
}

const Weapon bow = { .sounds = sounds, .action = action };
#endif
