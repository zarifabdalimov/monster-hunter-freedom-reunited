#ifndef NAMES_H
#define NAMES_H
/* Readable names for the functions of the game that our code calls. New code uses these; the address stays in the symbol, so Ghidra,
 * PPSSPP and the linker (mod/tools/extra.py) still agree. HOOK and ORIG need the symbol itself: they paste it into other names.
 * Included by moves.h, which has the types. */

/* The hunter: actions and motions */
extern void func_09A67778_game_task(void *hunter, s32 group, s32 number, s32 flags); /* of any group; ACTION() is the same by the object's own table */
#define start_action func_09A67778_game_task
extern void func_09A677F8_game_task(void *hunter, s32, s32, s32); /* (p, 0, 4, 0): back to standing */
#define end_action func_09A677F8_game_task
extern void func_088D5C74(void *hunter, s32 id, s32 blend, s32 frame); /* legs and body */
#define play_motion func_088D5C74
#define place_model func_088652DC
extern u8 func_08864408(f32 frame, void *tracks, s32 track); /* the motion is at this frame or later; AT() */
#define motion_at func_08864408
extern u8 func_08864348(f32 frame, void *tracks, s32 track); /* the motion passes this frame now; PASSES() */
#define motion_passes func_08864348
extern void func_09A6F4C0_game_task(void *hunter, s32, s16, s16); /* how the hunter moves in this action, at its start */
#define set_move func_09A6F4C0_game_task
extern void func_08865CEC(void *hunter, s16); /* at the start of a motion, 0 */
#define set_turn func_08865CEC
extern s32 func_09A8AF58_game_task(void *hunter); /* the hunter may start something */
#define may_act func_09A8AF58_game_task
extern s32 func_09A8B000_game_task(void *hunter); /* roll out of an attack, if cross is pressed; 1: it did */
#define roll_out func_09A8B000_game_task
extern void func_09A8BB90_game_task(void *hunter); /* it only puts a flag and a speed back: an attack does not turn, face_stick does */
#define turn_with_stick func_09A8BB90_game_task
extern void func_09A8B478_game_task(void *hunter); /* look at once where the stick points */
#define face_stick func_09A8B478_game_task
extern s32 func_09AA5EB0_game_task(void *hunter);
#define stick_used func_09AA5EB0_game_task
extern s32 func_09A8B690_game_task(void *hunter, u32 side); /* the stick points to the left (0x800000) or right (0x200000) of the hunter */
#define stick_side func_09A8B690_game_task
extern s32 func_09A8B798_game_task(void *hunter, s32 way); /* the stick points ahead (0), left (1) or right (2) of the hunter */
#define stick_ahead func_09A8B798_game_task
extern s32 func_09A8B160_game_task(void *hunter); /* the hop of the lances out of an attack, if cross is pressed; 1: it did */
#define hop_out func_09A8B160_game_task
extern u16 func_088147C8(void *camera); /* where the camera looks; + unk49C: where the stick points */
#define camera_angle func_088147C8
extern s32 func_088D6A1C(void *hunter, s32 skill);
#define has_skill func_088D6A1C
extern void func_09A6A1D0_game_task(void *hunter, s32);
#define add_stamina func_09A6A1D0_game_task
extern void func_09A6A270_game_task(void *hunter, s32); /* what running or the charge of the lance takes, negative */
#define use_stamina func_09A6A270_game_task
extern void func_08865A64(void *hunter, s32 flags); /* 0x8000: the hunter guards; the next action clears them */
#define set_flags func_08865A64
extern s32 func_09A8B190_game_task(void *hunter); /* a step of the lance to where the stick points; 1: it started */
#define step_out func_09A8B190_game_task
extern void func_09A6A498_game_task(void *hunter, s32); /* what a roll or a dash takes, negative */
#define roll_stamina func_09A6A498_game_task
extern void func_09AA6D70_game_task(void *hunter, s32); /* gather with the item, if it is a tool */
#define use_tool func_09AA6D70_game_task
extern void func_09AA7480_game_task(void *hunter, s32); /* use the item that is chosen */
#define use_item func_09AA7480_game_task
extern void func_09A8B618_game_task(void *hunter, s32 ticks); /* skills change it */
#define cannot_be_hit func_09A8B618_game_task

