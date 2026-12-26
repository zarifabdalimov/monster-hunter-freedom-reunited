/* Plants that wave in the wind. A stage is one model of the game, drawn from fixed vertices, and its plants are flat cards with a picture. In Pokke all
 * of them are one group of the model with one picture sheet, so the place of a corner in the sheet says what it belongs to and how far it is
 * from the root. The group gets vertices of our own, with places as floats (those of the game are steps of 1.8, too rough for something
 * slow), its display list is turned to them, and each frame they are bent anew. The game goes on drawing it as before. */
#include "../../include/mod_wind.h"
#if MOD_WIND
#include "hook.h"
#include "unk_stage.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef unsigned short u16;

extern Unk09A4F060 *D_09A4F060;
extern void func_088C7914(void *);               /* the first model of an area is drawn */

typedef struct Model { char magic[4], version[4]; u32 size; f32 radius, scale[3]; u16 meshes, materials; u32 at[8]; } Model; /* at: meshes, groups, .., 5: display lists */
typedef struct Group { unsigned char material, unk1; u16 unk2; u32 list, unk8, unkC; } Group;
typedef struct Corner { u16 u, v, color; short x, y, z; } Corner; /* vertex type 0x11A */
typedef struct Bent { u16 u, v, color, unused; f32 x, y, z; } Bent; /* 0x19A: the same with floats */
typedef struct Rest { f32 x, y, z, side, up, turn, own; } Rest;   /* place without wind, how far it goes, when its turn is */

/* a part of the picture sheet in 1/64, the edge where the tips are, how far a tip moves, to the side and up and down */
enum { TOP, LEFT };
typedef struct Kind { unsigned char u0, v0, u1, v1, tip, bend; f32 side, up; } Kind; /* bend 1: stiff like a branch; 2: more and more to the tip */
typedef struct Stage { u32 size; u16 meshes, group, corners; const Kind *kinds; } Stage;

static const Kind pokke[] = {
    { 32, 0, 64, 16, TOP, 1, 13, 0 },              /* grass, about 65 high */
    { 32, 16, 64, 32, LEFT, 2, 15, 0 },            /* flowers, 100; they lie in the sheet */
    { 0, 0, 16, 32, TOP, 2, 8, 9 },                /* branches, 200 long; the trunk is at the lower edge */
    { 0, 32, 16, 64, TOP, 2, 16, 0 },              /* the conifers behind, 1000 */
    { 16, 32, 32, 61, TOP, 2, 14, 0 },             /* and those nearer, 800 */
    { 0 },                                         /* trunks, snow and embers stay */
};
static const Stage stages[] = { { 0x45BE0, 22, 8, 1176, pokke } };

/* a list begins: 14 places count from here, 10 upper byte 0, 02 numbers, 01 corners, 12 type, 9B; the caller set the upper byte of the list before */
enum { CORNERS = 1200, OLD_TYPE = 0x1200111A, NEW_TYPE = 0x1200119A };
#define THEIRS(l) ((l)[0] == 0x14000000 && (l)[4] == OLD_TYPE)
#define OURS(l) ((l)[3] == NEW_TYPE)
static Bent bent[CORNERS] __attribute__((aligned(16)));
static Rest rest[CORNERS];
static u32 wind_time;

/* sine of x turns, near enough */
static f32 wave(f32 x) {
    f32 a;
    x -= (f32)(s32)x; if (x < 0) x += 1;
    x = x * 2 - 1; a = x < 0 ? -x : x;             /* -1 .. 1 */
    return -4 * x * (1 - a);
}

