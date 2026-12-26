/* The effects of the Switch Axe of Portable 3rd: sparks when its parts lock, the glow of the blade in cuts and in the discharge, the
 * blast. The game's own effects are functions with fixed numbers and cannot read the sets of P3, so this is a small player of P3's
 * format; the data comes from mod/tools/axe_effects.py. An effect has emitters, emitter k makes particles of kind k; a particle is one
 * group of a model that moves, grows and changes color by curves. Read from P3's game_sub: 0x9C0CF1C (an effect, each tick), 0x9C0CAC0
 * and 0x9C046D8 (a particle starts), 0x9C024C4 (its tick), 0x9C02CC4 (draws it). Nothing in the player knows the axe: another weapon
 * needs its set, and start(). */
#include "moves.h"
#include "unk_camera.h"
#include "unk_draw.h"
#include "effects.h"
#if MOD_AXE_EFFECTS

asm(".section .data\n.align 6\n.globl effect_data\neffect_data:\n.incbin \"build/new_files/axe_effects.raw\"\n.align 4\n.text");
extern const u8 effect_data[];
#define DATA(offset) ((const void *)(effect_data + (offset)))

typedef struct Mat { f32 m[4][4]; } __attribute__((aligned(16))) Mat;

/* as in the file */
typedef struct Emitter { u8 source[6]; s16 from, every, times; f32 ahead; f32 scale[4], turn[4], place[4], color[4]; } Emitter; /* times 0: without end; color in % */
typedef struct Kind {
    s32 unk0[5], size[8], unk34[3];        /* bytes of the curves: alpha, color, group, place, turn, scale, u, v */
    u16 life; u8 bank, unk43; s32 move, unk48; u32 look;
    f32 place[4], scale[4], turn[4], spin[4], speed[4], gain[4], drag, fall; u8 color[4]; s32 group[4], unkCC;
    f32 placeBy[4], turnBy[4], scaleBy[4], speedBy[4], wayBy[4]; /* how far chance changes them */
    u8 curves[];
} Kind;
typedef struct Picture { u16 w, h, format, colors; u32 pixels, palette; } Picture;
typedef struct Draw { u16 count, wide; u32 picture, points, order; } Draw;
typedef struct Group { f32 scale[3], uv[4]; u32 count; Draw draws[]; } Group;

enum { ALPHA, COLOR, GROUP, PLACE, TURN, SCALE, U, V };
enum { FACES = 3, NO_DEPTH = 4, SHEET = 0x80, NO_Y = 0x100, SPIN_ANY = 0x200, EDGES = 0x400, SCALE_EACH = 0x800, UV_CURVE = 0x10000, UV_STEPS = 0x20000,
    MIRROR_X = 0x40000, MIRROR_Y = 0x80000 }; /* look; 0xF000 how it mixes with the picture */
enum { M_PLACE = 1, M_TURN = 2, M_SPIN = 4, M_SPEED = 8, M_GAIN = 0x10 };
static const u8 moveBits[] = { M_PLACE | M_TURN, M_PLACE | M_SPIN, M_SPEED, M_SPEED | M_GAIN, M_SPEED | M_GAIN | M_SPIN, M_SPEED | M_GAIN | M_TURN };

/* in memory */
struct Effect {
    s8 used, bone, how, hold;              /* how: enum below; hold: stays until effect_stop() */
    s16 age, end, fade; u8 parts, area;    /* end 0: when its emitters are done; area: of the hunter when it began, it ends with it */
    u32 color;                             /* instead of the colors of the kinds, 0: none */
    Hunter *p; const Emitter *emitters; const Kind *kinds[16]; s32 count;
    f32 scale, turn[3], place[3];
    s16 made[16]; s8 pick[16];
    Mat start;                             /* the bone when it began */
};
typedef struct Particle {
    void *table; s32 unk4; struct Particle *next; f32 depth; /* what the layers of the game want of an element: func_0884CBD8 */
    Effect *of; const Kind *kind;
    s16 age, group; u8 moves, color[4]; u32 look;
    f32 scale[3], turn[3], spun[3], spin[3], at[3], home[3], speed[3], gain[3], way[3], ahead;
    Mat start, bone, world;
} Particle;
enum { EFFECTS = 24, PARTICLES = 160 };
static Effect effects[EFFECTS];
static Particle particles[PARTICLES] __attribute__((aligned(16)));

