/**
 *    Name:        system/object_helpers.cpp
 *    Description: the stage, scene and effect objects' shared helpers (mostly object_methods members), and the
 *                 class-0x08 and class-0x04 object loops that step every object by its type; also the debug
 *                 life chords, the linked game's score records and the glide bonus's score
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The two class-0x0C objects a super's lock attaches to a player: player 1's and player 2's. */
static constexpr uint32_t ACTION_LOCK_OBJECT_P1 = 0xFFFF210Eu;
static constexpr uint32_t ACTION_LOCK_OBJECT_P2 = 0xFFFF218Eu;

/* Advances the animation and does the class dispatch: the code the original has at fifteen addresses (the
   *_obj_anim_advance_and_cull members); obj_anim_advance_and_cull is the same with 20 cycles in place of
   18. */
static uint32_t anim_advance_and_dispatch(ram_ptr<struct object> object, uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return object_methods(object).obj_class_dispatch(frame_slot);
}

/* Advances the animation and hands back its 'frame_word': the code the original has at three addresses
   (stage_obj_01_anim_advance_ret, obj_anim_advance_keep_frame_word, player_effect_3a_anim_advance_ret). 'frame_word'
   the frame word anim::advance leaves, returned (the original's D1). */
static uint32_t anim_advance_ret(ram_ptr<struct actor> actor, uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(10);
	anim::advance(actor, frame_word, ignored);
	return frame_word;
}

/* Once (stage_script_pick_step 0), picks at random a script for the stage out of the table 0x024F30 into
   stage_script_ptr: by the stage's owner's row (0x01AAD0) when a random bit of 0x5555 is set or in a draw game,
   else by player 1's saved character's row (0x01ACD0). 'pick_mask' random draw's taps, then the 0x5555 bit mask the
   pick tests (the original's D1). */
void stage_script_random_pick(uint32_t pick_mask)
{
	const uint8_t pick_step = stage_script_pick_step;
	cycles((pick_step == 0u) ? 22 : 20);
	if (pick_step != 0u)
	{
		cycles(16);
		return;
	}
	stage_script_pick_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t random = rng(pick_mask, zero);
	set_low_word(pick_mask, 0x5555u);
	const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((pick_mask & bit) != 0u ? 24 : 26);
	bool by_owner = true;
	if ((pick_mask & bit) == 0u)
	{
		const uint8_t draw = draw_game;
		cycles((draw != 0u) ? 22 : 20);
		by_owner = draw != 0u;
	}
	uint16_t stage_char = 0;
	uint32_t rows = 0;
	if (by_owner)
	{
		stage_char = stage_owner_char;
		rows = object_helpers_stage_script_random_pick_data_ADDRESS;
		cycles(24);
	}
	else
	{
		stage_char = saved_stage_char_p1;
		rows = stage_script_random_pick_data_2_ADDRESS;
		cycles(34);
	}
	const uint32_t row = rows + (uint16_t)((uint32_t)stage_char << 5);
	cycles(46);
	uint32_t ignored = 0;
	random = rng(ignored, zero);
	stage_script_ptr = stage_script_random_pick_data_ADDRESS + (int16_t)TABLE16(stage_script_random_pick_data, (uint32_t)(int16_t)(DATA16(row + (random & 0x1Eu)) * 2u));
	cycles(96);
}

/* Starts a super's effect: activates the player's class-0x0C object (ACTION_LOCK_OBJECT_P1/P2) as its owner's,
   holds the player, empties its super meter and requests the sounds 0xC9 and 0xCA on its side. 'sound_id' sound
   request word, set to the super effect's sound (the original's D1). 'effect_object' left holding the action-lock
   effect object's address (the original's A4). */
void super_effect_start(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &effect_object)
{
	uint32_t effect = ACTION_LOCK_OBJECT_P1;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 30 : 28);
	if (index != PLAYER_1)
	{
		effect = ACTION_LOCK_OBJECT_P2;
		cycles(8);
	}
	mem_write8(effect, 1u);
	player->hold_gate = 1u;
	mem_write16(effect + 0x26u, address_of(player));
	player->special_meter = 0u;
	sound_id = 0xC900CAu;
	cycles(82);
	effect_object = effect;
	sound_req_player_saved(player, sound_id, sound_pan, third, effect_object);
}

/* With either player's action locked, steps the players' class-0x0C objects that are active. 'offset_y' register
   word handed back with the lock effect's y offset in its low word (the original's D2). */
uint32_t action_lock_objects_step(uint32_t offset_y)
{
	const uint8_t locked = players[0]->action_lock | players[1]->action_lock;
	cycles((locked == 0u) ? 34 : 32);
	if (locked == 0u)
	{
		cycles(16);
		return offset_y;
	}
	const uint8_t p1_active = classc_obj0_active;
	cycles((p1_active == 0u) ? 22 : 20);
	if (p1_active != 0u)
	{
		cycles(26);
		offset_y = action_lock_object_step(offset_y, pointer_to(ACTION_LOCK_OBJECT_P1));
	}
	const uint8_t p2_active = classc_obj1_active;
	cycles((p2_active == 0u) ? 22 : 20);
	if (p2_active == 0u)
	{
		cycles(16);
		return offset_y;
	}
	cycles(18);
	return action_lock_object_step(offset_y, pointer_to(ACTION_LOCK_OBJECT_P2));
}

/* A locked player's attached object: on its first step places itself at the player, offset by the player's
   character (the x and y of the table 0x028036, x mirrored unless the player faces left), takes its facing and
   its animation (0x0280B6); then its step (action_lock_object_anim_step). Hands back 'offset_y' with the y offset in its
   low word when it set it. 'lock_object' the player's class-0x0C object being stepped (the original's A6).
   'offset_y' register word handed back with the effect's y offset in its low word (the original's D2). */
uint32_t action_lock_object_step(uint32_t offset_y, ram_ptr<struct actor> lock_object)
{
	const ram_ptr<struct object> effect(lock_object);
	const uint32_t owner = (int16_t)effect->owner;
	cycles((effect->state != 0u) ? 38 : 40);
	if (effect->state != 0u)
	{
		action_lock_object_anim_step(owner, lock_object);
		return offset_y;
	}
	effect->state += 2u;
	effect->onscreen = 1u;
	effect->pos_x = mem_read16(owner + 6u);
	effect->pos_y = mem_read16(owner + 0xAu);
	const uint16_t character_x2 = (uint16_t)((uint32_t)mem_read8(owner + 0x391u) << 2);
	uint16_t offset_x = action_lock_object_step_data[character_x2 / 2u];
	set_low_word(offset_y, object_helpers_action_lock_object_step_data[character_x2 / 2u]);
	const uint8_t facing = mem_read8(owner + 0x12u);
	effect->facing = facing;
	cycles((facing == 0u) ? 152 : 150);
	if (facing != 0u)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	effect->pos_x += offset_x;
	effect->pos_y += (uint16_t)offset_y;
	effect->timer = 2u;
	effect->palette_override = 0u;
	effect->palette = 0xFu;
	cycles(98);
	anim::install_resolved(rom_pointer(action_lock_object_step_anim_record_ADDRESS), lock_object);
	return offset_y;
}

/* The locked player's attached object's step: animates while its frame is not marked; on a marked frame it
   flips its palette override and turns its facing (0 to 3) each step, and when its timer runs out it lets its
   owner go (hold_gate), clears its first 0x80 bytes and leaves its class 0x0C. 'owner' the object's owner player
   (its hold_gate cleared at the end) (the original's A4). 'lock_object' the player's class-0x0C object being stepped
   (the original's A6). */
void action_lock_object_anim_step(uint32_t owner, ram_ptr<struct actor> lock_object)
{
	const ram_ptr<struct object> effect(lock_object);
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((int16_t)effect->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)effect->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(lock_object, ignored, ignored_2);
		return;
	}
	const uint8_t timer = effect->timer;
	effect->timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		mem_write8(owner + 0x2ADu, 0u);
		uint16_t count = 0x1Fu;
		uint32_t at = address_of(lock_object);
		cycles(32);
		uint16_t left = 0;
		do
		{
			mem_write32(at, 0u);
			left = count - 1u;
			count = left;
			at += 4u;
			cycles((left != 0xFFFFu) ? 22 : 26);
		} while (left != 0xFFFFu);
		effect->obj_class = 0xCu;
		cycles(32);
		return;
	}
	effect->palette_override ^= 1u;
	effect->facing += 1u;
	effect->facing &= 3u;
	cycles(56);
	cycles(10);
	anim::advance(lock_object, ignored, ignored_2);
}

/* The class-0x08 object loop: fills scroll 1's column 2, then steps each of the 0x3C objects from 0xFFA9A2 that
   is active by its type (obj8_type_table). Some steps take the loop's count (the objects left after this one).
   'kept_word' the objects' steps' word scratch (step offsets, sound ids) (the original's D1). 'fill_count' the
   column fill's count, then the steps' blit count (the original's D2). 'tile_columns' the steps' tile columns or
   sound third word (the original's D3). 'tile_rows' the steps' tile rows scratch (the original's D4). 'kept_pointer'
   the steps' pointer scratch (the sound ring) (the original's A4). */