/* Attacks */
extern void func_09B62E48_game_task(void *attacks, void *hunter, s32 row, s32); /* attacks: D_09C18FD0; row R_FIRST.. are those of the weapon */
#define make_attack func_09B62E48_game_task
extern s32 func_09A8B550_game_task(void *hunter, s32 action); /* 1: the blade bounced off and that action starts */
#define bounced func_09A8B550_game_task
extern s32 func_09A8B4D0_game_task(void *hunter, s32 action); /* the same for the lance, which never sticks */
#define lance_bounced func_09A8B4D0_game_task
extern void func_09BADFF8_game_task(void *hunter, s32, s32, s32, s32); /* start an attack, turning with the stick */
#define start_turning func_09BADFF8_game_task
extern s32 func_09BAE130_game_task(void *hunter); /* long sword: the blade bounces off */
#define bounce_off func_09BAE130_game_task
extern void func_09BAE1F8_game_task(Hunter *hunter, s16); /* spirit gauge */
#define add_gauge func_09BAE1F8_game_task
extern s32 func_09BAD868_game_task(void *hunter); /* 1 triangle, 10 circle, 3 both, 4 R; loses presses in the stop of a blow */
#define buttons_pressed func_09BAD868_game_task
extern s32 func_09BA31E8_game_task(void *hunter, s32); /* 1: the blade sticks */
#define after_hit func_09BA31E8_game_task
extern u8 func_088D1BA8(void *hunter); /* great sword */
#define charge_level func_088D1BA8
extern s32 func_09A8B4D0_game_task(void *hunter, s32 action); /* as bounced(), without the stop of the motion: lances */
#define bounced_plain func_09A8B4D0_game_task
extern void func_09BB4D20_game_task(void *hunter); /* gunlance: a shell of the weapon's kind goes off */
#define fire_shell func_09BB4D20_game_task
extern void func_09BB4DA0_game_task(void *hunter); /* gunlance: the sharpness that a shell takes */
#define shell_sharpness func_09BB4DA0_game_task
extern s32 func_09BB4D10_game_task(void *hunter); /* gunlance: sharp enough to shell */
#define can_shell func_09BB4D10_game_task
extern void func_09BB3938_game_task(void *hunter); /* gunlance: the action of wyvern fire, every frame */
#define wyvern_fire func_09BB3938_game_task

/* Arrows and other shots: a list at D_09C18FD0 + 0x502C, each with a table of functions (bow.c) */
extern void func_09B8C5F8_game_task(void *, void *hunter, u16 yaw, u8 row, u8 place, u8 luck, s16 kind); /* an arrow; it becomes the first of the list */
#define make_arrow func_09B8C5F8_game_task
extern void func_09B674C0_game_task(void *, UnkObj_A *, s32, void *); /* gives a shot a new attack: it can hit again */
#define load_attack func_09B674C0_game_task
extern void func_09B8E1C0_game_task(void *shot); /* level of the charge, element, coating */
#define arrow_strength func_09B8E1C0_game_task
extern s32 func_09B67638_game_task(void *shot, s32 flags);
#define set_shot_flags func_09B67638_game_task
extern void func_09B67BB8_game_task(void *shot); /* one frame: speed, place */
#define move_shot func_09B67BB8_game_task
extern void func_09B671B8_game_task(void *shot);
#define set_shot_voice func_09B671B8_game_task
extern void func_09B672F8_game_task(void *shot);
#define delete_shot func_09B672F8_game_task
extern Unk09C18FD0_50A0 *func_09B66C68_game_task(void *all); /* an entry of the list of what is drawn; 0: full */
#define new_drawn func_09B66C68_game_task
extern f32 func_09C3FB70(void *ground, void *at, s32); /* the height of the ground there */
#define ground_height func_09C3FB70
extern s16 func_088DA398(void *hunter, u8 what); /* of his weapon: 0-3, 7 elements, 8 affinity */
#define weapon_value func_088DA398
extern void func_08891474(void *text, s32 x, s32 y, const char *format, ...);
#define draw_text func_08891474
extern void func_08890DE8(void *text, s32 w, s32 h);
#define text_size func_08890DE8
extern u8 func_0884FA5C(void *game, s32); /* the quest does not use up ammunition */
#define endless_items func_0884FA5C
extern s32 func_088D72A4(void *hunter, u16 item, s16 count, u8);
#define remove_item func_088D72A4