extern Unk089CBFFC *D_089CBFFC;
extern u32 *D_089CC000;
extern Unk09A4F0C4 *D_09A4F0C4;
extern UnkObj_A *func_088DCEBC(Unk09A4F0C4 *, s32);
#define GE(w) (*D_089CC000++ = (w))
#define GE_F(c, f) do { union { f32 v; u32 w; } x_ = { f }; GE((c) << 24 | x_.w >> 8); } while (0)
#define AREA(p) (*(u8 *)((u8 *)(p) + 0x29A))
#define VIEW (((Unk089CBBE4 *)D_089CBBE4)->unkB80)

/* ---- numbers ---- */
static u32 seed = 0x2F6E2B1;
static u32 any(void) { seed = seed * 1103515245 + 12345; return seed >> 16; }
static f32 chance(void) { return ((s32)(any() & 0x3FF) - 0x200) * .002f; } /* -1 to 1 */
static f32 root(f32 x) { f32 r; asm("sqrt.s %0, %1" : "=f"(r) : "f"(x)); return r; }
static f32 length(const f32 *v) { return root(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
#define RAD (3.14159265f / 180)
#define sine(x) sine_of((s32)((x) * (32768 / 3.14159265f)))
#define cosine(x) sine_of((s32)((x) * (32768 / 3.14159265f)) + 16384)

static void copy(Mat *to, const Mat *from) { s32 i; for (i = 0; i < 16; i++) to->m[0][i] = from->m[0][i]; } /* `=` makes lwl, which this assembler refuses */
static void multiply(Mat *to, const Mat *a, const Mat *b) { /* a first, then b; the last column is 0 0 0 1 */
    Mat r; s32 i, j;
    for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) r.m[i][j] = j == 3 ? i == 3 : a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j] + (i == 3 ? b->m[3][j] : 0);
    copy(to, &r);
}
/* two columns of the first three rows: a turn around one axis, after what the matrix does */
static void spin2(Mat *m, s32 a, s32 b, f32 s, f32 c) {
    s32 i; for (i = 0; i < 3; i++) { f32 x = m->m[i][a], y = m->m[i][b]; m->m[i][a] = x * c - y * s; m->m[i][b] = x * s + y * c; }
}
static void turn_z(Mat *m, f32 a) { if (a != 0) spin2(m, 0, 1, sine(a), cosine(a)); }
static void turn_by(Mat *m, const f32 *a, s32 no_y) {
    turn_z(m, a[2]);
    if (a[0] != 0) spin2(m, 1, 2, sine(a[0]), cosine(a[0]));
    if (a[1] != 0 && !no_y) spin2(m, 2, 0, sine(a[1]), cosine(a[1]));
}
static void scaling(Mat *m, f32 x, f32 y, f32 z) { s32 i, j; for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) m->m[i][j] = i != j ? 0 : i == 0 ? x : i == 1 ? y : i == 2 ? z : 1; }
static void turn_vector(f32 *v, const f32 *a) {
    Mat m; s32 i; scaling(&m, 1, 1, 1); for (i = 0; i < 3; i++) m.m[0][i] = v[i];
    turn_by(&m, a, 0); for (i = 0; i < 3; i++) v[i] = m.m[0][i];
}