void overlay_announce_obj8(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	uint32_t dispatch_word = kept_word;
	uint16_t step_arg = 2u;

	cycles(22);
	scroll1_column_fill(step_arg, dispatch_word, fill_count);
	ram_ptr<struct object> object = pointer_to(0xFFFFA9A2u);
	uint16_t count = 0x3Bu;
	cycles(16);
	uint16_t left = 0;
	do
	{
		const uint8_t active = object->active;
		cycles((active == 0u) ? 22 : 20);
		if (active != 0u)
		{
			if (object->obj_type == OBJ_STAGE_PACK_ANIM)
			{
				stage_pack_anim(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				goto next_object;
			}
			const uint32_t step = obj8_type_table[object->obj_type];
			step_arg = 0u;
			cycles(64);
			switch (step)
			{
			case credits_obj_97_step_ADDRESS:
				credits_obj_97(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case attract_intro_13_step_ADDRESS:
				attract_intro_13::step();
				break;
			case linked_scene_obj_30_step_ADDRESS:
				linked_scene_obj_30::step();
				break;
			case guile_stage_00_step_ADDRESS:
				guile_stage_00(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case stage_obj_01_step_ADDRESS:
				stage_obj_01(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case chun_stage_02_step_ADDRESS:
				chun_stage_02(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ken_stage_03_step_ADDRESS:
				ken_stage_03(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case zangief_stage_04_step_ADDRESS:
				zangief_stage_04(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case ken_stage_05_step_ADDRESS:
				ken_stage_05(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case boxer_stage_06_step_ADDRESS:
				boxer_stage_06(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case dhalsim_stage_07_step_ADDRESS:
				dhalsim_stage_07(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case blanka_stage_08_step_ADDRESS:
				blanka_stage_08(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case honda_stage_09_step_ADDRESS:
				honda_stage_09(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case honda_stage_0a_step_ADDRESS:
				honda_stage_0a(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case honda_stage_0b_step_ADDRESS:
				dispatch_word = honda_stage_0b(object).step(step_arg, dispatch_word);
				break;
			case claw_stage_0c_step_ADDRESS:
				claw_stage_0c(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case dictator_stage_0d_step_ADDRESS:
				dictator_stage_0d(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case honda_stage_0e_step_ADDRESS:
				dispatch_word = honda_stage_0e(object).step(step_arg, dispatch_word);
				break;
			case debris_17_step_ADDRESS:
				dispatch_word = debris_17(object).step(step_arg, dispatch_word);
				break;
			case boxer_stage_0f_step_ADDRESS:
				dispatch_word = boxer_stage_0f(object).step(step_arg, dispatch_word, (uint8_t)count);
				break;
			case boxer_stage_10_step_ADDRESS:
				dispatch_word = boxer_stage_10(object).step(step_arg, dispatch_word);
				break;
			case ryu_stage_11_step_ADDRESS:
				ryu_stage_11::step(step_arg, object, dispatch_word, kept_pointer);
				break;
			case start_screen_obj_12_dispatch_ADDRESS:
				start_screen_obj_12(object).dispatch(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case chun_stage_15_step_ADDRESS:
				chun_stage_15(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case obj_type_14_step_ADDRESS:
				object_methods(object).obj_type_14_step(dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case contact_effect_18_step_ADDRESS:
				contact_effect_18(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case split_dispatch4_read_ADDRESS:
				dispatch_word = split_dispatch4_read(dispatch_word, object);
				break;
			case continue_obj_1b_dispatch_ADDRESS:
				continue_obj_1b(object).dispatch(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case stage_obj_1c_step_ADDRESS:
				dispatch_word = stage_obj_1c(object).step(step_arg, dispatch_word, (uint8_t)count);
				break;
			case stage_scenery_1d_c86_route_ADDRESS:
				stage_scenery_1d::c86_route(object, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case player_pick_by_side_ADDRESS:
				player_pick_by_side(object, dispatch_word, kept_pointer);
				break;
			case character_portrait_2c_step_ADDRESS:
				dispatch_word = character_portrait_2c(object).step(step_arg, dispatch_word);
				break;
			case select_obj_2e_step_ADDRESS:
				select_obj_2e(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case select_obj_4e_step_ADDRESS:
				dispatch_word = select_obj_4e(object).step(step_arg, dispatch_word);
				break;
			case select_obj_1e_step_ADDRESS:
				select_obj_1e(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case select_obj_91_step_ADDRESS:
				dispatch_word = select_obj_91(object).step(step_arg, dispatch_word);
				break;
			case round_banner_22_handler_ADDRESS:
				round_banner_22(object).handler(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case stage_prop_24_step_ADDRESS:
				stage_prop_24(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case player_effect_25_step_ADDRESS:
				player_effect_25(object).step(step_arg, dispatch_word, fill_count, tile_columns);
				break;
			case claw_drop_28_step_ADDRESS:
				claw_drop_28(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ending_obj_2a_step_ADDRESS:
				ending_obj_2a(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case obj_state_dispatch_a_ADDRESS:
				obj_state_dispatch_a(object, dispatch_word, fill_count);
				break;
			case obj_type_2d_step_ADDRESS:
				dispatch_word = obj_type_2d_step(dispatch_word, object);
				break;
			case ending_obj_2f_step_ADDRESS:
				ending_obj_2f(object).step(step_arg, dispatch_word, fill_count);
				break;
			case obj_dispatch_arms_family_ADDRESS:
				dispatch_word = obj_dispatch_arms_family(dispatch_word, object);
				break;
			case hit_effect_20_step_ADDRESS:
				dispatch_word = hit_effect_20(object).step(step_arg, dispatch_word);
				break;
			case hit_effect_23_step_ADDRESS:
				hit_effect_23(object).step(step_arg, dispatch_word, fill_count, tile_columns);
				break;
			case ending_obj_32_step_ADDRESS:
				ending_obj_32(object).step(step_arg, dispatch_word, fill_count);
				break;
			case stage_obj_33_step_ADDRESS:
				dispatch_word = stage_obj_33(object).step(step_arg, dispatch_word);
				break;
			case hit_spark_35_step_ADDRESS:
				hit_spark_35(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case ko_effect_38_step_ADDRESS:
				kept_pointer = ko_effect_38(object).step(pointer_to(kept_pointer));
				break;
			case camera_shake_obj_36_step_ADDRESS:
				dispatch_word = camera_shake_obj_36(object).step(step_arg, dispatch_word);
				break;
			case hud_part_39_step_ADDRESS:
				dispatch_word = hud_part_39(object).step(step_arg, dispatch_word);
				break;
			case player_effect_3a_step_ADDRESS:
				player_effect_3a(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case obj_move_family_dispatch_ADDRESS:
				obj_move_family_dispatch(object, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case obj_type_8a_step_ADDRESS:
				dispatch_word = obj_type_8a_step(dispatch_word, object);
				break;
			case obj_type_8d_step_ADDRESS:
				dispatch_word = obj_type_8d_step(dispatch_word, object);
				break;
			case cpu_entrance_3c_step_ADDRESS:
				cpu_entrance_3c(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ending_obj_3d_step_ADDRESS:
				ending_obj_3d(object).step(step_arg, dispatch_word, fill_count);
				break;
			case start_screen_obj_26_step_ADDRESS:
				start_screen_obj_26(object).step(step_arg, dispatch_word, fill_count, tile_columns);
				break;
			case legal_text_29_step_ADDRESS:
				legal_text_29(object).step(step_arg, dispatch_word, fill_count, tile_columns);
				break;
			case start_screen_obj_65_step_ADDRESS:
				dispatch_word = start_screen_obj_65(object).step(step_arg, dispatch_word);
				break;
			case start_screen_obj_3e_step_ADDRESS:
				start_screen_obj_3e(object).step(step_arg, dispatch_word, fill_count, tile_columns);
				break;
			case obj_type_41_step_ADDRESS:
				dispatch_word = obj_type_41_step(dispatch_word, object);
				break;
			case ending_fei_40_step_ADDRESS:
				ending_fei_40(object).step(step_arg, dispatch_word, fill_count);
				break;
			case hud_part_51_step_ADDRESS:
				hud_part_51(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case hud_part_90_step_ADDRESS:
				dispatch_word = hud_part_90(object).step(step_arg, dispatch_word);
				break;
			case ending_obj_42_step_ADDRESS:
				ending_obj_42(object).step(step_arg, dispatch_word, fill_count);
				break;
			case round_announce_48_step_ADDRESS:
				round_announce_48(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case obj_type_49_step_ADDRESS:
				dispatch_word = obj_type_49_step(dispatch_word, object);
				break;
			case round_end_obj_4a_step_ADDRESS:
				dispatch_word = round_end_obj_4a(object).step(step_arg, dispatch_word);
				break;
			case round_end_obj_4b_step_ADDRESS:
				round_end_obj_4b(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case obj8_class_dispatch_ADDRESS:
				obj8_class_dispatch(object, dispatch_word, kept_pointer);
				break;
			case obj8_type33_ADDRESS:
				obj8_type33(object, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case projectile_obj_4d_step_ADDRESS:
				projectile_obj_4d(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count);
				break;
			case ending_obj_45_step_ADDRESS:
				ending_obj_45(object).step(step_arg, dispatch_word, fill_count);
				break;
			case player_follower_4f_step_ADDRESS:
				player_follower_4f(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case stage_obj_55_step_ADDRESS:
				stage_obj_55(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ending_cammy_3f_step_ADDRESS:
				ending_cammy_3f(object).step(step_arg, dispatch_word, fill_count);
				break;
			case stage_prop_56_step_ADDRESS:
				stage_prop_56(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case obj_type_57_step_ADDRESS:
				dispatch_word = obj_type_57_step(dispatch_word, object);
				break;
			case hud_part_58_step_ADDRESS:
				hud_part_58(object).step(step_arg, dispatch_word, tile_rows, kept_pointer);
				break;
			case debug_overlay_59_step_ADDRESS:
				dispatch_word = debug_overlay_59(object).step(step_arg, dispatch_word);
				break;
			case hawk_stage_5a_step_ADDRESS:
				hawk_stage_5a(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case boxer_stage_47_step_ADDRESS:
				boxer_stage_47(object).step(step_arg, dispatch_word, tile_columns);
				break;
			case deejay_stage_27_step_ADDRESS:
				deejay_stage_27(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case obj_type_34_step_ADDRESS:
				dispatch_word = obj_type_34_step(dispatch_word, object);
				break;
			case ending_obj_46_step_ADDRESS:
				dispatch_word = ending_obj_46(object).step(step_arg, dispatch_word);
				break;
			case ending_obj_43_step_ADDRESS:
				ending_obj_43::step(step_arg, dispatch_word, kept_pointer, object);
				break;
			case palette_fade_37_step_ADDRESS:
				palette_fade_37(object).step(step_arg, dispatch_word, tile_columns);
				break;
			case attract_intro_5c_step_ADDRESS:
				attract_intro_5c(object).step(step_arg, dispatch_word, fill_count, kept_pointer);
				break;
			case attract_intro_5b_step_ADDRESS:
				attract_intro_5b(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count, kept_pointer);
				break;
			case attract_intro_66_step_ADDRESS:
				attract_intro_66(object).step(step_arg, (uint8_t)count, dispatch_word, kept_pointer);
				break;
			case stage_prop_67_step_ADDRESS:
				stage_prop_67(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case ending_director_5d_step_ADDRESS:
				ending_director_5d(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case attract_intro_5e_step_ADDRESS:
				attract_intro_5e(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case attract_intro_6c_step_ADDRESS:
				attract_intro_6c(object).step(step_arg, (uint8_t)count, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case start_screen_obj_5f_step_ADDRESS:
				start_screen_obj_5f(object).step(step_arg, dispatch_word, tile_columns);
				break;
			case hawk_stage_60_step_ADDRESS:
				dispatch_word = hawk_stage_60(object).step(step_arg, dispatch_word);
				break;
			case attract_intro_61_step_ADDRESS:
				dispatch_word = attract_intro_61(object).step(step_arg, dispatch_word);
				break;
			case select_obj_62_step_ADDRESS:
				select_obj_62(object).step(dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case ending_prop_63_step_ADDRESS:
				ending_prop_63(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case obj_type_64_step_ADDRESS:
				dispatch_word = obj_type_64_step(dispatch_word, object);
				break;
			case obj_type_68_step_ADDRESS:
				dispatch_word = obj_type_68_step(dispatch_word, object);
				break;
			case helper_obj_69_step_ADDRESS:
				helper_obj_69(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case stage_prop_6b_step_ADDRESS:
				stage_prop_6b(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case player_trail_50_step_ADDRESS:
				dispatch_word = player_trail_50(object).step(step_arg, dispatch_word, (uint8_t)count);
				break;
			case linked_obj_70_step_ADDRESS:
				dispatch_word = linked_obj_70(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_71_step_ADDRESS:
				dispatch_word = linked_obj_71(object).step(step_arg, dispatch_word);
				break;
			case credit_display_72_step_ADDRESS:
				dispatch_word = credit_display_72(object).step(step_arg, dispatch_word);
				break;
			case obj_type_73_step_ADDRESS:
				dispatch_word = obj_type_73_step(dispatch_word, object);
				break;
			case credit_display_74_step_ADDRESS:
				credit_display_74(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case linked_obj_7b_step_ADDRESS:
				linked_obj_7b(object).step(step_arg, dispatch_word, fill_count);
				break;
			case linked_obj_76_step_ADDRESS:
				dispatch_word = linked_obj_76(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_77_step_ADDRESS:
				dispatch_word = linked_obj_77(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_78_step_ADDRESS:
				dispatch_word = linked_obj_78(object).step(step_arg, dispatch_word);
				break;
			case linked_slots_79_step_ADDRESS:
				linked_slots_79(object).step(step_arg, dispatch_word, fill_count, tile_rows, kept_pointer);
				break;
			case linked_obj_81_step_ADDRESS:
				dispatch_word = linked_obj_81(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_82_step_ADDRESS:
				dispatch_word = linked_obj_82(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_83_step_ADDRESS:
				dispatch_word = linked_obj_83(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_84_step_ADDRESS:
				dispatch_word = linked_obj_84(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_85_step_ADDRESS:
				dispatch_word = linked_obj_85(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_86_step_ADDRESS:
				dispatch_word = linked_obj_86(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_75_step_ADDRESS:
				dispatch_word = linked_obj_75(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_7a_step_ADDRESS:
				dispatch_word = linked_obj_7a(object).step(step_arg, dispatch_word);
				break;
			case ending_backdrop_7c_step_ADDRESS:
				ending_backdrop_7c::step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer, object);
				break;
			case ending_obj_80_step_ADDRESS:
				dispatch_word = ending_obj_80(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_7d_step_ADDRESS:
				linked_obj_7d(object).step(step_arg, dispatch_word, fill_count);
				break;
			case linked_obj_87_step_ADDRESS:
				linked_obj_87(object).step(step_arg, dispatch_word, fill_count, kept_pointer);
				break;
			case linked_camera_7e_step_ADDRESS:
				dispatch_word = linked_camera_7e(object).step(step_arg, dispatch_word);
				break;
			case linked_obj_7f_step_ADDRESS:
				dispatch_word = linked_obj_7f(object).step(step_arg, dispatch_word);
				break;
			case glide_dispatch_ADDRESS:
				kept_pointer = glide_dispatch(object, dispatch_word, fill_count, tile_columns, tile_rows);
				break;
			case ending_intro_89_step_ADDRESS:
				ending_intro_89(object).step(step_arg, dispatch_word, fill_count, kept_pointer);
				break;
			case linked_obj_8b_step_ADDRESS:
				dispatch_word = linked_obj_8b(object).step(step_arg, dispatch_word);
				break;
			case linked_result_8c_step_ADDRESS:
				linked_result_8c(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ending_picture_8e_step_ADDRESS:
				ending_picture_8e(object).step(step_arg, dispatch_word, fill_count, kept_pointer);
				break;
			case cpu_entrance_6d_step_ADDRESS:
				cpu_entrance_6d(object).step(step_arg, dispatch_word, kept_pointer);
				break;
			case trail_state_dispatch_ADDRESS:
				trail_state_dispatch(object, dispatch_word, fill_count, kept_pointer);
				break;
			case ending_hawk_44_step_ADDRESS:
				ending_hawk_44(object).step(step_arg, dispatch_word, fill_count);
				break;
			case ending_sagat_6e_step_ADDRESS:
				ending_sagat_6e(object).step(step_arg, dispatch_word, fill_count);
				break;
			case ending_obj_6f_step_ADDRESS:
				ending_obj_6f(object).step(step_arg, dispatch_word, fill_count);
				break;
			case start_screen_obj_52_step_ADDRESS:
				dispatch_word = start_screen_obj_52(object).step(step_arg, dispatch_word);
				break;
			case start_screen_obj_53_step_ADDRESS:
				dispatch_word = start_screen_obj_53(object).step(step_arg, dispatch_word);
				break;
			case dizzy_obj_6a_step_ADDRESS:
				dizzy_obj_6a(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case start_screen_obj_54_step_ADDRESS:
				dispatch_word = start_screen_obj_54(object).step(step_arg, dispatch_word);
				break;
			case stage_prop_92_step_ADDRESS:
				dispatch_word = stage_prop_92(object).step(step_arg, dispatch_word);
				break;
			case start_screen_obj_93_step_ADDRESS:
				dispatch_word = start_screen_obj_93(object).step(step_arg, dispatch_word);
				break;
			case ending_obj_94_step_ADDRESS:
				dispatch_word = ending_obj_94(object).step(step_arg, dispatch_word);
				break;
			case ending_obj_95_step_ADDRESS:
				ending_obj_95(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case ending_obj_96_step_ADDRESS:
				ending_obj_96(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case region0_screen_98_step_ADDRESS:
				dispatch_word = region0_screen_98(object).step(step_arg, dispatch_word);
				break;
			case player_effect_99_step_ADDRESS:
				player_effect_99(object).step(step_arg, dispatch_word, fill_count, tile_columns, tile_rows, kept_pointer);
				break;
			case cpu_entrance_9a_step_ADDRESS:
				cpu_entrance_9a(object).step(step_arg, dispatch_word, fill_count, tile_columns, kept_pointer);
				break;
			case obj_type_9b_step_ADDRESS:
				obj_type_9b_step(object, dispatch_word, kept_pointer);
				break;
			case speed_select_9c_step_ADDRESS:
				dispatch_word = speed_select_9c(object).step(step_arg, dispatch_word);
				break;
			default:
				invalid_jump(step);
			}
		}
	next_object:
		left = count - 1u;
		count = left;
		object = object + 1;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
	kept_word = dispatch_word;
}

/* Calls tile_anim_tick (with the call's 10 cycles). 'tile_offset' tile offset word of the tile animation (the
   original's D1). 'count' blit count of the tile animation (the original's D2). 'tile_columns' tile columns of the
   animation frame (the original's D3). 'tile_rows' tile rows of the animation frame (the original's D4). */
void tile_anim_tick_keep_count(ram_ptr<struct object> object, uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles(10);
	tile_anim_tick(object, tile_offset, count, tile_columns, tile_rows);
}

/* Keeps the object at its first y (kept in vel_y on its first step) moved down by half the screen's y, then
   culls it. 'dispatch_word' word the cull service and class dispatch leave, returned (the original's D1). */
uint32_t object_methods::screen_drift_init(uint32_t dispatch_word)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		object->substate += 2u;
		object->unk5a = (object->unk5a & 0xFFu) | 0x100u;
		object->vel_y = object->pos_y;
		cycles(52);
	}
	object->pos_y = object->vel_y;
	const uint16_t scroll_y = screen_y;
	object->pos_y += scroll_y;
	object->pos_y -= scroll_y >> 1;
	cycles(82);
	return obj_cull_service(dispatch_word);
}

/* Advances the object's animation and hands the frame word it leaves to the object cull service. */
uint32_t obj_anim_advance_and_cull_service(uint32_t frame_slot, ram_ptr<struct object> object)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return object_methods(object).obj_cull_service(frame_slot);
}

/* Advances the animation and hands back its 'frame_word' (a copy of anim_advance_ret, at its own addresses). 'frame_word'
   frame word anim::advance leaves, returned (the original's D1). */
uint32_t stage_obj_01_anim_advance_ret(uint32_t frame_word, ram_ptr<struct actor> actor)
{
	return anim_advance_ret(actor, frame_word);
}

/* Frees the object (obj8_free): an object type's last state. */
void object_methods::obj8_free_tail(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Ticks its tile animation until a win pose begins, then (once) picks its variant's tile animation from the
   table 0x02A0BE. 'tile_columns' tile columns of the animation frame (the original's D3). 'tile_rows' tile rows of
   the animation frame (the original's D4). */
void object_methods::obj_wait_go_a(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		const uint8_t begun = win_pose_begun;
		cycles((begun == 0u) ? 22 : 20);
		if (begun != 0u)
		{
			object->substate += 2u;
			cycles(46);
			tile_columns = 0; tile_rows = 0;
			tile_anim_pick(object->variant, object_helpers_obj_wait_go_a_data_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
			return;
		}
	}
	tile_anim_tick_keep_count(object, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Frees the object (objects of types 07 and 08). */
void object_methods::obj_types_07_08_free(void)
{
	obj8_free_tail();
}

/* Ticks its tile animation until a win pose begins, then (once) requests the sound 0x1A2 and picks its
   variant's tile animation from the table 0x02B7EE. 'tile_offset' tile offset word (saved across the sound request)
   (the original's D1). 'blit_count' blit count of the tile animation (saved across the sound request) (the
   original's D2). 'tile_columns' tile columns of the animation frame (the original's D3). 'tile_rows' tile rows of
   the animation frame (the original's D4). 'kept_pointer' pointer kept across the sound request (the original's A4). */
void object_methods::obj_wait_go_b(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t begun = win_pose_begun;
	cycles((begun == 0u) ? 22 : 20);
	if (begun != 0u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			object->substate += 2u;
			cycles(34);
			sound_req_save(tile_offset, blit_count, tile_columns, 0u, kept_pointer);
			set_low_word(tile_columns, 0x50u);
			cycles(46);
			sound_req_post(0x1A2u, 0x71020u, tile_columns, kept_pointer);
			cycles(18);
			uint32_t ignored = 0;
			sound_request_restore(tile_offset, blit_count, tile_columns, ignored, kept_pointer);
			cycles(30);
			uint32_t picked_rows = 0;
			tile_anim_pick(object->variant, object_helpers_obj_wait_go_b_data_ADDRESS, tile_offset, blit_count, tile_columns, picked_rows);
			set_low_word(tile_rows, picked_rows);
			return;
		}
	}
	cycles(10);
	tile_anim_tick(object, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Type 0x14: with a variant, installs its animation (0x02E9C2) and then animates and culls; variant 0 shows
   the first frame of its tile animation and then ticks it (table 0x02E98C). 'tile_offset' tile offset or dispatch
   word the step leaves (the original's D1). 'tile_columns' tile columns of the animation frame (the original's D3).
   'tile_rows' tile rows of the animation frame (the original's D4). */
void object_methods::obj_type_14_step(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		cycles((object->state != 0u) ? 22 : 20);
		if (object->state != 0u)
		{
			uint32_t ignored = 0;
			cycles(18);
			anim::advance(object, tile_offset, ignored);
			cycles(10);
			tile_offset = obj_cull_service(tile_offset);
		}
		else
		{
			object->state += 2u;
			cycles(34);
			anim::install_resolved(rom_pointer(obj_type_14_step_anim_record_ADDRESS), object);
		}
	}
	else
	{
		const uint8_t state = object->state;
		set_low_word(tile_offset, obj_type_14_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case 0:
			obj_tile_anim_first_frame(object, tile_offset, blit_count, tile_columns, tile_rows);
			break;
		case 2:
			tile_anim_tick_keep_count(object, tile_offset, blit_count, tile_columns, tile_rows);
			break;
		default:
			invalid_jump(obj_type_14_step_table_ADDRESS + (int16_t)tile_offset);
		}
	}
}

/* Steps the state and shows the first frame of the tile animation at 0x02ECEA. 'tile_columns' tile columns of the
   first frame (the original's D3). 'tile_rows' tile rows of the first frame (the original's D4). */
void obj_tile_anim_first_frame(ram_ptr<struct object> object, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;

	object->state += 2u;
	cycles(34);
	object_methods(object).tile_anim_first_frame(obj_tile_anim_first_frame_anim_ptr_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* The scene's object of type 0x1A: its step by state through the table 0x02ED42 (start, run, free).
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t attract_intro_1a_scene_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, attract_intro_1a_scene_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		attract_intro_1a(object).scene_init();
		return dispatch_word;
	case 2:
		return object_methods(object).obj_substate_dispatch_cull(dispatch_word);
	case 4:
	case 6:
		attract_intro_1a(object).free();
		return dispatch_word;
	default:
		invalid_jump(attract_intro_1a_scene_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves in from the left by its substate through the table 0x02EDA2 (slows down to 0x50, waits, speeds off to
   the right), then applies friction, advances the animation and culls. 'dispatch_word' jump-table word, returned
   as the class dispatch leaves it (the original's D1). */
uint32_t object_methods::obj_substate_dispatch_cull(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj_substate_dispatch_cull_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		obj_cull_slow_start();
		break;
	case 2:
		obj_cull_wait();
		break;
	case 4:
		obj_cull_exit_right();
		break;
	default:
		invalid_jump(obj_substate_dispatch_cull_table_ADDRESS + (int16_t)dispatch_word);
	}
	uint32_t ignored = 0;
	cycles(18);
	apply_friction(object);
	cycles(18);
	anim::advance(object, dispatch_word, ignored);
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Once its speed drops below 0x50, steps on at 0x50 with no acceleration and a wait of 0x40 frames. */
void object_methods::obj_cull_slow_start(void)
{
	cycles((object->vel_x >= 0x50u) ? 26 : 24);
	if (object->vel_x < 0x50u)
	{
		object->substate += 2u;
		object->vel_x = 0x50u;
		object->accel_x = 0u;
		object->timer = 0x40u;
		cycles(64);
	}
	cycles(16);
}

/* Counts the wait down, then steps on with the acceleration 0xFFF2. */
void object_methods::obj_cull_wait(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	object->accel_x = 0xFFF2u;
	cycles(48);
}

/* Once the object's x passes 0x1E0 (unsigned), goes to its next state. */
void object_methods::obj_cull_exit_right(void)
{
	const uint16_t pos_x = object->pos_x;
	cycles((pos_x < 0x1E0u) ? 26 : 24);
	if (pos_x < 0x1E0u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	cycles(48);
}

/* An object of the class-0x08 loop: by its state through the table 0x02F510, installs its variant's animation,
   then is culled, then freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's
   D1). */
uint32_t split_dispatch4_read(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, split_dispatch4_read_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		object_methods(object).split_dispatch4_read_init();
		return dispatch_word;
	case 2:
		return object_methods(object).split_dispatch4_read_draw_culled(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(split_dispatch4_read_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* split_dispatch4_read's first state: list 6 and its variant's animation (0x02F536). */
void object_methods::split_dispatch4_read_init(void)
{
	object->state += 2u;
	object->list_index = 6u;
	cycles(62);
	anim::install(object->variant, rom_pointer(split_dispatch4_read_init_anim_table_ADDRESS), object);
}

/* split_dispatch4_read's second state: culls the object. 'dispatch_word' word the cull service leaves, returned (the
   original's D1). */
uint32_t object_methods::split_dispatch4_read_draw_culled(uint32_t dispatch_word)
{
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* The scene's object of type 0x16: its step by state through the table 0x02F5E2 (start, run, free).
   'dispatch_word' jump-table word, as the state leaves it (the original's D1). */
void attract_intro_16_scene_step(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &columns_spent, uint32_t &next_tile)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, attract_intro_16_scene_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		attract_intro_16(object).init(state, dispatch_word, columns_spent, next_tile);
		break;
	case 2:
		dispatch_word = attract_intro_16(object).run(state, dispatch_word);
		break;
	case 4:
	case 6:
		attract_intro_16(object).free();
		break;
	default:
		invalid_jump(attract_intro_16_scene_step_table_ADDRESS + (int16_t)dispatch_word);
		return;
	}
}

/* One pass of a fade over the 0x10 colours from 'colours' (words 0x0RGB of the palette RAM): in each colour the
   lowest of red, green and blue goes up by one and the higher ones down by the amounts of the table 0x030594
   for their distance from it. The loop and its flags (L_030522, L_03055A) are the decompiler's, kept as they
   were: every path's reads and writes of the palette are in it. 'colours' the first of the 0x10 colours in the
   palette RAM (the original's A1). 'red_out' low word left with the last colour's shifted red (the original's D1).
   'green_out' low word left with the last colour's shifted green (the original's D2). 'blue_out' low word left with
   the last colour's blue (the original's D3). */
void pal_pass(uint32_t colours, uint32_t &red_out, uint32_t &green_out, uint32_t &blue_out)
{
	bool L_030522 = false, L_03055A = false;
	uint16_t count = 0, work = 0, red = 0, green = 0, blue = 0;
	uint32_t amounts = 0;
	uint16_t t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0, t7 = 0;

	count = 0xFu;
	amounts = pal_pass_data_ADDRESS;
	cycles(16);
	do
	{
		work = io_read16(colours);
		red = (work & 0xF00u) >> 8;
		green = (work & 0xF0u) >> 4;
		blue = work & 0xFu;
		cycles((green == red) ? 94 : 92);
		do
		{
			do
			{
				do
				{
					do
					{
						if (L_03055A || L_030522 || L_03055A || L_030522 || green == red)
						{
							if (!L_03055A)
							{
								if (!L_030522)
								{
									if (!L_03055A)
									{
										if (!L_030522)
											cycles((blue == green) ? 14 : 16);
									}
								}
							}
							if (L_03055A || L_030522 || L_03055A || L_030522 || blue != green)
							{
								if (!L_03055A)
								{
									if (!L_030522)
									{
										if (!L_03055A)
										{
											if (!L_030522)
												cycles((blue < green) ? 10 : 8);
										}
									}
								}
								if (L_03055A || (!L_030522 && (L_03055A || (!L_030522 && blue < green))))
								{
									L_03055A = false;
									blue++;
									t1 = red;
									work = (uint16_t)(t1 - blue);
									cycles((t1 <= blue) ? 22 : 20);
									if (blue < t1)
									{
										red = (uint8_t)(red - TABLE8(pal_pass_data, (uint32_t)(int16_t)work));
										cycles(22);
									}
									t2 = green;
									work = (uint16_t)(t2 - blue);
									cycles((t2 <= blue) ? 18 : 16);
									if (blue < t2)
									{
										green = (uint8_t)(green - TABLE8(pal_pass_data, (uint32_t)(int16_t)work));
										cycles(22);
									}
								}
								else
								{
									L_030522 = false;
									red++;
									t3 = green;
									work = (uint16_t)(t3 - red);
									cycles((t3 <= red) ? 22 : 20);
									if (red < t3)
									{
										green = (uint8_t)(green - DATA8(amounts + (int16_t)work));
										cycles(14);
									}
									t4 = blue;
									work = (uint16_t)(t4 - red);
									cycles((t4 <= red) ? 18 : 20);
									if (red < t4)
									{
										blue = (uint8_t)(blue - DATA8(amounts + (int16_t)work));
										cycles(24);
									}
								}
								red = (uint16_t)((uint32_t)red << 8);
								green = (uint16_t)((uint32_t)green << 4);
								io_write16(colours, (io_read16(colours) & ~0xFFFu) | red | green | blue);
								cycles(72);
							}
						}
						else
						{
							cycles((green < red) ? 10 : 8);
							if (red <= green)
							{
								cycles((blue < red) ? 14 : 12);
								L_03055A = blue < red;
								if (!L_03055A)
								{
									cycles(10);
									L_030522 = true;
								}
							}
							if (!L_03055A)
							{
								if (!L_030522)
								{
									cycles((green < blue) ? 14 : 12);
									if (blue <= green)
									{
										cycles((blue < red) ? 14 : 12);
										L_03055A = blue < red;
										if (!L_03055A)
										{
											cycles(10);
											L_030522 = true;
										}
									}
									if (!L_03055A)
									{
										if (!L_030522)
										{
											green++;
											t5 = red;
											work = (uint16_t)(t5 - green);
											cycles((t5 <= green) ? 22 : 20);
											if (green < t5)
											{
												red = (uint8_t)(red - DATA8(amounts + (int16_t)work));
												cycles(14);
											}
											t6 = blue;
											work = (uint16_t)(t6 - green);
											cycles((t6 <= green) ? 18 : 16);
											if (t6 <= green)
											{
												red = (uint16_t)((uint32_t)red << 8);
												green = (uint16_t)((uint32_t)green << 4);
												io_write16(colours, (io_read16(colours) & ~0xFFFu) | red | green | blue);
												cycles(72);
											}
											else
											{
												blue = (uint8_t)(blue - TABLE8(pal_pass_data, (uint32_t)(int16_t)work));
												cycles(32);
												red = (uint16_t)((uint32_t)red << 8);
												green = (uint16_t)((uint32_t)green << 4);
												io_write16(colours, (io_read16(colours) & ~0xFFFu) | red | green | blue);
												cycles(72);
											}
										}
									}
								}
							}
						}
					} while (L_03055A);
				} while (L_030522);
			} while (L_03055A);
		} while (L_030522);
		t7 = count - 1u;
		count = t7;
		colours += 2u;
		cycles((t7 != 0xFFFFu) ? 18 : 22);
	} while (t7 != 0xFFFFu);
	cycles(16);
	set_low_word(red_out, red);
	set_low_word(green_out, green);
	set_low_word(blue_out, blue);
}

/* player_pick_by_side's last state: frees the object (a copy of obj8_free_tail). */
void object_methods::player_pick_by_side_free(void)
{
	obj8_free_tail();
}

/* The select screen's object for a player's side (player 1 for variant 0, else player 2): by its state through
   the table 0x0305C2, starts with that player, runs (select::player_pick_by_side_run), then is freed.
   'dispatch_word' low word left with the jump-table word (the original's D1). 'picked_player' left holding the
   side's player address (the original's A4). */
void player_pick_by_side(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &picked_player)
{
	uint32_t player = 0xFFFF844Eu;
	cycles((object->variant == 0u) ? 30 : 28);
	if (object->variant != 0u)
	{
		player = 0xFFFF884Eu;
		cycles(8);
	}
	const uint16_t state = object->state;
	uint32_t jump_word = player_pick_by_side_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		object_methods(object).player_pick_by_side_free();
		break;
	case 0:
		object_methods(object).player_pick_by_side_init(pointer_to(player));
		break;
	case 2:
		jump_word = select(pointer_to(player)).player_pick_by_side_run(jump_word, object);
		break;
	default:
		invalid_jump(player_pick_by_side_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
	picked_player = player;
}

/* player_pick_by_side's first state: once its player is a human, installs its animation (table 0x030D62) by its
   variant, in the linked game also by this board's id. */
void object_methods::player_pick_by_side_init(ram_ptr<struct player> player)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled == 0u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 38 : 36);
	if (linked != 0u)
	{
		const uint32_t anim_index = (uint8_t)(link_board_id * 2u + object->variant);
		cycles(46);
		anim::install(anim_index, rom_pointer(select_player_pick_by_side_state_2_start_anim_table_ADDRESS), object);
		return;
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(select_player_pick_by_side_state_2_start_anim_table_ADDRESS), object);
}

/* Entry 0x2 of select_player_pick_by_side_state_2's table at 0x03067A, indexed by the substate: does nothing. */
void player_pick_by_side_idle(void)
{
	cycles(16);
}

/* Frees the object (a copy of obj8_free_tail). */
void object_methods::obj8_free_tail_b(void)
{
	obj8_free_tail();
}

/* A select screen face's first state: clears its timer, palette 0x19, then its frame (face_frame). 'dispatch_word'
   word the class dispatch leaves, returned (the original's D1). */
uint32_t object_methods::face_bring_up(uint32_t dispatch_word)
{
	object->state += 2u;
	object->timer = 0u;
	object->palette = 0x19u;
	cycles(48);
	return face_frame(dispatch_word);
}

/* face_frame for one player: when a human player has the face's character, the face is lit (list 0, frame
   0x031240), and blinks (palette override every 4 frames) while the player has not chosen. */
static void face_frame_for(ram_ptr<struct object> object, ram_ptr<struct player> player, uint32_t &anim_record)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled == 0u)
		return;
	const uint8_t character = player->character;
	const uint8_t variant = object->variant;
	cycles((character != variant) ? 34 : 32);
	if (character != variant)
		return;
	object->list_index = 0u;
	anim_record = face_frame_anim_record_2_ADDRESS;
	const uint8_t select_locked = player->select_locked;
	cycles((select_locked != 0u) ? 46 : 44);
	if (select_locked != 0u)
		return;
	const uint8_t select_confirm_timer = player->select_confirm_timer;
	cycles((select_confirm_timer != 0u) ? 22 : 20);
	if (select_confirm_timer != 0u)
		return;
	const uint8_t timer = object->timer;
	cycles((timer & 4u) == 0u ? 26 : 24);
	if ((timer & 4u) != 0u)
	{
		object->palette_override = 1u;
		cycles(16);
	}
}

/* A select screen face's frame: dark (list 6, 0x0311F4), or beaten (list 4, 0x03121A) when its character is
   beaten, or lit for a player who has it (face_frame_for, player 1 then player 2); then the class dispatch.
   'dispatch_word' word the class dispatch leaves, returned (the original's D1). */
uint32_t object_methods::face_frame(uint32_t dispatch_word)
{
	object->timer++;
	object->palette_override = 0u;
	object->list_index = 6u;
	uint32_t anim_record = face_frame_anim_record_ADDRESS;
	const uint8_t beaten = characters_beaten(object->variant);
	cycles((beaten == 0u) ? 100 : 98);
	if (beaten != 0u)
	{
		object->list_index = 4u;
		anim_record = object_helpers_face_frame_anim_record_ADDRESS;
		cycles(24);
	}
	face_frame_for(object, players[0], anim_record);
	face_frame_for(object, players[1], anim_record);
	cycles(18);
	anim::install_resolved(rom_pointer(anim_record), object);
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* The char_anim_* functions: when the player is a human, installs the animation of its character from
   'anim_table' and does the class dispatch. p_player the player either way. 'dispatch_word' the class dispatch's
   jump offset word (the original's D1). */
static void char_anim_for(ram_ptr<struct object> object, uint32_t player, uint32_t anim_table, uint32_t &dispatch_word, ram_ref<struct player> p_player)
{
	p_player = pointer_to(player);
	const uint8_t human_controlled = p_player->human_controlled;
	cycles((human_controlled == 0u) ? 30 : 28);
	if (human_controlled == 0u)
	{
		cycles(16);
		return;
	}
	const uint32_t character = p_player->character;
	cycles(38);
	anim::install(character, rom_pointer(anim_table), object);
	cycles(10);
	set_low_word(dispatch_word, object_methods(object).obj_class_dispatch(dispatch_word));
}

/* Player 1's character's animation from the table 0x0313B0 (char_anim_for). 'dispatch_word' the class dispatch's
   jump offset word (the original's D1). */
void object_methods::char_anim_p1_a(uint32_t &dispatch_word, ram_ref<struct player> p_player)
{
	char_anim_for(object, 0xFFFF844Eu, char_anim_anim_table_ADDRESS, dispatch_word, p_player);
}

/* Player 1's character's animation from the table 0x0313D2 (char_anim_for). 'dispatch_word' the class dispatch's
   jump offset word (the original's D1). */
void object_methods::char_anim_p1_b(uint32_t &dispatch_word, ram_ref<struct player> p_player)
{
	char_anim_for(object, 0xFFFF844Eu, char_anim_p1_b_anim_table_ADDRESS, dispatch_word, p_player);
}

/* Player 2's character's animation from the table 0x0313B0 (char_anim_for). 'dispatch_word' the class dispatch's
   jump offset word (the original's D1). */
void object_methods::char_anim_p2_a(uint32_t &dispatch_word, ram_ref<struct player> p_player)
{
	char_anim_for(object, 0xFFFF884Eu, char_anim_anim_table_ADDRESS, dispatch_word, p_player);
}

/* Player 2's character's animation from the table 0x0313D2 (char_anim_for). 'dispatch_word' the class dispatch's
   jump offset word (the original's D1). */
void object_methods::char_anim_p2_b(uint32_t &dispatch_word, ram_ref<struct player> p_player)
{
	char_anim_for(object, 0xFFFF884Eu, char_anim_p1_b_anim_table_ADDRESS, dispatch_word, p_player);
}

/* Installs the animation of the character in the object's spawn_param from 'anim_table' and does the class
   dispatch. 'dispatch_word' word the class dispatch leaves, returned (the original's D1). */
static uint32_t char_anim_own_from(ram_ptr<struct object> object, uint32_t anim_table, uint32_t dispatch_word)
{
	cycles(38);
	anim::install(object->spawn_param, rom_pointer(anim_table), object);
	cycles(10);
	return object_methods(object).obj_class_dispatch(dispatch_word);
}

/* The object's own character's animation from the table 0x0313B0. 'dispatch_word' word the class dispatch leaves,
   returned (the original's D1). */
uint32_t char_anim_own(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	return char_anim_own_from(object, char_anim_anim_table_ADDRESS, dispatch_word);
}

/* A copy of char_anim_own with the table 0x0313D2. 'dispatch_word' word the class dispatch leaves, returned (the
   original's D1). */
uint32_t object_methods::select_obj_1e_char_anim_own(uint32_t dispatch_word)
{
	return char_anim_own_from(object, char_anim_p1_b_anim_table_ADDRESS, dispatch_word);
}

/* Steps the state, installs the animation 'anim_record' and does the class dispatch. 'dispatch_word' word the class
   dispatch leaves, returned (the original's D1). */
static uint32_t anim_install_and_cull_from(ram_ptr<struct object> object, uint32_t anim_record, uint32_t dispatch_word)
{
	object->state += 2u;
	cycles(42);
	anim::install_resolved(rom_pointer(anim_record), object);
	cycles(10);
	return object_methods(object).obj_class_dispatch(dispatch_word);
}

/* Steps the state, installs the animation at 0x031380 and does the class dispatch. 'dispatch_word' word the class
   dispatch leaves, returned (the original's D1). */
uint32_t obj_anim_install_and_cull(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	return anim_install_and_cull_from(object, obj_anim_install_and_cull_anim_record_ADDRESS, dispatch_word);
}

/* A copy of obj_anim_install_and_cull with the animation at 0x031344. 'dispatch_word' word the class dispatch
   leaves, returned (the original's D1). */
uint32_t object_methods::select_obj_1e_obj_anim_install_and_cull(uint32_t dispatch_word)
{
	return anim_install_and_cull_from(object, select_obj_1e_obj_anim_install_and_cull_anim_record_ADDRESS, dispatch_word);
}

/* Merges 0x40 longs from 'source' into the palette RAM at 'palette', keeping the bits 0xFFF0FFF of each
   (palette_bank_pick and palette_rows_load_by_index). Hands back 'count' with 0xFFFF in its low word, as the
   loop leaves it. */
static uint32_t palette_longs_merge(uint32_t palette, uint32_t source, uint32_t count)
{
	set_low_word(count, 0x3Fu);
	cycles(8);
	uint16_t left = 0;
	do
	{
		const uint32_t colours = (io_read32(palette) & ~0xFFF0FFFu) | mem_read32(source);
		const uint32_t at = palette;
		palette += 4u;
		io_write32(at, colours);
		left = count - 1u;
		set_low_word(count, left);
		source += 4u;
		cycles((left != 0xFFFFu) ? 64 : 68);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Merges the 0x40 palette longs for row 'character' of set 'count' (from 0x031C48, or 0x036C48 past 9) into the palette
   RAM at 0x900800 ('side' set) or 0x900A00. 'side' the portrait's side, set for the left (0x900800) (the original's D1).
   'character' the character, the row of the set (the original's D3). */
uint32_t palette_bank_pick(uint8_t side, uint32_t count, uint16_t character)
{
	uint32_t palette = 0x900800u;
	cycles((side != 0u) ? 26 : 24);
	if (side == 0u)
	{
		palette = 0x900A00u;
		cycles(12);
	}
	uint32_t source = 0;
	cycles((uint8_t)count < 0xAu ? 18 : 16);
	if ((uint8_t)count < 0xAu)
	{
		source = 0x31C48u + (int16_t)(count << 7);
		cycles(mulu_cycles(0x500u));
		count = (uint16_t)character * 0x500u;
		source += count;
		cycles(86);
	}
	else
	{
		source = object_helpers_palette_bank_pick_data_ADDRESS;
		cycles(18);
	}
	return palette_longs_merge(palette, source, count);
}

/* Merges the 0x40 palette longs for row 'character' of set 'count' (from 0x036CFE, or 0x03BCFE past 9) into the
   palette RAM at 0x900020. 'character' the character, the row of the set (the original's D3). */
uint32_t palette_rows_load_by_index(uint32_t count, uint16_t character)
{
	uint32_t source = 0;
	cycles((uint8_t)count < 0xAu ? 30 : 28);
	if ((uint8_t)count < 0xAu)
	{
		source = 0x36CFEu + (int16_t)(count << 7);
		cycles(mulu_cycles(0x500u));
		count = (uint16_t)character * 0x500u;
		source += count;
		cycles(86);
	}
	else
	{
		source = object_helpers_palette_rows_load_by_index_data_ADDRESS;
		cycles(18);
	}
	return palette_longs_merge(GFX_RAM_900020, source, count);
}

/* The y the portraits are sliced at in the main tile layer. */
static constexpr uint32_t PORTRAIT_Y = 0xC0u;

/* Blits the linked game's first slot's portrait at the screen's (0x80, 0xB8). */
void linked_slot_tiles_blit(void)
{
	const uint16_t x = (uint16_t)(0x80u + screen_x);
	uint32_t y = (uint16_t)(0xB8u + screen_y);
	uint32_t bank = 0;
	uint32_t ignored = 0;

	cycles(58);
	const uint32_t map_at = tile_slice_main(x, y, bank);
	uint32_t character = (uint8_t)(slot_dest_a(0) >> 24u);
	set_low_byte(bank, slot_dest_b(0) >> 24u);
	cycles(38);
	tile_row_blit_bank_pick_b(0u, map_at, bank, character, ignored);
}

/* Blits the linked game's two slots' portraits (slot_dest_a/b by the board's id) at x 0xF0 (the other board's)
   and 0x10 (this board's). 'y_offset' portrait y for the tile slice, left as the side flag (the original's D1).
   'portrait_bank' portrait bank, left as the blit leaves it (the original's D2). 'portrait_char' portrait character,
   left as the blit leaves it (the original's D3). 'blit_leftover' left as the blit leaves it (the original's D4). */
void versus_portraits_blit(uint32_t &y_offset, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &blit_leftover)
{
	portrait_char = 0;
	blit_leftover = 0;
	uint32_t ignored = 0, ignored_2 = 0;

	y_offset = PORTRAIT_Y;
	cycles(34);
	uint32_t tiles = tile_slice_main(0xF0u, y_offset, ignored);
	uint16_t slot = (uint8_t)(link_board_id * 2u + 1u);
	portrait_char = RAM8(slot_dest_a_ADDRESS + slot);
	portrait_bank = RAM8(slot_dest_b_ADDRESS + slot);
	cycles(94);
	tile_row_blit_bank_pick_b(0u, tiles, portrait_bank, portrait_char, ignored_2);
	y_offset = PORTRAIT_Y;
	cycles(34);
	tiles = tile_slice_main(0x10u, y_offset, ignored);
	slot = (uint8_t)(link_board_id * 2u);
	portrait_char = RAM8(slot_dest_a_ADDRESS + slot);
	portrait_bank = RAM8(slot_dest_b_ADDRESS + slot);
	y_offset = 1u;
	cycles(82);
	tile_row_blit_bank_pick_b((uint16_t)y_offset, tiles, portrait_bank, portrait_char, blit_leftover);
}

/* Blits player 2's portrait (character and portrait bank) at x 0xF0 and player 1's at x 0x10. 'y_offset' portrait y
   for the tile slice, left as the side flag (the original's D1). 'portrait_bank' tile slice's column tile, then
   portrait bank (the original's D2). 'portrait_char' portrait character, left as the blit leaves it (the original's
   D3). 'blit_leftover' left as the blit leaves it (the original's D4). */
void portrait_p2_blit(uint32_t &y_offset, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &blit_leftover)
{
	portrait_char = 0;
	blit_leftover = 0;
	uint32_t ignored = 0;

	y_offset = 0xB0u;
	cycles(34);
	uint32_t tiles = tile_slice_main(0xF0u, y_offset, portrait_bank);
	portrait_char = players[1]->character;
	set_low_byte(portrait_bank, players[1]->colour);
	cycles(46);
	tile_row_blit_bank_pick_b(0u, tiles, portrait_bank, portrait_char, ignored);
	y_offset = 0xB0u;
	cycles(34);
	tiles = tile_slice_main(0x10u, y_offset, portrait_bank);
	portrait_char = players[0]->character;
	set_low_byte(portrait_bank, players[0]->colour);
	y_offset = 1u;
	cycles(38);
	tile_row_blit_bank_pick_b((uint16_t)y_offset, tiles, portrait_bank, portrait_char, blit_leftover);
}

/* For portrait_p2_blit_b: a computer player whose character is Ryu but who is Akuma shows the portrait of row
   8 (CHAR_DICTATOR's) in bank 0, or bank 1 when 'other' has character 8 in bank 0. */
static void cpu_akuma_portrait(ram_ptr<struct player> player, ram_ptr<struct player> other, uint32_t &bank, uint32_t &character)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled != 0u) ? 50 : 48);
	if (human_controlled != 0u)
		return;
	const uint8_t own_character = player->character;
	cycles((own_character != CHAR_RYU) ? 22 : 20);
	if (own_character != CHAR_RYU)
		return;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 22 : 20);
	if (char_akuma == 0u)
		return;
	character = CHAR_DICTATOR;
	bank &= ~0xFFu;
	const uint8_t other_character = other->character;
	cycles((other_character != CHAR_DICTATOR) ? 42 : 40);
	if (other_character != CHAR_DICTATOR)
		return;
	const uint8_t other_portrait = other->colour;
	cycles((other_portrait != 0u) ? 22 : 20);
	if (other_portrait == 0u)
	{
		bank |= 1u;
		cycles(8);
	}
}

/* portrait_p2_blit with the computer's Akuma (cpu_akuma_portrait) on either side. 'y_offset' portrait y for the tile
   slice, left as the side flag (the original's D1). 'portrait_bank' tile slice's column tile, then portrait bank
   (the original's D2). 'portrait_char' portrait character, left as the blit leaves it (the original's D3).
   'blit_leftover' left as the blit leaves it (the original's D4). */
void portrait_p2_blit_b(uint32_t &y_offset, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &blit_leftover)
{
	portrait_char = 0;
	blit_leftover = 0;
	uint32_t ignored = 0;

	y_offset = 0xB0u;
	cycles(34);
	uint32_t tiles = tile_slice_main(0xF0u, y_offset, portrait_bank);
	portrait_char = players[1]->character;
	set_low_byte(portrait_bank, players[1]->colour);
	cpu_akuma_portrait(players[1], players[0], portrait_bank, portrait_char);
	cycles(18);
	tile_row_blit_bank_pick_b(0u, tiles, portrait_bank, portrait_char, ignored);
	y_offset = 0xB0u;
	cycles(34);
	tiles = tile_slice_main(0x10u, y_offset, portrait_bank);
	portrait_char = players[0]->character;
	set_low_byte(portrait_bank, players[0]->colour);
	y_offset = 1u;
	cpu_akuma_portrait(players[0], players[1], portrait_bank, portrait_char);
	tile_row_blit_bank_pick_b((uint16_t)y_offset, tiles, portrait_bank, portrait_char, blit_leftover);
}

/* Blits a portrait: sets its bank (tile_row_bank) and its palette (palette_bank_pick, 0x900800 for 'side' set,
   else 0x900A00), then for a bank below 0xA the record of the table 0x03CA7E (0x03CA9E for 'side' 0) by the
   character, blitted as mirrored pairs, else the record 0x03CABE (0x03CBA4) as offset words. 'side' the portrait's
   side, set for the left (palette 0x900800, mirrored) (the original's D1). 'tiles' the tile map address the portrait
   is blitted at (the original's A0). 'portrait_bank' portrait bank in, left with the blit's palette word (the
   original's D2). 'portrait_char' portrait character in, left with the record's tile word (the original's D3).
   'record_word' left with a word of the blit record (the original's D4). */
void tile_row_blit_bank_pick_b(uint16_t side, uint32_t tiles, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &record_word)
{
	uint16_t character = (uint16_t)(int8_t)portrait_char;
	portrait_char = 0;
	record_word = 0;

	tile_row_bank = portrait_bank;
	cycles(36);
	portrait_bank = palette_bank_pick((uint8_t)side, portrait_bank, character);
	const uint8_t bank = tile_row_bank;
	cycles((bank < 0xAu) ? 26 : 24);
	if (bank < 0xAu)
	{
		character = (uint16_t)(character * 2u);
		uint32_t record = object_helpers_tile_row_blit_bank_pick_b_data_ADDRESS;
		cycles((side != 0u) ? 30 : 28);
		if (side == 0u)
		{
			record = tile_row_blit_bank_pick_b_data_2_ADDRESS;
			cycles(12);
		}
		set_low_word(portrait_bank, DATA16(record + (int16_t)character));
		record += (int16_t)portrait_bank;
		portrait_char = DATA16(record);
		record += 2u;
		record_word = DATA16(record);
		record += 2u;
		set_low_word(portrait_bank, DATA16(record));
		record += 2u;
		cycles(60);
		tile_blit_pairs_mirrored(side, tiles, record, portrait_bank, record_word, portrait_char);
	}
	else
	{
		uint32_t record = tile_row_blit_bank_pick_b_data_3_ADDRESS;
		cycles((side != 0u) ? 26 : 24);
		if (side == 0u)
		{
			record = tile_row_blit_bank_pick_b_data_4_ADDRESS;
			cycles(22);
		}
		portrait_char = DATA16(record);
		record += 2u;
		record_word = DATA16(record);
		record += 2u;
		set_low_word(portrait_bank, DATA16(record));
		record += 2u;
		cycles(34);
		tile_blit_words_offset_mirrored(side, tiles, record, record_word, portrait_bank, portrait_char);
	}
}

/* Blits both players' portraits, the winner's (saved_stage_index_p2 its index) through tile_row_blit_bank_pick
   and the other's through portrait_tile_row_blit_bank_pick: player 1's at x 0x10, player 2's at x 0xF0. 'y_offset'
   portrait y for the tile slice, then portrait bank (the original's D1). 'portrait_bank' portrait bank or side flag,
   left as the blit leaves it (the original's D2). 'portrait_char' portrait character, left as the blit leaves it
   (the original's D3). 'blit_leftover' left as the blit leaves it (the original's D4). */
void versus_winner_portraits_blit(uint32_t &y_offset, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &blit_leftover)
{
	uint32_t tiles = 0;
	portrait_bank = 0;
	blit_leftover = 0;
	uint32_t ignored = 0;

	const uint8_t winner = round_winner;
	cycles((winner == 2u) ? 26 : 28);
	if (winner == 2u)
	{
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0x10u, y_offset, ignored);
		portrait_bank = 1u;
		set_low_byte(portrait_char, players[0]->character);
		set_low_byte(y_offset, players[0]->colour);
		saved_stage_index_p2 = players[0]->index;
		cycles(66);
		tile_row_blit_bank_pick(tiles, y_offset, portrait_bank, portrait_char);
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0xF0u, y_offset, portrait_bank);
		y_offset = 0u;
		set_low_byte(portrait_char, players[1]->character);
		set_low_byte(portrait_bank, players[1]->colour);
		cycles(38);
		blit_leftover = portrait_tile_row_blit_bank_pick((uint16_t)y_offset, tiles, portrait_bank, portrait_char);
	}
	else
	{
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0x10u, y_offset, portrait_bank);
		set_low_byte(portrait_char, players[0]->character);
		set_low_byte(portrait_bank, players[0]->colour);
		cycles(46);
		portrait_tile_row_blit_bank_pick(1u, tiles, portrait_bank, portrait_char);
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0xF0u, y_offset, ignored);
		portrait_bank = 0u;
		set_low_byte(portrait_char, players[1]->character);
		set_low_byte(y_offset, players[1]->colour);
		saved_stage_index_p2 = players[1]->index;
		cycles(58);
		blit_leftover = tile_row_blit_bank_pick(tiles, y_offset, portrait_bank, portrait_char);
	}
}

/* Slices the main tile layer at x 0xF0 or 0x10 and clears an ending's panel there. 'right' set for the
   right side (x 0xF0) (the original's D0). 'y_offset' portrait y for the tile slice, as the slice leaves it (the
   original's D1). 'tiles_spent' tiles the panel clear spent (the original's D2). 'rows_spent' rows the panel clear
   spent (the original's D3). 'row_width' row width the panel clear leaves (the original's D4). */
void main_tiles_draw_at_side(uint8_t right, uint32_t &y_offset, uint32_t &tiles_spent, uint32_t &rows_spent, uint32_t &row_width)
{
	tiles_spent = 0;
	rows_spent = 0;
	row_width = 0;
	uint32_t ignored = 0;

	cycles((right != 0u) ? 14 : 16);
	const uint16_t x = (right != 0u) ? 0xF0u : 0x10u;
	y_offset = PORTRAIT_Y;
	cycles(34);
	const uint32_t tiles = tile_slice_main(x, y_offset, ignored);
	cycles(10);
	ending_obj_96::panel_clear(tiles, tiles_spent, rows_spent, row_width);
}

/* The object stage 8 (the stage owner's character CHAR_DICTATOR) has with its portraits: an object of type
   0x6B at (x, y), when one is free. p_object the object, else as it was. */
static void stage_prop_6b_spawn(int16_t x, int16_t y, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_STAGE_PROP_6B;
		object->pos_x = x;
		object->pos_y = y;
		cycles(64);
	}
	p_object = object;
}

/* stage_backdrop_setup's stage 8 object at (x, 0xC8). */
static void stage_8_prop_spawn(int16_t x, ram_ref<struct object> p_object)
{
	const uint8_t owner = stage_owner_char;
	cycles((owner != CHAR_DICTATOR) ? 26 : 24);
	if (owner == CHAR_DICTATOR)
		stage_prop_6b_spawn(x, 0xC8, p_object);
}

/* Resets scroll 1; blits the stage owner's portrait and player 1's saved character's, the winner (by
   saved_stage_index_p1) through tile_row_blit_bank_pick on its side, with stage 8's object on the owner's
   side (stage_8_prop_spawn). 'y_offset' portrait y for the tile slice, then bank or side flag (the original's D1).
   'portrait_bank' portrait bank or side flag, left as the blit leaves it (the original's D2). 'portrait_char'
   portrait character, left as the blit leaves it (the original's D3). 'blit_leftover' left as the blit leaves it
   (the original's D4). */
void stage_backdrop_setup(uint32_t y_offset, uint32_t &portrait_bank, uint32_t &portrait_char, uint32_t &blit_leftover, ram_ref<struct object> p_object)
{
	uint32_t tiles = 0;
	portrait_bank = 0;
	blit_leftover = 0;
	uint32_t ignored = 0;

	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	const uint8_t owner_on_left = saved_stage_index_p1;
	cycles((owner_on_left != 0u) ? 54 : 56);
	if (owner_on_left != 0u)
	{
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0x10u, y_offset, ignored);
		portrait_bank = 1u;
		set_low_byte(portrait_char, stage_owner_char);
		set_low_byte(y_offset, stage_variant);
		cycles(46);
		tile_row_blit_bank_pick(tiles, y_offset, portrait_bank, portrait_char);
		stage_8_prop_spawn(0x10, p_object);
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0xF0u, y_offset, portrait_bank);
		set_low_byte(portrait_char, saved_stage_char_p1);
		set_low_byte(portrait_bank, players[1]->colour);
		cycles(38);
		blit_leftover = portrait_tile_row_blit_bank_pick(0u, tiles, portrait_bank, portrait_char);
	}
	else
	{
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0x10u, y_offset, portrait_bank);
		y_offset = 1u;
		set_low_byte(portrait_char, saved_stage_char_p1);
		set_low_byte(portrait_bank, players[0]->colour);
		cycles(46);
		portrait_tile_row_blit_bank_pick((uint16_t)y_offset, tiles, portrait_bank, portrait_char);
		stage_8_prop_spawn(0xF0, p_object);
		y_offset = PORTRAIT_Y;
		cycles(34);
		tiles = tile_slice_main(0xF0u, y_offset, ignored);
		portrait_bank = 0u;
		set_low_byte(portrait_char, stage_owner_char);
		set_low_byte(y_offset, stage_variant);
		cycles(38);
		blit_leftover = tile_row_blit_bank_pick(tiles, y_offset, portrait_bank, portrait_char);
	}
}

/* A copy of tile_row_blit_bank_pick_b (the same C, at its own addresses). 'side' the portrait's side, set for the
   left (the original's D1). 'tiles' the tile map address the portrait is blitted at (the original's A0).
   'portrait_bank' portrait bank in, left with the blit's palette word (the original's D2). 'portrait_char' portrait
   character in, left as the blit leaves it (the original's D3). Hands back the blit's leftover word (the original's
   D4). */
uint32_t portrait_tile_row_blit_bank_pick(uint16_t side, uint32_t tiles, uint32_t &portrait_bank, uint32_t &portrait_char)
{
	uint32_t blit_leftover = 0;
	tile_row_blit_bank_pick_b(side, tiles, portrait_bank, portrait_char, blit_leftover);
	return blit_leftover;
}

/* Blits a tile row (a stage's portrait) after picking its palette bank: for a bank of 0xA or more the record
   0x0408AE (0x040994 with saved_stage_index_p2 set) as offset words; else a record of the table 0x04045E
   (0x0404FE) by the character ('portrait_char', ten records each) and a pick of 0 to 9 from the RNG and the frame
   number, blitted as mirrored pairs. 'tiles' the tile map address the portrait is blitted at (the original's A0).
   'portrait_bank' portrait bank in, left with the side (the original's D1). 'side_word' side flag in, left with the
   palette word (the original's D2). 'portrait_char' portrait character in, left with the record's tile word (the
   original's D3). Hands back a word of the blit record (the original's D4). */
uint32_t tile_row_blit_bank_pick(uint32_t tiles, uint32_t &portrait_bank, uint32_t &side_word, uint32_t &portrait_char)
{
	uint32_t blit_leftover = 0;
	uint32_t char_word = 0;
	uint32_t char_row = portrait_char;
	set_low_word(char_row, (uint16_t)(int8_t)char_row);
	uint32_t side = side_word;
	uint32_t bank = portrait_bank;
	tile_row_bank = bank;
	cycles(42);
	bank = palette_bank_pick((uint8_t)side, bank, (uint16_t)char_row);
	const uint8_t row_bank = tile_row_bank;
	cycles((row_bank >= 0xAu) ? 26 : 28);
	if (row_bank >= 0xAu)
	{
		uint32_t record = stage_scenery_1d_char_frame_put_palette_data_2_ADDRESS;
		const uint8_t winner_side = saved_stage_index_p2;
		cycles((winner_side == 0u) ? 34 : 32);
		if (winner_side != 0u)
		{
			record = stage_scenery_1d_char_frame_put_palette_data_3_ADDRESS;
			cycles(12);
		}
		char_word = (char_row & ~0xFFFFu) | DATA16(record);
		record += 2u;
		blit_leftover = DATA16(record);
		record += 2u;
		set_low_word(bank, DATA16(record));
		record += 2u;
		cycles(34);
		tile_blit_words_offset_mirrored((uint16_t)side, tiles, record, blit_leftover, bank, char_word);
	}
	else
	{
		bank = side;
		uint16_t count = (uint16_t)char_row;
		cycles((uint16_t)char_row == 0u ? 18 : 16);
		if ((uint16_t)char_row != 0u)
		{
			char_row = 0u;
			count--;
			cycles(8);
			uint16_t left = 0;
			do
			{
				char_row = (uint16_t)(char_row + 0xAu);
				left = count - 1u;
				count = left;
				cycles((left != 0xFFFFu) ? 18 : 22);
			} while (left != 0xFFFFu);
		}
		cycles(18);
		bool zero = false;
		uint32_t pick = rng(side, zero);
		set_low_byte(side, frame_number);
		side = side & ~0xFFF9u;
		pick = (uint16_t)((pick & 0xEu) + side);
		cycles(32);
		for (;;)
		{
			cycles((pick < 0xAu) ? 18 : 16);
			if (pick < 0xAu)
				break;
			pick = (uint16_t)(pick - 0xAu);
			cycles(18);
		}
		set_low_word(char_row, char_row + pick);
		side = (side & ~0xFFFFu) | bank;
		uint32_t record = object_helpers_tile_row_blit_bank_pick_data_ADDRESS;
		const uint8_t winner_side = saved_stage_index_p2;
		cycles((winner_side == 0u) ? 42 : 40);
		if (winner_side != 0u)
		{
			record = tile_row_blit_bank_pick_data_2_ADDRESS;
			cycles(12);
		}
		bank = DATA16(record + (int16_t)char_row);
		record += (int16_t)bank;
		char_word = (char_row & ~0xFFFFu) | DATA16(record);
		record += 2u;
		blit_leftover = DATA16(record);
		record += 2u;
		bank = DATA16(record);
		record += 2u;
		cycles(60);
		tile_blit_pairs_mirrored((uint16_t)side, tiles, record, bank, blit_leftover, char_word);
	}
	portrait_bank = side;
	side_word = bank;
	portrait_char = char_word;
	return blit_leftover;
}

/* Resets scroll 1; with stage 8, its object 0x6B at (0x30, 0xB8); loads the stage's palette rows
   (palette_rows_load_by_index by the stage owner's character and the stage's variant) and spawns the stage's
   scenery (type 0x1D, variant 0, at (0x10, 0xB0), with its player by stage_screen_side) and an object of type
   0x92 (variant 1, at (0x70, 0x50)). 'palette_word' left as the palette rows load leaves it (the original's D2).
   'char_word' low byte left with the stage owner's character (the original's D3). */
void stage_palette_objects_setup(uint32_t &palette_word, uint32_t &char_word, ram_ref<struct object> p_object)
{
	uint32_t load_count = palette_word;
	uint16_t load_char = (uint16_t)char_word;
	bool none_free = false;
	uint32_t ignored = 0;

	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	const uint8_t owner = stage_owner_char;
	cycles((owner != CHAR_DICTATOR) ? 58 : 56);
	if (owner == CHAR_DICTATOR)
		stage_prop_6b_spawn(0x30, 0xB8, p_object);
	set_low_byte(load_char, stage_owner_char);
	set_low_byte(load_count, stage_variant);
	cycles(44);
	load_count = palette_rows_load_by_index(load_count, load_char);
	cycles(12);
	cycles(18);
	obj8_alloc(ignored, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		p_object->active = 1u;
		p_object->obj_type = OBJ_STAGE_SCENERY_1D;
		p_object->variant = 0u;
		p_object->stage_scenery_1d.piece = stage_owner_char;
		p_object->stage_scenery_1d.bank_byte = stage_variant;
		p_object->pos_x = 0x10;
		p_object->pos_y = 0xB0;
		p_object->stage_scenery_1d.drawn = 0u;
		uint16_t player = 0x844Eu;
		const uint8_t screen_side = stage_screen_side;
		cycles((screen_side == 0u) ? 166 : 164);
		if (screen_side != 0u)
		{
			player = 0x884Eu;
			cycles(8);
		}
		p_object->stage_scenery_1d.layer_ptr = player;
		cycles(30);
		obj8_alloc(ignored, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			p_object->active = 1u;
			p_object->obj_type = OBJ_STAGE_PROP_92;
			p_object->variant = 1u;
			p_object->pos_x = 0x70;
			p_object->pos_y = 0x50;
			cycles(80);
		}
	}
	cycles(16);
	palette_word = load_count;
	set_low_byte(char_word, load_char);
}

/* As stage_palette_objects_setup for the fight: stage 8's object at (0xA0, 0xB8), the scenery of variant 1 at
   (0x40, 0xB0) and the object of type 0x92 at (0xE0, 0x50). 'palette_word' left as the palette rows load leaves it
   (the original's D2). 'char_word' low byte left with the stage owner's character (the original's D3). */
void game_stage_objects_setup(uint32_t &palette_word, uint32_t &char_word, ram_ref<struct object> p_object)
{
	uint32_t load_count = palette_word;
	uint16_t load_char = (uint16_t)char_word;
	bool none_free = false;
	uint32_t ignored = 0;

	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	const uint8_t owner = stage_owner_char;
	cycles((owner != CHAR_DICTATOR) ? 58 : 56);
	if (owner == CHAR_DICTATOR)
		stage_prop_6b_spawn(0xA0, 0xB8, p_object);
	set_low_byte(load_char, stage_owner_char);
	set_low_byte(load_count, stage_variant);
	cycles(44);
	load_count = palette_rows_load_by_index(load_count, load_char);
	cycles(12);
	cycles(18);
	obj8_alloc(ignored, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
		cycles(16);
	else
	{
		p_object->active = 1u;
		p_object->obj_type = OBJ_STAGE_SCENERY_1D;
		p_object->variant = 1u;
		p_object->stage_scenery_1d.piece = stage_owner_char;
		p_object->stage_scenery_1d.bank_byte = stage_variant;
		p_object->pos_x = 0x40;
		p_object->pos_y = 0xB0;
		cycles(130);
		cycles(18);
		obj8_alloc(ignored, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			cycles(16);
		else
		{
			p_object->active = 1u;
			p_object->obj_type = OBJ_STAGE_PROP_92;
			p_object->variant = 1u;
			p_object->pos_x = 0xE0;
			p_object->pos_y = 0x50;
			cycles(96);
		}
	}
	palette_word = load_count;
	set_low_byte(char_word, load_char);
}

/* Spawns the stage's ambient task: with saved_stage_aux_p1 set and region 0, the task 0x2400 with an argument
   at random (0x0460BA), or nothing (scene_busy cleared) in other regions; else scene_busy and a task by region
   (0x3000 in region 6, 0x1800 in the others but 0, 0x2400 in region 0) with an id at random from the region's
   row of player 1's saved character (0x046144, stage_ambient_id_adjust). 'kept_entry' word the task spawn keeps,
   returned (the original's D3). */
uint32_t stage_ambient_spawn(uint32_t kept_entry)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t aux = saved_stage_aux_p1;
	cycles((aux == 0u) ? 22 : 20);
	if (aux != 0u)
	{
		const uint16_t this_region = region;
		cycles((this_region == 0u) ? 22 : 20);
		if (this_region != 0u)
		{
			scene_busy = 0u;
			cycles(32);
			return kept_entry;
		}
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		const uint16_t task_arg = stage_ambient_spawn_data[(random & 0x1Eu) / 2u];
		cycles(40);
		task_spawn_when_free(0x2400u, task_arg, ignored_2, kept_entry);
		return kept_entry;
	}
	scene_busy = 1u;
	const uint32_t ids = stage_ambient_spawn_data_2_ADDRESS + (int16_t)TABLE16(stage_ambient_spawn_data_2, (uint32_t)(int16_t)region);
	const uint16_t row = (uint16_t)((uint32_t)(int8_t)saved_stage_char_p1 << 5);
	cycles(112);
	const uint32_t random = rng(ignored, zero);
	uint32_t id = DATA16(ids + (int16_t)((random & 0x1Eu) + row));
	cycles(44);
	id = stage_ambient_id_adjust(id);
	const uint16_t region_6 = region;
	cycles((region_6 == 6u) ? 26 : 24);
	if (region_6 == 6u)
	{
		cycles(18);
		task_spawn_when_free(0x3000u, (uint16_t)id, ignored_2, kept_entry);
		return kept_entry;
	}
	const uint16_t other_region = region;
	cycles((other_region != 0u) ? 22 : 20);
	if (other_region != 0u)
	{
		cycles(18);
		task_spawn_when_free(0x1800u, (uint16_t)id, ignored_2, kept_entry);
		return kept_entry;
	}
	cycles(18);
	task_spawn_when_free(0x2400u, (uint16_t)id, ignored_2, kept_entry);
	return kept_entry;
}

/* Swaps the ambient task's id for some stages: with player 1's saved character 8, 0x2E for 0x2A unless the
   owner is 0xC or 5; with 5 and the owner 0xC or 5, 0x5E for 0x76 and 0x5D for 0x75. 'ambient_id' ambient sound id,
   returned adjusted for the stage (the original's D1). */
uint32_t stage_ambient_id_adjust(uint32_t ambient_id)
{
	const uint8_t saved_char = saved_stage_char_p1;
	cycles((saved_char == 8u) ? 30 : 32);
	if (saved_char == 8u)
	{
		cycles((ambient_id != 0x2Eu) ? 18 : 16);
		if (ambient_id == 0x2Eu)
		{
			const uint8_t owner = stage_owner_char;
			cycles((owner == 0xCu) ? 26 : 24);
			if (owner != 0xCu)
			{
				const uint8_t owner_2 = stage_owner_char;
				cycles((owner_2 == 5u) ? 26 : 24);
				if (owner_2 != 5u)
				{
					ambient_id = 0x2Au;
					cycles(8);
				}
			}
		}
		cycles(16);
		return ambient_id;
	}
	cycles((saved_char != 5u) ? 18 : 16);
	if (saved_char != 5u)
	{
		cycles(16);
		return ambient_id;
	}
	const uint8_t owner = stage_owner_char;
	cycles((owner == 0xCu) ? 26 : 24);
	if (owner != 0xCu)
	{
		const uint8_t owner_2 = stage_owner_char;
		cycles((owner_2 != 5u) ? 26 : 24);
		if (owner_2 != 5u)
		{
			cycles(16);
			return ambient_id;
		}
	}
	cycles((ambient_id != 0x5Eu) ? 18 : 16);
	if (ambient_id == 0x5Eu)
	{
		cycles(24);
		return 0x76u;
	}
	cycles((ambient_id != 0x5Du) ? 18 : 16);
	if (ambient_id == 0x5Du)
	{
		ambient_id = 0x75u;
		cycles(8);
	}
	cycles(16);
	return ambient_id;
}

/* Clears 16 longs of object RAM at 'address'. 'address' start of the object RAM block to clear (the original's A0). */
void objram_block_clear_16(uint32_t address)
{
	for (uint32_t repeat = 0; repeat < 14u; repeat++)
	{
		io_write32(address, 0u);
		address += 4u;
	}
	io_write32(address, 0u);
	io_write32(address + 4u, 0u);
	cycles(212);
}

/* In the linked game's demo before slot round 8, spawns an object of type 0x89 (variant 1) and hands it back;
   else ending_intro_89::spawn. */
uint32_t object_methods::spawn_ending_intro_89(void)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		const uint8_t demo = demo_input_mode;
		cycles((demo == 0u) ? 22 : 20);
		if (demo != 0u)
		{
			const uint8_t round_8 = slot_round_8;
			cycles((round_8 != 0u) ? 22 : 20);
			if (round_8 == 0u)
			{
				bool none_free = false;
				uint32_t ignored = 0;
				cycles(18);
				obj8_alloc(ignored, object.address, none_free);
				cycles(none_free ? 10 : 8);
				if (!none_free)
				{
					object->active = 1u;
					object->obj_type = OBJ_ENDING_INTRO_89;
					object->variant = 1u;
					cycles(64);
					return address_of(object);
				}
			}
		}
	}
	return ending_intro_89(object).spawn();
}

/* A copy of obj_tile_anim_first_frame with the tile animation at 0x04725A. 'tile_columns' tile columns of the first
   frame (the original's D3). 'tile_rows' tile rows of the first frame (the original's D4). */
void object_methods::stage_prop_24_obj_tile_anim_first_frame(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;

	object->state += 2u;
	cycles(34);
	tile_anim_first_frame(stage_prop_24_obj_tile_anim_first_frame_anim_ptr_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* A copy of tile_anim_tick_keep_count. 'tile_offset' tile offset word of the tile animation (the original's D1).
   'tile_columns' tile columns of the animation frame (the original's D3). 'tile_rows' tile rows of the animation
   frame (the original's D4). */
void object_methods::stage_prop_24_tile_anim_tick_keep_count(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_anim_tick_keep_count(object, tile_offset, count, tile_columns, tile_rows);
}

/* A copy of obj_anim_advance_and_cull_service. */
uint32_t object_methods::stage_prop_24_obj_anim_advance_and_cull_service(uint32_t frame_slot)
{
	return obj_anim_advance_and_cull_service(frame_slot, object);
}

/* Steps the state, clears the list index and installs the animation 'anim_record'. */
static void anim_install_list_0(ram_ptr<struct object> object, uint32_t anim_record)
{
	object->state += 2u;
	object->list_index = 0u;
	cycles(50);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* Steps the state, clears the list index and installs the animation at 0x04782A. */
void obj_anim_install_state_step(ram_ptr<struct object> object)
{
	anim_install_list_0(object, obj_anim_install_state_step_anim_record_ADDRESS);
}

/* A copy of stage_piece_init: steps the state and installs the animation at 0x047A5E. */
void object_methods::player_effect_25_obj6_type_0_init(void)
{
	object->state += 2u;
	cycles(34);
	anim::install_resolved(rom_pointer(player_effect_25_obj6_type_0_init_anim_record_ADDRESS), object);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::player_effect_25_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* A copy of obj_anim_install_state_step with the animation at 0x047CA8. */
void object_methods::player_effect_25_obj_anim_install_state_step(void)
{
	anim_install_list_0(object, player_effect_25_obj_anim_install_state_step_anim_record_ADDRESS);
}

/* By its substate through the table 0x0485AA (with the high byte of 'state'), waits for the ending's player to come
   near (obj_substate_cull_a_start), then nothing; culls the object either way. 'dispatch_word' jump-table word,
   returned as the cull service leaves it (the original's D1). */
uint32_t obj_substate_cull_a(uint16_t state, uint32_t dispatch_word, ram_ptr<struct object> object)
{
	set_low_word(dispatch_word, obj_substate_cull_a_table[((state & ~0xFFu) | object->substate) / 2u]);
	cycles(48);
	switch ((uint16_t)dispatch_word)
	{
	case 0x4u: /* entry 0 */
		dispatch_word = object_methods(object).obj_substate_cull_a_start(dispatch_word);
		break;
	case 0x56u: /* entry 2 */
		obj_substate_cull_a_idle();
		break;
	default:
		invalid_jump(obj_substate_cull_a_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return object_methods(object).obj_cull_service(dispatch_word);
}

/* Once the ending's player is within 0x30 of its x, stops at y 0x40; while it is above y 0x40, it flies (vel
   0x300 and accel 0x25 across, mirrored when it faces left, 0x80 and 0xC up) with friction. 'gap_x' word handed back
   with the player's x distance plus 0x30 in its low word (the original's D1). */
uint32_t object_methods::obj_substate_cull_a_start(uint32_t gap_x)
{
	const uint32_t player = (int16_t)ending_player;
	set_low_word(gap_x, mem_read16(player + 6u));
	set_low_word(gap_x, gap_x - object->pos_x);
	set_low_word(gap_x, gap_x + 0x30u);
	cycles((uint16_t)gap_x < 0x60u ? 62 : 60);
	if ((uint16_t)gap_x < 0x60u)
	{
		object->substate += 2u;
		object->pos_y = 0x40;
		cycles(32);
		obj_substate_cull_a_idle();
		return gap_x;
	}
	const uint16_t pos_y = object->pos_y;
	cycles((pos_y >= 0x40u) ? 26 : 24);
	if (pos_y < 0x40u)
	{
		object->vel_y = 0x80u;
		object->accel_y = 0xCu;
		object->vel_x = 0x300u;
		object->accel_x = 0x25u;
		cycles((object->facing != FACING_LEFT) ? 86 : 84);
		if (object->facing == FACING_LEFT)
		{
			object->vel_x = 0u - object->vel_x;
			object->accel_x = 0u - object->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	apply_friction(object);
	return gap_x;
}

/* Entry 2 of obj_substate_cull_a's table at 0x0485AA: does nothing. */
void obj_substate_cull_a_idle(void)
{
	cycles(16);
}

/* Merges eight longs of colours from 'source' into the palette RAM at 'palette', keeping the bits 0xFFF0FFF of
   each. 'source' the eight longs of colours (the original's A0). 'palette' the palette RAM they are merged into (the
   original's A1). */
void copy_record_merge_bright(uint32_t source, uint32_t palette)
{
	for (uint32_t index = 0; index < 8u; index++)
	{
		io_write32(palette, (io_read32(palette) & ~0xFFF0FFFu) | mem_read32(source));
		palette += 4u;
		source += 4u;
	}
	cycles(448);
}

/* By its state through the table 0x04B04A: sets itself up (obj_palette_and_anim_install_b), animates, then is
   freed. 'dispatch_word' jump-table word, as the state leaves it (the original's D1). */
void obj_state_dispatch_a(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &spent_page)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_state_dispatch_a_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		obj_palette_and_anim_install_b(object, dispatch_word, spent_page);
		return;
	case 2:
		dispatch_word = object_methods(object).ending_deejay_2b_obj_anim_advance_and_cull(dispatch_word);
		return;
	case 4:
	case 6:
		object_methods(object).obj_free();
		return;
	default:
		invalid_jump(obj_state_dispatch_a_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the state, sets plane_sel 0xFF and the list index by the variant from 'list_indexes', applies the
   palettes of the table 'palettes' for variant 0, and installs the variant's animation from 'anim_table': the
   code the original has at several addresses (the *_obj_palette_and_anim_install_b functions). 'spent_palette' the
   palette list walk's palette index scratch, left 0 (the original's D1). 'spent_page' the palette list walk's
   scratch, left 0 (the original's D2). */
static void palette_and_anim_install_b(ram_ptr<struct object> object, const uint8_t *list_indexes, uint32_t palettes, uint32_t anim_table, uint32_t &spent_palette, uint32_t &spent_page)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = list_indexes[object->variant];
	cycles((object->variant != 0u) ? 92 : 90);
	if (object->variant == 0u)
	{
		cycles(32);
		palette_pages_apply_from_table(palettes, spent_palette, spent_page);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(anim_table), object);
}

/* palette_and_anim_install_b with the list indexes 0x04B086, the palettes 0x04B08E and the animations
   0x04B0BC. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1). 'spent_page'
   the palette list walk's scratch, left 0 (the original's D2). */
void obj_palette_and_anim_install_b(ram_ptr<struct object> object, uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_b(object, obj_palette_and_anim_install_b_data, object_helpers_obj_palette_and_anim_install_b_data_ADDRESS, obj_palette_and_anim_install_b_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_deejay_2b_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Frees the object (a copy of obj8_free_tail). */
void object_methods::obj_free(void)
{
	obj8_free_tail();
}

/* The object of type 0x2D: by its state through the table 0x04B6CE, sets itself up, runs (obj_type_2d_run),
   then is freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_2d_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_type_2d_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		object_methods(object).obj_type_2d_init();
		return dispatch_word;
	case 2:
		return object_methods(object).obj_type_2d_run(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_2d_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_2d's first state: merges its colours (0x04B6FA) into the palette RAM at 0x9003C0, list 0, not done,
   and its animation (0x04B7C2). */
void object_methods::obj_type_2d_init(void)
{
	object->state += 2u;
	cycles(54);
	copy_record_merge_bright(object_helpers_obj_type_2d_init_data_ADDRESS, 0x9003C0u);
	object->list_index = 0u;
	object->obj_type_2d.done = 0u;
	cycles(50);
	anim::install_resolved(rom_pointer(obj_type_2d_init_anim_record_ADDRESS), object);
}

/* obj_type_2d's run, by its substate through the table 0x04B72A: waits for its start, jumps, lands and slides,
   then animates; then it is on screen when within 0x40 of the screen (0x280 across, 0x200 down from the
   coordinates obj_screen_coords hands back), and does the class dispatch only then. 'dispatch_word' jump-table word,
   returned as the cull and class dispatch leave it (the original's D1). */
uint32_t object_methods::obj_type_2d_run(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj_type_2d_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		dispatch_word = obj_type_2d_step_state_2_start(dispatch_word);
		break;
	case 2:
		obj_type_2d_slide();
		break;
	case 4:
		dispatch_word = obj_type_2d_slide_animate(dispatch_word);
		break;
	case 6:
		dispatch_word = obj_anim_advance_keep_frame_word(dispatch_word, object);
		break;
	default:
		invalid_jump(obj_type_2d_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	cycles((object->active == 0u) ? 22 : 20);
	if (object->active != 0u)
	{
		uint32_t x = 0, layer = 0;
		object->onscreen = 0u;
		cycles(34);
		obj_screen_coords(x, dispatch_word, layer);
		x = (uint16_t)(x - mem_read16(layer + 6u) + 0x40u);
		cycles((x > 0x280u) ? 38 : 36);
		if (x <= 0x280u)
		{
			set_low_word(dispatch_word, dispatch_word - mem_read16(layer + 0xAu));
			set_low_word(dispatch_word, dispatch_word + 0x40u);
			cycles((uint16_t)dispatch_word > 0x200u ? 38 : 36);
			if ((uint16_t)dispatch_word <= 0x200u)
			{
				object->onscreen++;
				cycles(16);
				return obj_class_dispatch(dispatch_word);
			}
		}
	}
	obj_class_dispatch_table_idle();
	return dispatch_word;
}

/* obj_type_2d's wait: once told to start (skip_start), jumps forward (0x180 across, mirrored when it faces
   left, falling at 0x48) and animates. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_2d_step_state_2_start(uint32_t frame_word)
{
	cycles((object->obj_type_2d.skip_start != 0u) ? 22 : 20);
	if (object->obj_type_2d.skip_start == 0u)
	{
		cycles(16);
		return frame_word;
	}
	object->substate += 2u;
	object->vel_x = 0x180u;
	cycles((object->facing != FACING_LEFT) ? 54 : 52);
	if (object->facing == FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		cycles(16);
	}
	object->vel_y = 0u;
	object->accel_x = 0u;
	object->accel_y = 0x48u;
	uint32_t ignored = 0;
	cycles(58);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}

/* obj_type_2d's jump: moves (apply_friction) until it comes below y 0x24, then lands there (done), and bounces
   off at 0x200 across (mirrored when it faces left) and up, with a wait of 0xA frames. */
void object_methods::obj_type_2d_slide(void)
{
	cycles(((uint16_t)object->pos_y < 0x24u) ? 26 : 24);
	if ((uint16_t)object->pos_y >= 0x24u)
	{
		cycles(10);
		apply_friction(object);
		return;
	}
	object->substate += 2u;
	object->timer = 0xAu;
	object->obj_type_2d.done = 1u;
	object->pos_y = 0x24;
	object->vel_x = 0x200u;
	cycles((object->facing != FACING_LEFT) ? 102 : 100);
	if (object->facing == FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		cycles(16);
	}
	object->vel_y = 0x200u;
	cycles(26);
	apply_friction(object);
}

/* obj_type_2d's bounce: after its wait, moves until it comes below y 0x24 again, then stays there and
   animates. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_2d_slide_animate(uint32_t frame_word)
{
	cycles((object->timer == 0u) ? 22 : 20);
	if (object->timer != 0u)
	{
		object->timer--;
		cycles(32);
		return frame_word;
	}
	cycles(((uint16_t)object->pos_y < 0x24u) ? 26 : 24);
	if ((uint16_t)object->pos_y < 0x24u)
	{
		object->substate += 2u;
		object->pos_y = 0x24;
		cycles(32);
		return obj_anim_advance_keep_frame_word(frame_word, object);
	}
	cycles(10);
	apply_friction(object);
	return frame_word;
}

/* Advances the object's animation and hands back its 'frame_word' (anim_advance_ret). 'frame_word' frame word anim::advance
   leaves, returned (the original's D1). */
uint32_t obj_anim_advance_keep_frame_word(uint32_t frame_word, ram_ptr<struct actor> actor)
{
	return anim_advance_ret(actor, frame_word);
}

/* The scene's object of type 0x13: its step by state through the table 0x04B962 (start, run, free).
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t attract_intro_13_scene_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, attract_intro_13_scene_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		attract_intro_13(object).scene_init();
		return dispatch_word;
	case 2:
		return attract_intro_13(object).run(state, dispatch_word);
	case 4:
	case 6:
		attract_intro_13(object).free();
		return dispatch_word;
	default:
		invalid_jump(attract_intro_13_scene_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Once its speed drops below 0x100, steps on at 0x100 with no acceleration and a wait of 0x40 frames (as
   obj_cull_slow_start with 0x50). */
void object_methods::obj_cull_slow_start_100(void)
{
	cycles((object->vel_x >= 0x100u) ? 26 : 24);
	if (object->vel_x < 0x100u)
	{
		object->substate += 2u;
		object->vel_x = 0x100u;
		object->accel_x = 0u;
		object->timer = 0x40u;
		cycles(64);
	}
	cycles(16);
}

/* Counts the wait down, then steps on with the acceleration 0xFFEC (as obj_cull_wait with 0xFFF2). */
void object_methods::obj_cull_wait_ffec(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	object->accel_x = 0xFFECu;
	cycles(48);
}

/* Once the object's x passes 0x280 (unsigned), goes to its next state (as obj_cull_exit_right with
   0x1E0). */
void object_methods::obj_cull_exit_right_280(void)
{
	const uint16_t pos_x = object->pos_x;
	cycles((pos_x < 0x280u) ? 26 : 24);
	if (pos_x < 0x280u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	cycles(48);
}

/* Steps the state, sets plane_sel 0xFF, applies the palettes of the table 'palettes' for variant 0, then the
   list index by the variant from 'list_indexes' and the variant's animation from 'anim_table': the code the
   original has at several addresses (the *_obj_palette_and_anim_install_a functions). 'spent_palette' the palette
   list walk's palette index scratch, left 0 (the original's D1). 'spent_page' the palette list walk's scratch, left
   0 (the original's D2). */
static void palette_and_anim_install_a(ram_ptr<struct object> object, uint32_t palettes, const uint8_t *list_indexes, uint32_t anim_table, uint32_t &spent_palette, uint32_t &spent_page)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	uint32_t variant = object->variant;
	cycles((variant != 0u) ? 58 : 56);
	if (variant == 0u)
	{
		cycles(28);
		palette_pages_apply_from_table(palettes, spent_palette, spent_page);
		variant = object->variant;
		cycles(12);
	}
	object->list_index = list_indexes[variant];
	cycles(40);
	anim::install(variant, rom_pointer(anim_table), object);
}

/* palette_and_anim_install_a with the palettes 0x04C428, the list indexes 0x04C424 and the animations
   0x04C444. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1). 'spent_page'
   the palette list walk's scratch, left 0 (the original's D2). */
void obj_palette_and_anim_install_a(ram_ptr<struct object> object, uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_a(object, object_helpers_obj_palette_and_anim_install_a_data_ADDRESS, obj_palette_and_anim_install_a_data, obj_palette_and_anim_install_a_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_2f_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* The class-0x08 object of type 0x31 (scenery_part_31's family): by its state through the table 0x04C736,
   sets itself up by its variant (obj_arms_family_init), runs by its variant (obj_arms_family_run), then is
   freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_dispatch_arms_family(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_dispatch_arms_family_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return obj_arms_family_init(dispatch_word, object);
	case 2:
		return object_methods(object).obj_arms_family_run(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_dispatch_arms_family_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_dispatch_arms_family's first state: clears scene_cue and sets up its palette by its variant (0 or 1,
   table 0x04C754). 'dispatch_word' jump-table word, returned as the palette init leaves it (the original's D1). */
uint32_t obj_arms_family_init(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	object->state += 2u;
	scene_cue = 0u;
	const uint8_t variant = object->variant;
	set_low_word(dispatch_word, obj_arms_family_init_table[variant]);
	cycles(76);
	switch (variant)
	{
	case 0:
		return scenery_part_31(object).init_palette(dispatch_word);
	case 1:
		return scenery_part_31(object).init_palette_b(dispatch_word);
	default:
		invalid_jump(obj_arms_family_init_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_dispatch_arms_family's run by its variant (0 or 1, table 0x04C79E). 'dispatch_word' jump-table word, returned
   as the state leaves it (the original's D1). */
uint32_t object_methods::obj_arms_family_run(uint32_t dispatch_word)
{
	const uint8_t variant = object->variant;

	set_low_word(dispatch_word, obj_arms_family_state_2_table[variant]);
	cycles(44);
	switch (variant)
	{
	case 0:
		scenery_part_31(object).colour_free();
		return dispatch_word;
	case 1:
		return scenery_part_31(object).colour_scroll_free();
	default:
		invalid_jump(obj_arms_family_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Adds 'offset_y' to the y of count+1 sprites from 'sprites' (8 bytes each) and posts the object RAM's copy. 'offset_y' the amount
   added to each sprite's y (the original's D0). 'sprites' the first sprite in the object RAM (the original's A0). */
uint32_t objram_sprites_move_y(uint16_t offset_y, uint32_t count, uint32_t sprites)
{
	uint16_t left = 0;
	do
	{
		io_write16(sprites + 2u, io_read16(sprites + 2u) + offset_y);
		left = count - 1u;
		count = left;
		sprites += 8u;
		cycles((left != 0xFFFFu) ? 34 : 38);
	} while (left != 0xFFFFu);
	cycles(10);
	objram_copy_req_post();
	return count;
}

/* Spawns a hit effect of type 0x23, variant 6, owned by 'owner'. */
void spawn_throw_mash_effect(uint16_t owner, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	bool none_free = false;

	cycles(18);
	obj8_alloc(new_free_sp, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return;
	}
	p_object->active = 1u;
	p_object->obj_type = OBJ_HIT_EFFECT_23;
	p_object->variant = 6u;
	p_object->owner = owner;
	cycles(60);
	cycles(16);
}

/* palette_and_anim_install_b with the list indexes, palettes (0x04DAA6) and animations (0x04DAC0) of
   ending_obj_32. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_obj_32_obj_palette_and_anim_install_b(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_b(object, ending_obj_32_obj_palette_and_anim_install_b_data, object_helpers_ending_obj_32_obj_palette_and_anim_install_b_data_ADDRESS, ending_obj_32_obj_palette_and_anim_install_b_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_32_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Spawns an object of type 0x35 at the player's place, facing its way: with a KO record kind, in palette 0xF
   (6 for kind 2). Hands back the object (when one was free). */
ram_ptr<struct object> object_methods::hit_spark_spawn_at_player(ram_ptr<struct player> player)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return object;
	}
	object->active = 1u;
	object->obj_type = OBJ_HIT_SPARK_35;
	const uint8_t ko_record_kind = player->ko_record_kind;
	cycles((ko_record_kind == 0u) ? 54 : 52);
	if (ko_record_kind != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0xFu;
		const uint8_t kind = player->ko_record_kind;
		cycles((kind != 2u) ? 58 : 56);
		if (kind == 2u)
		{
			object->palette = 6u;
			cycles(16);
		}
	}
	object->pos_x = player->pos_x;
	object->pos_y = player->pos_y;
	object->step_index = player->facing;
	cycles(60);
	cycles(16);
	return object;
}

/* Spawns the hit spark (type 0x35, variant 1) of the hit on the player: owned by it, facing its way, lasting
   by the hit's strength (0x04DE02), in palette 0xF for the reaction 0x2A. 'new_free_sp' the free list's new stack
   pointer (the original's A0). */
void hit_spark_spawn(ram_ptr<struct player> player, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;

	cycles(18);
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
		cycles(16);
	else
	{
		object->active = 1u;
		object->obj_type = OBJ_HIT_SPARK_35;
		object->variant = 1u;
		object->owner = address_of(player);
		const uint8_t hit_reaction = player->hit_reaction;
		cycles((hit_reaction != 0x2Au) ? 86 : 84);
		if (hit_reaction == 0x2Au)
		{
			object->palette_override = 1u;
			object->palette = 0xFu;
			cycles(32);
		}
		object->step_index = player->facing;
		object->timer = hit_spark_spawn_timer[(int16_t)(int8_t)player->hit_strength];
		cycles(74);
	}
	p_object = object;
}

/* Spawns an object of type 0x35 (variant 2) owned by the player and facing its way. */
void hit_spark_spawn_variant_2(ram_ptr<struct player> player, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;

	cycles(18);
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_HIT_SPARK_35;
		object->variant = 2u;
		object->owner = address_of(player);
		object->step_index = player->facing;
		cycles(96);
	}
	cycles(16);
	p_object = object;
}

/* Whether the camera may shake: not in the linked game's no-damage mode nor the ending's fight, and no shake
   out (camera_shake_spawned). */
static bool camera_shake_may_spawn(void)
{
	const uint8_t no_damage = linked_no_damage;
	cycles((no_damage != 0u) ? 22 : 20);
	if (no_damage != 0u)
		return false;
	const uint8_t in_ending = ending_fight;
	cycles((in_ending != 0u) ? 22 : 20);
	if (in_ending != 0u)
		return false;
	const uint8_t spawned = camera_shake_spawned;
	cycles((spawned != 0u) ? 22 : 20);
	return spawned == 0u;
}

/* Spawns the camera shake (type 0x36, 8 frames) when it may (camera_shake_may_spawn). 'new_free_sp' the free list's
   new stack pointer (the original's A0). */
void camera_shake_spawn_8_frames(uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	if (camera_shake_may_spawn())
	{
		bool none_free = false;
		cycles(18);
		obj8_alloc(new_free_sp, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_CAMERA_SHAKE_OBJ_36;
			object->timer = 8u;
			camera_shake_spawned = 1u;
			cycles(64);
		}
	}
	cycles(16);
	p_object = object;
}

/* Spawns the camera shake (type 0x36, 5 frames) when it may (camera_shake_may_spawn). Hands back the object
   (when one was free). */
ram_ptr<struct object> object_methods::camera_shake_object_spawn(void)
{
	if (!camera_shake_may_spawn())
	{
		cycles(16);
		return object;
	}
	bool none_free = false;
	uint32_t ignored = 0;
	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return object;
	}
	object->active = 1u;
	object->obj_type = OBJ_CAMERA_SHAKE_OBJ_36;
	object->timer = 5u;
	camera_shake_spawned = 1u;
	cycles(80);
	return object;
}

/* Shakes the screen by 'jolt': the main layer's camera and screen_y. 'jolt' the shake's offset added to the y's (the
   original's D0). */
void camera_shake_layer_a(uint16_t jolt)
{
	stage_cam_y0 += jolt;
	screen_y += jolt;
	cycles(48);
}

/* Shakes the screen by 'jolt': screen_y and the back layer's camera. 'jolt' the shake's offset added to the y's (the
   original's D0). */
void camera_shake_layer_b(uint16_t jolt)
{
	screen_y += jolt;
	stage_cam_y1 += jolt;
	cycles(48);
}

/* Shakes the screen by 'jolt': both layers' cameras and screen_y. 'jolt' the shake's offset added to the y's (the
   original's D0). */
void camera_shake_both(uint16_t jolt)
{
	stage_cam_y0 += jolt;
	screen_y += jolt;
	stage_cam_y1 += jolt;
	cycles(64);
}

/* A side's bar (player 1's for variant 0, else player 2's): stays put for a human with a portrait bank of 0xA
   or more; else slides out by the high word of data_ptr (left for variant 0, right for the others), which
   slows by 0x3800 a frame down to 0, and is culled. 'dispatch_word' word the cull service leaves, returned (the
   original's D1). */
uint32_t object_methods::bar_side(uint32_t dispatch_word)
{
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	cycles((object->variant == 0u) ? 30 : 28);
	if (object->variant != 0u)
	{
		player = pointer_to(0xFFFF884Eu);
		cycles(8);
	}
	const uint8_t colour = player->colour;
	cycles((colour < 0xAu) ? 26 : 24);
	if (colour >= 0xAu)
	{
		const uint8_t human_controlled = player->human_controlled;
		cycles((human_controlled == 0u) ? 22 : 20);
		if (human_controlled != 0u)
		{
			cycles(16);
			return dispatch_word;
		}
	}
	cycles((object->data_ptr == 0u) ? 26 : 28);
	if (object->data_ptr == 0u)
	{
		cycles(10);
		return obj_cull_service(dispatch_word);
	}
	const uint32_t speed = object->data_ptr - 0x3800u;
	object->data_ptr = speed;
	cycles((int32_t)speed >= 0 ? 42 : 40);
	if ((int32_t)speed < 0)
	{
		object->data_ptr = 0u;
		cycles(24);
	}
	const uint16_t step = (uint16_t)(object->data_ptr >> 16u);
	cycles((object->variant != 0u) ? 34 : 32);
	if (object->variant == 0u)
	{
		object->pos_x -= step;
		cycles(26);
		return obj_cull_service(dispatch_word);
	}
	object->pos_x += step;
	cycles(16);
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Advances the animation and hands back its 'frame_word' (anim_advance_ret). 'frame_word' frame word anim::advance leaves,
   returned (the original's D1). */
uint32_t player_effect_3a_anim_advance_ret(uint32_t frame_word, ram_ptr<struct actor> actor)
{
	return anim_advance_ret(actor, frame_word);
}

/* The round's end bonus object (type 0x3B): by its state through the table 0x04E9C0, set up by its variant
   (round_end_obj_3b::obj_move_family_init), runs (obj_move_family_run), then is freed. 'dispatch_word' jump-table
   word, as the state leaves it (the original's D1).
   'fill_count' count register threaded through to the state's step (the original's D2). 'tile_columns' register
   threaded through to the state's step (the original's D3). 'kept_pointer' pointer threaded through to the state's
   step (the original's A4). */
void obj_move_family_dispatch(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_move_family_dispatch_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		round_end_obj_3b(object).obj_move_family_init(dispatch_word, fill_count, tile_columns, kept_pointer);
		return;
	case 2:
		object_methods(object).obj_move_family_run(dispatch_word, fill_count, tile_columns, kept_pointer);
		return;
	case 4:
	case 6:
		object_methods(object).obj_move_family_free();
		return;
	default:
		invalid_jump(obj_move_family_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Entry 0x8 of round_end_obj_3b_obj_move_family_init's table at 0x04EA06, indexed by the variant: before slot
   round 8 frees the object (and hands back what obj_move_family_free does); else hands back the table 0x04F0B2
   (in slot round 8's round 1) or 0x04F0CA. 'round_out' slot_round_8 in its low byte (the original's D1). Hands
   back the move table for the slot round (the original's A0). */
uint32_t object_methods::obj_move_family_init_free(uint32_t &round_out)
{
	uint32_t anim_record = object_helpers_obj_move_family_init_free_data_ADDRESS;
	const uint8_t round = slot_round_8;
	cycles((round == 0u) ? 30 : 32);
	if (round == 0u)
	{
		anim_record = obj_move_family_free();
		set_low_byte(round_out, round);
		return anim_record;
	}
	cycles((round == 1u) ? 18 : 16);
	if (round != 1u)
	{
		anim_record = obj_move_family_init_free_data_2_ADDRESS;
		cycles(8);
	}
	cycles(16);
	set_low_byte(round_out, round);
	return anim_record;
}

/* The bonus object's run by its variant through the table 0x04EBEE: counts the time bonus (0), the vitality
   bonus (2), shows the total (4), or nothing; then the class dispatch unless the objects are halted. 'dispatch_word'
   the jump-table word, left as the class dispatch's result (the original's D1). 'task_offset' the bonus counts' task
   offset word (the original's D2). 'kept_entry' the bonus counts' kept entry word (the original's D3). */
void object_methods::obj_move_family_run(uint32_t &dispatch_word, uint32_t &task_offset, uint32_t &kept_entry, uint32_t &kept_pointer)
{
	const uint8_t variant = object->variant;

	set_low_word(dispatch_word, obj_move_family_state_2_table[variant / 2u]);
	cycles(48);
	switch (variant)
	{
	case 0:
		round_end_obj_3b(object).time_bonus_count(dispatch_word, task_offset, kept_entry);
		break;
	case 2:
		round_end_obj_3b(object).vital_bonus_count(dispatch_word, task_offset, kept_entry);
		break;
	case 4:
		round_end_obj_3b(object).bonus_total_show(dispatch_word, task_offset, kept_entry, kept_pointer);
		break;
	case 6:
	case 8:
		obj_move_family_variant_6_idle();
		break;
	default:
		invalid_jump(obj_move_family_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	const uint8_t halted = objects_halted;
	cycles((halted == 0u) ? 22 : 20);
	if (halted == 0u)
	{
		cycles(10);
		dispatch_word = obj_class_dispatch(dispatch_word);
	}
	else
		cycles(16);
}

/* Entries 6 and 8 of obj_move_family_state_2's table at 0x04EBEE: does nothing. */
void obj_move_family_variant_6_idle(void)
{
	cycles(16);
}

/* Puts count-2 hex digits of 'bcd_value' as tiles (0x8100 on), lowest first, backwards from 'tiles'. 'tiles' the address after the
   lowest digit's tile (filled backwards) (the original's A1). 'bcd_value' BCD number whose digits are put, low digit
   first (the original's D0). 'last_tile' low word left with the last digit tile put (the original's D1). 'p_count'
   the digit count plus 2 in its low word, left with the loop's spent count (the original's D2). */
void digit_tiles_put(uint16_t bcd_value, uint32_t tiles, uint32_t &last_tile, uint32_t &p_count)
{
	uint16_t count = (uint16_t)p_count;
	uint16_t tile = 0;
	uint16_t left = 0;

	count -= 3u;
	cycles(4);
	do
	{
		tile = (uint16_t)((bcd_value & 0xFu) - 0x7F00u);
		tiles -= 2u;
		mem_write16(tiles, tile);
		bcd_value = (uint16_t)bcd_value >> 4;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 52 : 56);
	} while (left != 0xFFFFu);
	cycles(16);
	set_low_word(last_tile, tile);
	set_low_word(p_count, count);
}

/* Frees the object; hands back obj8_free's result. */
uint32_t object_methods::obj_move_family_free(void)
{
	cycles(10);
	return obj8_free(address_of(object));
}

/* A score display (type 0x8A): by its state through the table 0x04EE32, sets itself up (obj_type_8a_init),
   then is drawn, then freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's
   D1). */
uint32_t obj_type_8a_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_type_8a_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_8a_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_8a_draw(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj_move_family_free();
		return dispatch_word;
	default:
		invalid_jump(obj_type_8a_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_8a's first state: list 2; copies the 0x1D words of its sprites (0x04EFDE, 0x04F018 in region 6)
   to 0xFF227C (variant 0, player 1's) or 0xFF22B6 (player 2's), adds the variant to their byte 0x35 back from
   the end, puts the player's score (obj_type_8a_sprites_set_a/b) and installs its animation (0x04F0E2 or
   0x04F0FA). 'digit_word' low byte set to the variant, returned as the score digits leave it (the original's D1). */
uint32_t object_methods::obj_type_8a_init(uint32_t digit_word)
{
	object->state += 2u;
	object->list_index = 2u;
	uint32_t source = object_helpers_obj_type_8a_init_data_ADDRESS;
	const uint16_t this_region = region;
	cycles((this_region != 6u) ? 66 : 64);
	if (this_region == 6u)
	{
		source = obj_type_8a_init_data_2_ADDRESS;
		cycles(8);
	}
	uint32_t anim_record = obj_type_8a_init_anim_record_ADDRESS;
	uint32_t sprites = 0xFFFF227Cu;
	bool player_2 = false;
	const uint8_t variant = object->variant;
	set_low_byte(digit_word, variant);
	cycles((variant == 0u) ? 46 : 44);
	if (variant != 0u)
	{
		anim_record = object_helpers_obj_type_8a_init_anim_record_ADDRESS;
		sprites = 0xFFFF22B6u;
		player_2 = true;
		cycles(24);
	}
	uint16_t count = 0x1Cu;
	cycles(4);
	uint16_t left = 0;
	do
	{
		const uint32_t at = sprites;
		sprites += 2u;
		mem_write16(at, DATA16(source));
		left = count - 1u;
		count = left;
		source += 2u;
		cycles((left != 0xFFFFu) ? 22 : 26);
	} while (left != 0xFFFFu);
	const uint8_t byte = mem_read8(sprites - 0x35u);
	const bool extend = (uint8_t)(byte + digit_word) < byte;
	mem_write8(sprites - 0x35u, byte + digit_word);
	cycles(32);
	if (player_2)
		digit_word = obj_type_8a_sprites_set_b(digit_word, extend);
	else
		digit_word = obj_type_8a_sprites_set_a(digit_word, extend);
	cycles(10);
	anim::install_resolved(rom_pointer(anim_record), object);
	return digit_word;
}

/* obj_type_8a's draw: the class dispatch. 'dispatch_word' word the class dispatch leaves, returned (the original's
   D1). */
uint32_t object_methods::obj_type_8a_draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Puts player 1's score (score_b's 8 hex digits, leading zeros blank) as tiles (0x80B0 on) from 0xFF22A6,
   after the four sprite words. The ROL takes in 'extend', the carry of obj_type_8a_init's add. 'digit_tile' variant
   byte in, left with the last score digit tile (the original's D1). */
uint32_t obj_type_8a_sprites_set_a(uint32_t digit_tile, bool extend)
{
	uint32_t at = 0xFFFF22A6u;
	obj_8a_sprite_a0 = 0x80B080A0u;
	obj_8a_sprite_a1 = 0x80A080A0u;
	obj_8a_sprite_a2 = 0x80A080A0u;
	obj_8a_sprite_a3 = 0x80A080A0u;
	uint32_t digits = m68k_shift(M68K_ROL, players[0]->score_b, 4u, extend, 32);
	uint16_t leading = 1u;
	uint16_t count = 7u;
	cycles(140);
	uint16_t left = 0;
	do
	{
		set_low_word(digit_tile, digits);
		const uint16_t digit = digit_tile & 0xFu;
		set_low_word(digit_tile, digit);
		cycles((digit != 0u) ? 22 : 20);
		bool put = digit != 0u;
		if (!put)
		{
			cycles((leading != 0u) ? 14 : 12);
			put = leading == 0u;
		}
		if (put)
		{
			extend = (uint16_t)(digit_tile - 0x7F50u) < (uint16_t)digit_tile;
			set_low_word(digit_tile, digit_tile - 0x7F50u);
			mem_write16(at, digit_tile);
			leading = 0u;
			at += 2u;
			cycles(20);
		}
		digits = m68k_shift(M68K_ROL, digits, 4u, extend, 32);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	cycles(16);
	return digit_tile;
}

/* Puts player 2's score as obj_type_8a_sprites_set_a does, from 0xFF22E0, where a blank digit keeps its place
   (the original steps its pointer for every digit). 'digit_tile' variant byte in, left with the last score digit
   tile (the original's D1). */
uint32_t obj_type_8a_sprites_set_b(uint32_t digit_tile, bool extend)
{
	uint32_t at = 0xFFFF22E0u;
	obj_8a_sprite_b0 = 0x80A080A0u;
	obj_8a_sprite_b1 = 0x80A080A0u;
	obj_8a_sprite_b2 = 0x80A080A0u;
	obj_8a_sprite_b3 = 0x80A080B0u;
	uint32_t digits = m68k_shift(M68K_ROL, players[1]->score_b, 4u, extend, 32);
	uint16_t leading = 1u;
	uint16_t count = 7u;
	cycles(140);
	uint16_t left = 0;
	do
	{
		set_low_word(digit_tile, digits);
		const uint16_t digit = digit_tile & 0xFu;
		set_low_word(digit_tile, digit);
		cycles((digit != 0u) ? 22 : 20);
		bool put = digit != 0u;
		if (!put)
		{
			cycles((leading != 0u) ? 14 : 12);
			put = leading == 0u;
		}
		if (put)
		{
			extend = (uint16_t)(digit_tile - 0x7F50u) < (uint16_t)digit_tile;
			set_low_word(digit_tile, digit_tile - 0x7F50u);
			mem_write16(at, digit_tile);
			leading = 0u;
			cycles(20);
		}
		digits = m68k_shift(M68K_ROL, digits, 4u, extend, 32);
		left = count - 1u;
		count = left;
		at += 2u;
		cycles((left != 0xFFFFu) ? 34 : 38);
	} while (left != 0xFFFFu);
	cycles(16);
	return digit_tile;
}

/* The object of type 0x8D: by its variant (only 0, table 0x04EF2A) obj_type_8d_variant_0_step. 'dispatch_word'
   jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_8d_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, obj_type_8d_step_table[variant_x2 / 2u]);
	cycles(48);
	if (variant_x2 != 0u)
		invalid_jump(obj_type_8d_step_table_ADDRESS + (int16_t)dispatch_word);
	return object_methods(object).obj_type_8d_variant_0_step(variant_x2, dispatch_word);
}

/* obj_type_8d's variant 0 by its state through the table 0x04EF38 ('variant_x2' 0, as obj_type_8d_step has it):
   list 2, then nothing. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_8d_variant_0_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_type_8d_step_variant_0_table[((variant_x2 & ~0xFFu) | state) / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		obj_type_8d_step_variant_0_init();
		return dispatch_word;
	case 2:
		obj_type_8d_variant_0_idle();
		return dispatch_word;
	default:
		invalid_jump(obj_type_8d_step_variant_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_8d's first state: list 2. */
void object_methods::obj_type_8d_step_variant_0_init(void)
{
	object->state += 2u;
	object->list_index = 2u;
	cycles(32);
	obj_type_8d_variant_0_idle();
}

/* Entry 2 of obj_type_8d_step_variant_0's table at 0x04EF38: does nothing. */
void obj_type_8d_variant_0_idle(void)
{
	cycles(16);
}

/* Merges eight longs of colours from 'colours' into the palette RAM at 'palette_at', keeping the bits 0xFFF0FFF of
   each. 'last_long' the last long merged (the original's D0). 'palette_at' the palette RAM, past the eight longs on
   return (the original's A0). 'colours' the colours merged in, past them on return (the original's A1). */
void palette_eight_longs_merge(uint32_t &last_long, uint32_t &palette_at, uint32_t &colours)
{
	uint32_t palette = palette_at;

	for (uint32_t repeat = 0; repeat < 8u; repeat++)
	{
		last_long = (io_read32(palette) & ~0xFFF0FFFu) | mem_read32(colours);
		const uint32_t at = palette;
		palette += 4u;
		io_write32(at, last_long);
		colours += 4u;
	}
	cycles(448);
	palette_at = palette;
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x26, 0x29, 0x3E and 0x65). */
void object_methods::obj_types_26_29_3e_65_free(void)
{
	obj8_free_tail();
}

/* Writes count+1 words from 'text' with the attribute 'attribute' down a column of the scroll RAM from 'column' (a word
   every 0x80 bytes); 'text' past them. Hands back 'column' past them. 'column' where the column starts in the scroll RAM
   (the original's A0). 'attribute' the attribute word written after each tile (the original's D3). */
static uint32_t text_column_put(uint32_t column, uint32_t &text, uint16_t attribute, uint16_t count)
{
	uint16_t left = 0;
	do
	{
		io_write16(column, DATA16(text));
		io_write16(column + 2u, attribute);
		column += 0x80u;
		left = count - 1u;
		count = left;
		text += 2u;
		cycles((left != 0xFFFFu) ? 54 : 58);
	} while (left != 0xFFFFu);
	return column;
}

/* Paints the region's legal text in scroll 1 with the attribute 2: for region 6 the columns 0x0503AC,
   0x05033C and 0x05037A; region 2 0x0503AC and 0x0503D8; region 0xA 0x0503AC and the two columns of 0x050404;
   the others 0x0503AC. 'spent_count' the last column's spent word count in its low word (the original's D1).
   'spent_columns' the column loop's spent count in its low word (the original's D2). 'attribute_word' the attribute
   2 in its low word (the original's D3). */
void region_legal_text_paint(uint32_t &spent_count, uint32_t &spent_columns, uint32_t &attribute_word)
{
	uint16_t count_2 = (uint16_t)spent_columns;
	const uint16_t attribute = 2u;
	uint32_t count = 0;

	const uint16_t region_6 = region;
	cycles((region_6 == 6u) ? 34 : 32);
	if (region_6 == 6u)
	{
		cycles(30);
		legal_text_paint_column_b(count, attribute, 0x90C6E8u);
		cycles(30);
		legal_text_paint_rows(attribute, 0x90C56Cu);
		cycles(22);
		uint32_t text = object_helpers_region_legal_text_paint_data_ADDRESS;
		cycles(26);
		text_column_put(0x90C670u, text, attribute, 0x17u);
		count = 0xFFFFu;
		cycles(16);
	}
	else
	{
		const uint16_t region_2 = region;
		cycles((region_2 == 2u) ? 26 : 24);
		if (region_2 == 2u)
		{
			cycles(30);
			legal_text_paint_column_b(count, attribute, 0x90C6ECu);
			cycles(22);
			cycles(18);
			count = legal_text_paint_column(count, attribute, 0x90C6F0u, region_legal_text_paint_data_2_ADDRESS);
		}
		else
		{
			const uint16_t region_a = region;
			cycles((region_a == 0xAu) ? 26 : 24);
			if (region_a == 0xAu)
			{
				cycles(30);
				legal_text_paint_column_b(count, attribute, 0x90C6E8u);
				uint32_t column = 0x90C56Cu;
				cycles(22);
				uint32_t text = region_legal_text_paint_data_3_ADDRESS;
				count_2 = 2u;
				cycles(16);
				uint16_t left = 0;
				do
				{
					cycles(8);
					column = text_column_put(column, text, attribute, 0x1Bu);
					count = 0xFFFFu;
					column -= 0xDFCu;
					left = count_2 - 1u;
					count_2 = left;
					cycles((left != 0xFFFFu) ? 18 : 22);
				} while (left != 0xFFFFu);
				cycles(16);
			}
			else
			{
				cycles(22);
				count = legal_text_paint_column_b(count, attribute, 0x90C6ECu);
			}
		}
	}
	set_low_word(spent_count, count);
	set_low_word(spent_columns, count_2);
	set_low_word(attribute_word, attribute);
}

/* Writes the 0x1F words from 0x05033C with the attribute 'attribute' down a column from 'column'. 'attribute' the attribute word
   written after each tile (the original's D3). 'column' where the column starts in the scroll RAM (the original's
   A0). */
void legal_text_paint_rows(uint16_t attribute, uint32_t column)
{
	uint32_t text = object_helpers_legal_text_paint_rows_data_ADDRESS;
	cycles(26);
	text_column_put(column, text, attribute, 0x1Eu);
	cycles(16);
}

/* Paints the column from 0x0503AC (legal_text_paint_column). 'attribute' the attribute word written after each tile
   (the original's D3). 'column' where the column starts in the scroll RAM (the original's A0). */
uint32_t legal_text_paint_column_b(uint32_t count, uint16_t attribute, uint32_t column)
{
	cycles(8);
	return legal_text_paint_column(count, attribute, column, object_helpers_legal_text_paint_column_b_data_ADDRESS);
}

/* Writes 0x16 words from 'text' with the attribute 'attribute' down a column from 'column' (a word every 0x80 bytes). Hands back
   count with 0xFFFF in its low word. 'attribute' the attribute word written after each tile (the original's D3).
   'column' where the column starts in the scroll RAM (the original's A0). 'text' the column's words (the original's
   A1). */
uint32_t legal_text_paint_column(uint32_t count, uint16_t attribute, uint32_t column, uint32_t text)
{
	uint16_t left = 0;

	set_low_word(count, 0x15u);
	cycles(8);
	do
	{
		io_write16(column, mem_read16(text));
		io_write16(column + 2u, attribute);
		column += 0x80u;
		left = count - 1u;
		set_low_word(count, left);
		text += 2u;
		cycles((left != 0xFFFFu) ? 54 : 58);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Advances the animation and, at a marked frame (the sign of anim_frame), steps the state and clears the
   substate. */
void obj_anim_advance_state_on_sign(ram_ptr<struct object> object)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(object, ignored, ignored_2);
	const uint8_t frame_high = (uint8_t)(object->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high < 0)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The flying pieces (type 0x41): by their variant through the table 0x0513E4 (0, 6 and 8 the same, 4 and 0x10
   the same), each with its states (set up, run, freed). 'dispatch_word' jump-table word, returned as the state
   leaves it (the original's D1). */
uint32_t obj_type_41_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, obj_type_41_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
	case 6:
	case 8:
		return object_methods(object).obj_type_41_variant_0_step(variant_x2, dispatch_word);
	case 2:
		return object_methods(object).obj_type_41_variant_2_step(variant_x2, dispatch_word);
	case 4:
	case 16:
		return object_methods(object).obj_type_41_variant_4_step(variant_x2, dispatch_word);
	case 10:
		return object_methods(object).obj_type_41_variant_a_step(variant_x2, dispatch_word);
	case 12:
		return object_methods(object).obj_type_41_variant_c_step(variant_x2, dispatch_word);
	case 14:
		return object_methods(object).obj_type_41_variant_e_step(variant_x2, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The pieces' fall (variants 0, 2, 4 and 0xC; the original has the code and its table for each): by its
   substate through 'table' (the variant's), waits its timer (obj_timer_1e_wait) then blinks for 0x14 frames
   (obj_timer_80_step_state) and ends; moves, and is culled but on the blink's odd frames. 'state' 0 but for
   the state in its low byte, as obj_type_41_step leaves it. 'dispatch_word' jump-table word, returned as the cull
   service leaves it (the original's D1). */
static uint32_t obj_type_41_fall(ram_ptr<struct object> object, const uint16_t *table, uint32_t table_address, uint16_t state, uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, table[((state & ~0xFFu) | substate) / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		obj_timer_1e_wait(object);
		break;
	case 2:
		obj_timer_80_step_state(object);
		break;
	default:
		invalid_jump(table_address + (int16_t)dispatch_word);
	}
	cycles(18);
	apply_friction(object);
	cycles((object->obj_type_41.blink_timer & 1u) != 0u ? 26 : 24);
	if ((object->obj_type_41.blink_timer & 1u) != 0u)
	{
		cycles(16);
		return dispatch_word;
	}
	cycles(10);
	return object_methods(object).obj_cull_service(dispatch_word);
}

/* Variants 0, 6 and 8 by their state through the table 0x051402: set up, fall (obj_type_41_fall), freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_0_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_0_init();
		return dispatch_word;
	case 2:
		return obj_type_41_fall(object, obj_substate_friction_cull_table, obj_substate_friction_cull_table_ADDRESS, state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variants 0, 6 and 8's set up: list 0, its place and speed by its variant (0, or 6 and 8 less 2), falling at 0x40, a wait of 0x14 frames and its variant's animation (0x0518B8). */
void object_methods::obj_type_41_step_variant_0_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->obj_type_41.blink_timer = 0u;
	uint16_t index = object->variant;
	cycles((index == 0u) ? 74 : 72);
	if (index != 0u)
	{
		index = (uint8_t)(index - 2u);
		cycles(4);
	}
	index = (uint16_t)((int8_t)index * 2u);
	object->pos_x = obj_type_41_step_variant_0_init_pos_x[(int16_t)index / 2];
	object->pos_y = obj_type_41_step_variant_0_init_pos_y[(int16_t)index / 2];
	object->vel_x = obj_type_41_step_variant_0_init_vel_x[(int16_t)index / 2];
	object->vel_y = obj_type_41_step_variant_0_init_vel_y[(int16_t)index / 2];
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0x14u;
	cycles(174);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Counts the object's timer down and, at one, steps the substate and starts a blink of 0x14 frames (byte
   0x80). */
void obj_timer_1e_wait(ram_ptr<struct object> object)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		object->obj_work_80 = 0x14u;
		cycles(32);
	}
	cycles(16);
}

/* Counts the object's byte 0x80 down and, at one, steps the state and clears the substate. */
void obj_timer_80_step_state(ram_ptr<struct object> object)
{
	const uint8_t count = object->obj_work_80;
	object->obj_work_80 = count - 1u;
	cycles((count != 1u) ? 26 : 24);
	if (count == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Variant 2 by its state through the table 0x0514C2: set up, fall (obj_type_41_fall), freed. 'dispatch_word'
   jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_2_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_2_init();
		return dispatch_word;
	case 2:
		return obj_type_41_fall(object, obj_type_41_step_variant_2_state_2_table, obj_type_41_step_variant_2_state_2_table_ADDRESS, state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 2's set up: list 0, at (0xCF, 0x5A) leaving at 0x300 across (mirrored for step_index 0) and 0x600
   up, falling at 0x40, a wait of 0x14 frames and its animation. */
void object_methods::obj_type_41_step_variant_2_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->obj_type_41.blink_timer = 0u;
	object->pos_x = 0xCF;
	object->pos_y = 0x5A;
	object->vel_x = 0x300u;
	object->vel_y = 0x600u;
	cycles((object->step_index != 0u) ? 134 : 132);
	if (object->step_index == 0u)
	{
		object->vel_x = 0u - object->vel_x;
		cycles(16);
	}
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0x14u;
	cycles(78);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Variants 4 and 0x10 by their state through the table 0x051566: set up, fall (obj_type_41_fall), freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_4_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_4_init();
		return dispatch_word;
	case 2:
		return obj_type_41_fall(object, obj_type_41_step_variant_4_state_2_table, obj_type_41_step_variant_4_state_2_table_ADDRESS, state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variants 4 and 0x10's set up: list 0, place and speed by step_index from the tables 0x0515F0-0x0515FC
   (variant 2) or 0x051600-0x05160C, falling at 0x40, a wait of 0x14 frames, and the animation of its variant
   (plus one for a step_index but in variant 2). */
void object_methods::obj_type_41_step_variant_4_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->obj_type_41.blink_timer = 0u;
	uint32_t pos_xs = object_helpers_obj_type_41_step_variant_4_init_data_ADDRESS;
	uint32_t pos_ys = obj_type_41_step_variant_4_init_data_2_ADDRESS;
	uint32_t vel_xs = obj_type_41_step_variant_4_init_data_3_ADDRESS;
	uint32_t vel_ys = obj_type_41_step_variant_4_init_data_4_ADDRESS;
	cycles((object->variant == 2u) ? 110 : 108);
	if (object->variant != 2u)
	{
		pos_xs = obj_type_41_step_variant_4_init_data_5_ADDRESS;
		pos_ys = obj_type_41_step_variant_4_init_data_6_ADDRESS;
		vel_xs = obj_type_41_step_variant_4_init_data_7_ADDRESS;
		vel_ys = obj_type_41_step_variant_4_init_data_8_ADDRESS;
		cycles(32);
	}
	const uint16_t index = (uint16_t)((int8_t)object->step_index * 2u);
	object->pos_x = DATA16(pos_xs + (int16_t)index);
	object->pos_y = DATA16(pos_ys + (int16_t)index);
	object->vel_x = DATA16(vel_xs + (int16_t)index);
	object->vel_y = DATA16(vel_ys + (int16_t)index);
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0x14u;
	uint32_t anim_index = object->variant;
	cycles((anim_index == 2u) ? 186 : 184);
	if (anim_index != 2u)
	{
		cycles((object->step_index == 0u) ? 22 : 20);
		if (object->step_index != 0u)
		{
			anim_index = (uint8_t)(anim_index + 1u);
			cycles(4);
		}
	}
	cycles(18);
	anim::install(anim_index, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Variant 0xA by its state through the table 0x051660: set up, run (obj_type_41_variant_a_run), freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_a_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_a_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_a_init();
		return dispatch_word;
	case 2:
		return obj_type_41_variant_a_run(state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_a_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0xA's set up: list 0, not flashing, place and speed by step_index, falling at 0x30, and its animation. */
void object_methods::obj_type_41_step_variant_a_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->obj_type_41.flash_timer = 0u;
	object->obj_type_41.flash_on = 0u;
	const uint16_t index = (uint16_t)((int8_t)object->step_index * 2u);
	object->pos_x = obj_type_41_step_variant_a_init_pos_x[(int16_t)index / 2];
	object->pos_y = obj_type_41_step_variant_a_init_pos_y[(int16_t)index / 2];
	object->vel_x = obj_type_41_step_variant_a_init_vel_x[(int16_t)index / 2];
	object->vel_y = obj_type_41_step_variant_a_init_vel_y[(int16_t)index / 2];
	object->accel_x = 0u;
	object->accel_y = 0x30u;
	cycles(234);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Variant 0xA's run by its substate through the table 0x0516F4: rises
   (obj_type_41_step_variant_a_state_2_start), then flashes (obj_type_41_variant_a_idle); animates, and is culled
   on odd frames unless flashing.
   'dispatch_word' jump-table word, returned as the animation and cull service leave it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_a_run(uint16_t state, uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj_type_41_step_variant_a_state_2_table[((state & ~0xFFu) | substate) / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		obj_type_41_step_variant_a_state_2_start();
		break;
	case 2:
		obj_type_41_variant_a_idle();
		break;
	default:
		invalid_jump(obj_type_41_step_variant_a_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, dispatch_word, ignored);
	const uint8_t frame = frame_number;
	cycles((frame & 1u) == 0u ? 26 : 24);
	if ((frame & 1u) != 0u)
	{
		cycles((object->obj_type_41.flash_on != 0u) ? 22 : 20);
		if (object->obj_type_41.flash_on == 0u)
		{
			cycles(10);
			return obj_cull_service(dispatch_word);
		}
	}
	cycles(16);
	return dispatch_word;
}

/* Variant 0xA's rise: moves until it starts falling (vel_y below 0), then flashes for 0x1E frames. */
void object_methods::obj_type_41_step_variant_a_state_2_start(void)
{
	cycles(18);
	apply_friction(object);
	cycles((int16_t)object->vel_y < 0 ? 22 : 20);
	if ((int16_t)object->vel_y < 0)
	{
		object->substate += 2u;
		object->obj_type_41.flash_on = 1u;
		object->obj_type_41.flash_timer = 0x1Eu;
		cycles(64);
		return;
	}
	cycles(16);
}

/* Variant 0xA's flash: when its count runs out, goes back to its set up (state 0) for another rise, or once its
   timer runs out past it to be freed. */
void object_methods::obj_type_41_variant_a_idle(void)
{
	const uint8_t flash_timer = object->obj_type_41.flash_timer - 1u;
	object->obj_type_41.flash_timer = flash_timer;
	cycles((int8_t)flash_timer >= 0 ? 26 : 24);
	if ((int8_t)flash_timer < 0)
	{
		object->state -= 2u;
		object->substate = 0u;
		const uint8_t timer = object->timer;
		object->timer = timer - 1u;
		cycles((timer != 1u) ? 58 : 56);
		if (timer == 1u)
		{
			object->state += 4u;
			cycles(16);
		}
	}
	cycles(16);
}

/* Variant 0xC by its state through the table 0x05173C: set up, fall (obj_type_41_fall), freed. 'dispatch_word'
   jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_c_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_c_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_c_init();
		return dispatch_word;
	case 2:
		return obj_type_41_fall(object, obj_type_41_step_variant_c_state_2_table, obj_type_41_step_variant_c_state_2_table_ADDRESS, state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_c_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0xC's set up: list 0, place and speed by step_index, falling at 0x40, a wait of 0x14 frames and its animation. */
void object_methods::obj_type_41_step_variant_c_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->obj_type_41.blink_timer = 0u;
	const uint16_t index = (uint16_t)((int8_t)object->step_index * 2u);
	object->pos_x = obj_type_41_step_variant_c_init_pos_x[(int16_t)index / 2];
	object->pos_y = obj_type_41_step_variant_c_init_pos_y[(int16_t)index / 2];
	object->vel_x = obj_type_41_step_variant_c_init_vel_x[(int16_t)index / 2];
	object->vel_y = obj_type_41_step_variant_c_init_vel_y[(int16_t)index / 2];
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0x14u;
	cycles(234);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Variant 0xE by its state through the table 0x0517F6: set up, run (obj_type_41_variant_e_run), freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_e_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	const uint16_t state = (uint16_t)((variant_x2 & ~0xFFu) | object->state);

	set_low_word(dispatch_word, obj_type_41_step_variant_e_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		obj8_free_tail();
		return dispatch_word;
	case 0:
		obj_type_41_step_variant_e_init(state);
		return dispatch_word;
	case 2:
		return obj_type_41_variant_e_run(state, dispatch_word);
	default:
		invalid_jump(obj_type_41_step_variant_e_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0xE's set up: list 0, its place by step_index, palette 0xF but for step_index 0, and its
   animation. 'state_word' state word whose high byte joins the table index (the original's D0). */
void object_methods::obj_type_41_step_variant_e_init(uint16_t state_word)
{
	object->state += 2u;
	object->list_index = 0u;
	const uint16_t index = (uint16_t)(((state_word & ~0xFFu) | object->step_index) * 2u);
	object->pos_x = obj_type_41_step_variant_e_init_data[index / 2u];
	object->pos_y = obj_type_41_step_variant_e_init_pos_y[index / 2u];
	cycles((object->step_index == 0u) ? 114 : 112);
	if (object->step_index != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0xFu;
		cycles(32);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
}

/* Variant 0xE's run by its substate through the table 0x05185A: two animations taking turns
   (obj_type_41_step_variant_e_state_2_start, obj_type_41_variant_e_animate); culled on odd frames. 'dispatch_word'
   jump-table word, returned as the cull service leaves it (the original's D1). */
uint32_t object_methods::obj_type_41_variant_e_run(uint16_t state, uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj_type_41_step_variant_e_state_2_table[((state & ~0xFFu) | substate) / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		dispatch_word = obj_type_41_step_variant_e_state_2_start(dispatch_word);
		break;
	case 2:
		dispatch_word = obj_type_41_variant_e_animate(dispatch_word);
		break;
	default:
		invalid_jump(obj_type_41_step_variant_e_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	const uint8_t frame = frame_number;
	cycles((frame & 1u) == 0u ? 26 : 24);
	if ((frame & 1u) == 0u)
	{
		cycles(16);
		return dispatch_word;
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Variant 0xE's first animation: animates until a marked frame, then installs the second (0x051A54) with a
   random first frame's length and animates. 'frame_word' frame word anim::advance leaves, returned (the original's
   D1). */
uint32_t object_methods::obj_type_41_step_variant_e_state_2_start(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
	if ((int16_t)object->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(object, frame_word, ignored);
		return frame_word;
	}
	object->substate += 2u;
	cycles(42);
	anim::install_resolved(rom_pointer(obj_type_41_step_variant_e_state_2_start_anim_record_ADDRESS), object);
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(frame_word, zero);
	object->anim_frames_left = obj_type_41_step_variant_e_state_2_start_data[(random & 0xEu) / 2u];
	cycles(40);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}

/* Variant 0xE's second animation: animates until a marked frame, then goes back to its variant's animation
   and animates. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_41_variant_e_animate(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
	if ((int16_t)object->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(object, frame_word, ignored);
		return frame_word;
	}
	object->substate -= 2u;
	cycles(54);
	anim::install(object->variant, rom_pointer(obj_type_41_anim_table_ADDRESS), object);
	cycles(10);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}

/* palette_and_anim_install_b with the list indexes, palettes (0x051C30) and animations (0x051C4A) of
   ending_fei_40. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_fei_40_obj_palette_and_anim_install_b(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_b(object, ending_fei_40_obj_palette_and_anim_install_b_data, object_helpers_ending_fei_40_obj_palette_and_anim_install_b_data_ADDRESS, ending_fei_40_obj_palette_and_anim_install_b_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_fei_40_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* The scene's object of type 0x30: its step by its variant (0 to 8) through the table 0x051DD8. 'dispatch_word' low
   word left with the variant's jump-table word (the original's D1). */
void linked_scene_obj_30_scene_step(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &scene_offset)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);
	uint32_t jump_word = linked_scene_obj_30_scene_step_table[variant_x2 / 2u];

	cycles(48);
	switch (variant_x2)
	{
	case 0:
		jump_word = linked_scene_obj_30(object).variant_0_step(variant_x2, jump_word);
		break;
	case 2:
		jump_word = linked_scene_obj_30(object).variant_2_step(variant_x2, jump_word);
		break;
	case 4:
		jump_word = linked_scene_obj_30(object).variant_4_step(variant_x2, jump_word);
		break;
	case 6:
		jump_word = linked_scene_obj_30(object).variant_6_step(variant_x2, jump_word);
		break;
	case 8:
		linked_scene_obj_30(object).variant_8_step(variant_x2, jump_word, scene_offset);
		break;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
}

/* Steps the state, list 8, tile bank 0xA000, facing left and the animation at 0x0521EE. */
void obj_anim_install_facing_zero(ram_ptr<struct object> object)
{
	object->state += 2u;
	object->list_index = 8u;
	object->tile_bank = 0xA000u;
	object->facing = FACING_LEFT;
	cycles(82);
	anim::install_resolved(rom_pointer(obj_anim_install_facing_zero_anim_record_ADDRESS), object);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x51 and 0x90). */
void object_methods::obj_types_51_90_free(void)
{
	obj8_free_tail();
}

/* palette_and_anim_install_b with the list indexes, palettes (0x053442) and animations (0x053462) of
   ending_obj_42. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_obj_42_obj_palette_and_anim_install_b(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_b(object, ending_obj_42_obj_palette_and_anim_install_b_data, object_helpers_ending_obj_42_obj_palette_and_anim_install_b_data_ADDRESS, ending_obj_42_obj_palette_and_anim_install_b_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_42_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* The object of type 0x49: by its state through the table 0x053E6E, sets itself up, is drawn, then freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_49_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_type_49_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_49_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_49_draw(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_49_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_49's set up by its variant: facing right and list 6 for the variants whose bit is set in 0x74 (2, 4,
   5 and 6), else facing left and list 4; its place, and its frame (anim_ptr) out of the animation table and
   frame of its variant's entry at 0x053F36 (0x18 bytes a frame). 'work' work word: facing bit mask, then frame size;
   returned (the original's D1). */
uint32_t object_methods::obj_type_49_init(uint32_t work)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	uint16_t variant = object->variant;
	object->facing = FACING_LEFT;
	set_low_word(work, 0x74u);
	const uint32_t bit = shl32(1u, (int)(variant & 0x1Fu));
	cycles((work & bit) == 0u ? 84 : 82);
	if ((work & bit) != 0u)
	{
		object->facing = FACING_RIGHT;
		cycles(16);
	}
	object->list_index = 4u;
	set_low_word(work, 0x74u);
	const uint32_t bit_2 = shl32(1u, (int)(variant & 0x1Fu));
	cycles((work & bit_2) == 0u ? 40 : 38);
	if ((work & bit_2) != 0u)
	{
		object->list_index = 6u;
		cycles(16);
	}
	const uint16_t variant_x4 = (uint16_t)((uint32_t)variant << 2);
	object->pos_x = obj_type_49_init_data[variant_x4 / 2u];
	object->pos_y = obj_type_49_init_pos_y[variant_x4 / 2u];
	uint32_t frames = object_helpers_obj_type_49_init_data[variant_x4 / 4u];
	const uint32_t entry = 0x53F36u + variant_x4;
	frames += (int16_t)mem_read16(frames + (int16_t)(DATA16(entry) * 2u));
	const uint16_t frame = DATA16(entry + 2u);
	set_low_word(work, 0x18u);
	cycles(mulu_cycles((uint16_t)work));
	object->anim_ptr = frames + (int16_t)(frame * work);
	cycles(252);
	return work;
}

/* obj_type_49's draw: the class dispatch. 'dispatch_word' word the class dispatch leaves, returned (the original's
   D1). */
uint32_t object_methods::obj_type_49_draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x4A and 0x4B). */
void object_methods::obj_types_4a_4b_free(void)
{
	obj8_free_tail();
}

/* A copy of tile_anim_tick_keep_count. 'tile_offset' tile offset word of the tile animation (the original's D1).
   'tile_columns' tile columns of the animation frame (the original's D3). 'tile_rows' tile rows of the animation
   frame (the original's D4). */
void object_methods::round_end_obj_4b_tile_anim_tick_keep_count(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_anim_tick_keep_count(object, tile_offset, count, tile_columns, tile_rows);
}

/* The HUD part of type 0x4C: by its state through the table 0x054278, set up and run by hud_part_4c, then
   freed. 'dispatch_word' low word left with the state's jump-table word (the original's D1). 'kept_pointer' pointer
   threaded through to the state's step (the original's A4). */
void obj8_class_dispatch(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	uint32_t jump_word = obj8_class_dispatch_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		break;
	case 0:
		hud_part_4c(object).obj8_class_init(state);
		break;
	case 2:
		kept_pointer = hud_part_4c(object).obj8_class_run(jump_word);
		break;
	default:
		invalid_jump(obj8_class_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
}

/* The object of type 0x33: variant 0 by its state through the table 0x0545B8 (hud_obj_21's start, the low life
   obj8_type33_sub_state, freed); the other variants through the table 0x054826 (set up, run, freed).
   'dispatch_word' jump-table word, as the state leaves it (the original's D1). 'fill_count' count register threaded
   through to the state's step (the original's D2). 'tile_columns' register threaded through to the state's step (the
   original's D3). 'kept_pointer' pointer threaded through to the state's step (the original's A4). */
void obj8_type33(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &kept_pointer)
{
	const uint8_t state = object->state;

	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		set_low_word(dispatch_word, obj8_type33_state_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case 0:
			dispatch_word = object_methods(object).obj8_type33_init(dispatch_word);
			return;
		case 2:
			dispatch_word = object_methods(object).obj8_type33_run(dispatch_word);
			return;
		case 4:
		case 6:
			object_methods(object).obj8_free_tail();
			return;
		default:
			invalid_jump(obj8_type33_state_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
	else
	{
		set_low_word(dispatch_word, obj8_type33_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case 0:
			hud_obj_21(object).obj8_type33_start(dispatch_word, fill_count, tile_columns, kept_pointer);
			return;
		case 2:
			obj8_type33_sub_state(object, dispatch_word, fill_count, tile_columns, kept_pointer);
			return;
		case 4:
		case 6:
			object_methods(object).obj8_free_tail();
			return;
		default:
			invalid_jump(obj8_type33_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
}

/* The object of type 0x33's run by its substate through the table 0x05461A: waits for a player's low life
   (obj8_type33_sub_state_start), animates until the round ends (obj8_type33_animate_then_idle), then nothing;
   then the debug chords, hud_obj_21's step and the class dispatch unless the objects are halted.
   'dispatch_word' word the substate and class dispatch leave (the original's D1). 'fill_count' count
   register threaded through to the state's step (the original's D2). 'tile_columns' register threaded through to the
   state's step (the original's D3). 'kept_pointer' pointer threaded through to the state's step (the original's A4). */
void obj8_type33_sub_state(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &kept_pointer)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj8_type33_sub_state_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		object_methods(object).obj8_type33_sub_state_start(dispatch_word, fill_count, tile_columns, kept_pointer);
		break;
	case 2:
		object_methods(object).obj8_type33_animate_then_idle();
		break;
	case 4:
		obj8_type33_sub_state_idle();
		break;
	default:
		invalid_jump(obj8_type33_sub_state_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(18);
	obj8_type33_debug_gate_a();
	cycles(18);
	obj8_type33_debug_gate_b(dispatch_word, fill_count, kept_pointer);
	cycles(18);
	hud_obj_21(object).sub_step(dispatch_word, fill_count, tile_columns, kept_pointer);
	const uint8_t halted = objects_halted;
	cycles((halted != 0u) ? 22 : 20);
	if (halted != 0u)
		cycles(16);
	else
	{
		cycles(10);
		dispatch_word = object_methods(object).obj_class_dispatch(dispatch_word);
	}
}

/* Merges eight longs of colours from 'row' into the palette RAM at 0x900C00, keeping the bits 0xFFF0FFF of
   each. 'row' eight longs of colours merged (the original's A0). */
void palette_row_merge_900c00(uint32_t row)
{
	for (uint32_t index = 0; index < 8u; index++)
	{
		const uint32_t at = GFX_RAM_900C00 + index * 4u;
		io_write32(at, (io_read32(at) & ~0xFFF0FFFu) | mem_read32(row + index * 4u));
	}
	cycles(460);
}

/* Once a player's life is low (player 1's below 0x30 or player 2's 0x30 or less), steps on and, after a round
   was won, marks a later round and requests the stage's sound by stage_number (0xD6 on stage 8 when
   cpu_akuma_gate hands back its zero flag set). */
void object_methods::obj8_type33_sub_state_start(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t life = players[0]->life;
	cycles((int16_t)life < 0x30 ? 26 : 24);
	if ((int16_t)life >= 0x30)
	{
		const uint16_t life_2 = players[1]->life;
		cycles((int16_t)life_2 > 0x30 ? 26 : 24);
		if ((int16_t)life_2 > 0x30)
		{
			cycles(16);
			return;
		}
	}
	object->substate += 2u;
	const uint8_t rounds_won = players[0]->rounds_won;
	cycles((rounds_won != 0u) ? 38 : 36);
	if (rounds_won == 0u)
	{
		const uint8_t rounds_won_2 = players[1]->rounds_won;
		cycles((rounds_won_2 == 0u) ? 22 : 20);
		if (rounds_won_2 == 0u)
		{
			cycles(16);
			return;
		}
	}
	later_round = 1u;
	cycles(28);
	const uint16_t stage = stage_number;
	cycles((stage != 8u) ? 26 : 24);
	if (stage == 8u)
	{
		bool gate_zero = false;
		cycles(18);
		cpu_akuma_gate(gate_zero);
		cycles((!gate_zero) ? 10 : 8);
		if (gate_zero)
		{
			cycles(18);
			sound_req_id(0xD6u, kept_id, kept_pan, kept_third, kept_pointer);
			return;
		}
	}
	const uint16_t sound_id = stage_pack_is(stage_number) ? stage_pack_music_later()
		: obj8_type33_sub_state_start_data[(int16_t)(stage_number * 2u) / 2];
	cycles(40);
	sound_req_id(sound_id, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Animates until the round's timer runs out or a player's life is gone, then steps on with the animation
   0x0548B8. */
void object_methods::obj8_type33_animate_then_idle(void)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(object, ignored, ignored_2);
	const uint8_t expired = round_timer_expired;
	cycles((expired != 0u) ? 22 : 20);
	if (expired == 0u)
	{
		const uint16_t life = players[0]->life;
		cycles((int16_t)life < 0 ? 22 : 20);
		if ((int16_t)life >= 0)
		{
			const uint16_t life_2 = players[1]->life;
			cycles((int16_t)life_2 >= 0 ? 22 : 20);
			if ((int16_t)life_2 >= 0)
			{
				obj8_type33_sub_state_idle();
				return;
			}
		}
	}
	object->substate += 2u;
	cycles(34);
	anim::install_resolved(rom_pointer(hud_obj_21_obj8_type33_start_anim_record_ADDRESS), object);
}

/* Entry 4 of obj8_type33_sub_state's table at 0x05461A: does nothing. */
void obj8_type33_sub_state_idle(void)
{
	cycles(16);
}

/* The other variants' set up: plane_sel 0xFF, list 2, tile bank 0xE000; variant 2 at (0x2D, 0xBA) (x 0x14F
   for a step_index) with the animation 0x054908, variant 3 at (0xC0, 0x10) with the animation of slot round
   8 (0x054924), the others at (0xC0, 0xD7) with the animation 0x0548EC; then its run. 'dispatch_word' word the class
   dispatch leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type33_init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 2u;
	object->tile_bank = 0xE000u;
	cycles((object->variant == 2u) ? 90 : 88);
	if (object->variant == 2u)
	{
		object->pos_y = 0xBA;
		object->pos_x = 0x2D;
		cycles((object->step_index == 0u) ? 54 : 52);
		if (object->step_index != 0u)
		{
			object->pos_x = 0x14F;
			cycles(16);
		}
		cycles(26);
		anim::install_resolved(rom_pointer(object_helpers_obj8_type33_init_anim_record_ADDRESS), object);
		cycles(10);
		return obj8_type33_run(dispatch_word);
	}
	cycles((object->variant == 3u) ? 26 : 24);
	if (object->variant == 3u)
	{
		object->pos_x = 0xC0;
		object->pos_y = 0x10;
		const uint32_t anim_index = slot_round_8;
		cycles(70);
		anim::install(anim_index, rom_pointer(obj8_type33_init_anim_table_ADDRESS), object);
		return obj8_type33_run(dispatch_word);
	}
	object->pos_x = 0xC0;
	object->pos_y = 0xD7;
	cycles(58);
	anim::install_resolved(rom_pointer(obj8_type33_init_anim_record_ADDRESS), object);
	cycles(10);
	return obj8_type33_run(dispatch_word);
}

/* The other variants' run: the class dispatch unless the objects are halted. 'dispatch_word' word the class dispatch
   leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type33_run(uint32_t dispatch_word)
{
	const uint8_t halted = objects_halted;
	cycles((halted != 0u) ? 22 : 20);
	if (halted != 0u)
	{
		cycles(16);
		return dispatch_word;
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* In debug mode with the switch A 4: the life chords (debug_life_max_chord and the others). */
void obj8_type33_debug_gate_a(void)
{
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 24);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 4u) == 0u ? 26 : 28);
		if ((switches & 4u) != 0u)
		{
			cycles(18);
			debug_life_max_chord();
			cycles(18);
			debug_opponent_life_max_chord();
			cycles(18);
			debug_life_mid_chord();
			cycles(18);
			debug_life_low_chord();
			cycles(18);
			debug_life_zero_chord();
		}
	}
	cycles(16);
}

/* In debug mode with the switch A 0x10, once: spawns the computer's side (hud_obj_21::cpu_side_spawn and
   objects_spawn), and with the switch C 4 the debug overlay (type 0x59). 'p_object' the last object spawned.
   'next_variant' the debug numbers' next variant (the original's D1). 'p_count' low word left with the count
   objects_spawn leaves (the original's D2). */
void obj8_type33_debug_gate_b(uint32_t &next_variant, uint32_t &p_count, ram_ref<struct object> p_object)
{
	uint32_t count = p_count;

	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug == 0u)
		cycles(16);
	else
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 0x10u) == 0u ? 26 : 24);
		if ((switches & 0x10u) == 0u)
		{
			cycles(16);
			set_low_word(p_count, count);
			return;
		}
		const uint8_t done = debug_obj33_done;
		cycles((done != 0u) ? 22 : 20);
		if (done != 0u)
			cycles(16);
		else
		{
			debug_obj33_done = 1u;
			cycles(36);
			p_object = hud_obj_21(p_object).cpu_side_spawn();
			cycles(20);
			next_variant = hud_obj_21::objects_spawn(count, p_object);
			const uint8_t switches_c = debug_switches_c;
			cycles((switches_c & 4u) == 0u ? 26 : 24);
			if ((switches_c & 4u) == 0u)
			{
				cycles(16);
				set_low_word(p_count, count);
				return;
			}
			bool none_free = false;
			uint32_t ignored = 0;
			cycles(12);
			cycles(18);
			obj8_alloc(ignored, p_object.address, none_free);
			cycles(none_free ? 10 : 12);
			if (!none_free)
			{
				p_object->active = 1u;
				p_object->obj_type = OBJ_DEBUG_OVERLAY_59;
				cycles(32);
			}
			cycles(16);
		}
	}
	set_low_word(p_count, count);
}

/* Both players' life (and with 'hud' their bars') to 'life'. */
static void debug_lives_set(uint16_t life, bool hud)
{
	players[0]->life = life;
	players[1]->life = life;
	if (!hud)
	{
		cycles(32);
		return;
	}
	players[0]->life_hud = life;
	players[1]->life_hud = life;
	cycles(64);
}

/* The life chords: when player 1's, then player 2's newly pressed buttons hold all of 'chord', both players'
   life (and with 'hud' their bars') to 'life'. */
static void debug_lives_chord(uint16_t chord, uint16_t life, bool hud)
{
	uint16_t pressed = ~p1_input_prev & p1_input & chord;
	cycles((pressed != chord) ? 54 : 52);
	if (pressed == chord)
		debug_lives_set(life, hud);
	pressed = ~p2_input_prev & p2_input & chord;
	cycles((pressed != chord) ? 54 : 52);
	if (pressed == chord)
		debug_lives_set(life, hud);
	cycles(16);
}

/* On either player's new buttons 0x220 together, both players' life to 0. */
void debug_life_zero_chord(void)
{
	debug_lives_chord(0x220u, 0u, false);
}

/* On either player's new buttons 0x110 together, both players' life (and their bars) to 0x1E. */
void debug_life_low_chord(void)
{
	debug_lives_chord(0x110u, 0x1Eu, true);
}

/* On either player's new buttons 0x440 together, both players' life (and their bars) to 0x90. */
void debug_life_mid_chord(void)
{
	debug_lives_chord(0x440u, 0x90u, true);
}

/* On a player's new buttons 0x410 together, the other player's life to 0xFFFF. */
void debug_opponent_life_max_chord(void)
{
	uint16_t pressed = ~p1_input_prev & p1_input & 0x410u;
	cycles((pressed != 0x410u) ? 54 : 52);
	if (pressed == 0x410u)
	{
		players[1]->life = 0xFFFFu;
		cycles(16);
	}
	pressed = ~p2_input_prev & p2_input & 0x410u;
	cycles((pressed != 0x410u) ? 54 : 52);
	if (pressed == 0x410u)
	{
		players[0]->life = 0xFFFFu;
		cycles(16);
	}
	cycles(16);
}

/* On either player's new buttons 0x140 together, both players' life to 0x7FFF. */
void debug_life_max_chord(void)
{
	debug_lives_chord(0x140u, 0x7FFFu, false);
}

/* Spawns an object of type 0x4D of 'variant' at the player's place, facing its way (its byte 0xB5 the facing
   negated). 'new_free_sp' the free list's new stack pointer (the original's A0). 'p_object' left with the object
   obj8_alloc hands out. */
void projectile_launch(uint8_t variant, ram_ptr<struct player> player, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;

	cycles(18);
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_PROJECTILE_OBJ_4D;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->obj_work_B5 = 0u - player->facing;
		object->variant = variant;
		cycles(132);
	}
	cycles(16);
	p_object = object;
}

/* palette_and_anim_install_b with the list indexes, palettes (0x055046) and animations (0x05506E) of
   ending_obj_45. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_obj_45_obj_palette_and_anim_install_b(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_b(object, ending_obj_45_obj_palette_and_anim_install_b_data, object_helpers_ending_obj_45_obj_palette_and_anim_install_b_data_ADDRESS, ending_obj_45_obj_palette_and_anim_install_b_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_45_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* A stage object of type 0x55 (stage_obj_55) after its set up: list spawn_param, then its step by its variant
   through the table 0x055660 (with D1's bits 8-15 in the index, as the original has it): 6 animates with
   its sound, 0xE (obj8_type85_variant_e_step), 0x1A and 0x1C (stage_obj_55's), 0x20
   (obj8_type85_variant_20_step), the others below 0x20 animate and are culled. 'dispatch_word' word whose bits 8-15
   index the variant table, left as the step's result (the original's D1). 'kept_pointer' pointer handed to the
   variant steps (the original's A4). */
void obj8_type85_frame(uint16_t state, ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->list_index = object->spawn_param;
	set_low_byte(dispatch_word, object->variant);
	set_low_word(dispatch_word, dispatch_word * 2u);
	set_low_word(dispatch_word, obj8_type85_frame_table[(int16_t)dispatch_word / 2]);
	cycles(64);
	switch ((uint32_t)(int16_t)dispatch_word)
	{
	case 0x22u:
		dispatch_word = obj_anim_advance_and_cull_service(dispatch_word, object);
		break;
	case 0x2Au:
		stage_obj_55(object).type85_variant_1a_step(state, dispatch_word, sound_pan, third, kept_pointer);
		break;
	case 0x182u:
		stage_obj_55(object).type85_variant_1c_step(state, dispatch_word, sound_pan, third, kept_pointer);
		break;
	case 0x284u:
		object_methods(object).obj8_type85_variant_20_step(dispatch_word, sound_pan, third, kept_pointer);
		break;
	case 0x324u:
		stage_obj_55(object).type85_animate_with_sound(dispatch_word, sound_pan, third, kept_pointer);
		break;
	case 0x36Eu:
		dispatch_word = object_methods(object).obj8_type85_variant_e_step(dispatch_word);
		break;
	default:
		invalid_jump(obj8_type85_frame_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Animates; at a frame whose low byte is set, clears it and at random (one in two) waits again: a wait from
   'waits' at random, substate 0 and its variant's animation (0x055A5E). 'odd_cycles' the cycles of the test
   of the random bit when it is set (16 in variant 0x1A's copy, 20 in variant 0x1C's). 'frame_word' frame word
   anim::advance leaves (also the random draw's taps), returned (the original's D1). */
static uint32_t type85_random_anim(ram_ptr<struct object> object, const uint16_t *waits, uint32_t odd_cycles, uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	const uint8_t frame = (uint8_t)object->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(16);
		return frame_word;
	}
	object->anim_frame &= 0xFF00u;
	bool zero = false;
	cycles(34);
	uint32_t random = rng(frame_word, zero);
	const uint8_t odd = random & 1u;
	cycles((odd == 0u) ? 18 : odd_cycles);
	if (odd == 0u)
	{
		cycles(16);
		return frame_word;
	}
	cycles(18);
	random = rng(frame_word, zero);
	const uint32_t wait = waits[(random & 0xEu) / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	object->substate = 0u;
	cycles(76);
	anim::install(object->variant, rom_pointer(stage_obj_55_init_anim_table_ADDRESS), object);
	return frame_word;
}

/* Entry 2 of stage_obj_55's variant 0x1A's table at 0x0556C6 (type85_random_anim). 'frame_word' frame word
   anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type85_random_anim(uint32_t frame_word)
{
	return type85_random_anim(object, obj8_type85_frame_variant_1a_sub_2_data, 16u, frame_word);
}

/* Entry 4 of stage_obj_55's variant 0x1A's table at 0x0556C6 (and of 0x1C's and 0x20's): animates; at a frame
   whose low byte is set, steps on, stopped with the acceleration 0xFFE0 across. 'frame_word' frame word
   anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type85_frame_variant_1a_animate(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	const uint8_t frame = (uint8_t)object->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		object->substate += 2u;
		object->vel_x = 0u;
		object->vel_y = 0u;
		object->accel_x = 0xFFE0u;
		object->accel_y = 0u;
		cycles(80);
	}
	cycles(16);
	return frame_word;
}

/* Entry 6 of stage_obj_55's variant 0x1A's table at 0x0556C6 (and of 0x1C's and 0x20's): but on frame 2 rises
   (0x100, falling at 0xD); moves (mirrored when it faces left), its acceleration stopped at 0x200 across and
   its fall at 0; animates. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type85_slide(uint32_t frame_word)
{
	const uint8_t frame = (uint8_t)object->anim_frame;
	cycles((frame == 2u) ? 26 : 24);
	if (frame != 2u)
	{
		object->vel_y = 0x100u;
		object->accel_y = 0xDu;
		cycles(32);
	}
	cycles((object->facing != FACING_LEFT) ? 22 : 20);
	if (object->facing != FACING_LEFT)
	{
		cycles(18);
		apply_friction(object);
	}
	else
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(50);
		apply_friction(object);
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(42);
	}
	cycles((int16_t)object->vel_x < 0x200 ? 26 : 24);
	if ((int16_t)object->vel_x >= 0x200)
	{
		object->accel_x = 0u;
		cycles(16);
	}
	cycles((int16_t)object->vel_y > 0 ? 22 : 20);
	if ((int16_t)object->vel_y <= 0)
	{
		object->vel_y = 0u;
		object->accel_y = 0u;
		cycles(32);
	}
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}

/* Entry 2 of stage_obj_55's variant 0x1C's table at 0x05581E (type85_random_anim). 'frame_word' frame word
   anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj8_type85_random_anim_b(uint32_t frame_word)
{
	return type85_random_anim(object, obj8_type85_frame_variant_1c_sub_2_data, 20u, frame_word);
}

/* Variant 0x20 by its substate through the table 0x0558F4: waits (obj8_type85_frame_variant_20_start),
   animates (obj8_type85_random_anim_c), then as variant 0x1A (obj8_type85_frame_variant_1a_animate,
   obj8_type85_slide); culled. 'dispatch_word' word the substate and cull service leave (the original's D1). 'third'
   third sound register, saved across the sound request (the original's D3). 'kept_pointer' pointer kept across the
   sound request (the original's A4). */
void object_methods::obj8_type85_variant_20_step(uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj8_type85_frame_variant_20_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case 0:
		obj8_type85_frame_variant_20_start(dispatch_word, sound_pan, third, kept_pointer);
		break;
	case 2:
		dispatch_word = obj8_type85_random_anim_c(dispatch_word);
		break;
	case 4:
		dispatch_word = obj8_type85_frame_variant_1a_animate(dispatch_word);
		break;
	case 6:
		dispatch_word = obj8_type85_slide(dispatch_word);
		break;
	default:
		invalid_jump(obj8_type85_frame_variant_20_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	dispatch_word = obj_cull_service(dispatch_word);
}

/* Variant 0x20's wait: counts its timer down and then steps on with a new wait at random; when a win pose
   begins, faces right, goes to substate 4 with the animation 0x056B46 and requests the sound 0x1A2. 'sound_id'
   random draw's taps, saved across the sound request (the original's D1). 'third' third sound register, saved across
   the sound request (the original's D3). 'kept_pointer' pointer kept across the sound request (the original's A4). */
void object_methods::obj8_type85_frame_variant_20_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = (((uint32_t)object->timer << 8u) | object->timer_b);
	const uint32_t timer_left = timer - 1u;
	object->timer = (uint8_t)(timer_left >> 8u);
	object->timer_b = (uint8_t)timer_left;
	cycles((int16_t)timer >= 1 ? 26 : 24);
	if ((int16_t)timer < 1)
	{
		object->substate += 2u;
		bool zero = false;
		cycles(34);
		const uint32_t random = rng(sound_id, zero);
		const uint32_t wait = obj8_type85_frame_variant_20_start_data[(random & 0xEu) / 2u];
		object->timer = (uint8_t)(wait >> 8u);
		object->timer_b = (uint8_t)wait;
		cycles(30);
	}
	const uint8_t begun = win_pose_begun;
	cycles((begun == 0u) ? 22 : 20);
	if (begun == 0u)
	{
		cycles(16);
		return;
	}
	object->facing = FACING_RIGHT;
	object->substate = 4u;
	cycles(58);
	anim::install_resolved(rom_pointer(obj8_type85_frame_variant_20_start_anim_record_ADDRESS), object);
	cycles(18);
	sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
	set_low_word(third, 0x50u);
	cycles(46);
	sound_req_post(0x1A2u, 0x71020u, third, kept_pointer);
	cycles(10);
	/* The original's D3 here is 0 (the decompiler's copy of it): D3 is cleared before the restore. */
	third = 0u;
	uint32_t ignored = 0;
	sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
}

/* Variant 0x20's animation: animates; at a frame whose low byte is set, clears it and at random (one in two)
   goes back to its wait with its variant's animation. 'frame_word' frame word anim::advance leaves, returned (the
   original's D1). */
uint32_t object_methods::obj8_type85_random_anim_c(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	const uint8_t frame = (uint8_t)object->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		object->anim_frame &= 0xFF00u;
		bool zero = false;
		cycles(34);
		const uint32_t random = rng(frame_word, zero);
		const uint16_t odd = random & 1u;
		cycles((odd != 0u) ? 18 : 16);
		if (odd == 0u)
		{
			object->substate = 0u;
			cycles(46);
			anim::install(object->variant, rom_pointer(stage_obj_55_init_anim_table_ADDRESS), object);
			return frame_word;
		}
	}
	cycles(16);
	return frame_word;
}

/* Variant 0xE by its substate through the table 0x0559DA: stage_obj_55's start, then its random frames.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj8_type85_variant_e_step(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, obj8_type85_frame_variant_e_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case 0:
		return stage_obj_55(object).obj8_type85_frame_variant_e_start(dispatch_word);
	case 2:
		return stage_obj_55(object).type85_variant_e_random(dispatch_word);
	default:
		invalid_jump(obj8_type85_frame_variant_e_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* palette_and_anim_install_a with the palettes (0x056CA0), list indexes and animations (0x056CDA) of
   ending_cammy_3f. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_cammy_3f_obj_palette_and_anim_install_a(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_a(object, object_helpers_ending_cammy_3f_obj_palette_and_anim_install_a_data_ADDRESS, ending_cammy_3f_obj_palette_and_anim_install_a_data, ending_cammy_3f_obj_palette_and_anim_install_a_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_cammy_3f_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Steps the state, list 1, and picks its variant's tile animation from 'anims' (obj_tile_anim_pick_1 and its
   copy). 'tile_columns' tile columns of the picked animation (the original's D3). 'tile_rows' tile rows of the
   picked animation (the original's D4). */
static void tile_anim_pick_list_1(ram_ptr<struct object> object, uint32_t anims, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;

	object->state += 2u;
	object->list_index = 1u;
	cycles(62);
	object_methods(object).tile_anim_pick(object->variant, anims, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Steps the state, list 1, and picks its variant's tile animation from the table 0x0572CC. 'tile_columns' tile
   columns of the picked animation (the original's D3). 'tile_rows' tile rows of the picked animation (the original's
   D4). */
void obj_tile_anim_pick_1(ram_ptr<struct object> object, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_anim_pick_list_1(object, stage_props_tiles_start_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* The object of type 0x57: by its state through the table 0x0579C6, its variant's animation (0x0579F2), then
   drawn, then freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_57_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_type_57_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_57_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_57_draw(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_57_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_57's set up: list 0, plane_sel 0xFF, its variant's animation; then drawn. 'dispatch_word' word the class
   dispatch leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_57_init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	cycles(86);
	anim::install(object->variant, rom_pointer(obj_type_57_init_anim_table_ADDRESS), object);
	return obj_type_57_draw(dispatch_word);
}

/* obj_type_57's draw: the class dispatch. 'dispatch_word' word the class dispatch leaves, returned (the original's
   D1). */
uint32_t object_methods::obj_type_57_draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* A copy of obj_tile_anim_pick_1 with the table 0x059F60. 'tile_columns' tile columns of the picked animation (the
   original's D3). 'tile_rows' tile rows of the picked animation (the original's D4). */
void object_methods::deejay_stage_27_obj_tile_anim_pick_1(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_anim_pick_list_1(object, deejay_stage_27_data_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* The object of type 0x34: by its state through the table 0x05A5D4, set up and run by its variant (only 0),
   then freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_34_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_type_34_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_34_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_34_run(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_34_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_34's set up by its variant through the table 0x05A5EA (only variant 0: obj_type_34_init_idle).
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_34_init(uint32_t dispatch_word)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(dispatch_word, obj_type_34_step_state_0_table[variant_x2 / 2u]);
	cycles(44);
	if (variant_x2 != 0u)
		invalid_jump(obj_type_34_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	obj_type_34_init_idle();
	return dispatch_word;
}

/* Variant 0's set up: its frames (a palette script) from the table 0x05A5EA's entry 0. */
void object_methods::obj_type_34_init_idle(void)
{
	object->state += 2u;
	object->anim_ptr = obj_type_34_step_state_0_variant_0_data_ADDRESS;
	object->anim_frames_left = obj_type_34_step_state_0_variant_0_data;
	cycles(76);
}

/* obj_type_34's run by its variant through the table 0x05A60E (only variant 0: obj_type_34_idle). 'dispatch_word'
   jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_34_run(uint32_t dispatch_word)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(dispatch_word, obj_type_34_step_state_2_table[variant_x2 / 2u]);
	cycles(44);
	if (variant_x2 != 0u)
		invalid_jump(obj_type_34_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	return obj_type_34_idle(dispatch_word);
}

/* Variant 0's run, once the scene's cue is given: counts its frame down; then the next frame of its script
   (its length in the high word of its first long, its palette in the low word: 8 longs from 0x05A6A0 merged
   into the palette RAM at 0x900E00), or at a length of 0 or less its next state. Hands back 'count' with
   0xFFFF in its low word after a palette. */
uint32_t object_methods::obj_type_34_idle(uint32_t count)
{
	const uint8_t cue = scene_cue;
	cycles((cue == 0u) ? 22 : 20);
	if (cue == 0u)
	{
		cycles(16);
		return count;
	}
	const uint16_t frames_left = object->anim_frames_left;
	object->anim_frames_left = frames_left - 1u;
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left != 1u)
	{
		cycles(16);
		return count;
	}
	const rom_ptr<struct anim_record> frame = rom_pointer(object->anim_ptr);
	const uint16_t length = (uint16_t)(frame->sprite_list >> 16u);
	object->anim_frames_left = length;
	cycles((int16_t)length > 0 ? 54 : 52);
	if ((int16_t)length <= 0)
	{
		object->state += 2u;
		cycles(32);
		return count;
	}
	object->anim_ptr = address_of(&frame->sprite_list);
	uint32_t colours = 0x5A6A0u + (int16_t)((uint32_t)(uint16_t)frame->sprite_list << 5);
	uint32_t palette = 0x900E00u;
	set_low_word(count, 7u);
	cycles(76);
	uint16_t left = 0;
	do
	{
		const uint32_t merged = (io_read32(palette) & ~0xFFF0FFFu) | DATA32(colours);
		const uint32_t at = palette;
		palette += 4u;
		io_write32(at, merged);
		left = count - 1u;
		set_low_word(count, left);
		colours += 4u;
		cycles((left != 0xFFFFu) ? 64 : 68);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x43 and 0x46). */
void object_methods::obj_types_43_46_free(void)
{
	obj8_free_tail();
}

/* Counts the object's word timer (timer and timer_b, high byte first) down; hands back its value before. */
static uint16_t timer_word_count(ram_ptr<struct object> object)
{
	const uint16_t timer = (((uint32_t)object->timer << 8u) | object->timer_b);
	const uint32_t left = timer - 1u;
	object->timer = (uint8_t)(left >> 8u);
	object->timer_b = (uint8_t)left;
	return timer;
}

/* Counts the object's word timer down and, at one, steps the state and clears the substate. */
void obj_word_1e_step_state(ram_ptr<struct object> object)
{
	const uint16_t timer = timer_word_count(object);
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
}

/* A copy of obj_word_1e_step_state. */
void object_methods::palette_fade_37_obj_word_1e_step_state(void)
{
	obj_word_1e_step_state(object);
}

/* palette_fade_37::palette_channels_raise over 0x200 colours. 'palette' 0x200 colours raised in place (the
   original's A1). 'last_channel' the last colour's last channel (the original's D1). 'count_end' the count's end,
   0xFFFF, in its low word (the original's D3). */
uint32_t object_methods::palette_channels_raise_512(uint32_t palette, bool extend, uint32_t &count_end)
{
	uint32_t last_channel = 0;
	uint32_t count = 0x1FFu;

	cycles(8);
	palette_fade_37(object).palette_channels_raise(palette, extend, last_channel, count);
	set_low_word(count_end, count);
	return last_channel;
}

/* palette_fade_37::palette_channels_lower over 0x200 colours. 'sources' colours each colour is set from (the
   original's A0). 'palette' 0x200 colours set (the original's A1). 'last_brightness' the last colour's brightness
   bits (the original's D1). 'count_end' the count's end, 0xFFFF, in its low word (the original's D3). */
uint32_t object_methods::palette_channels_lower_512(uint32_t sources, uint32_t palette, bool extend, uint32_t &count_end)
{
	uint32_t last_brightness = 0;
	uint32_t count = 0x1FFu;

	cycles(8);
	palette_fade_37(object).palette_channels_lower(sources, palette, extend, last_brightness, count);
	set_low_word(count_end, count);
	return last_brightness;
}

/* Counts the object's word timer down and, at one, steps the substate and requests the sound 0xC2 (pan
   'sound_pan', 0x130): obj_sound_on_timer_1e and its copy. 'kept_pan' sound pan register, saved across the sound
   request (the original's D2). 'third' third sound register, saved across the sound request (the original's D3).
   'kept_pointer' pointer kept across the sound request (the original's A4). */
static void sound_on_timer(ram_ptr<struct object> object, uint32_t sound_pan, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = timer_word_count(object);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	cycles(34);
	sound_req_save(sound_id, kept_pan, third, 0u, kept_pointer);
	set_low_word(third, 0x130u);
	cycles(46);
	sound_req_post(0xC2u, sound_pan, third, kept_pointer);
	cycles(10);
	/* The original's D3 here is 0 (the decompiler's copy of it): D3 is cleared before the restore. */
	third = 0u;
	uint32_t ignored = 0;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

/* A copy of obj_sound_on_timer_1e with the pan 0x30020. 'sound_pan' sound pan register, saved across the sound
   request (the original's D2). 'third' third sound register, saved across the sound request (the original's D3).
   'kept_pointer' pointer kept across the sound request (the original's A4). */
void object_methods::ending_director_5d_obj_sound_on_timer_1e(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	sound_on_timer(object, 0x30020u, sound_id, sound_pan, third, kept_pointer);
}

/* sound_on_timer with the pan 0x42020. 'sound_pan' sound pan register, saved across the sound request (the
   original's D2). 'third' third sound register, saved across the sound request (the original's D3). 'kept_pointer'
   pointer kept across the sound request (the original's A4). */
void obj_sound_on_timer_1e(ram_ptr<struct object> object, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	sound_on_timer(object, 0x42020u, sound_id, sound_pan, third, kept_pointer);
}

/* Steps the object's step, loads the three graphics blocks (gfxram::three_blocks_load), the palette rows'
   brightness (palette_rows_brightness_c), and waits (ending_director_5d::sub_4_4_wait). 'mask_word' low word left
   with the brightness pass's colour mask (the original's D1). 'last_count' low word left with the brightness pass's
   last count (the original's D2). 'brightness' low word left with the brightness set (the original's D3). */
void object_methods::obj_gfxram_load_step(uint32_t &mask_word, uint32_t &last_count, uint32_t &brightness)
{
	mask_word = 0; last_count = 0; brightness = 0; uint32_t brightness_word = 0;

	object->step += 2u;
	cycles(36);
	gfxram::three_blocks_load(brightness);
	cycles(20);
	palette_rows_brightness_c(mask_word, last_count, brightness_word);
	ending_director_5d(object).sub_4_4_wait();
	set_low_word(brightness, brightness_word);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x5E and 0x6C). */
void object_methods::obj_types_5e_6c_free(void)
{
	obj8_free_tail();
}

/* Counts the object's word timer down and, at one, steps the substate. */
void obj_word_1e_substate_step(ram_ptr<struct object> object)
{
	const uint16_t timer = timer_word_count(object);
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* By the object's sub_step through the table 0x05D2E2: installs animation 4 (obj_sub_step_anim_install), then
   animates (obj_sub_step_animate). 'dispatch_word' jump-table word, returned as the state leaves it (the
   original's D1). */
uint32_t object_methods::obj_sub_step_anim_then_animate(uint32_t dispatch_word)
{
	const uint8_t sub_step = object->sub_step;

	set_low_word(dispatch_word, obj_unk04_dispatch_a_table[sub_step / 2u]);
	cycles(40);
	switch (sub_step)
	{
	case 0:
		obj_sub_step_anim_install(object);
		return dispatch_word;
	case 2:
		return obj_sub_step_animate(dispatch_word);
	default:
		invalid_jump(obj_unk04_dispatch_a_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the object's sub_step and installs animation 4 of the table 0x05D48A. */
void obj_sub_step_anim_install(ram_ptr<struct object> object)
{
	object->sub_step += 2u;
	cycles(42);
	anim::install(4u, rom_pointer(hawk_stage_60_init_anim_table_ADDRESS), object);
}

/* Animates; at a frame whose low byte is set, steps the object's step (sub_step 0), stopped with the
   accelerations 0xFFE0. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::obj_sub_step_animate(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	const uint8_t frame = (uint8_t)object->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		object->step += 2u;
		object->sub_step = 0u;
		object->vel_x = 0u;
		object->vel_y = 0u;
		object->accel_x = 0xFFE0u;
		object->accel_y = 0xFFE0u;
		cycles(96);
	}
	cycles(16);
	return frame_word;
}

/* A copy of tile_anim_tick_keep_count. 'tile_offset' tile offset word of the tile animation (the original's D1).
   'tile_columns' tile columns of the animation frame (the original's D3). 'tile_rows' tile rows of the animation
   frame (the original's D4). */
void object_methods::ending_prop_63_tile_anim_tick_keep_count(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_anim_tick_keep_count(object, tile_offset, count, tile_columns, tile_rows);
}

/* The object of type 0x64: by its state through the table 0x05E49C, set up and waits (obj_type_64_init), runs
   by its variant (obj_type_64_run), then is freed.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_64_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, obj_type_64_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_64_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_64_run(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_64_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_64's first state by its substate through the table 0x05E4B0: set up, then its wait.
   'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t object_methods::obj_type_64_init(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, obj_type_64_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case 0:
		return obj_type_64_step_state_0_start(dispatch_word);
	case 2:
		return obj_type_64_init_run(dispatch_word);
	default:
		invalid_jump(obj_type_64_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_64's set up: faces by its step_index; its plane, list, wait and animation (0x05E640) by its
   variant; then its wait. 'dispatch_word' word the class dispatch leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_64_step_state_0_start(uint32_t dispatch_word)
{
	object->substate += 2u;
	object->facing = object->step_index;
	const uint16_t variant = object->variant;
	object->plane_sel = obj_type_64_step_state_0_start_plane_sel[variant];
	object->list_index = obj_type_64_step_state_0_start_data[variant];
	const uint32_t wait = obj_type_64_step_state_0_start_timer[(uint8_t)(variant * 2u) / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	cycles(156);
	anim::install(object->variant, rom_pointer(obj_type_64_step_state_0_start_anim_table_ADDRESS), object);
	return obj_type_64_init_run(dispatch_word);
}

/* obj_type_64's wait: counts its word timer down, then goes to its run. 'dispatch_word' word the class dispatch
   leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_64_init_run(uint32_t dispatch_word)
{
	const uint16_t timer = timer_word_count(object);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return dispatch_word;
	}
	object->state += 2u;
	object->substate = 0u;
	cycles(42);
	return obj_type_64_run(dispatch_word);
}

/* obj_type_64's run by its variant through the table 0x05E560: 0 and 2 (obj_type_64_run_a), 4 and 0x10
   animate, 8 (obj_type_64_run_b), the others nothing; then the class dispatch. 'dispatch_word' word the class
   dispatch leaves, returned (the original's D1). */
uint32_t object_methods::obj_type_64_run(uint32_t dispatch_word)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, obj_type_64_step_state_2_table[variant_x2 / 2u]);
	cycles(56);
	switch (variant_x2)
	{
	case 0:
	case 2:
		obj_type_64_run_a(variant_x2);
		break;
	case 4:
	case 16:
		obj_type_64_animate(object);
		break;
	case 6:
	case 10:
	case 12:
	case 14:
	case 18:
	case 20:
	case 22:
	case 24:
	case 26:
	case 28:
	case 30:
	case 32:
	case 34:
	case 36:
	case 38:
	case 40:
	case 42:
		obj_type_64_variant_6_idle();
		break;
	case 8:
		obj_type_64_run_b(variant_x2);
		break;
	default:
		invalid_jump(obj_type_64_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Variants 0 and 2 by their substate through the table 0x05E598: wait for the scene's cue (then a wait by the
   variant), count the wait down (obj_word_1e_substate_step), then animate. */
void object_methods::obj_type_64_run_a(uint16_t variant_x2)
{
	const uint16_t substate = (uint16_t)((variant_x2 & ~0xFFu) | object->substate);
	const uint16_t jump_word = obj_type_64_step_state_2_variant_0_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case 0:
		obj_type_64_step_state_2_variant_0_start(substate);
		return;
	case 2:
		obj_word_1e_substate_step(object);
		return;
	case 4:
		obj_type_64_animate(object);
		return;
	default:
		invalid_jump(obj_type_64_step_state_2_variant_0_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variants 0 and 2's first wait: on the scene's cue, steps on with a wait by the variant. 'substate_word' substate
   word whose high byte joins the table index (the original's D0). */
void object_methods::obj_type_64_step_state_2_variant_0_start(uint16_t substate_word)
{
	const uint8_t cue = scene_cue;
	cycles((cue == 0u) ? 22 : 20);
	if (cue != 0u)
	{
		object->substate += 2u;
		const uint16_t variant = (uint16_t)((substate_word & ~0xFFu) | object->variant);
		const uint32_t wait = obj_type_64_step_state_2_variant_0_start_data[((variant & ~0xFFu) | (uint8_t)(variant * 2u)) / 2u];
		object->timer = (uint8_t)(wait >> 8u);
		object->timer_b = (uint8_t)wait;
		cycles(54);
	}
	cycles(16);
}

/* Advances the animation (obj_type_64's variants 4 and 0x10, and the last substate of 0 and 2). */
void obj_type_64_animate(ram_ptr<struct actor> actor)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(10);
	anim::advance(actor, ignored, ignored_2);
}

/* obj_type_64's other variants: nothing. */
void obj_type_64_variant_6_idle(void)
{
	cycles(16);
}

/* Variant 8 by its substate through the table 0x05E5F8: set up, then flickers (obj_type_64_run_b_animate). */
void object_methods::obj_type_64_run_b(uint16_t variant_x2)
{
	const uint8_t substate = object->substate;
	const uint16_t jump_word = obj_type_64_step_state_2_variant_8_table[((variant_x2 & ~0xFFu) | substate) / 2u];

	cycles(40);
	switch (substate)
	{
	case 0:
		obj_type_64_step_state_2_variant_8_start();
		return;
	case 2:
		obj_type_64_run_b_animate();
		return;
	default:
		invalid_jump(obj_type_64_step_state_2_variant_8_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 8's set up: a wait of 0x3C frames, palette 0 (override 0xFF); then its step. */
void object_methods::obj_type_64_step_state_2_variant_8_start(void)
{
	object->substate += 2u;
	object->timer = 0u;
	object->timer_b = 0x3Cu;
	object->palette_override = 0xFFu;
	object->palette = 0u;
	cycles(64);
	obj_type_64_run_b_animate();
}

/* Variant 8's step: at the end of each wait, the next wait by its palette (counted down from 0) and the palette
   down by one; animates. */
void object_methods::obj_type_64_run_b_animate(void)
{
	const uint16_t timer = timer_word_count(object);
	cycles((timer != 1u) ? 30 : 28);
	if (timer == 1u)
	{
		const uint32_t wait = obj_type_64_run_b_animate_timer_halfword_2[(int16_t)((0u - object->palette) * 2u) / 2];
		object->timer = (uint8_t)(wait >> 8u);
		object->timer_b = (uint8_t)wait;
		object->palette--;
		cycles(62);
	}
	uint32_t ignored = 0, ignored_2 = 0;
	cycles(10);
	anim::advance(object, ignored, ignored_2);
}

/* The object of type 0x68: by its state through the table 0x05F4AC, its variant's animation (0x05F4C8), then
   drawn, then freed. 'dispatch_word' jump-table word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_68_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_type_68_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		object_methods(object).obj_type_68_init();
		return dispatch_word;
	case 2:
		return object_methods(object).obj_type_68_draw(dispatch_word);
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(obj_type_68_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_68's set up: its variant's animation. */
void object_methods::obj_type_68_init(void)
{
	object->state += 2u;
	cycles(46);
	anim::install(object->variant, rom_pointer(obj_type_68_init_anim_table_ADDRESS), object);
}

/* obj_type_68's draw: the class dispatch. 'dispatch_word' word the class dispatch leaves, returned (the original's
   D1). */
uint32_t object_methods::obj_type_68_draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Frees the object (a copy of obj8_free_tail). */
void object_methods::obj8_type105_free(void)
{
	obj8_free_tail();
}

/* Every fourth frame (by the player's index), spawns a trail (type 0x50) owned by the player: variant 0 for
   Ken (CHAR_KEN), else 1. 'new_free_sp' the free list's new stack pointer (the original's A0). 'p_object' left with
   the object obj8_alloc hands out. */
void spawn_player_trail_50(ram_ptr<struct player> player, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t phase = (frame_number + player->index) & 3u;
	cycles((phase != 0u) ? 42 : 40);
	if (phase == 0u)
	{
		bool none_free = false;
		cycles(18);
		obj8_alloc(new_free_sp, object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_PLAYER_TRAIL_50;
			object->owner = address_of(player);
			object->variant = 0u;
			const uint8_t character = player->character;
			cycles((character == CHAR_KEN) ? 86 : 84);
			if (character != CHAR_KEN)
			{
				object->variant = 1u;
				cycles(16);
			}
		}
	}
	cycles(16);
	p_object = object;
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x70 and 0x71). */
void object_methods::obj_types_70_71_free(void)
{
	obj8_free_tail();
}

/* The object of type 0x73: by its state through the table 0x062420, set up, then its run. 'dispatch_word' jump-table
   word, returned as the state leaves it (the original's D1). */
uint32_t obj_type_73_step(uint32_t dispatch_word, ram_ptr<struct object> object)
{
	const uint8_t state = object->state;

	set_low_word(dispatch_word, obj_type_73_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		return object_methods(object).obj_type_73_init(dispatch_word);
	case 2:
		return object_methods(object).obj_type_73_run(dispatch_word);
	default:
		invalid_jump(obj_type_73_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* obj_type_73's set up: plane_sel 0xFF, list 2; then its run. 'dispatch_word' word the class dispatch leaves,
   returned (the original's D1). */
uint32_t object_methods::obj_type_73_init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 2u;
	cycles(48);
	return obj_type_73_run(dispatch_word);
}

/* obj_type_73's run: the animation of the game state timer's high byte from the region's table (by
   obj_type_73_run_anim_table, with 'dispatch_word's high word in the index's), and the class dispatch. 'dispatch_word' word
   whose high word joins the region index (the original's D1). */
uint32_t object_methods::obj_type_73_run(uint32_t dispatch_word)
{
	const uint32_t anim_index = (uint8_t)(curr_gamestate_timer >> 8u);
	uint32_t region_x4 = (dispatch_word & ~0xFFFFu) | region;
	set_low_word(region_x4, region_x4 * 2u);
	const uint32_t anim_table = PROGRAM32(obj_type_73_run_anim_table_ADDRESS + (int16_t)region_x4);
	cycles(64);
	anim::install(anim_index, rom_pointer(anim_table), object);
	cycles(12);
	return obj_class_dispatch(region_x4);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x72 and 0x74). */
void object_methods::obj_types_72_74_free(void)
{
	obj8_free_tail();
}

/* The class dispatch, or with the scene's cue 3 frees the object. 'dispatch_word' word the class dispatch leaves,
   returned (the original's D1). */
uint32_t object_methods::obj_cull_unless_mode_3(uint32_t dispatch_word)
{
	const uint8_t cue = scene_cue;
	cycles((cue == 3u) ? 26 : 28);
	if (cue == 3u)
	{
		obj_types_77_86_free();
		return dispatch_word;
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x77 to 0x86). */
void object_methods::obj_types_77_86_free(void)
{
	obj8_free_tail();
}

/* Steps the state, plane_sel 0xFF, list 0 and the animation 'anim_record' (obj_state_step_anim_install_a,
   obj_anim_install_clear_index and their copies; the latter two write the list before plane_sel, which is the
   same). */
static void anim_install_plane_list_0(ram_ptr<struct object> object, uint32_t anim_record)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	cycles(66);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* anim_install_plane_list_0 with the animation at 0x0667EA. */
void obj_state_step_anim_install_a(ram_ptr<struct object> object)
{
	anim_install_plane_list_0(object, obj_state_step_anim_install_a_anim_record_ADDRESS);
}

/* anim_install_plane_list_0 with the animation at 0x066850. */
void object_methods::linked_obj_7a_obj_state_step_anim_install_a(void)
{
	anim_install_plane_list_0(object, linked_obj_7a_obj_state_step_anim_install_a_anim_record_ADDRESS);
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x75 and 0x7A). */
void object_methods::obj_types_75_7a_free(void)
{
	obj8_free_tail();
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x7C and 0x80). */
void object_methods::obj_types_7c_80_free(void)
{
	obj8_free_tail();
}

/* anim_install_plane_list_0 with the animation at 0x0671F6. */
void obj_anim_install_clear_index(ram_ptr<struct object> object)
{
	anim_install_plane_list_0(object, obj_anim_install_clear_index_anim_record_ADDRESS);
}

/* anim_install_plane_list_0 with the animation at 0x067236. */
void object_methods::linked_obj_7d_obj_anim_install_clear_index(void)
{
	anim_install_plane_list_0(object, linked_obj_7d_obj_anim_install_clear_index_anim_record_ADDRESS);
}

/* The entering player's (player 1's for variant 0, else player 2's) new buttons and inputs (low words).
   'new_buttons' the entering player's new buttons in its low word (the original's D0). 'held_inputs'
   the entering player's inputs in its low word (the original's D1). */
void object_methods::linked_name_entry_input_read(uint32_t &new_buttons, uint32_t &held_inputs)
{
	uint16_t inputs = 0, pressed = 0;

	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		inputs = p2_input;
		pressed = ~p2_input_prev & inputs;
	}
	else
	{
		inputs = p1_input;
		pressed = ~p1_input_prev & inputs;
	}
	cycles(48);
	set_low_word(new_buttons, pressed);
	set_low_word(held_inputs, inputs);
}

/* The linked game's scores: copies the four slots' two scores (from 0xFF206C, 0x20 bytes a slot) to the eight
   at 0xFF25F0, clears those whose side is not taken (the bits 1 and 2 of 0xFF8357 on), tags each with its
   number (0x10 to 0x80 in its top nibble) and sorts them (linked_scores_sort); clears the tags of the five
   records at 0xFFD6A2, puts linked_score_slot after them and sorts them (score_records_sort); finds this
   board's sides' ranks (linked_side_ranks_find). 'rank_leftover' the last rank search's rotated record long (the
   original's D2). 'sort_leftover' the last long the score sort wrote second (the original's D3). 'sort_passes' the
   record sort's pass count (the original's D4). */
void linked_scores_snapshot(uint32_t &rank_leftover, uint32_t &sort_leftover, uint32_t &sort_passes)
{
	uint16_t count = 0, left = 0;

	uint32_t from = 0xFFFF206Cu;
	uint32_t to = 0xFFFF25F0u;
	count = 3u;
	cycles(20);
	do
	{
		mem_write32(to, mem_read32(from));
		to += 4u;
		mem_write32(to, mem_read32(from + 4u));
		left = count - 1u;
		count = left;
		to += 4u;
		from += 0x20u;
		cycles((left != 0xFFFFu) ? 62 : 66);
	} while (left != 0xFFFFu);
	uint32_t taken = 0xFFFF8357u;
	uint32_t scores = 0xFFFF25F0u;
	count = 3u;
	cycles(20);
	do
	{
		const uint8_t sides = mem_read8(taken);
		taken++;
		cycles((sides & 1u) != 0u ? 28 : 26);
		if ((sides & 1u) == 0u)
		{
			mem_write16(scores + 2u, 0u);
			mem_write16(scores, 0u);
			cycles(20);
		}
		cycles((sides & 2u) != 0u ? 20 : 18);
		if ((sides & 2u) == 0u)
		{
			mem_write16(scores + 6u, 0u);
			mem_write16(scores + 4u, 0u);
			cycles(24);
		}
		left = count - 1u;
		count = left;
		scores += 8u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	scores = 0xFFFF25F0u;
	uint8_t tag = 0x10u;
	count = 7u;
	cycles(16);
	do
	{
		mem_write8(scores, mem_read8(scores) & 0xFu);
		mem_write8(scores, mem_read8(scores) | tag);
		tag += 0x10u;
		left = count - 1u;
		count = left;
		scores += 4u;
		cycles((left != 0xFFFFu) ? 54 : 58);
	} while (left != 0xFFFFu);
	cycles(18);
	sort_leftover = linked_scores_sort();
	uint32_t record = 0xFFFFD6A2u;
	count = 4u;
	cycles(12);
	do
	{
		const uint32_t score = mem_read32(record) & 0xFFFFFFFu;
		mem_write16(record + 2u, score);
		mem_write16(record, score >> 16);
		left = count - 1u;
		count = left;
		record += 8u;
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	mem_write32(record, linked_score_slot);
	record += 4u;
	mem_write16(record + 2u, 0u);
	mem_write16(record, 0u);
	cycles(66);
	sort_passes = score_records_sort();
	cycles(18);
	rank_leftover = linked_side_ranks_find();
	cycles(16);
}

/* Sorts the eight scores at 0xFF25F0 highest first (by their low 28 bits, a bubble sort from the end). Hands
   back the last long it wrote second. */
uint32_t linked_scores_sort(void)
{
	uint32_t upper_slot = 0, lower_slot = 0;
	uint16_t pass = 6u, left = 0;
	uint32_t upper = 0, lower = 0;

	cycles(4);
	do
	{
		uint16_t count = (uint16_t)pass;
		upper_slot = 0xFFFF260Cu;
		lower_slot = 0xFFFF2610u;
		cycles(20);
		do
		{
			upper_slot -= 4u;
			upper = mem_read32(upper_slot);
			const uint32_t upper_score = upper & 0xFFFFFFFu;
			lower_slot -= 4u;
			lower = mem_read32(lower_slot);
			const uint32_t lower_score = lower & 0xFFFFFFFu;
			cycles((lower_score <= upper_score) ? 84 : 82);
			if (upper_score < lower_score)
			{
				const uint32_t swap = upper;
				upper = lower;
				lower = swap;
				cycles(6);
			}
			mem_write32(upper_slot, upper);
			mem_write32(lower_slot, lower);
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 34 : 38);
		} while (left != 0xFFFFu);
		left = pass - 1u;
		pass = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	return lower;
}

/* Sorts the five score records at 0xFFD6A2 (8 bytes each) highest first (by their first long's low 28 bits).
   Hands back the pass count, 0xFFFF in its low word. */
uint32_t score_records_sort(void)
{
	uint32_t upper_record = 0, lower_record = 0;
	uint32_t pass = 4u;
	uint16_t left = 0;

	cycles(4);
	do
	{
		uint16_t count = (uint16_t)pass;
		upper_record = 0xFFFFD6C2u;
		lower_record = 0xFFFFD6CAu;
		cycles(20);
		do
		{
			uint32_t upper = mem_read32(upper_record) & 0xFFFFFFFu;
			uint32_t lower = mem_read32(lower_record) & 0xFFFFFFFu;
			cycles((lower <= upper) ? 72 : 70);
			if (upper < lower)
			{
				upper = mem_read32(upper_record);
				lower = mem_read32(upper_record + 4u);
				mem_write32(upper_record, mem_read32(lower_record));
				mem_write32(upper_record + 4u, mem_read32(lower_record + 4u));
				mem_write32(lower_record, upper);
				mem_write32(lower_record + 4u, lower);
				cycles(104);
			}
			lower_record -= 8u;
			left = count - 1u;
			count = left;
			upper_record -= 8u;
			cycles((left != 0xFFFFu) ? 26 : 30);
		} while (left != 0xFFFFu);
		left = pass - 1u;
		pass = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	return pass;
}

/* The ranks among the score records of this board's two sides (tags board*2+1 and board*2+2) into 0xFF2610
   and 0xFF2611 (score_record_rank_find). The ROL there takes in the carry of each tag's add. */
uint32_t linked_side_ranks_find(void)
{
	uint8_t tag = (uint8_t)(link_board_id * 2u);
	bool extend = (uint8_t)(tag + 1u) < tag;
	tag++;
	cycles(46);
	score_record_rank_find(tag, 0xFFFF2610u, extend);
	tag = (uint8_t)(link_board_id * 2u);
	extend = (uint8_t)(tag + 2u) < tag;
	tag += 2u;
	cycles(28);
	return score_record_rank_find(tag, 0xFFFF2611u, extend);
}

/* The place among the five records at 0xFFD6A2 of the one tagged 'side_tag' (its top nibble) into 'rank_at', 0xFF
   when none.
   Hands back the last record's rotated first long, 0xFFF0 cleared. 'side_tag' tag of the record looked for (the
   original's D0). 'rank_at' where the place goes (the original's A1). */
uint32_t score_record_rank_find(uint8_t side_tag, uint32_t rank_at, bool extend)
{
	uint16_t count = 4u, left = 0;
	uint32_t record = 0xFFFFD6A2u;
	uint32_t tag = 0;

	cycles(12);
	do
	{
		tag = m68k_shift(M68K_ROL, mem_read32(record), 4u, extend, 32);
		tag = tag & ~0xFFF0u;
		cycles((side_tag == (uint8_t)tag) ? 50 : 48);
		if (side_tag == (uint8_t)tag)
		{
			mem_write8(rank_at, 4u - count);
			cycles(32);
			return tag;
		}
		left = count - 1u;
		count = left;
		record += 8u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	mem_write8(rank_at, 0xFFu);
	cycles(28);
	return tag;
}

/* For each of the four slots' two sides at 0xFF206C, sets the score of the record tagged by its id
   (score_record_by_id_set); then clears the tags of the five records at 0xFFD6A2 and puts 0x20 in the low
   byte of their second long. Hands back the last score_record_by_id_set's result. */
uint32_t linked_score_records_apply(bool extend)
{
	uint16_t count = 3u, left = 0;
	uint32_t side = 0xFFFF206Cu;
	uint32_t result = 0;

	cycles(12);
	do
	{
		uint8_t id = (uint8_t)mem_read32(side);
		side += 4u;
		cycles(30);
		score_record_by_id_set(id, side, extend);
		id = (uint8_t)mem_read32(side);
		side += 4u;
		cycles(30);
		result = score_record_by_id_set(id, side, extend);
		side += 0x18u;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	uint32_t record = 0xFFFFD6A2u;
	count = 4u;
	cycles(12);
	do
	{
		const uint32_t score = mem_read32(record) & 0xFFFFFFFu;
		mem_write16(record + 2u, score);
		mem_write16(record, score >> 16);
		record += 4u;
		uint32_t second = mem_read32(record);
		set_low_byte(second, 0x20u);
		mem_write32(record, second);
		left = count - 1u;
		count = left;
		record += 4u;
		cycles((left != 0xFFFFu) ? 70 : 74);
	} while (left != 0xFFFFu);
	cycles(16);
	return result;
}

/* Finds the record at 0xFFD6A2 tagged 'id' (its top nibble) and sets its second long from the long before 'side'.
   Hands back the count of the records left. 'id' tag of the record looked for (the original's D0). 'side' address
   just past the side's long at 0xFF206C (the long copied) (the original's A0). */
uint32_t score_record_by_id_set(uint8_t id, uint32_t side, bool extend)
{
	uint32_t count = 4u;
	uint32_t record = 0xFFFFD6A2u;

	cycles(12);
	for (;;)
	{
		const uint8_t tag = (uint8_t)(m68k_shift(M68K_ROL, mem_read32(record), 4u, extend, 32) & 0xFu);
		cycles((tag != (uint8_t)id) ? 50 : 48);
		if (tag == (uint8_t)id)
			break;
		record += 8u;
		const uint16_t left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
		if (left == 0xFFFFu)
		{
			cycles(16);
			return count;
		}
	}
	mem_write32(record + 4u, mem_read32(side - 4u));
	cycles(44);
	return count;
}

/* Frees the object (a copy of obj8_free_tail; objects of types 0x7E, 0x7F and 0x87). */
void object_methods::obj_types_7e_7f_87_free(void)
{
	obj8_free_tail();
}

/* Spawns the two gliding objects (type 0x88): variant 0 for player 1 at x 0x20 (0x80 0xFF, 0x81 0x40) and, when
   one more is free, variant 1 for player 2 at x 0x160 (0x80 2), both at y 0x98, plane_sel 0xFF, list 2, tile
   bank 0xE000. Hands back the last object. */
ram_ptr<struct object> object_methods::spawn_glide_88_pair(void)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_GLIDE_88;
		object->variant = 0u;
		object->owner = 0x844Eu;
		object->plane_sel = 0xFFu;
		object->list_index = 2u;
		object->tile_bank = 0xE000u;
		object->obj_work_84 = 0x20u;
		object->obj_work_80 = 0xFFu;
		object->obj_work_81 = 0x40u;
		object->pos_y = 0x98;
		cycles(182);
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_GLIDE_88;
			object->variant = 1u;
			object->owner = 0x884Eu;
			object->plane_sel = 0xFFu;
			object->list_index = 2u;
			object->tile_bank = 0xE000u;
			object->obj_work_84 = 0x160u;
			object->obj_work_80 = 2u;
			object->obj_work_81 = 0x40u;
			object->pos_y = 0x98;
			cycles(164);
		}
	}
	cycles(16);
	return object;
}

/* The gliding bonus object (type 0x88): by its state through the table 0x068F32, with its owner the player
   (A4), glide_88's arm and step, then freed. 'dispatch_word' jump-table word, as the state leaves it (the
   original's D1). 'fill_count' register threaded through to the glide state (the original's D2). 'tile_columns'
   register threaded through to the glide state (the original's D3). 'tile_rows' register threaded through to the
   glide state (the original's D4). Hands back the object's owner address (the original's A4). */
uint32_t glide_dispatch(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint32_t owner_address = (int16_t)object->owner;
	const uint16_t state = object->state;
	set_low_word(dispatch_word, glide_dispatch_table[state / 2u]);
	cycles(52);
	switch (state)
	{
	case 0:
		glide_88(object).glide_arm(state, pointer_to(owner_address), dispatch_word, fill_count, tile_columns, tile_rows);
		return owner_address;
	case 2:
		glide_88(object).glide_step(state, pointer_to(owner_address), dispatch_word, fill_count, tile_columns, tile_rows);
		return owner_address;
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		return owner_address;
	default:
		invalid_jump(glide_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
	return owner_address;
}

/* The glide's bonus: its animation by the count (tables 0x06912A, 0x06917A), the bonus at the owner's
   +0x294, added in BCD to +0x3BB. 'award_index' award count, made the award table offset (the original's D0).
   'bonus_word' bonus read and digit tile word, as the score add leaves it (the original's D1). 'tens_word' tens tile
   word, as the score add leaves it (the original's D2). 'score_leftover' left as the score add leaves it (the
   original's D3). Hands back the award's velocity longword (the original's D4). */
uint32_t object_methods::glide_bonus_award(uint16_t award_index, ram_ptr<struct player> player, uint32_t &bonus_word, uint32_t &tens_word, uint32_t &score_leftover)
{
	bool zero = false, negative = false, overflow = false;

	award_index = (uint8_t)(award_index - 1u);
	bool carry = award_index >> 13;
	bool extend = carry;
	award_index = (uint16_t)((uint32_t)award_index << 3);
	uint32_t awards = object_helpers_glide_bonus_award_data_ADDRESS;
	const uint8_t variant = object->variant;
	cycles((variant == 0u) ? 46 : 44);
	if (variant != 0u)
	{
		awards = glide_bonus_award_data_2_ADDRESS;
		cycles(8);
	}
	const uint32_t award_velocity = DATA32(awards + 4u + award_index);
	const uint32_t anim_record = DATA32(awards + award_index);
	cycles(54);
	anim::install_resolved(rom_pointer(anim_record), object);
	ram_ptr<struct actor> actor = pointer_to(address_of(player) + 0x258u);
	const uint8_t win_quote = player->win_quote;
	cycles((win_quote != 1u) ? 34 : 32);
	if (win_quote != 1u)
	{
		actor->vel_x = (uint16_t)(award_velocity >> 16u);
		actor->vel_y = (uint16_t)award_velocity;
		cycles(12);
	}
	else
	{
		cycles(18);
		glide_bonus_combine(address_of(&actor->vel_x), address_of(player), extend, bonus_word, tens_word);
		cycles(10);
	}
	extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
	const uint8_t t1 = (uint8_t)actor->vel_y;
	ram_ptr<struct actor> actor_2 = pointer_to(address_of(player) + 0x384u);
	const uint8_t t2 = (uint8_t)actor_2->hitbox_ptr;
	const uint8_t t3 = m68k_abcd(t2, t1, extend);
	carry = m68k_abcd_cy(t2, t1, extend);
	extend = carry;
	actor_2->hitbox_ptr = (actor_2->hitbox_ptr & 0xFFFFFF00u) | (t3 & 0xFFu);
	const uint8_t vel_y = (uint8_t)(actor->vel_y >> 8u);
	const uint8_t t4 = (uint8_t)(actor_2->hitbox_ptr >> 8u);
	const uint8_t t5 = m68k_abcd(t4, vel_y, extend);
	carry = m68k_abcd_cy(t4, vel_y, extend);
	extend = carry;
	actor_2->hitbox_ptr = (actor_2->hitbox_ptr & 0xFFFF00FFu) | ((t5 & 0xFFu) << 8u);
	const uint8_t t6 = (uint8_t)actor->vel_x;
	const uint8_t t7 = (uint8_t)(actor_2->hitbox_ptr >> 16u);
	const uint8_t t8 = m68k_abcd(t7, t6, extend);
	carry = m68k_abcd_cy(t7, t6, extend);
	extend = carry;
	actor_2->hitbox_ptr = (actor_2->hitbox_ptr & 0xFF00FFFFu) | ((t8 & 0xFFu) << 16u);
	actor_2->hitbox_ptr = (actor_2->hitbox_ptr & 0xFFFFFFu) | ((m68k_abcd((uint8_t)(actor_2->hitbox_ptr >> 24u), (uint8_t)(actor->vel_x >> 8u), extend) & 0xFFu) << 24u);
	const uint8_t score_variant = object->variant;
	cycles(144);
	score_add_bonus(score_variant, address_of(&actor->vel_x), (ram_ptr<struct task> )object, bonus_word, tens_word, score_leftover);
	player->win_quote_sub = 0u;
	player->win_quote = 0u;
	player->bonus_bcd_3 = 0u;
	player->bonus_bcd_2 = 0u;
	player->bonus_bcd_1 = 0u;
	player->bonus_bcd_0 = 0u;
	cycles(72);
	return award_velocity;
}

/* Reads the owner's bonus at +0x294. Hands back the owner's BCD bonus (the original's D1). */
uint32_t glide_bonus_read(ram_ptr<struct player> player, bool &p_extend)
{
	bool extend = p_extend;
	bool zero = false, negative = false, overflow = false, carry = false;
	uint32_t bonus_bcd = 0;
	ram_ptr<struct actor> actor;
	uint8_t t1 = 0, t2 = 0, t3 = 0, t4 = 0, vel_y = 0, t5 = 0, t6 = 0, t7 = 0, t8 = 0, t9 = 0, vel_x = 0, t10 = 0;

	bonus_bcd = (((uint32_t)player->bonus_bcd_3 << 24u) | ((uint32_t)player->bonus_bcd_2 << 16u) | ((uint32_t)player->bonus_bcd_1 << 8u) | player->bonus_bcd_0);
	glide_vel_3 = (uint8_t)(bonus_bcd >> 24u);
	glide_vel_2 = (uint8_t)(bonus_bcd >> 16u);
	glide_vel_1 = (uint8_t)(bonus_bcd >> 8u);
	glide_vel_0 = (uint8_t)bonus_bcd;
	extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
	t1 = glide_vel_0;
	actor = pointer_to(address_of(player) + 0x258u);
	t2 = (uint8_t)actor->vel_y;
	t3 = m68k_abcd(t2, t1, extend);
	carry = m68k_abcd_cy(t2, t1, extend);
	extend = carry;
	actor->vel_y = (actor->vel_y & 0xFF00u) | (t3 & 0xFFu);
	t4 = glide_vel_1;
	vel_y = (uint8_t)(actor->vel_y >> 8u);
	t5 = m68k_abcd(vel_y, t4, extend);
	carry = m68k_abcd_cy(vel_y, t4, extend);
	extend = carry;
	actor->vel_y = (actor->vel_y & 0xFFu) | ((t5 & 0xFFu) << 8u);
	t6 = glide_vel_2;
	t7 = (uint8_t)actor->vel_x;
	t8 = m68k_abcd(t7, t6, extend);
	carry = m68k_abcd_cy(t7, t6, extend);
	extend = carry;
	actor->vel_x = (actor->vel_x & 0xFF00u) | (t8 & 0xFFu);
	t9 = glide_vel_3;
	vel_x = (uint8_t)(actor->vel_x >> 8u);
	t10 = m68k_abcd(vel_x, t9, extend);
	carry = m68k_abcd_cy(vel_x, t9, extend);
	extend = carry;
	actor->vel_x = (actor->vel_x & 0xFFu) | ((t10 & 0xFFu) << 8u);
	cycles(156);
	p_extend = extend;
	return bonus_bcd;
}

/* With the owner's +0x291 at 1, combines the new bonus with the one at +0x294. 'digit_tile' bonus read, then left
   with the last digit tile written (the original's D1). 'tens_tile' low word left with the tens tile word (the
   original's D2). */
void object_methods::glide_bonus_combine(uint32_t actor, uint32_t player, bool extend, uint32_t &digit_tile, uint32_t &tens_tile)
{
	uint16_t tens_word = (uint16_t)tens_tile;
	bool carry = false;

	uint32_t text_at = 0xFFFF2616u;
	const uint8_t variant = object->variant;
	cycles((variant == 0u) ? 30 : 28);
	if (variant != 0u)
	{
		text_at = 0xFFFF2716u;
		cycles(8);
	}
	uint32_t work = 0u;
	const uint8_t big_hit_count_won = PLAYER(player)->big_hit_count_won;
	cycles((big_hit_count_won == 0u) ? 26 : 24);
	if (big_hit_count_won != 0u)
	{
		work = 0x10u;
		cycles(4);
	}
	const uint16_t t1 = mem_read16((int16_t)PLAYER(player)->opponent + 0x2Au);
	cycles((int16_t)t1 >= 0 ? 34 : 32);
	if ((int16_t)t1 < 0)
	{
		const uint16_t life = ACTOR(player)->life;
		cycles((int16_t)life < 0 ? 22 : 20);
		if ((int16_t)life >= 0)
		{
			work += 8u;
			cycles(26);
			digit_tile = glide_bonus_read(pointer_to(player), extend);
		}
	}
	const uint8_t variant_2 = object->variant;
	cycles((variant_2 == 0u) ? 22 : 20);
	if (variant_2 != 0u)
	{
		carry = work + 4u < work;
		extend = carry;
		work += 4u;
		cycles(8);
	}
	const uint32_t text = TABLE32(glide_bonus_combine_data, work);
	cycles(44);
	words_copy_to_ffff(text, text_at);
	text_at += 0xAu;
	uint32_t digit_at = text_at;
	uint8_t digit_shown = 0u;
	work = (((uint32_t)(uint16_t)ACTOR(actor - 0x3Cu)->vel_x << 16u) | (uint16_t)ACTOR(actor - 0x3Cu)->vel_y);
	work = (work << 16) | (work >> 16);
	set_low_word(digit_tile, work);
	const uint16_t t2 = digit_tile & 0xFu;
	set_low_word(digit_tile, t2);
	cycles((t2 == 0u) ? 54 : 52);
	if (t2 == 0u)
	{
		const uint8_t variant_3 = object->variant;
		cycles((variant_3 == 0u) ? 22 : 20);
		if (variant_3 != 0u)
		{
			digit_at += 2u;
			cycles(8);
		}
	}
	else
	{
		carry = (uint16_t)(digit_tile - 0x7F50u) < (uint16_t)digit_tile;
		extend = carry;
		set_low_word(digit_tile, digit_tile - 0x7F50u);
		mem_write16(digit_at, digit_tile);
		digit_shown = 1u;
		digit_at += 2u;
		cycles(38);
	}
	work = (work << 16) | (work >> 16);
	uint16_t count = 3u;
	cycles(8);
	uint16_t left = 0;
	do
	{
		set_low_word(digit_tile, work);
		digit_tile = (digit_tile & ~0xFFFFu) | m68k_shift(M68K_ROL, (uint16_t)digit_tile, 4u, extend, 16);
		const uint16_t t3 = digit_tile & 0xFu;
		set_low_word(digit_tile, t3);
		cycles((t3 != 0u) ? 36 : 34);
		if (t3 != 0u)
		{
			digit_shown = 1u;
			set_low_word(digit_tile, digit_tile - 0x7F50u);
			mem_write16(digit_at, digit_tile);
			digit_at += 2u;
			cycles(38);
		}
		else
		{
			cycles((digit_shown == 0u) ? 14 : 12);
			if (digit_shown == 0u)
			{
				const uint8_t variant_4 = object->variant;
				cycles((variant_4 == 0u) ? 22 : 20);
				if (variant_4 != 0u)
				{
					digit_at += 2u;
					cycles(8);
				}
			}
			else
			{
				digit_shown = 1u;
				set_low_word(digit_tile, digit_tile - 0x7F50u);
				mem_write16(digit_at, digit_tile);
				digit_at += 2u;
				cycles(38);
			}
		}
		carry = ((uint16_t)work >> 12) & 1u;
		extend = carry;
		work = (uint16_t)(work << 4);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 24 : 28);
	} while (left != 0xFFFFu);
	set_low_word(digit_tile, 0x8082u);
	uint8_t quote_units = PLAYER(player)->win_quote_sub;
	text_at += 0xAu;
	cycles((int8_t)quote_units < 8 ? 46 : 44);
	if ((int8_t)quote_units >= 8)
	{
		do
		{
			tens_word = 0x8081u;
			quote_units -= 0xAu;
			cycles((int8_t)quote_units >= 8 ? 38 : 36);
		} while ((int8_t)quote_units >= 8);
		mem_write16(text_at, tens_word);
		cycles(8);
	}
	set_low_byte(digit_tile, digit_tile + quote_units);
	mem_write16(text_at + 2u, digit_tile);
	cycles(36);
	set_low_word(tens_tile, tens_word);
}

/* Copies words from 'from' to 'dest' up to the end mark 0xFFFF. 'from' words' address (the original's A1). 'dest' where they
   go (the original's A2). */
void words_copy_to_ffff(uint32_t from, uint32_t dest)
{
	cycles(4);
	for (;;)
	{
		const uint16_t word = mem_read16(from);
		from += 2u;
		cycles((word != 0xFFFFu) ? 26 : 24);
		if (word == 0xFFFFu)
			break;
		mem_write16(dest, word);
		dest += 2u;
		cycles(18);
	}
	cycles(16);
}

/* Steps the state, list 2, at (0xC0, 0x98), plane_sel 0xFF, a word timer of 0x3C at 0x80 and the animation
   'anim_record' (obj_anim_install_at_c0_98 and its copy). */
static void anim_install_at_c0_98(ram_ptr<struct object> object, uint32_t anim_record)
{
	object->state += 2u;
	object->list_index = 2u;
	object->pos_x = 0xC0;
	object->pos_y = 0x98;
	object->plane_sel = 0xFFu;
	object->obj_work_80 = 0u;
	object->obj_work_81 = 0x3Cu;
	cycles(114);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* anim_install_at_c0_98 with the animation at 0x069B54. */
void obj_anim_install_at_c0_98(ram_ptr<struct object> object)
{
	anim_install_at_c0_98(object, obj_anim_install_at_c0_98_anim_record_ADDRESS);
}

/* Counts the object's word timer at 0x80 down and, at one, steps the substate with palette 0xFFF0 (override
   0xFF) and does the class dispatch. */
uint32_t obj_word_80_timer_step(uint32_t jump_word, ram_ptr<struct object> object)
{
	const uint16_t timer = (((uint32_t)object->obj_work_80 << 8u) | object->obj_work_81);
	const uint32_t left = timer - 1u;
	object->obj_work_80 = (uint8_t)(left >> 8u);
	object->obj_work_81 = (uint8_t)left;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		object->palette_override = 0xFFu;
		object->palette = 0xFFF0u;
		cycles(58);
		return object_methods(object).obj_class_dispatch(jump_word);
	}
	cycles(16);
	return jump_word;
}

/* anim_install_at_c0_98 with the animation at 0x069BF6. */
void object_methods::ending_intro_89_obj_anim_install_at_c0_98(void)
{
	anim_install_at_c0_98(object, ending_intro_89_obj_anim_install_at_c0_98_anim_record_ADDRESS);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::linked_obj_8b_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Adds 'step' to the 16 colours from 'colours'. Hands back the zero flag the original leaves clear. 'step' amount added to each
   colour (the original's D1). 'colours' colours' address (the original's A0). */
bool palette_colours_add_14(uint16_t step, uint32_t colours)
{
	for (uint32_t repeat = 0; repeat < 14u; repeat++)
	{
		io_write16(colours, io_read16(colours) + step);
		colours += 2u;
	}
	io_write16(colours, io_read16(colours) + step);
	io_write16(colours + 2u, io_read16(colours + 2u) + step);
	cycles(340);
	return false;
}

/* A copy of obj_anim_advance_and_cull_service. */
uint32_t object_methods::cpu_entrance_6d_obj_anim_advance_and_cull_service(uint32_t frame_slot)
{
	return obj_anim_advance_and_cull_service(frame_slot, object);
}

/* The sprite trail (type 0x8F's master): by its state through the table 0x06B5B6, sets up its pieces
   (trail_init), places them (trail_place), then is freed.
   'dispatch_word' jump-table word, as the state leaves it (the original's D1). 'seed_count' count the trail ring
   seed leaves (the original's D2). 'kept_pointer' spawned object or trail ring position, as the state leaves it (the
   original's A4). */
void trail_state_dispatch(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &seed_count, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, trail_state_dispatch_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case 0:
		dispatch_word = trail_init(object, kept_pointer);
		break;
	case 2:
		kept_pointer = object_methods(object).trail_place(dispatch_word, seed_count);
		break;
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		break;
	default:
		invalid_jump(trail_state_dispatch_table_ADDRESS + (int16_t)dispatch_word);
		return;
	}
}

/* The trail's set up ('master' the trail): the master in the ring's first word (sprite_trail_ring_p1), two
   more pieces of type 0x8F (its spawn_param and list) after it at 0xFF2818; the three words sorted by
   address; then each piece in state 2 with variant 0, 1, 2 and palettes counting down from 5 (0x14 for
   player 2's trail, 0x17 when its owner is character 8, CHAR_DICTATOR, whose third piece has palette 2, or
   0x11 when player 1 is not character 8). 'p_object' as the sort leaves it. Hands back the variant after the last
   piece (the original's D1). */
uint32_t trail_init(ram_ptr<struct object> master, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	uint16_t count = 1u, left = 0;

	master->state = 2u;
	const uint32_t master_address = address_of(master);
	sprite_trail_ring_p1(0) = (uint8_t)(master_address >> 8u);
	sprite_trail_ring_p1(1) = (uint8_t)master_address;
	uint32_t slot = 0xFFFF2818u;
	cycles(40);
	do
	{
		bool none_free = false;
		uint32_t ignored = 0;
		cycles(18);
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		object->active = 1u;
		object->obj_type = 0x8Fu;
		object->spawn_param = master->spawn_param;
		object->list_index = master->list_index;
		mem_write16(slot, address_of(object));
		left = count - 1u;
		count = left;
		slot += 2u;
		cycles((left != 0xFFFFu) ? 90 : 94);
	} while (left != 0xFFFFu);
	uint32_t sorted = 0xFFFF2816u;
	uint16_t pass = 1u;
	cycles(16);
	do
	{
		count = (uint16_t)pass;
		uint32_t next = sorted;
		object = pointer_to((int16_t)mem_read16(next));
		next += 2u;
		cycles(16);
		do
		{
			const uint32_t other = (int16_t)mem_read16(next);
			next += 2u;
			cycles((address_of(object) <= other) ? 24 : 22);
			if (other < address_of(object))
			{
				const uint32_t lowest = address_of(object);
				object = pointer_to(other);
				mem_write16(next - 2u, lowest);
				cycles(18);
			}
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
		} while (left != 0xFFFFu);
		mem_write16(sorted, address_of(object));
		left = pass - 1u;
		pass = left;
		sorted += 2u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	uint32_t ring = 0xFFFF2816u;
	uint32_t variant = 0u;
	uint16_t palette = 5u;
	cycles((master->spawn_param == 0u) ? 38 : 36);
	if (master->spawn_param != 0u)
	{
		palette = 0x14u;
		cycles(4);
	}
	const uint8_t owner_character = mem_read8((int16_t)master->owner + 0x391u);
	cycles((owner_character != CHAR_DICTATOR) ? 38 : 36);
	if (owner_character == CHAR_DICTATOR)
	{
		palette = 0x17u;
		cycles(4);
	}
	count = 2u;
	cycles(4);
	do
	{
		const uint32_t piece = (int16_t)mem_read16(ring);
		mem_write8(piece + 2u, 2u);
		mem_write8(piece + 0x13u, 1u);
		mem_write8(piece + 0x21u, variant);
		mem_write16(piece + 0x16u, palette);
		ring += 2u;
		cycles((palette != 0x15u) ? 82 : 80);
		if (palette == 0x15u)
		{
			mem_write16(piece + 0x16u, 2u);
			const uint8_t character = players[0]->character;
			cycles((character == CHAR_DICTATOR) ? 42 : 40);
			if (character != CHAR_DICTATOR)
			{
				mem_write16(piece + 0x16u, 0x11u);
				cycles(16);
			}
		}
		variant = (uint8_t)(variant + 1u);
		palette = (uint8_t)(palette - 1u);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
	p_object = object;
	return variant;
}

/* A trail piece's step: player 1's trail (ring 0xFF2816) for spawn_param 0, else player 2's (0xFF2876); the
   piece of variant 0 keeps the ring (trail_record_dispatch); while the player has trails, each piece takes
   its place, facing and frame from its record of the ring (at the offset trail_place_data has for its
   variant) and is culled. 'dispatch_word' word the record dispatch and cull service leave (the original's D1).
   'seed_count' count the trail ring seed leaves (the original's D2). Hands back the trail ring's read position,
   past the record (the original's A4). */
uint32_t object_methods::trail_place(uint32_t &dispatch_word, uint32_t &seed_count)
{
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	uint32_t ring = 0xFFFF2816u;

	cycles((object->spawn_param == 0u) ? 38 : 36);
	if (object->spawn_param != 0u)
	{
		player = pointer_to(0xFFFF884Eu);
		ring = 0xFFFF2876u;
		cycles(16);
	}
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		cycles(18);
		trail_record_dispatch(player, ring, dispatch_word, seed_count);
	}
	const uint8_t sprite_trails = player->sprite_trails;
	cycles((sprite_trails == 0u) ? 22 : 20);
	if (sprite_trails == 0u)
		cycles(16);
	else
	{
		ring += (int16_t)trail_place_data[object->variant];
		object->pos_x = mem_read16(ring);
		ring += 2u;
		object->pos_y = mem_read16(ring);
		ring += 2u;
		object->facing = mem_read8(ring);
		object->anim_ptr = mem_read32(ring);
		object->anim_ptr &= 0xFFFFFFu;
		ring += 4u;
		cycles(160);
		dispatch_word = obj_cull_service(dispatch_word);
	}
	return ring;
}

/* The ring of the player's last places (12 records of 8 bytes at 'ring'), by the substate through the table
   0x06B6D6: filled when the trails start (trail_ring_seed), then shifted each frame (trail_ring_shift). 'ring'
   ring's address (the original's A4). 'dispatch_word' jump-table word, as the substate leaves it (the original's
   D1). 'seed_count' count the trail ring seed leaves (the original's D2). */
void object_methods::trail_record_dispatch(ram_ptr<struct player> player, uint32_t ring, uint32_t &dispatch_word, uint32_t &seed_count)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, trail_record_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case 0:
		trail_ring_seed(player, ring, dispatch_word, seed_count);
		break;
	case 2:
		trail_ring_shift(player, ring);
		break;
	default:
		invalid_jump(trail_record_dispatch_table_ADDRESS + (int16_t)dispatch_word);
		return;
	}
}

/* Once the player has trails, fills the 12 records of the ring with its place (x, y), facing and frame. 'ring'
   ring's address (the original's A4). 'record_word' left with the facing and animation longword seeded (the
   original's D1). 'seed_count' low word left with the seed loop's count (the original's D2). */
void object_methods::trail_ring_seed(ram_ptr<struct player> player, uint32_t ring, uint32_t &record_word, uint32_t &seed_count)
{
	uint16_t count = (uint16_t)seed_count;

	const uint8_t sprite_trails = player->sprite_trails;
	cycles((sprite_trails == 0u) ? 22 : 20);
	if (sprite_trails != 0u)
	{
		object->substate += 2u;
		uint32_t place = (uint16_t)player->pos_x;
		place = (place << 16) | (place >> 16) | (uint16_t)player->pos_y;
		record_word = player->facing;
		record_word = (uint16_t)(record_word << 8);
		record_word = (record_word << 16) | (record_word >> 16) | player->anim_ptr;
		uint32_t record = ring;
		count = 0xBu;
		cycles(116);
		uint16_t left = 0;
		do
		{
			mem_write32(record, place);
			record += 4u;
			mem_write32(record, record_word);
			left = count - 1u;
			count = left;
			record += 4u;
			cycles((left != 0xFFFFu) ? 34 : 38);
		} while (left != 0xFFFFu);
	}
	cycles(16);
	set_low_word(seed_count, count);
}

/* While the player has trails, shifts the ring's records one on and puts its place, frame and facing in the
   first; else back to trail_ring_seed. 'ring' ring's address (the original's A4). */
void object_methods::trail_ring_shift(ram_ptr<struct player> player, uint32_t ring)
{
	const uint8_t sprite_trails = player->sprite_trails;
	cycles((sprite_trails != 0u) ? 22 : 20);
	if (sprite_trails == 0u)
	{
		object->substate = 0u;
		cycles(32);
		return;
	}
	uint32_t from = ring + 0x50u;
	uint32_t to = ring + 0x58u;
	uint16_t count = 0xAu, left = 0;
	cycles(20);
	do
	{
		mem_write32(to, mem_read32(from));
		mem_write32(to + 4u, mem_read32(from + 4u));
		from -= 8u;
		to -= 8u;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 82 : 86);
	} while (left != 0xFFFFu);
	mem_write16(ring, player->pos_x);
	mem_write16(ring + 2u, player->pos_y);
	mem_write32(ring + 4u, player->anim_ptr);
	mem_write8(ring + 4u, player->facing);
	cycles(104);
}

/* palette_and_anim_install_a with the palettes (0x06B7A2), list indexes and animations (0x06B7BE) of
   ending_hawk_44. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_hawk_44_obj_palette_and_anim_install_a(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_a(object, object_helpers_ending_hawk_44_obj_palette_and_anim_install_a_data_ADDRESS, ending_hawk_44_obj_palette_and_anim_install_a_data, ending_hawk_44_obj_palette_and_anim_install_a_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_hawk_44_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* palette_and_anim_install_a with the palettes (0x06BAE4), list indexes and animations (0x06BB18) of
   ending_sagat_6e. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_sagat_6e_obj_palette_and_anim_install_a(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_a(object, object_helpers_ending_sagat_6e_obj_palette_and_anim_install_a_data_ADDRESS, ending_sagat_6e_obj_palette_and_anim_install_a_data, ending_sagat_6e_obj_palette_and_anim_install_a_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_sagat_6e_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* palette_and_anim_install_a with the palettes (0x06BF0C), list indexes and animations (0x06BF2C) of
   ending_obj_6f. 'spent_palette' the palette list walk's palette index scratch, left 0 (the original's D1).
   'spent_page' the palette list walk's scratch, left 0 (the original's D2). */
void object_methods::ending_obj_6f_obj_palette_and_anim_install_a(uint32_t &spent_palette, uint32_t &spent_page)
{
	palette_and_anim_install_a(object, object_helpers_ending_obj_6f_obj_palette_and_anim_install_a_data_ADDRESS, ending_obj_6f_obj_palette_and_anim_install_a_data, ending_obj_6f_obj_palette_and_anim_install_a_anim_table_ADDRESS, spent_palette, spent_page);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_6f_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Advances the object's animation and does the class dispatch (anim_advance_and_dispatch's code with 20
   cycles in place of 18). */
uint32_t obj_anim_advance_and_cull(uint32_t frame_slot, ram_ptr<struct object> object)
{
	uint32_t ignored = 0;

	cycles(20);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return object_methods(object).obj_class_dispatch(frame_slot);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::start_screen_obj_53_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Spawns the dizzy object (type 0x6A) of 'variant' for 'owner', step_index 'step_index'. 'new_free_sp' the free
   list's new stack pointer (the original's A0). */
void spawn_dizzy_obj_6a(uint8_t step_index, uint8_t variant, uint16_t owner, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;

	cycles(18);
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_DIZZY_OBJ_6A;
		object->variant = variant;
		object->step_index = step_index;
		object->owner = owner;
		cycles(68);
	}
	cycles(16);
	p_object = object;
}

/* Places the object at its owner (a player), offset by the owner's character (the tables
   park_on_owner_data and park_on_owner_data_2, x mirrored unless the owner faces left). 'offset_index'
   low word left with the owner's character times 4, with its bits 8-15 in the index (the original's D0). Hands
   back the owner's address (the original's A0). */
uint32_t object_methods::park_on_owner(uint32_t &offset_index)
{
	const uint16_t char_word = (uint16_t)offset_index;

	const uint32_t owner = (int16_t)object->owner;
	object->pos_x = ACTOR(owner)->pos_x;
	object->pos_y = ACTOR(owner)->pos_y;
	uint16_t character_x4 = (uint16_t)((char_word & ~0xFFu) | PLAYER(owner)->character);
	character_x4 = (uint16_t)((uint32_t)character_x4 << 2);
	uint16_t offset_x = park_on_owner_data[(int16_t)character_x4 / 2];
	const uint16_t offset_y = park_on_owner_data_2[(int16_t)character_x4 / 2];
	const uint8_t facing = ACTOR(owner)->facing;
	cycles((facing == FACING_LEFT) ? 124 : 122);
	if (facing != FACING_LEFT)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	object->pos_x += offset_x;
	object->pos_y += offset_y;
	cycles(48);
	set_low_word(offset_index, character_x4);
	return owner;
}

/* stage_objects_92_spawn's object: type 0x92, variant 1, at (x, 0x60), when one is free. Hands back whether
   none was. */
static bool stage_prop_92_spawn(ram_ptr<struct object> &object, int16_t x)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_STAGE_PROP_92;
		object->variant = 1u;
		object->pos_x = x;
		object->pos_y = 0x60;
	}
	return none_free;
}

/* Spawns the stage's two objects of type 0x92 (stage_prop_92_spawn) at x 0x50 and 0x130; on stage 8 (the stage
   owner's character CHAR_DICTATOR) only one: at 0x50 with saved_stage_index_p1 0, else at 0x130. Hands back
   the last object. */
ram_ptr<struct object> object_methods::stage_objects_92_spawn(void)
{
	const uint8_t owner_on_left = saved_stage_index_p1;
	cycles((owner_on_left == 0u) ? 22 : 20);
	if (owner_on_left == 0u)
	{
		if (stage_prop_92_spawn(object, 0x50))
		{
			cycles(16);
			return object;
		}
		const uint8_t owner = stage_owner_char;
		cycles((owner != CHAR_DICTATOR) ? 106 : 104);
		if (owner == CHAR_DICTATOR)
		{
			cycles(16);
			return object;
		}
	}
	else
	{
		const uint8_t owner = stage_owner_char;
		cycles((owner == CHAR_DICTATOR) ? 26 : 24);
		if (owner != CHAR_DICTATOR)
		{
			if (stage_prop_92_spawn(object, 0x50))
			{
				cycles(16);
				return object;
			}
			cycles(80);
		}
	}
	if (!stage_prop_92_spawn(object, 0x130))
		cycles(80);
	cycles(16);
	return object;
}

/* Draws the side's object (stage_prop_92::variant_2_draw: player 1's for spawn_param 0, else player 2's) once
   the player is or was a human. 'dispatch_word' word the class dispatch leaves, returned (the original's D1). */
uint32_t object_methods::side_joined_end(uint32_t dispatch_word)
{
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	cycles((object->spawn_param == 0u) ? 30 : 28);
	if (object->spawn_param != 0u)
	{
		player = pointer_to(0xFFFF884Eu);
		cycles(8);
	}
	const uint8_t joined = player->human_controlled | player->formerly_human;
	cycles((joined != 0u) ? 34 : 32);
	if (joined != 0u)
		return stage_prop_92(object).variant_2_draw(dispatch_word);
	cycles(16);
	return dispatch_word;
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_94_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Advances the animation and does the class dispatch (anim_advance_and_dispatch). */
uint32_t object_methods::ending_obj_95_obj_anim_advance_and_cull(uint32_t frame_slot)
{
	return anim_advance_and_dispatch(object, frame_slot);
}

/* Moves the object by its velocity (pos += vel << 8) and slows it by its acceleration. */
void object_methods::obj_motion_step(void)
{
	AT32(object->pos_x, -2) += (uint32_t)(int16_t)object->vel_x << 8;
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)object->vel_y << 8;
	object->vel_x -= object->accel_x;
	object->vel_y -= object->accel_y;
	cycles(216);
}

/* The object of type 0x9B: by its state through the table 0x06E106, set up at its owner (obj_type_9b_init,
   which hands back the owner), follows it (obj_type_9b_run), then is freed.
   'dispatch_word' low word left with the state's jump-table word (the original's D1). 'kept_pointer' pointer the
   init leaves, threaded to the run (the original's A4). */
void obj_type_9b_step(ram_ptr<struct object> object, uint32_t &dispatch_word, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	uint32_t jump_word = obj_type_9b_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case 0:
		kept_pointer = object_methods(object).obj_type_9b_init();
		break;
	case 2:
		kept_pointer = object_methods(object).obj_type_9b_run(jump_word);
		break;
	case 4:
	case 6:
		object_methods(object).obj8_free_tail();
		break;
	default:
		invalid_jump(obj_type_9b_step_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
}

/* obj_type_9b's set up: at its owner, palette 6, its timer and list by its variant, and the animation
   0x06E252. Hands back the owner. */
uint32_t object_methods::obj_type_9b_init(void)
{
	object->state += 2u;
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	object->pos_x = owner->pos_x;
	object->pos_y = owner->pos_y;
	object->palette_override = 1u;
	object->palette = 6u;
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->timer = obj_type_9b_init_data[variant_x2];
	object->list_index = obj_type_9b_init_list_index[variant_x2];
	cycles(178);
	anim::install_resolved(rom_pointer(obj_type_9b_init_anim_record_ADDRESS), object);
	return address_of(owner);
}

/* obj_type_9b's run: at its owner 5 ahead (mirrored unless it faces left), bobbing by its timer (0 to 0x1F,
   the table 0x06E1D2), in list 4 for the first 0xF frames of each 0x20 else 0; while the record its owner's word
   0x26 names has this owner in its word 0x1D4, animates and is culled, else steps on. 'dispatch_word'
   the class dispatch's jump offset word (the original's D1). Hands back the owner's address (the original's A4). */
uint32_t object_methods::obj_type_9b_run(uint32_t &dispatch_word)
{
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	object->palette = 6u;
	object->pos_x = owner->pos_x;
	uint16_t ahead = 5u;
	cycles((object->facing == FACING_LEFT) ? 78 : 76);
	if (object->facing != FACING_LEFT)
	{
		ahead = (uint16_t)(0u - ahead);
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y = owner->pos_y;
	const uint8_t timer = object->timer;
	object->timer++;
	object->timer &= 0x1Fu;
	object->list_index = 0u;
	cycles((object->timer >= 0xFu) ? 134 : 132);
	if (object->timer < 0xFu)
	{
		object->list_index = 4u;
		cycles(16);
	}
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)DATA16(object_helpers_obj_type_9b_run_data_ADDRESS + (int16_t)((int8_t)timer * 2u * 2u) + 2u) << 8;
	const uint16_t owner_word = object->owner;
	const uint32_t owner_address = (int16_t)owner_word;
	const uint16_t owned = mem_read16((int16_t)mem_read16(owner_address + 0x26u) + 0x1D4u);
	cycles((owner_word == owned) ? 138 : 136);
	if (owner_word == owned)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, dispatch_word, ignored);
		cycles(10);
		dispatch_word = obj_cull_service(dispatch_word);
		return owner_address;
	}
	object->state += 2u;
	cycles(32);
	return owner_address;
}

/* While the side's player (player 1's for spawn_param 0, else player 2's) is in its move state 0x89, animates
   and does the class dispatch. 'frame_word' frame word anim::advance leaves, returned (the original's D1). */
uint32_t object_methods::side_anim_while89(uint32_t frame_word)
{
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	cycles((object->spawn_param == 0u) ? 30 : 28);
	if (object->spawn_param != 0u)
	{
		player = pointer_to(0xFFFF884Eu);
		cycles(8);
	}
	const uint8_t move_state = player->move_state_89;
	cycles((move_state == 0u) ? 22 : 20);
	if (move_state == 0u)
	{
		cycles(16);
		return frame_word;
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(10);
	return obj_class_dispatch(frame_word);
}

/* The speed select's side object (player 1's for spawn_param 0, else player 2's): by its state through the
   table 0x06E5E8 (with the high byte of 'variant_x2' in the index): speed_select_9c's set up (entry 0) and its mode's
   animation (entry 2), then freed (entries 4 and 6). 'dispatch_word' jump-table word, returned as the state leaves
   it (the original's D1). */
uint32_t side_dispatch_pick(uint16_t variant_x2, uint32_t dispatch_word, ram_ptr<struct object> object)
{
	uint32_t player = 0xFFFF844Eu;
	cycles((object->spawn_param == 0u) ? 30 : 28);
	if (object->spawn_param != 0u)
	{
		player = 0xFFFF884Eu;
		cycles(8);
	}
	set_low_word(dispatch_word, side_dispatch_pick_table[((variant_x2 & ~0xFFu) | object->state) / 2u]);
	cycles(40);
	switch ((uint32_t)(int16_t)dispatch_word)
	{
	case 0x8u:
		return speed_select_9c(object).side_pick_init(dispatch_word, pointer_to(player));
	case 0x1Eu:
		return speed_select_9c(object).side_mode_anim(dispatch_word, pointer_to(player));
	case 0xBEu:
		object_methods(object).side_pick_free();
		return dispatch_word;
	default:
		invalid_jump(side_dispatch_pick_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Frees the object (a copy of obj8_free_tail; also speed_select_9c's). */
void object_methods::side_pick_free(void)
{
	obj8_free_tail();
}

/* The class-0x04 object loop (the projectiles): fills scroll 1's column 8, then steps each of the 8 objects
   from 0xFF97A2 that is active by its type (obj4_type_table). 'dispatch_word' column fill word, then threaded
   through the projectile steps (the original's D1). 'kept_pan' count register threaded through the projectile steps
   (the original's D2). 'kept_pointer' pointer threaded through the projectile steps (the original's A4). */
void overlay_announce_obj4(uint32_t &dispatch_word, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint16_t step_arg = 8u;

	cycles(22);
	scroll1_column_fill(step_arg, dispatch_word, kept_pan);
	ram_ptr<struct object> object = pointer_to(0xFFFF97A2u);
	uint16_t count = 7u;
	cycles(16);
	uint16_t left = 0;
	do
	{
		const uint8_t active = object->active;
		cycles((active == 0u) ? 22 : 20);
		if (active != 0u)
		{
			const uint32_t step = obj4_type_table[object->obj_type];
			step_arg = 0u;
			cycles(64);
			switch (step)
			{
			case hadouken_00_dispatch_ADDRESS:
				hadouken_00(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case yoga_fire_01_step_ADDRESS:
				yoga_fire_01(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case yoga_flame_02_step_ADDRESS:
				yoga_flame_02(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case sonic_boom_03_step_ADDRESS:
				sonic_boom_03(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case tiger_shot_04_step_ADDRESS:
				tiger_shot_04(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case ryu_hadouken_05_dispatch_ADDRESS:
				ryu_hadouken_05(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case kikoken_06_step_ADDRESS:
				kikoken_06(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case air_slasher_07_step_ADDRESS:
				air_slasher_07(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case shinku_hadouken_08_dispatch_ADDRESS:
				shinku_hadouken_08(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case dhalsim_projectile_09_dispatch_ADDRESS:
				dhalsim_projectile_09(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case gou_hadouken_0a_step_ADDRESS:
				gou_hadouken_0a(object).step(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case gou_hadouken_0b_dispatch_ADDRESS:
				gou_hadouken_0b(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			case akuma_projectile_0c_dispatch_ADDRESS:
				akuma_projectile_0c(object).dispatch(step_arg, dispatch_word, kept_pan, third, kept_pointer);
				break;
			default:
				invalid_jump(step);
			}
		}
		left = count - 1u;
		count = left;
		object = object + 1;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Steps the object's state and clears its owner's owned_object_ptr; hands back the owner. */
ram_ptr<struct player> obj_state_step_clear_owner(ram_ptr<struct object> object)
{
	object->state += 2u;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	owner->owned_object_ptr = 0u;
	cycles(60);
	return owner;
}

/* By the low byte of script_bank (byte 0x4F) while it is positive, through the table 0x075838: 0 sets the
   script (obj_script_bank_set_3a), 1 and 2 do nothing. */
void object_methods::obj_script_bank_step(void)
{
	const uint8_t bank = (uint8_t)object->script_bank;
	const uint16_t bank_index = bank;
	cycles((int8_t)bank < 0 ? 26 : 24);
	if ((int8_t)bank >= 0)
	{
		const uint16_t jump_word = obj_unk4c_dispatch_table[bank_index & 0x7FFFu];
		cycles(32);
		switch (bank)
		{
		case 0:
			obj_script_bank_set_3a();
			return;
		case 1:
		case 2:
			break;
		default:
			invalid_jump(obj_unk4c_dispatch_table_ADDRESS + (int16_t)jump_word);
		}
	}
	obj_script_bank_nop();
}

/* Sets the low byte of script_index (byte 0x4D) to 1 and the high byte of script_bank (byte 0x4E) to 0x3A,
   then nothing (obj_script_bank_nop). */
void object_methods::obj_script_bank_set_3a(void)
{
	object->script_index = (object->script_index & 0xFF00u) | 0x1u;
	object->script_bank = (object->script_bank & 0xFFu) | 0x3A00u;
	cycles(32);
	obj_script_bank_nop();
}

/* Does nothing (the empty entries of obj_script_bank_step's table). */
void obj_script_bank_nop(void)
{
	cycles(16);
}
