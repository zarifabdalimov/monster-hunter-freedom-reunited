/* The bowguns of Portable 3rd (its module we04, see CLAUDE.md). New for both: a roll with the gun in the hand, cross to a side out of a shot
 * or out of the blow (the light gun steps, the heavy one rolls), circle out of the blow for a quick shot, the blow on SELECT.
 * The light gun steps back with cross, and once more out of a step. The rolls and hops are the actions of the game with motions of P3. */
#include "moves.h"
#if MOD_LIGHT_BOWGUN || MOD_HEAVY_BOWGUN

enum { HEAVY = 1, LIGHT = 5 };           /* types of weapon */
enum { SMALL = 0, BLOW = 3, MIDDLE = 4, LARGE = 5, RAPID = 8, /* the shots of the game by their recoil */
       QUICK = 0x20, BACK, BACK_BLOW,
       CROUCH, LOAD, FIRE, BIG_FIRE, WAIT, EMPTY, REFUSE, RISE };  /* actions of group 1; these are ours */
enum { ROLL = 0x1C, HOP_L = 0x31, HOP_R = 0x32 }; /* of group 0 */
enum { M_ROLL = 0x3F3, M_RIGHT = 0x3F4, M_LEFT = 0x3F5, M_BACK = 0x3F6, /* P3 0:0b-0:0e */
       M_MIDDLE = ID(1), M_SMALL = ID(5), M_LARGE = ID(8), M_BLOW = ID(0xD), M_RAISE = ID(0x22), M_LEAN = ID(0x23),
       M_CROUCH = ID(0x24), M_RISE, M_WAIT, M_FIRE = ID(0x29), M_BIG_FIRE = ID(0x2C), M_CLICK = ID(0x2F) }; /* those of waiting and firing with two more behind it: aiming up, down. P3 1:22-1:2f have the same numbers */
enum { CROSS = 0x4000, SELECT = 1, DIRECTIONS = 0xF00000, STEP_COST = 75 };
enum { NO_STICK, AHEAD, TO_LEFT, TO_RIGHT, BEHIND };

#define SECOND(p) (*(u8 *)((char *)(p) + 0x7C4))  /* this step came out of a step: no third one */
#define WANTS(p) (*(u8 *)((char *)(p) + 0x7C5))   /* the step that was asked for a little early */
#define DEG(d) ((d) * 65536 / 360)

extern void func_09A9DAC0_game_task(Hunter *, s32);
extern void func_09A9F7E8_game_task(Hunter *, s32);
extern s32 func_09BA42E8_game_task(Hunter *);     /* the light gun fires this ammunition rapidly */
#define fires_rapidly func_09BA42E8_game_task
extern s32 func_09A6F598_game_task(Hunter *, u8); /* the recoil: 0 small, 1 middle, 2 large */
#define recoil func_09A6F598_game_task

static s32 is_gun(Hunter *p) { return (MOD_LIGHT_BOWGUN && is_type(p, LIGHT)) || (MOD_HEAVY_BOWGUN && is_type(p, HEAVY)); }
static s32 mine(Hunter *p) { return p->unk1E6 == D_089CC438->unk28; }

/* where the stick points from the hunter: ahead up to `front` degrees to each side, behind from `rear` */
static s32 stick(Hunter *p, s32 front, s32 rear) {
    s32 a, d;
    if (!(*(u32 *)&p->unk480 & DIRECTIONS)) return NO_STICK;
    a = (s16)(D_089CC438->unk6ADE4 == 1 ? p->unk49C + camera_angle(D_089CBBE4) - p->unk1F4 : p->unk49C - 0x4000);
    d = a < 0 ? -a : a;
    return d < DEG(front) ? AHEAD : d >= DEG(rear) ? BEHIND : a < 0 ? TO_LEFT : TO_RIGHT;
}

static s32 crossed(Hunter *p) { return (p->unk484 & CROSS) && p->unk55A >= STEP_COST; }