/* ---- curves: keys {time, n values}, time -1 ends, -2 starts again ---- */
static const f32 *curve_of(const Kind *k, s32 which) { const u8 *p = k->curves; s32 i; for (i = 0; i < which; i++) p += k->size[i]; return (const f32 *)p; }
static void curve(const Kind *k, s32 which, s32 n, f32 t, f32 *out, s32 steps) {
    const f32 *first = curve_of(k, which), *q = first; s32 i, s = n + 1;

    if (k->size[which] < 4 * (s + 1)) return;
    for (;;) {
        if (q[0] == -1) { for (i = 0; i < n; i++) out[i] = q[i + 1 - s]; return; }
        if (q[0] == -2) { t = (s32)t % ((s32)q[-s] + 1); q = first; if (q[0] < 0) return; continue; }
        if (q[0] == t || (q[0] < t && (q[s] == -1 || (q[s] >= 0 && t < q[s])))) {
            f32 f = q[0] == t || q[s] < 0 || steps ? 0 : (t - q[0]) / (q[s] - q[0]);
            for (i = 0; i < n; i++) out[i] = q[i + 1] + f * (f != 0 ? q[s + i + 1] - q[i + 1] : 0);
            return;
        }
        q += s;
    }
}
static void colors(const Kind *k, s32 t, u8 *out) {
    const s32 *first = (const s32 *)curve_of(k, COLOR), *q = first; s32 i;

    if (k->size[COLOR] < 12) return;
    while (q[0] != -1) {
        if (q[0] == -2) { t %= q[-2] + 1; q = first; }
        if (q[0] == t || q[2] == -1) break;
        if (q[0] < t && q[2] >= 0 && t < q[2]) {
            const u8 *a = (const u8 *)&q[1], *b = (const u8 *)&q[3];
            for (i = 0; i < 3; i++) out[i] = a[i] + (b[i] - a[i]) * (t - q[0]) / (q[2] - q[0]);
            return;
        }
        q += 2;
    }
    for (i = 0; i < 3; i++) out[i] = ((const u8 *)&q[1])[i];
}
static s32 group_at(const Kind *k, s32 t) {
    const s32 *first = (const s32 *)curve_of(k, GROUP), *q = first; s32 g = first[1];

    while (q[0] != -1 && t >= q[0]) {
        g = q[1];
        if (q[2] == -2) { if (!q[0]) break; t %= q[0]; q = first; } else q += 2;
    }
    return g;
}

/* ---- particles ---- */
static const Mat *bone_of(const Effect *e) { return (const Mat *)bone_matrix(e->p, e->bone); }

static void spawn(Effect *e, s32 n) {
    const Emitter *m = &e->emitters[n]; const Kind *k = e->kinds[n]; Particle *q = particles; s32 i, picks[4], found = 0; f32 c, turn[3];

    while (q->of) if (++q == particles + PARTICLES) return;
    q->of = e; q->kind = k; q->age = -1; q->look = k->look; q->moves = moveBits[k->move]; q->ahead = m->ahead; e->parts++;
    scaling(&q->start, e->scale * m->scale[0], e->scale * m->scale[1], e->scale * m->scale[2]);
    for (i = 0; i < 3; i++) { turn[i] = (e->turn[i] + m->turn[i]) * RAD; q->start.m[3][i] = e->place[i] + m->place[i]; }
    turn_by(&q->start, turn, 0);
    copy(&q->bone, e->how == AT_START ? &e->start : bone_of(e));

    for (i = 0; i < 4; i++) q->color[i] = e->color ? (u8)(e->color >> 8 * i) : (u8)(k->color[i] * m->color[i] * .01f);
    if (e->end && e->fade && e->age > e->end) { c = q->color[3] * (1 - (f32)(e->age - e->end) / e->fade); q->color[3] = c > 0 ? c : 0; }

    q->group = -1; /* by the curve */
    for (i = 0; i < 4; i++) if (k->group[i] >= 0) { if (i == e->pick[n]) q->group = k->group[i]; else picks[found++] = i; }
    if (found) { i = picks[any() % found]; e->pick[n] = i; q->group = k->group[i]; } /* another one than the last time */

    c = chance();
    for (i = 0; i < 3; i++) {
        q->home[i] = q->at[i] = k->place[i] + k->placeBy[i] * chance();
        q->turn[i] = (k->turn[i] + k->turnBy[i] * chance()) * RAD; q->spun[i] = 0; q->spin[i] = k->spin[i] * RAD;
        q->scale[i] = k->scale[i] * (1 + k->scaleBy[i] * (k->look & SCALE_EACH ? chance() : c) * .01f);
        q->speed[i] = (q->moves & M_SPEED ? k->speed[i] : 0) + k->speedBy[i] * chance();
        q->way[i] = k->wayBy[i] * chance() * RAD; q->gain[i] = q->moves & M_GAIN ? k->gain[i] : 0;
    }
    if (k->look & MIRROR_X && any() & 1) q->scale[0] = -q->scale[0];
    if (k->look & MIRROR_Y && any() & 1) q->scale[1] = -q->scale[1];
    if (k->look & SPIN_ANY && any() & 1) for (i = 0; i < 3; i++) q->spin[i] = -q->spin[i];
}

