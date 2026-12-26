/* Plants that wave in the wind. An area is two models of the game, drawn from fixed vertices, the ground and what stands on it, and its plants are flat cards with a picture.
 * Which part of which picture is a plant, where its root is and how it moves is data: the texts in mod/wind, made into wind_pictures.h by
 * mod/tools/wind.py. A picture is known by a sum over its pixels, so it is described once for all areas, day and night. When an area is there,
 * the groups of its model with such pictures get vertices of our own, with places as floats (those of the game are steps of 1 to 3 units, too rough
 * for something slow), their display lists are turned to them, and each frame they are bent anew. The game goes on drawing them as before. */
#include "../../include/mod_wind.h"
#if MOD_WIND
#include "hook.h"
#include "unk_stage.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

extern Unk09A4F060 *D_09A4F060;
extern void func_088C7914(void *);               /* the first model of an area is drawn */
extern u32 func_0890DFB8(void);                  /* sceKernelGetSystemTimeLow, millionths of a second */
extern char end[];                               /* our code and data end here (extra.py), then up to 1 MB nobody uses it */

typedef struct Model { char magic[4], version[4]; u32 size; f32 radius, scale[3]; u16 meshes, materials; u32 at[8]; } Model; /* at: meshes, groups, material of a group, bones, materials, lists */
typedef struct Mesh { f32 u, v; u32 unk8, unkC; u16 unk10, material, groups, first; } Mesh; /* the sheet is repeated u, v times */
typedef struct Group { u8 material, unk1; u16 unk2; u32 list, unk8, unkC; } Group;
typedef struct Corner { u16 u, v, color; short x, y, z; } Corner; /* vertex type 0x11A */
typedef struct Bent { u16 u, v, color; u8 side, up; f32 x, y, z; } Bent; /* 0x19A: the same with floats; the chip skips two bytes, where we keep how far it goes while an area is prepared */
typedef struct Rest { Bent *b; f32 x, y, z, side, up, turn, own; } Rest; /* place without wind, how far it goes, when its turn is */

/* a part of a picture in 1/64 */
enum { STIFF, TREE, LEAF, CROWN };               /* like grass; more and more to the tip; the same, but to the side and up and down; all of it a little */
enum { FROM_LEFT = 1, FROM_RIGHT = 2, FROM_TOP = 4, FROM_BOTTOM = 8 }; /* where the root is */
typedef struct Kind { u8 u0, v0, u1, v1, type, root, strength, unused; } Kind; /* strength in tenths */
typedef struct Picture { u32 sum; u16 first, count; } Picture;
#include "wind_pictures.h"
const Picture *wind_table = pictures; const Kind *wind_kinds = kinds; s32 wind_pictures = sizeof pictures / sizeof *pictures; /* a test puts its own here */

enum { SLOTS = 16384, STEP = 12 };               /* a table to find corners at the same place; Bent.side and .up are in 1/STEP */
#define TOP ((char *)0x09EFC000)                 /* the last 16 KB are for tests: a table that is not built in yet */
#define MOVERS ((Rest *)0x09DD8000)               /* what moves, up to our code: free memory behind the models of the weapons (axe_tables.c), 5120 of them */
#define FIRST ((Bent *)(((u32)end + 0x4000 + 15) & ~15u)) /* extra.py puts the starts of the hooked functions behind the end */
#define THEIRS(l) ((l)[0] == 0x14000000 && (l)[2] >> 24 == 2 && ((l)[4] == 0x1200111A || (l)[4] == 0x1200091A))
typedef struct Taken { const Model *m; u32 size, look; u32 *list; Rest *rest; s32 movers, corners, left; Bent *b; } Taken; /* left: groups for which there was no room */
static Taken now[2];                             /* the two models. The corners of both lie one behind the other from FIRST up to the slots, what moves in them from MOVERS up */
u32 wind_time, wind_cost, wind_ready;            /* ticks; millionths of a second for the last tick, and to prepare the area */
u32 wind_last, wind_tick, wind_calm;             /* for the tests: when the last tick was, the longest time between two since a test wrote 0 here, 1: no wind */