/* the loaded model gets our vertices */
static void take_over(const Stage *s, Model *m, u32 *list) {
    const Corner *c = (const Corner *)((char *)list + (list[3] & 0xFFFFFF));
    const u16 *number = (const u16 *)((char *)list + (list[2] & 0xFFFFFF));
    const u32 *strip;
    s32 i, n;

    for (i = 0; i < s->corners; i++, c++) {
        Rest *r = &rest[i];
        bent[i].u = c->u; bent[i].v = c->v; bent[i].color = c->color;
        bent[i].x = r->x = c->x / 32768.0f; bent[i].y = r->y = c->y / 32768.0f; bent[i].z = r->z = c->z / 32768.0f;
        r->side = r->up = 0;
        /* the wind runs over the village: a corner's turn comes from its place, so corners that lie on each other stay together */
        r->turn = (r->x * m->scale[0] + 0.6f * r->z * m->scale[2]) / 1500; r->own = (r->z * m->scale[2] - 0.4f * r->x * m->scale[0]) / 430;
    }
    /* what a strip shows is known by its middle: the pictures touch each other in the sheet */
    for (strip = list + 6; *strip >> 24 == 4; strip++, number += n) {
        const Kind *k; f32 u = 0, v = 0;
        n = *strip & 0xFFFF;
        for (i = 0; i < n; i++) { u += bent[number[i]].u / 512.0f; v += bent[number[i]].v / 512.0f; }
        u /= n; v /= n;
        for (k = s->kinds; k->u1; k++) if (u > k->u0 && u < k->u1 && v > k->v0 && v < k->v1) break;
        if (k->u1) for (i = 0; i < n; i++) {
            const Bent *b = &bent[number[i]];
            f32 far = k->tip == TOP ? (k->v1 - b->v / 512.0f) / (k->v1 - k->v0) : (k->u1 - b->u / 512.0f) / (k->u1 - k->u0);
            if (far < 0.05f) far = 0; else if (far > 1) far = 1;
            if (k->bend == 2) far *= far;
            rest[number[i]].side = k->side * far; rest[number[i]].up = k->up * far;
        }
    }
    list[0] = 0x02000000 | (((u32)list + (list[2] & 0xFFFFFF)) & 0xFFFFFF);
    list[1] = 0x10000000 | ((u32)bent >> 8 & 0xFF0000); list[2] = 0x01000000 | ((u32)bent & 0xFFFFFF); list[3] = NEW_TYPE; list[4] = list[5]; list[5] = 0;
}

static void blow(const Stage *s, const Model *m) {
    f32 t = wind_time / 30.0f, x = 1 / m->scale[0], y = 1 / m->scale[1], z = 1 / m->scale[2];
    s32 i;

    for (i = 0; i < s->corners; i++) {
        const Rest *r = &rest[i]; f32 gust, sway;
        if (r->side == 0) continue;
        gust = 0.65f + 0.35f * wave(t * 0.11f - r->turn * 0.5f); /* it comes and goes in 9 seconds */
        sway = gust * (0.35f + 0.5f * wave(t * 0.27f - r->turn) + 0.25f * wave(t * 0.61f - r->own));
        bent[i].x = r->x + r->side * sway * x; bent[i].z = r->z + r->side * 0.5f * sway * z;
        if (r->up != 0) bent[i].y = r->y + r->up * gust * wave(t * 0.2f - r->own) * y;
    }
}

static void h_stage(void *area);
HOOK("BOOT.BIN", func_088C7914, h_stage);
static void h_stage(void *area) {
    Model *m = area ? *(Model **)((char *)area + 0x50) : 0;
    u32 i;

    if (m && *(u32 *)m->magic == 0x006F6D70) for (i = 0; i < sizeof stages / sizeof *stages; i++) if (m->size == stages[i].size && m->meshes == stages[i].meshes) {
        /* the game copies the lists and corners into the memory of the graphics chip and draws from there */
        u32 *list = (u32 *)(*(char **)((char *)area + 0x54) + ((Group *)((char *)m + m->at[1]))[stages[i].group].list);
        if (THEIRS(list)) take_over(&stages[i], m, list);
        if (OURS(list)) { wind_time++; blow(&stages[i], m); }
    }
    ORIG(func_088C7914)(area);
}
#endif