static void step(Hunter *p, s32 side, s32 back, s32 second) {
    if (side == TO_LEFT) ACTION(p, 0, HOP_L, 4); else if (side == TO_RIGHT) ACTION(p, 0, HOP_R, 4);
    else if (back) ACTION(p, 1, back, 4); else ACTION(p, 0, ROLL, 4);
    SECOND(p) = second; WANTS(p) = NO_STICK;
}

/* cross out of a shot or out of the blow; 1: it started something */
static s32 leave(Hunter *p, s32 back) {
    s32 light = p->unk1E8 == LIGHT, s;
    if (!crossed(p)) return 0;
    s = light ? stick(p, 45, 135) : stick(p, 60, 181);
    step(p, s, light && s != AHEAD ? back : 0, 0);
    return 1;
}

/* the shot with this ammunition */
static s32 shot(Hunter *p) {
    if (fires_rapidly(p) == 1) return RAPID;
    switch (recoil(p, p->unk55C)) { case 0: return SMALL; case 1: return MIDDLE; }
    return LARGE;
}

#if MOD_HEAVY_BOWGUN
/* The crouched fire of the heavy gun (P3 0x9E4FDA0, 0x9E4704C, 0x9E5033C, 0x9E50804): triangle and circle crouch, circle puts a belt in, circle shoots
 * until the belt is empty, cross stands up. Which ammunition works is written in each gun of P3; ours have no such data, see suits(). */
#define BELT(p) (*(s16 *)((char *)(p) + 0x7C6))   /* rounds left */
#define WAITED(p) (*(s16 *)((char *)(p) + 0x7C8)) /* ticks; not unk468, which the game counts down */
#define CIRCLE(p) (((p)->unk1120 & 1) || (*(u16 *)((char *)(p) + 0x480) & 0x2000)) /* pressed, or held: +0x1124 stays empty with a gun */
extern void func_09AA4CD0_game_task(Hunter *);     /* aiming with a gun while standing: R, stick, up and down */
extern void func_09A8B328_game_task(Hunter *, u16 up, u16 down); /* the pose of the aim, as part of these motions */
extern void func_09B63710_game_task(void *, Hunter *, s32 ammo, s32, s32, f32);
extern void func_088130C4(void *, s32, Hunter *);
#define aim_by_stick func_09AA4CD0_game_task
#define aim_pose func_09A8B328_game_task
#define fire_ammo func_09B63710_game_task
#define shake_screen func_088130C4
extern void *D_08A631A8;                           /* the text of the screen */
extern u8 D_08960B9C[][28], D_089786F8[][32];      /* guns: +0x10 row of clips, +0x18 what it loads; clips by ammunition */

/* rounds of a belt in P3 (0x9E52528), in the order of this game: normal, pierce, pellet, crag, clust, elements, dragon, recovery, poison, paralysis, sleep, tranq, paint, demon, armor */
static const u8 belt[32] = { 30, 30, 30, 20, 20, 20, 20, 20, 20, 9, 9, 9, 3, 3, 3, 20, 20, 20, 20, 3, 4, 4, 6, 4, 6, 4, 6, 4, 3, 3, 1, 1 };
/* guns that both games have, with P3's list as far as the gun loads it here. Bone Shooter (freeze) and both Tigrex Skulls (water, freeze) load none of theirs */
static const struct { u16 gun; u32 ammo; } known[] = {
    { 84, 1 << 2 },                                /* Meteor Cannon, in P3 sleep Lv2 too */
    { 86, 1 << 10 },                               /* Tigrex Howl, in P3 flaming too */
    { 267, 1 << 4 | 1 << 7 },                      /* Ukanlos Cannon, in P3 water and paralysis Lv2 too */
};

