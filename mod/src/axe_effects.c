/* When the Switch Axe shows its effects, and which: as we08 of Portable 3rd does (0x9E4A1DC glow, 0x9E4B954 and 0x9E4C654 modes,
 * 0x9E4BEA0 cuts, 0x9E4CE88 stab, 0x9E4D45C blast). The player of effects is effects.c. */
#include "moves.h"
#include "effects.h"
#if MOD_AXE_EFFECTS

/* What the phial changes: the colors, 0xAABBGGRR, and some effects of the set. 0 power, 1 element, 2 to 5 the others of P3 in its order.
 * Phial 3 has effects of its own instead of colored ones. An element blast is 5 for fire; P3 takes 6, 10, 13 to 17 for the other elements. */
typedef struct Phial { u32 glow, sparks, burst, smoke; u8 glowId, sparksId, burstId, smokeId, blastId; } Phial;
static const Phial phials[] = {
    { 0xFF0000FF, 0xFF82C8FF, 0xFF0000C8, 0xFF232364, 7, 8, 0, 1, 2 }, { 0xFF326400, 0xFF82C8B4, 0xFF3C5000, 0xFF1E3C0A, 7, 8, 0, 1, 5 },
    { 0xFF1E96AA, 0xFF82C8FF, 0xFF1E96AA, 0xFF1E4664, 7, 8, 0, 1, 15 }, { 0, 0, 0, 0, 9, 0xFF, 3, 4, 14 },
    { 0xFFC85000, 0xFF82C882, 0xFFC85000, 0xFF551E0A, 7, 8, 0, 1, 18 }, { 0xFFA0006E, 0xFFFA96DC, 0xFF821C6E, 0xFF461E32, 7, 8, 0, 1, 16 } };
static const Phial *phial_of(Hunter *p) { return &phials[0]; } /* the one place that knows the phial of the axe: all have power until they have phials */

enum { ROOT = 1, RIGHT = 14, LEFT = 18 }; /* bones: the hands of FU; P3 has 0, 7, 11 */
enum { OUT = 0xB, LOCK = 0xC };           /* smoke when the parts open, sparks when they lock */
typedef struct Start { u8 slot, frame, number, bone, how; f32 place[3], turn[3]; } Start;
static const Start starts[] = {
    { 0x29, 12, OUT, RIGHT, AT_SPAWN, { 20, 0, 200 } }, { 0x29, 92, LOCK, RIGHT, AT_START, { 20, 0, 200 }, { 0, 180, -40 } },
    { 0x28, 64, LOCK, RIGHT, AT_START, { 25, 0, 140 }, { 0, 25, 0 } },
    { 0x2A, 34, LOCK, RIGHT, AT_START, { 25, 0, 150 }, { 0, 50, -120 } },
    { 0x2B, 16, OUT, RIGHT, AT_SPAWN, { 25, 0, 170 } }, { 0x2B, 36, LOCK, RIGHT, AT_START, { 25, 0, 170 } },
    { 0x19, 66, OUT, RIGHT, AT_SPAWN, { 20, 0, 100 } }, { 0x19, 104, LOCK, RIGHT, AT_START, { 25, 0, 200 }, { 0, 140, -20 } } };
static const u8 cuts[][2] = { { 0x14, 38 }, { 0x15, 48 }, { 0x1D, 20 } }; /* with the sword: the glow runs along the blade */

static void glow(Hunter *p, const Phial *f, s32 left, s32 end) {
    static const f32 place[2][3] = { { 10, 0, 65 }, { -23, 10, 65 } }, turn[2][3] = { { 0, 0, 0 }, { -20, -40, 0 } };

    effect_start(p, f->glowId, left ? LEFT : RIGHT, FOLLOWS, place[left], turn[left], f->glow, end, 5);
    if (f->sparksId != 0xFF) effect_start(p, f->sparksId, left ? LEFT : RIGHT, FOLLOWS, place[left], turn[left], f->sparks, end, 5);
}

void axe_effects(Hunter *p) {
    static const f32 none[3] = { 0, 0, 0 }, burst[3] = { -10, 5, 5 }, smoke[3] = { -21, 10, 10 }, blast[3] = { -30, 180, 155 }, down[3] = { -10, 0, 0 };
    const Phial *f = phial_of(p); s32 slot = p->unk324 - ID(0), i;

    if (slot != 0x16 && slot != 0x17 && slot != 0x19) effect_stop(p, 5); /* whatever ended the discharge */
    if (!PLAYING(p)) return;
    for (i = 0; i < sizeof cuts / sizeof *cuts; i++) if (slot == cuts[i][0] && PASSES(p, cuts[i][1])) glow(p, f, 0, 7);
    for (i = 0; i < sizeof starts / sizeof *starts; i++) if (slot == starts[i].slot && PASSES(p, starts[i].frame))
        effect_start(p, starts[i].number, starts[i].bone, starts[i].how, starts[i].place, starts[i].turn, 0, 0, 0);
    if (slot == 0x16) {
        if (PASSES(p, 30)) effect_start(p, f->burstId, LEFT, FOLLOWS, burst, none, f->burst, 0, 0);
        if (PASSES(p, 40)) effect_start(p, f->smokeId, LEFT, FOLLOWS, smoke, none, f->smoke, 20, 0);
        if (PASSES(p, 42)) glow(p, f, 1, -1);
        if (PASSES(p, 112)) effect_stop(p, 5);
    }
    if (slot == 0x19) {
        if (PASSES(p, 10)) effect_stop(p, 5);
        if (PASSES(p, 12)) effect_start(p, f->blastId, ROOT, AT_START, blast, down, 0, 0, 0);
    }
}
#else
void axe_effects(Hunter *p) {}
#endif