static void particle_tick(Particle *q) {
    f32 v[3]; s32 i;

    if (++q->age > q->kind->life) { q->of->parts--; q->of = 0; return; }
    if (q->moves & M_TURN) { curve(q->kind, TURN, 3, q->age, q->spun, 0); for (i = 0; i < 3; i++) q->spun[i] *= RAD; }
    else if (q->moves & M_SPIN) for (i = 0; i < 3; i++) q->spun[i] += q->spin[i];
    if (q->moves & M_PLACE) {
        v[0] = v[1] = v[2] = 0; curve(q->kind, PLACE, 3, q->age, v, 0); turn_vector(v, q->way);
        for (i = 0; i < 3; i++) q->at[i] = q->home[i] + v[i];
    } else {
        for (i = 0; i < 3; i++) v[i] = q->speed[i];
        turn_vector(v, q->way);
        for (i = 0; i < 3; i++) { q->at[i] += v[i]; q->speed[i] += q->gain[i]; if (q->kind->drag != 0) q->speed[i] *= q->kind->drag; }
    }
}

/* where it is now, for the graphics chip */
static void place_particle(Particle *q) {
    f32 s[3] = { 1, 1, 1 }, d[3], n; s32 i, turns = q->moves & (M_TURN | M_SPIN); Mat m, flat; const f32 *view = VIEW;

    curve(q->kind, SCALE, 3, q->age, s, 0);
    for (i = 0; i < 3; i++) s[i] *= q->scale[i];
    scaling(&m, s[0], s[1], s[2]);
    if (!(q->look & FACES)) { turn_by(&m, turns ? q->spun : q->turn, q->look & NO_Y); if (turns) turn_by(&m, q->turn, 0); }
    for (i = 0; i < 3; i++) m.m[3][i] = q->at[i];
    multiply(&m, &m, &q->start);
    multiply(&m, &m, q->of->how == FOLLOWS ? bone_of(q->of) : &q->bone);
    if (q->look & FACES) { /* turned to the camera: only the place, the size and the turn in the picture are left */
        const f32 *a = q->start.m[1]; f32 l = root(a[0] * a[0] + a[1] * a[1]);
        scaling(&flat, s[0], s[1], s[2]); turn_z(&flat, turns ? q->spun[2] : q->turn[2]); turn_z(&flat, q->turn[2]);
        for (i = 0; i < 3; i++) { s32 j; for (j = 0; j < 3; j++) flat.m[i][j] *= length(q->start.m[j]); }
        if (l > .0001f) spin2(&flat, 0, 1, -a[0] / l, a[1] / l);
        for (i = 0; i < 3; i++) { s32 j; for (j = 0; j < 3; j++) m.m[i][j] = flat.m[i][0] * view[4 * j] + flat.m[i][1] * view[4 * j + 1] + flat.m[i][2] * view[4 * j + 2]; }
    }
    if (q->ahead != 0) { /* along the line from the camera */
        for (i = 0; i < 3; i++) d[i] = m.m[3][i] + view[12] * view[4 * i] + view[13] * view[4 * i + 1] + view[14] * view[4 * i + 2];
        n = length(d); if (n > 1) for (i = 0; i < 3; i++) m.m[3][i] += d[i] / n * q->ahead;
    }
    m.m[3][1] += .5f * q->kind->fall * q->age * q->age * length(q->start.m[1]);
    copy(&q->world, &m);
}

static void draw_particle(void *element);
static void nothing(void) {}
static void *const table[8] = { 0, 0, (void *)nothing, (void *)draw_particle, (void *)nothing, (void *)nothing, (void *)nothing, (void *)nothing }; /* of virtual functions: the layers call the one at 0xC */

static void address(u32 command, const void *p) { GE(0x10000000 | ((u32)p >> 24 & 15) << 16); GE(command << 24 | ((u32)p & 0xFFFFFF)); }
static s32 bits(s32 n) { s32 k = 0; while (1 << k < n) k++; return k; }