/* Our choice for all other guns, NOT a rule of P3 (nothing in its records gives its lists): the highest level it loads of normal, pierce and pellet, and what it holds more of than the plain gun does (crag, clust, elements). */
static s32 suits(Hunter *p) {
    const u8 *gun = D_08960B9C[p->unk4EA], *clip = D_089786F8[gun[0x10]];
    u32 loads = *(const u32 *)(gun + 0x18), ammo = 0, i, k;
    if (p->unk55C >= 32 || p->unk646 == 0) return 0;
    for (i = 0; i < sizeof known / sizeof *known; i++) if (known[i].gun == p->unk4EA) ammo = known[i].ammo & loads;
    if (!ammo) {
        for (i = 0; i < 9; i += 3) for (k = i + 3; k-- > i;) if (loads >> k & 1) { ammo |= 1 << k; break; }
        for (k = 9; k < 20; k++) if ((loads >> k & 1) && clip[k] > (k >= 15 && k < 19 ? 3 : 1)) ammo |= 1 << k;
    }
    return ammo >> p->unk55C & 1;
}

static void show_belt(Hunter *p) { p->unk67C = BELT(p) < p->unk67D ? BELT(p) : p->unk67D; p->unk644 = p->unk67C; }

/* what circle and cross do from these frames on (0: at once, AT is not true for it in the short motion of waiting); 1: something started */
static s32 crouched(Hunter *p, s32 fire, s32 rise) {
    if (!mine(p)) return 0;
    if (CIRCLE(p) && (!fire || AT(p, fire))) { ACTION(p, 1, !BELT(p) ? EMPTY : recoil(p, p->unk55C) == 2 ? BIG_FIRE : FIRE, 5); return 1; }
    if ((p->unk484 & CROSS) && (!rise || AT(p, rise))) { ACTION(p, 1, RISE, 4); return 1; }
    return 0;
}

static void wait(Hunter *p) { /* the aim works only while the hunter stands: lend it the number of that motion */
    u16 motion = p->unk324; u8 ready = p->unk5F3;
    p->unk324 = 0x3E9; p->unk5F3 = 1; aim_by_stick(p); p->unk324 = motion; p->unk5F3 = ready;
    aim_pose(p, M_WAIT + 1, M_WAIT + 2);
}

static void crouch(Hunter *p) {
    switch (p->unk1D5) {
    case 0: p->unk1D5 = 1; WAITED(p) = 0; WANTS(p) = 0; set_move(p, 0, 1, 0); play_motion(p, M_CROUCH, 2, 0); return;
    case 1:
        if (mine(p) && AT(p, 46) && (p->unk1120 & 1)) WANTS(p) = 1; /* P3 keeps circle from frame 50 on and takes it at 148 */
        if (mine(p) && AT(p, 144) && (WANTS(p) || CIRCLE(p)) && suits(p)) { ACTION(p, 1, LOAD, 4); return; }
        if (!PLAYING(p)) { p->unk1D5 = 2; play_motion(p, M_WAIT, 0, 0); }
        return;
    }
    wait(p);
    if (!mine(p)) return;
    if (!suits(p)) ACTION(p, 1, REFUSE, 4); else if (CIRCLE(p) || ++WAITED(p) > 1800) ACTION(p, 1, LOAD, 4);
}

static void load(Hunter *p) {
    if (p->unk1D5 == 0) {
        p->unk1D5 = 1; WAITED(p) = 0; set_move(p, 0, 1, 0); if (p->unk324 != M_WAIT) play_motion(p, M_WAIT, 0, 0);
        BELT(p) = belt[p->unk55C]; if (p->unk646 != 0xFF && p->unk646 < BELT(p)) BELT(p) = p->unk646;
        show_belt(p);
    }
    wait(p);
    if (++WAITED(p) > 10) crouched(p, 0, 0);
}