/* Sounds, effects, camera, drawing */
extern s32 func_08883B54(void *, s32 bank, s32 id, s32, s32 voice, s32, void *at, s32 far, s32, s32, u8); /* a sound at a place of the world */
#define sound_in_world func_08883B54
extern void func_09C752D0(void *at, s32 kind, f32 scale);
#define explosion func_09C752D0
extern void func_09C8ABE8(void *, s32, s32 kind, s32, f32 scale, void *at); /* 1, 0x1E: a cloud of dust */
#define dust_cloud func_09C8ABE8
extern void func_09C55950(void *hunter, s32 frame, s32 id, s32); /* a sound at a frame of the motion */
#define sound_at func_09C55950
extern void func_09C55E48(void *hunter, s32 frame, s32 foot); /* a foot slides, at a frame */
#define slide_at func_09C55E48
extern void func_09C55F28(void *hunter, s32 frame, s32 foot); /* a step at a frame */
#define step_at func_09C55F28
extern void func_09C55830(void *hunter, s32 frame, s32 id); /* a shout of the hunter at a frame */
#define shout_at func_09C55830
extern void func_09C557E8(void *hunter);
#define roll_sound func_09C557E8
extern s32 func_0888553C(void *, s32, s32, s32, s32); /* one of two sounds by chance; ANY_OF() */
#define one_of func_0888553C
extern void func_09C6F068(f32 size, void *hunter, s32 bone, s32, s32, s32); /* dust where the weapon hits the ground */
#define ground_dust func_09C6F068
extern void func_088D2674(void *hunter, f32 frame, s32 bone, s32); /* 5 and 8 the feet, 1 a step: their dust at a frame of the motion */
#define dust_at func_088D2674
extern void func_09C6EF18(void *hunter, s32 bone, s32); /* 0xD: dust of the feet */
#define small_dust func_09C6EF18
extern void func_09C5F6E0(void *hunter, s32, s32, s32); /* the trail of the blade */
#define blade_trail func_09C5F6E0
#define blade_dust func_09C571D0 /* dust where the blade hits the ground */
extern void func_09CB1C58(void *hunter, s32, f32); /* the glow of a spirit slash */
#define spirit_glow func_09CB1C58
#define start_glow func_09CB4458 /* glow of a charge */
extern void func_09C85BB0(void *hunter, s32 mode); /* gunlance: smoke of a shell (0 to 2) or of wyvern fire (3) */
#define shell_smoke func_09C85BB0
extern void func_09CA7F28(void *hunter, s32 kind); /* gunlance: fire at the muzzle: 0 normal, 2 long, 1 wide, 3 wyvern fire */
#define shell_flash func_09CA7F28
extern void func_09CA8098(void *hunter, s32); /* gunlance: reload, 3 */
#define reload_effect func_09CA8098
extern void func_09CA8190(void *hunter); /* gunlance: the flame before wyvern fire */
#define wyvern_glow func_09CA8190
extern void func_09C60CA0(void *hunter, s32, s32, s32, s32, f32); /* hammer: the glow of the charge, (p, 6, 0, 2, 0, 4.0f) */
#define hammer_glow func_09C60CA0
extern void func_09C6B460(void *hunter, s32);
#define end_effect func_09C6B460
extern void func_08812F90(void *camera, s32, void *hunter); /* camera: D_089CBBE4 */
#define shake_camera func_08812F90
extern void func_0882D6F0(Unk089CBBEC *ui, u16 x, u16 y, u16 w, u16 h, s32 r, s32 g, s32 b);
#define fill_rect func_0882D6F0
extern f32 *func_08865F68(void *hunter, s32);
#define bone_matrix func_08865F68 /* (hunter, bone): 4 rows of 4 floats, in the world */
extern s32 func_0884CBD8(void *layers, s32, void *element, const f32 *place, s32);
#define draw_in_layer func_0884CBD8 /* (D_089CBFFC, layer, element, place, 1): for this frame; the layer calls the element's virtual function 0xC */
extern void func_0884CDE4(void *layers, const void *matrix);
#define set_world func_0884CDE4 /* (D_089CBFFC, matrix): the place of what is drawn next */

extern Unk089CC438 *D_089CC438;
extern Unk09C18FD0 *D_09C18FD0_game_task;
extern void *D_08A62D8C;
extern void *D_089CBBE4;

/* the hunting horn */
extern void func_09BB11B0_game_task(Hunter *, u8 song, u8); /* a song takes effect, and its name is shown */
#define song_effect func_09BB11B0_game_task
extern u8 D_09C0BC38_game_task[0x2F][4];                  /* the songs, the newest note first: 0 any or none, | 0x80 not this one */
extern u8 D_089B7E18[][3];                                /* the three notes of a horn */
extern void func_08883988(void *, s32, s32, s32, s32, s32, s32, s32, s32);
#define menu_sound(n) func_08883988(D_08A62D8C, 0, n, 0, 0, 0, 0, 0, 0)

#endif
