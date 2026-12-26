/* The weapons with new moves of Portable 3rd, and what they share. */
#include "moves.h"
#if MOD_ANY_MOVES

static const Weapon *weapons[13] = {
#if MOD_GREAT_SWORD
    [0] = &great_sword,
#endif
#if MOD_HAMMER
    [2] = &hammer,
#endif
#if MOD_LANCE
    [3] = &lance,
#endif
#if MOD_SWORD_SHIELD
    [4] = &sword_shield,
#endif
#if MOD_DUAL_BLADES
    [6] = &dual_blades,
#endif
#if MOD_LONG_SWORD
    [7] = &long_sword,
#endif
#if MOD_GUNLANCE
    [9] = &gunlance,
#endif
#if MOD_HORN
    [8] = &horn,
#endif
#if MOD_BOW
    [10] = &bow,
#endif
#if MOD_LIGHT_BOWGUN
    [5] = &bowgun,
#endif
#if MOD_HEAVY_BOWGUN
    [1] = &bowgun,
#endif
};

s32 moves_of(s32 type) { return type >= 0 && type < 13 && weapons[type]; }
s32 is_type(Hunter *p, s32 type) { return p->unk1E9 == 0 && p->unk1E8 == type && !IS_AXE_MODEL(p->unk534); }

static const Weapon *of(Hunter *p) {
    return p && p->unk1E9 == 0 && p->unk1E8 < 13 && !IS_AXE_MODEL(p->unk534) ? weapons[p->unk1E8] : 0;
}

s32 moves_row(Hunter *p, s32 row, void **table) {
    const Weapon *w = row >= R_FIRST ? of(p) : 0;
    if (!w || row >= R_FIRST + w->count) return row;
    *table = (void *)w->rows;
    return row - R_FIRST;
}
void moves_tick(Hunter *p) { const Weapon *w = of(p); if (w && w->tick) w->tick(p); }
s32 moves_sounds(Hunter *p) { const Weapon *w = of(p); return w && w->sounds ? w->sounds(p) : 0; }
s32 moves_hand(Hunter *p, s32 hand) { const Weapon *w = of(p); return w && w->hand ? w->hand(p, hand) : hand; }
void moves_gauge(Unk089CBBEC *ui) {
    Hunter *p = (Hunter *)ui->unk530; const Weapon *w = of(p);
    if (w && w->gauge) w->gauge(ui, p);
}
s32 moves_action(Hunter *p) { const Weapon *w = of(p); return w && w->action ? w->action(p) : 0; }
s32 moves_drawn(Hunter *p) { const Weapon *w = of(p); return w && w->drawn ? w->drawn(p) : 0; }
s32 moves_bar(Hunter *p) { const Weapon *w = of(p); return w && w->bar; }

/* the start of a quest and the return to the camp empty the gauge */
extern void func_09A6CF28_game_task(Hunter *);
static void h_reset(Hunter *p);
HOOK("game_task", func_09A6CF28_game_task, h_reset);
static void h_reset(Hunter *p) {
    const Weapon *w = of(p);
    ORIG(func_09A6CF28_game_task)(p);
    if (w && w->reset) w->reset(p);
}

/* what a hit adds to the gauge, or a move takes */
static void h_fill(Hunter *p, s16 add);
HOOK("game_task", func_09BAE1F8_game_task, h_fill);
static void h_fill(Hunter *p, s16 add) {
    const Weapon *w = of(p);
    if (!w || !w->fill || !w->fill(p, add)) ORIG(func_09BAE1F8_game_task)(p, add);
}

/* a guarded blow of middle (0) or great strength (1) pushes the hunter back */
extern void func_09A8D1C0_game_task(Hunter *, s32);
static void h_pushed(Hunter *p, s32 strong);
HOOK("game_task", func_09A8D1C0_game_task, h_pushed);
static void h_pushed(Hunter *p, s32 strong) {
    const Weapon *w = of(p);
    if (!w || !w->pushed || !w->pushed(p, strong)) pushed_as_before(p, strong);
}
void pushed_as_before(Hunter *p, s32 strong) { ORIG(func_09A8D1C0_game_task)(p, strong); }

/* sin by its series */
f32 sine_of(s32 a) {
    f32 x, y;
    a = (s16)a;
    if (a > 0x4000) a = 0x8000 - a; else if (a < -0x4000) a = -0x8000 - a;
    x = a * 9.58738e-5f; y = x * x;
    return x * (1 - y / 6 * (1 - y / 20 * (1 - y / 42)));
}
#else
s32 moves_row(Hunter *p, s32 row, void **table) { return row; }
void moves_tick(Hunter *p) {}
s32 moves_sounds(Hunter *p) { return 0; }
s32 moves_hand(Hunter *p, s32 hand) { return hand; }
void moves_gauge(Unk089CBBEC *ui) {}
s32 moves_action(Hunter *p) { return 0; }
s32 moves_drawn(Hunter *p) { return 0; }
s32 moves_bar(Hunter *p) { return 0; }
#endif