static void fire(Hunter *p, s32 big) {
    s32 motion = big ? M_BIG_FIRE : M_FIRE;
    if (p->unk1D5 == 0) { p->unk1D5 = 1; set_move(p, 0, 1, 0); aim_pose(p, motion + 1, motion + 2); play_motion(p, motion, 0, 0); return; }
    if (p->unk1D5 == 1 && AT(p, 4)) {
        p->unk1D5 = 2; p->unk320 = p->unk1F4;
        if (mine(p)) shake_screen(D_089CBBE4, 1, p);
        fire_ammo(D_09C18FD0_game_task, p, p->unk55C, 0xE, 0, 1.0f);
        BELT(p)--; show_belt(p);
        if (mine(p) && !endless_items(D_089CC438, 1)) remove_item(p, D_089CC438->unk6AEA6[p->unk686].unk0, -1, 0);
        p->unk642 = p->unk646; p->unk645 = p->unk67D;
    }
    if (!PLAYING(p)) { ACTION(p, 1, WAIT, 5); return; }
    if (p->unk1D5 == 2) crouched(p, big ? 92 : 42, big ? 82 : 24);
}

static void click(Hunter *p, s32 rise) {
    if (p->unk1D5 == 0) { p->unk1D5 = 1; set_move(p, 0, 1, 0); aim_pose(p, M_WAIT + 1, M_WAIT + 2); play_motion(p, M_CLICK, 0, 0); } /* P3 has 1:30, 1:31 for this aim: no room in the motion file */
    else if (!PLAYING(p)) ACTION(p, 1, rise ? RISE : WAIT, 5);
}

static void rise(Hunter *p) {
    if (p->unk1D5 == 0) { p->unk1D5 = 1; set_move(p, 0, 1, 0); play_motion(p, M_RISE, 2, 0); }
    else if (!PLAYING(p)) end_action(p, 0, 8, 0);
    else if (mine(p) && AT(p, 28) && (u8)may_act(p)) leave(p, 0);
}
static void waiting(Hunter *p) {
    if (p->unk1D5 == 0) { p->unk1D5 = 1; set_move(p, 0, 1, 0); play_motion(p, M_WAIT, 0, 0); }
    wait(p); crouched(p, 0, 0);
}

/* the number of rounds in the belt, below those of the clip */
static void gauge(Unk089CBBEC *ui, Hunter *p) {
    if (p->unk298 != 1 || p->unk299 < LOAD || p->unk299 > EMPTY || !is_type(p, HEAVY)) return;
    text_size(D_08A631A8, 10, 12); draw_text(D_08A631A8, 112, 36, "%d", BELT(p));
}
#endif

/* our actions of group 1: the gun goes up again after the blow; back with the gun */
static void quick(Hunter *p) {
    if (p->unk1D5 == 0) { p->unk1D5 = 1; set_move(p, 0, 1, 0); play_motion(p, M_RAISE, 2, 0); }
    else if (!PLAYING(p)) ACTION(p, 1, shot(p), 5);
}

static void ahead(Hunter *p, f32 side, f32 front) {
    f32 s = sine_of(p->unk1F4), c = sine_of(p->unk1F4 + 0x4000);
    p->unk200 += c * side + s * front; p->unk208 += c * front - s * side;
}

/* the second step: from frame 36 of P3, asked for 6 before */
static s32 again(Hunter *p) {
    if (!mine(p) || SECOND(p) || !(u8)may_act(p)) return 0;
    if (AT(p, 26) && !WANTS(p) && crossed(p)) { s32 s = stick(p, 45, 135); WANTS(p) = s == TO_LEFT || s == TO_RIGHT ? s : BEHIND; }
    if (!AT(p, 32) || !WANTS(p)) return 0;
    step(p, WANTS(p), BACK, 1);
    return 1;
}

static void back(Hunter *p, s32 blow) {
    switch (p->unk1D5) {
    case 0:
        p->unk1D5 = blow ? 1 : 2; p->unk468 = 0; p->unk3F4 = 0;
        cannot_be_hit(p, blow ? 12 : 6); set_move(p, 0, 0, 0); roll_stamina(p, -STEP_COST); roll_sound(p);
        if (blow) play_motion(p, M_LEAN, 0, 4); else play_motion(p, M_BACK, 2, 4);
        return;
    case 1:
        if (!PLAYING(p)) { p->unk1D5 = 2; play_motion(p, M_BACK, 0, 10); }
        break;
    default:
        if (!PLAYING(p)) { end_action(p, 0, 8, 0); return; }
        if (again(p)) return;
        break;
    }
    if (!AT(p, 28)) ahead(p, 0, has_skill(p, 0xBC) == 1 ? -18 : -8);
}