/* sine of x turns, near enough */
static f32 wave(f32 x) {
    f32 a;
    x -= (f32)(s32)x; if (x < 0) x += 1;
    x = x * 2 - 1; a = x < 0 ? -x : x;             /* -1 .. 1 */
    return -4 * x * (1 - a);
}

static f32 root(f32 x) { __asm__("sqrt.s %0, %0" : "+f"(x)); return x; }

static const Picture *known(const char *t, u32 number) {
    const char *p = t + 16; const u32 *w, *e; u32 i, sum = 0;
    if (number >= *(const u32 *)(t + 8)) return 0;
    for (i = 0; i < number; i++) p += *(const u32 *)p;
    for (w = (const u32 *)(p + 32), e = (const u32 *)(p + 16 + *(const u32 *)(p + 16)); w < e; w++) sum = (sum << 5 | sum >> 27) + *w;
    for (i = 0; i < wind_pictures; i++) if (wind_table[i].sum == sum) return &wind_table[i];
    return 0;
}

static s32 index_of(const void *list, s32 wide, s32 i) { return wide ? ((const u16 *)list)[i] : ((const u8 *)list)[i]; }
static s32 corners_of(const u32 *l) {
    s32 wide = l[4] == 0x1200111A, i, n, most = -1; const char *number = (const char *)l + (l[2] & 0xFFFFFF); const u32 *s;
    for (s = l + 6; *s >> 24 == 4; s++, number += n << wide) for (n = *s & 0xFFFF, i = 0; i < n; i++) if (index_of(number, wide, i) > most) most = index_of(number, wide, i);
    return most + 1;
}

/* copies the corners of a group and finds out how far each may go; 0 if nothing in it moves, else how many do. l: the list as the model has it */
static s32 bend(const Model *m, const Mesh *mesh, const u32 *l, const Picture *p, Bent *b, s32 corners) {
    const Corner *c = (const Corner *)((const char *)l + (l[3] & 0xFFFFFF)); const char *number = (const char *)l + (l[2] & 0xFFFFFF);
    s32 wide = l[4] == 0x1200111A, i, a, n, moves = 0; const u32 *s;

    for (i = 0; i < corners; i++, c++) {
        b[i].u = c->u; b[i].v = c->v; b[i].color = c->color; b[i].side = b[i].up = 255;
        b[i].x = c->x / 32768.0f; b[i].y = c->y / 32768.0f; b[i].z = c->z / 32768.0f;
    }
    /* what a strip shows is known by its middle: the pictures touch each other in the sheet */
    for (s = l + 6; *s >> 24 == 4; s++, number += n << wide) {
        const Kind *k = &wind_kinds[p->first], *e = k + p->count; f32 u = 0, v = 0, low[3], high[3], size = 0, far, slope = 0;
        n = *s & 0xFFFF;
        for (i = 0; i < n; i++) {
            const Bent *q = &b[index_of(number, wide, i)]; u += q->u; v += q->v;
            for (a = 0; a < 3; a++) { f32 x = (&q->x)[a]; if (!i || x < low[a]) low[a] = x; if (!i || x > high[a]) high[a] = x; }
        }
        u *= mesh->u / 512 / n; v *= mesh->v / 512 / n;
        for (a = 0; a < 3; a++) { f32 d = (high[a] - low[a]) * m->scale[a]; size += d * d; }
        size = root(size); far = 13 + size * 0.003f; if (far > size * 0.2f) far = size * 0.2f; /* a tip goes about 13 units, small things less */
        {
            f32 du = (s32)(u / 64) * 64, dv = (s32)(v / 64) * 64; /* a sheet that repeats */
            u -= du; v -= dv;
            for (; k < e; k++) if (u > k->u0 && u < k->u1 && v > k->v0 && v < k->v1) break;
            for (i = 0; i < n; i++) { const Bent *q = &b[index_of(number, wide, i)]; slope += (q->v * mesh->v / 512 - dv - v) * (q->y - (low[1] + high[1]) / 2); }
            for (i = 0; i < n; i++) {
                Bent *q = &b[index_of(number, wide, i)]; f32 f = 0, side = 0, up = 0; s32 x, y;
                if (k < e) {
                    f32 x0 = (q->u * mesh->u / 512 - du - k->u0) / (k->u1 - k->u0), y0 = (q->v * mesh->v / 512 - dv - k->v0) / (k->v1 - k->v0); s32 parts = 0;
                    if (k->root & FROM_LEFT) f += x0, parts++;
                    if (k->root & FROM_RIGHT) f += 1 - x0, parts++;
                    if (k->root & FROM_TOP) f += y0, parts++;
                    if (k->root & FROM_BOTTOM) f += 1 - y0, parts++;
                    if (parts == 2) f *= 0.5f;
                    if (k->type == STIFF && k->root == FROM_TOP && slope > 0) f = 1 - f; /* a vine with its picture upside down still hangs from above */
                    if (k->type == CROWN) f = 1;
                    if (f < 0.05f) f = 0; else if (f > 1) f = 1;
                    if (k->type == TREE || k->type == LEAF) f *= f;
                    f *= far * k->strength * 0.1f; side = k->type == LEAF ? f * 0.6f : k->type == CROWN ? f * 0.4f : f; up = k->type == LEAF ? f * 0.7f : k->type == CROWN ? f * 0.2f : 0;
                }
                x = side * STEP + 0.5f; y = up * STEP + 0.5f; if (x > 254) x = 254; if (y > 254) y = 254;
                if (x < q->side) q->side = x;
                if (y < q->up) q->up = y;
            }
        }
    }
    for (i = 0; i < corners; i++) moves += b[i].side != 0 || b[i].up != 0;
    return moves;
}

