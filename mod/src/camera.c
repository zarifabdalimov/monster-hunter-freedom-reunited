/* The camera behind the hunter at any height, as in the later games of the series. The game has five views, rows of a table: how high it stands, how
 * far away, what it looks at above the hunter's feet; up and down go one row on. Ours is a place between two rows, which moves as long as the
 * button is held, and the game gets all five rows filled with the blend of them. What it does with a row (walls, the ground, moving there
 * smoothly, the aim of the bow and the bowguns) stays the same. */
#include "../../include/mod_camera.h"
#if MOD_FREE_CAMERA
#include "hook.h"
#include "unk_camera.h"
#include "unk_game.h"

typedef float f32;
typedef int s32;
typedef struct View { f32 lens, up, away, unkC, look, unk14, ground, unk1C; } View; /* ground: not nearer to it than this */

extern Unk089CBBE4 *D_089CBBE4;
extern Unk089CC438 *D_089CC438;
extern View D_08933AE0[6];                     /* row 1 to 4: views 1 to 4; row 5: view 0, the highest; row 0 is something else */
extern void func_08886E50(char *);

enum { VIEWS = 5, UP = 0x10, DOWN = 0x40 };    /* of the D-pad */
#define HELD(c) (*(unsigned short *)((c) + 0xA0 + 0x84))
#define VIEW(c) (*(View **)((c) + 0xA0 + 0x70))
#define SETTLE(c) (*(unsigned char *)((c) + 0xA0 + 0x8D)) /* for so many frames it may pass a wall, as while it turns */
#define DEGREES 2.0f                           /* in a frame; the game turns by 6 to the sides */

static const f32 apart[VIEWS + 1] = { 23, 7, 25, 15, 15, 12 }; /* degrees between one view and the next, ours at both ends included */
static View game[6];                           /* the table as it was */
static f32 camera_place;                       /* -1 (ours) .. 0 (view 0) .. 4 .. 5 (ours) */

static s32 nearest(void) { return camera_place < 0.5f ? 0 : camera_place > 3.5f ? 4 : (s32)(camera_place + 0.5f); }

static void copy(View *to, const View *from) { s32 i; for (i = 0; i < 8; i++) ((s32 *)to)[i] = ((const s32 *)from)[i]; } /* `=` makes lwl, see CLAUDE.md */

/* view n of a table; -1 looks down more steeply than the game does, 5 looks up more */
static void view(View *v, const View *t, s32 n) {
    copy(v, t + (n <= 0 ? 5 : n > 4 ? 4 : n));
    if (n < 0) { v->up += 90; v->away -= 90; }
    if (n > 4) v->look += 90;
}

static void h_camera(char *c);
HOOK("BOOT.BIN", func_08886E50, h_camera);
static void h_camera(char *c) {
    Unk089CBBE4 *g = D_089CBBE4;
    unsigned char *area = (unsigned char *)g->unkA90, own = area[2];
    const View *table = own ? game : (View *)(area + 0x20);
    s32 n, i, from; f32 k; View a, b;

    if (game[1].up == 0) for (i = 0; i < 6; i++) copy(game + i, D_08933AE0 + i);
    if (g->unk14 != nearest()) camera_place = g->unk14; /* the game chose one: a new quest, a loaded state */
    from = camera_place < 0 ? -1 : (s32)camera_place;
    if (from > 4) from = 4;
    k = camera_place - from;
    view(&a, table, from); view(&b, table, from + 1);
    a.up += (b.up - a.up) * k; a.away += (b.away - a.away) * k; a.look += (b.look - a.look) * k; a.ground += (b.ground - a.ground) * k;
    for (i = 1; i < 6; i++) copy(D_08933AE0 + i, &a);

    n = g->unk14;
    area[2] = 1; /* use that table */
    ORIG(func_08886E50)(c);
    area[2] = own;
    g->unk14 = n; /* the press of a button went one view on */

    if (g->unkA8D || !g->unkA88 || VIEW(c) < D_08933AE0 + 1 || VIEW(c) > D_08933AE0 + 5) return; /* aiming, a scene, a narrow place: another camera */
    i = HELD(c) & (UP | DOWN);
    if (i == UP || i == DOWN) {
        s32 lower = (i == UP) == (D_089CC438->unk6ADE1 == 0); /* the option turns it round */
        from = camera_place < 0 ? 0 : (s32)camera_place + 1; /* the gap it is in: */
        if (!lower && camera_place == from - 1 && from > 0) from--; /* on a view, the one above */
        if (from > VIEWS) from = VIEWS;
        camera_place += (lower ? DEGREES : -DEGREES) / apart[from];
        if (camera_place < -1) camera_place = -1;
        if (camera_place > VIEWS) camera_place = VIEWS;
        g->unk14 = nearest();
        SETTLE(c) = 8;
    }
}
#endif