/* Frames from which something may follow are 4 less than in P3: what we ask for begins two ticks later. The shots have the numbers of P3, whose motions start 4 later. */
static s32 action(Hunter *p) {
    f32 from;
    switch (p->unk299) {
    case QUICK: quick(p); return 1;
    case BACK: back(p, 0); return 1;
    case BACK_BLOW: back(p, 1); return 1;
#if MOD_HEAVY_BOWGUN
    case CROUCH: crouch(p); return 1;
    case LOAD: load(p); return 1;
    case FIRE: fire(p, 0); return 1;
    case BIG_FIRE: fire(p, 1); return 1;
    case WAIT: waiting(p); return 1;
    case EMPTY: click(p, 0); return 1;
    case REFUSE: click(p, 1); return 1;
    case RISE: rise(p); return 1;
#endif
    case MIDDLE: case SMALL: case LARGE: case RAPID:
        if (p->unk1D5 == 0 || !mine(p) || (p->unk299 == RAPID && p->unk1D7 > 1)) return 0;
        switch (p->unk324) { case M_SMALL: from = 26; break; case M_MIDDLE: from = 84; break; case M_LARGE: from = 110; break; default: return 0; }
        return AT(p, from) && PLAYING(p) && (u8)may_act(p) && leave(p, BACK);
    case BLOW:
        if (p->unk324 != M_BLOW || !mine(p) || !AT(p, 44) || AT(p, 66) || !(u8)may_act(p)) return 0;
        if (p->unk1120 == 1 && p->unk67C) { ACTION(p, 1, QUICK, 4); return 1; }
        return leave(p, BACK_BLOW);
    }
    return 0;
}

static s32 drawn(Hunter *p) {
    if (crossed(p)) { /* he does not turn to the stick */
        step(p, 0, p->unk1E8 == LIGHT && stick(p, 60, 60) != AHEAD ? BACK : 0, 0);
        return 1;
    }
    if (MOD_HEAVY_BOWGUN && p->unk1E8 == HEAVY && p->unk1120 == 3) { ACTION(p, 1, CROUCH, 4); return 1; }
    if ((p->unk484 & SELECT) && p->unk564 == 0 && !(p->unk614 & 0x1000)) { ACTION(p, 1, BLOW, 4); return 1; }
    return 0;
}

/* the roll and the hops of the game, with the gun in the hand */
#define DRAWN(p) (p->unk410 & 8)
static void h_roll(Hunter *p, s32 kind);
HOOK("game_task", func_09A9DAC0_game_task, h_roll);
static void h_roll(Hunter *p, s32 kind) {
    s32 first = p->unk1D5 == 0 && kind == 0 && DRAWN(p) && is_gun(p);
    ORIG(func_09A9DAC0_game_task)(p, kind);
    if (first) play_motion(p, M_ROLL, 2, 0);
}

static void h_hop(Hunter *p, s32 right);
HOOK("game_task", func_09A9F7E8_game_task, h_hop);
static void h_hop(Hunter *p, s32 right) {
    s32 first = p->unk1D5 == 0, light = DRAWN(p) && p->unk1E8 == LIGHT && is_gun(p);
    if (light && !first) {
        if (PLAYING(p) && again(p)) return;
        if (AT(p, 10) && !AT(p, 28)) ahead(p, right ? 4 : -4, 0);
    }
    ORIG(func_09A9F7E8_game_task)(p, right);
    if (light && first) play_motion(p, right ? M_RIGHT : M_LEFT, 2, 4);
}