/* the first of our corners at this place, or where it would go */
static u16 *place(u16 *slots, const Bent *b, f32 x, f32 y, f32 z) {
    u32 h = (s32)(x * 32768) * 7919 + (s32)(y * 32768) * 104729 + (s32)(z * 32768) * 1299709;
    for (h ^= h >> 15; ; h++) {
        u16 *s = &slots[h & (SLOTS - 1)];
        if (!*s || (b[*s - 1].x == x && b[*s - 1].y == y && b[*s - 1].z == z)) return s;
    }
}

/* a new area: finds its plants */
static void take_over(Taken *k, const Model *m, const char *t, char *lists) {
    const Mesh *mesh = (const Mesh *)((const char *)m + m->at[0]); const Group *group = (const Group *)((const char *)m + m->at[1]);
    u16 *slots = (u16 *)TOP - SLOTS; Bent *b = k == now ? FIRST : now[0].b + now[0].corners, *e = b; Rest *r = k == now ? MOVERS : now[0].rest + now[0].movers;
    s32 i, j, pass, look, moves = 0, some; const Picture *seen[64];

    k->list = 0; k->left = 0; k->b = b;
    if (k == now) now[1].m = 0; /* its corners lay behind the old ones */
    for (i = 0; i < 64; i++) seen[i] = (const Picture *)1;
    for (i = 0; i < SLOTS; i++) slots[i] = 0;
    /* first the plants, then what stands still: a corner that touches it stays, so there are no gaps */
    for (pass = 0; pass < 2; pass++) for (i = 0; i < m->meshes; i++) for (j = mesh[i].first; j < mesh[i].first + mesh[i].groups; j++) {
        u32 *l = (u32 *)(lists + group[j].list); const u32 *own = (const u32 *)((const char *)m + m->at[5] + group[j].list);
        u32 number = ((const u8 *)m + m->at[4])[16 * ((const u8 *)m + m->at[2])[mesh[i].material + group[j].material] + 8]; s32 n;
        if (!THEIRS(own)) continue;
        if (pass) {
            const Corner *c = (const Corner *)((const char *)own + (own[3] & 0xFFFFFF));
            if (THEIRS(l)) for (n = corners_of(own); n > 0; n--, c++) { u16 *s = place(slots, b, c->x / 32768.0f, c->y / 32768.0f, c->z / 32768.0f); if (*s) b[*s - 1].side = b[*s - 1].up = 0; }
            continue;
        }
        if (number >= 64) continue;
        if (seen[number] == (const Picture *)1) seen[number] = known(t, number);
        if (!seen[number] || !THEIRS(l)) continue;
        n = corners_of(own);
        if ((char *)(e + n) > (char *)slots || e - b + n > SLOTS * 3 / 4) { k->left++; continue; }
        if (!(some = bend(m, &mesh[i], own, seen[number], e, n))) continue;
        if (r + moves + some > (Rest *)EXTRA_BASE) { k->left++; continue; }
        moves += some;
        l[0] = 0x02000000 | (((u32)l + (l[2] & 0xFFFFFF)) & 0xFFFFFF); l[4] = l[4] | 0x80; /* the type, now with floats */
        l[1] = 0x10000000 | ((u32)e >> 8 & 0xFF0000); l[2] = 0x01000000 | ((u32)e & 0xFFFFFF); l[3] = l[4]; l[4] = l[5]; l[5] = 0;
        if (!k->list) k->list = l;
        for (look = 0; look < n; look++) {
            u16 *s = place(slots, b, e[look].x, e[look].y, e[look].z);
            if (!*s) *s = e - b + look + 1;
            else { Bent *q = &b[*s - 1]; if (e[look].side < q->side) q->side = e[look].side; if (e[look].up < q->up) q->up = e[look].up; }
        }
        e += n;
    }
    k->rest = r;
    for (; b < e; b++) {
        const Bent *q = &k->b[*place(slots, k->b, b->x, b->y, b->z) - 1]; f32 x = b->x * m->scale[0], z = b->z * m->scale[2];
        if (!q->side && !q->up) continue;
        r->b = b; r->x = b->x; r->y = b->y; r->z = b->z; r->side = (f32)q->side / STEP; r->up = (f32)q->up / STEP;
        /* the wind runs over the area: a corner's turn comes from its place, so corners that lie on each other stay together */
        r->turn = (x + 0.6f * z) / 1500; r->own = (z - 0.4f * x) / 430; r++;
    }
    k->movers = r - k->rest; k->corners = e - k->b;
}