static void draw_particle(void *element) {
    static const u32 mix[4] = { 0, 0x32, 0xA2, 0x2A2 }; /* over the picture, added, taken away */
    Particle *q = element; const Kind *k = q->kind; const u32 *bank = DATA(0); const Group *g; Mat m; u8 c[4] = { 255, 255, 255, 255 }; f32 alpha = 255, uv[2] = { 0, 0 };
    s32 i, j, n = q->group >= 0 ? q->group : group_at(k, q->age);

    copy(&m, &q->world); bank = DATA(bank[1 + (k->bank == 6 ? 7 : k->bank)]);
    if (bank == DATA(0) || n >= bank[0] || !bank[1 + n]) return;
    g = DATA(bank[1 + n]);
    colors(k, q->age, c); curve(k, ALPHA, 1, q->age, &alpha, 0);
    for (i = 0; i < 3; i++) c[i] = c[i] * q->color[i] / 255;
    c[3] = alpha * q->color[3] / 255;
    if (!c[3]) return;
    if (q->look & SHEET) { uv[0] = (q->age & 3) * .25f; uv[1] = (q->age >> 2) * .25f; }
    else if (q->look & (UV_CURVE | UV_STEPS)) for (i = 0; i < 2; i++) curve(k, U + i, 1, q->age, &uv[i], !(q->look & UV_CURVE));
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) m.m[i][j] *= g->scale[i];

    set_world(D_089CBFFC, &m);
    GE(0x17000000); GE(0x1F000000); GE(0x1D000000); GE(0x27000000); /* no light, no fog, both sides */
    GE(0xDE000005); GE(0xE7000000 | (q->look & NO_DEPTH) >> 2); GE(q->look & EDGES ? 0xDBFFC007 : 0xDBFF0006);
    GE(0x21000001); n = q->look >> 12 & 15; GE(0xDF000000 | (n < 4 && n ? mix[n] : 0xA6)); GE(0xE0FFFFFF); GE(0xE1FFFFFF);
    GE_F(0x48, g->uv[0]); GE_F(0x49, g->uv[1]); GE_F(0x4A, g->uv[2] + uv[0]); GE_F(0x4B, g->uv[3] + uv[1]);
    GE(0x53000003); GE(0x54000000); GE(0x55000000 | c[2] << 16 | c[1] << 8 | c[0]); GE(0x56000000 | c[2] << 16 | c[1] << 8 | c[0]); GE(0x58000000 | c[3]);
    GE(0x1E000001); GE(0xC2000001); GE(0xC6000101); GE(0xC7000000); GE(0xC9000100);
    for (i = 0; i < g->count; i++) {
        const Draw *d = &g->draws[i]; const Picture *t = DATA(d->picture); u32 pixels = (u32)DATA(t->pixels), palette = (u32)DATA(t->palette);
        GE(0xC3000000 | t->format); GE(0xA0000000 | (pixels & 0xFFFFFF)); GE(0xA8000000 | (pixels >> 24) << 16 | t->w); GE(0xB8000000 | bits(t->h) << 8 | bits(t->w));
        GE(0xB0000000 | (palette & 0xFFFFFF)); GE(0xB1000000 | (palette >> 24) << 16); GE(0xC500FF00 | t->colors); GE(0xC4000000 | (t->format == 4 ? 2 : 32)); GE(0xCB000000);
        GE(0x13000000); GE(0x12000102 | (d->wide ? 2 : 1) << 11); address(1, DATA(d->points)); address(2, DATA(d->order)); GE(0x04030000 | d->count);
    }
    GE(0xE7000000); GE(0x4A000000); GE(0x4B000000); GE(0x1F000001); GE(0xDF000032); GE(0xDBFF0006);
}

/* ---- effects ---- */
void effect_stop(Hunter *p, s32 fade) { /* the one that is held fades away */
    s32 i; for (i = 0; i < EFFECTS; i++) if (effects[i].used && effects[i].p == p && effects[i].hold) { effects[i].hold = 0; effects[i].end = effects[i].age ? effects[i].age : 1; effects[i].fade = fade; }
}