/* P3's tables at 0x9E53350 (light) and 0x9E53840 (heavy): this game has no dust for these motions with a gun */
static void dust(Hunter *p, s32 light) {
    s32 body = 0;
    switch (p->unk324) {
    case M_ROLL: body = 20; break;
    case M_RIGHT: if (light) { dust_at(p, 20, 5, 1); dust_at(p, 22, 8, 1); } else body = 18; break;
    case M_LEFT: if (light) { dust_at(p, 24, 5, 1); dust_at(p, 18, 8, 1); } else body = 16; break;
    case M_CROUCH: if (!light) { dust_at(p, 62, 8, 0); dust_at(p, 118, 7, 0); dust_at(p, 118, 5, 1); } break;
    case M_RISE: if (!light) dust_at(p, 62, 8, 0); break;
    case M_BACK: dust_at(p, 22, 5, 1); dust_at(p, 18, 8, 1); break;
    }
    if (body && PASSES(p, body)) small_dust(p, 0xA, 0xB);
}

/* Frames of P3; its sounds 41, 11 and 8 are the shouts 0x3F, 0x41 and 0x3E of the rolls here. */
static s32 sounds(Hunter *p) {
    s32 voice = ANY_OF(0x23, 2, 0x24, 2), light = p->unk1E8 == LIGHT;
    dust(p, light);
    switch (p->unk324) {
    case M_ROLL:
        sound_at(p, 6, voice, 0); shout_at(p, 4, 0x3F); shout_at(p, 28, 0x41);
        slide_at(p, 4, 3); slide_at(p, 46, 0); step_at(p, 20, 0); step_at(p, 52, 2);
        return 1;
    case M_RIGHT:
        if (light) break;
        sound_at(p, 2, voice, 0); shout_at(p, 4, 0x3F); shout_at(p, 22, 0x41);
        step_at(p, 46, 0); step_at(p, 74, 3); slide_at(p, 40, 0); slide_at(p, 48, 1); slide_at(p, 76, 1);
        return 1;
    case M_LEFT:
        if (light) break;
        sound_at(p, 4, voice, 0); shout_at(p, 6, 0x3F); shout_at(p, 22, 0x41);
        step_at(p, 24, 0); step_at(p, 62, 3); slide_at(p, 68, 0);
        return 1;
    case M_BACK: break;
    case M_RAISE: case M_LEAN: return 1;
    case M_CROUCH: /* the sounds of the gun: 6, 89, 9, 5, 3 of P3 are 3, 0xD, 0xE, 4, 5 here; its 8 has none */
        sound_at(p, 22, 3, 0); sound_at(p, 26, 5, 0); sound_at(p, 82, 0xD, 0); sound_at(p, 96, 0xE, 0); sound_at(p, 118, 1, 0);
        slide_at(p, 6, 2); slide_at(p, 70, 3); shout_at(p, 120, 0x3E); step_at(p, 74, 2); step_at(p, 122, 3);
        return 1;
    case M_RISE:
        sound_at(p, 18, 0xD, 0); sound_at(p, 32, 0xE, 0); sound_at(p, 40, 5, 0); slide_at(p, 62, 2); step_at(p, 64, 3);
        return 1;
    case M_FIRE: sound_at(p, 24, 5, 0); return 1;
    case M_BIG_FIRE: shout_at(p, 8, 0x3E); sound_at(p, 24, 5, 0); step_at(p, 74, 3); return 1;
    case M_CLICK: sound_at(p, 8, 8, 0); return 1;
    case M_WAIT: return 1;
    default: return 0;
    }
    sound_at(p, 4, voice, 0); shout_at(p, 20, 0x3E); slide_at(p, 6, 0); slide_at(p, 26, 1); slide_at(p, 50, 1); step_at(p, 24, p->unk324 == M_BACK ? 2 : 0);
    return 1;
}

#if MOD_HEAVY_BOWGUN
const Weapon bowgun = { .sounds = sounds, .action = action, .drawn = drawn, .gauge = gauge };
#else
const Weapon bowgun = { .sounds = sounds, .action = action, .drawn = drawn };
#endif
#endif