static void blow(const Taken *k, const Model *m) {
    f32 t = wind_time / 30.0f, x = 1 / m->scale[0], y = 1 / m->scale[1], z = 1 / m->scale[2]; const Rest *r = k->rest, *e = r + k->movers;

    for (; r < e; r++) {
        f32 gust = 0.65f + 0.35f * wave(t * 0.11f - r->turn * 0.5f); /* it comes and goes in 9 seconds */
        f32 sway = r->side * gust * (0.35f + 0.5f * wave(t * 0.27f - r->turn) + 0.25f * wave(t * 0.61f - r->own));
        r->b->x = r->x + sway * x; r->b->z = r->z + 0.5f * sway * z;
        if (r->up != 0) r->b->y = r->y + r->up * gust * wave(t * 0.2f - r->own) * y;
    }
}

/* one of the two models of the area is going to be drawn: k is its place in `now`, `at` where the area keeps it */
static void windy(void *area, Taken *k, u32 at) {
    const Model *m = area ? *(const Model **)((char *)area + at) : 0; const char *t = area ? *(const char **)((char *)area + 0x70) : 0; u32 a, look;

    if (!m || !t || *(const u32 *)m->magic != 0x006F6D70 || *(const u32 *)t != 0x484D542E) return;
    a = func_0890DFB8(); look = *(const u32 *)&m->radius + m->at[5] + *(const u32 *)(t + 16);
    if (k == now) {
        wind_cost = 0;
        if (a - wind_last > wind_tick) wind_tick = a - wind_last;
        wind_last = a;
        if (!wind_calm) wind_time++;
    }
    /* the game copies the lists and corners into the memory of the graphics chip and draws from there: a new copy is not ours yet */
    if (k->m != m || k->size != m->size || k->look != look || (k->list && THEIRS(k->list))) {
        take_over(k, m, t, *(char **)((char *)area + at + 4)); k->m = m; k->size = m->size; k->look = look;
        look = func_0890DFB8(); wind_ready = k == now ? look - a : wind_ready + look - a; wind_last += look - a; a = look;
    }
    if (k->list && !wind_calm) blow(k, m);
    wind_cost += func_0890DFB8() - a;
}

static void h_stage(void *area);
HOOK("BOOT.BIN", func_088C7914, h_stage);
/* the second one, too: func_088C7CDC draws it in some areas, in others their own modules do, as single trees */
static void h_stage(void *area) { windy(area, &now[0], 0x50); windy(area, &now[1], 0x1D0); ORIG(func_088C7914)(area); }
#endif