Effect *effect_start(Hunter *p, s32 number, s32 bone, s32 how, const f32 *place, const f32 *turn, u32 color, s32 end, s32 fade) {
    const u8 *set = DATA(*(const u32 *)effect_data), *b; const u32 *o; Effect *e = effects; s32 i;

    if (number < 0 || number >= *(const s32 *)set) return 0;
    while (e->used) if (++e == effects + EFFECTS) return 0;
    b = set + ((const u32 *)set)[2 + number]; o = (const u32 *)b;
    e->count = *(const s32 *)(b + o[1] + 4); if (e->count > 16) return 0;
    e->used = 1; e->p = p; e->bone = bone; e->how = how; e->hold = end < 0; e->age = 0; e->end = end < 0 ? 0 : end; e->fade = fade; e->parts = 0; e->area = AREA(p); e->color = color; e->scale = 1;
    e->emitters = (const Emitter *)(b + o[1] + 8);
    for (i = 0; i < e->count; i++) { e->kinds[i] = (const Kind *)(b + o[2 + i]); e->made[i] = 0; e->pick[i] = -1; }
    for (i = 0; i < 3; i++) { e->place[i] = place[i]; e->turn[i] = turn[i]; }
    copy(&e->start, bone_of(e));
    return e;
}

static void effect_tick(Effect *e) {
    s32 i, more = 0, over = e->end && !e->hold && e->age >= e->end + e->fade;

    for (i = 0; i < e->count && !over; i++) {
        const Emitter *m = &e->emitters[i]; s32 t = e->age - m->from;
        if (m->times && e->made[i] >= m->times) continue;
        if (t > 0 && !m->every) continue;
        more = 1;
        if (t == 0 || (t > 0 && t % m->every == 0)) { e->made[i]++; spawn(e, i); }
    }
    if (!more && !e->parts) e->used = 0;
    e->age++;
}

static void clear_of(Hunter *p) { /* 0: all */
    s32 i;

    for (i = 0; i < PARTICLES; i++) if (particles[i].of && (!p || particles[i].of->p == p)) particles[i].of = 0;
    for (i = 0; i < EFFECTS; i++) if (!p || effects[i].p == p) effects[i].used = 0;
}

void effects_tick(Hunter *p) {
    s32 i;

    for (i = 0; i < EFFECTS; i++) if (effects[i].used && effects[i].p == p && effects[i].area != AREA(p)) { clear_of(p); break; }
    for (i = 0; i < EFFECTS; i++) if (effects[i].used && effects[i].p == p) effect_tick(&effects[i]);
    for (i = 0; i < PARTICLES; i++) if (particles[i].of && particles[i].of->p == p) particle_tick(&particles[i]); /* a new one gets age 0 and shows at once */
}

/* The game forgets its own effects (not when only the area changes). */
extern void func_09C2BF00_game_sub(void *);
static void h_forget(void *o);
HOOK("game_sub", func_09C2BF00_game_sub, h_forget);
static void h_forget(void *o) { ORIG(func_09C2BF00_game_sub)(o); clear_of(0); }

static s32 lives(Hunter *p) { s32 i; for (i = 0; i < 4 && D_09A4F0C4; i++) if ((void *)func_088DCEBC(D_09A4F0C4, i) == p) return 1; return 0; }

/* The layers of a frame are drawn. Ours is 7, for what is transparent: it sorts by distance, together with the game's effects. */
extern void func_0884BB58(Unk089CBFFC *);
static void h_layers(Unk089CBFFC *o);
HOOK("BOOT.BIN", func_0884BB58, h_layers);
static void h_layers(Unk089CBFFC *o) {
    s32 i;

    for (i = 0; i < EFFECTS; i++) if (effects[i].used && !lives(effects[i].p)) clear_of(effects[i].p);
    for (i = 0; i < PARTICLES; i++) if (particles[i].of && particles[i].age >= 0) {
        Particle *q = &particles[i];
        q->table = (void *)table; place_particle(q); draw_in_layer(o, 7, q, q->world.m[3], 1);
    }
    ORIG(func_0884BB58)(o);
}
#else
void effect_stop(Hunter *p, s32 fade) {}
void effects_tick(Hunter *p) {}
#endif
