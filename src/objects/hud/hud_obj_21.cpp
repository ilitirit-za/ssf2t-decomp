/**
 *    Name:        objects/hud/hud_obj_21.cpp
 *    Description: the object of type 0x21 (the class-0x08 type 0x33's code): the debug HUD's spawns, and the
 *                 finish's flash: on a KO of the special class, the back layer's flashing palette for 0x2D
 *                 frames, then the stage's palette again
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Spawns a CPU debug panel (type 0x4C) for each side the computer plays, until none is free. Hands back
   the last object obj8_alloc gave (the object is the method's, which obj8_alloc moves). */
ram_ptr<struct object> hud_obj_21::cpu_side_spawn(void)
{
	/* (spawns a panel for 'player'; whether one was free) */
	const auto panel_spawn = [&](ram_ptr<struct player> player) -> bool {
		uint32_t ignored = 0, ignored_2 = 0;
		bool none_free = false;

		cycles(18);
		ignored = obj8_alloc(ignored_2, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_HUD_PART_4C;
			object->variant = player->index;
			object->owner = address_of(player);
			cycles(64);
		}
		return !none_free;
	};

	const uint8_t p1_human = players[0]->human_controlled;
	cycles((p1_human != 0u) ? 34 : 32);
	if (p1_human == 0u && !panel_spawn(pointer_to(PLAYER_ADDRESS(0))))
	{
		cycles(16);
		return object;
	}
	const uint8_t p2_human = players[1]->human_controlled;
	cycles((p2_human != 0u) ? 34 : 32);
	if (p2_human == 0u)
		panel_spawn(pointer_to(PLAYER_ADDRESS(1)));
	cycles(16);
	return object;
}

/* Its start (state 0 of the type's table): moves on, clears the debug flags and the halt, places its
   animation at (0xC0, 0xCE) and runs its substate (obj8_type33_sub_state). 'sound_id' sound id kept around the
   substate's sound request (the original's D1). 'sound_pan' sound pan kept around the substate's sound request (the
   original's D2). 'third' sound third word kept around the substate's sound request (the original's D3).
   'kept_pointer' pointer kept around the substate's sound request (the original's A4). */
void hud_obj_21::obj8_type33_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	debug_obj33_done = 0u;
	my.menu_step = 0u;
	objects_halted = 0u;
	object->plane_sel = 0xFFu;
	object->list_index = 2u;
	object->tile_bank = 0xE000u;
	object->pos_x = 0xC0;
	object->pos_y = 0xCE;
	cycles(170);
	anim::install_resolved(rom_pointer(hud_obj_21_obj8_type33_start_anim_record_ADDRESS), object);
	obj8_type33_sub_state(object, sound_id, sound_pan, third, kept_pointer);
}

/* Its finish's step (its menu_step, through the table at 0x05462E): the wait for the finish, the flash,
   the palette's load, then nothing. 'sound_id' the step's jump table word, then the sound id kept around the request
   (the original's D1). 'kept_pointer' pointer kept around the sound request (the original's A4). */
void hud_obj_21::sub_step(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t step = my.menu_step;

	sound_id = (sound_id & ~0xFFFFu) | hud_obj_21_sub_step_table[step / 2u];
	cycles(44);
	switch (step)
	{
	case WAIT:
		finish_wait(sound_id, sound_pan, third, kept_pointer);
		return;
	case FLASH:
		layers_restore();
		return;
	case PALETTE:
		palette_load();
		return;
	case DONE:
		nop();
		return;
	default:
		invalid_jump(hud_obj_21_sub_step_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Once a round is won (round_winner set, not negative) by a KO of the class with bit 6 (either player's
   ko_by_class_bit6), moves on to FLASH for 0x2D frames: holds the camera and the effects, saves the video
   layer mode, the back layer's place, the layer control, the priorities and the put bank and sets its own
   (the back layer at (0, 0x600), both players' tiles from bank 0xE000), and requests sound 0xCB (the
   registers kept around it). 'kept_pointer' pointer kept around the sound request (the original's A4). */
void hud_obj_21::finish_wait(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t winner = round_winner;
	const bool negative = winner >> 7;

	cycles((winner == 0u) ? 22 : 24);
	if (winner != 0u)
	{
		cycles(negative ? 10 : 12);
		if (!negative)
		{
			const uint8_t p1_ko_bit6 = players[0]->ko_by_class_bit6;
			cycles((p1_ko_bit6 != 0u) ? 22 : 20);
			if (p1_ko_bit6 == 0u)
			{
				const uint8_t p2_ko_bit6 = players[1]->ko_by_class_bit6;
				cycles((p2_ko_bit6 == 0u) ? 22 : 24);
				if (p2_ko_bit6 == 0u)
				{
					cycles(16);
					return;
				}
			}
			my.menu_step += 2u;
			takeover_camera_hold = 1u;
			takeover_effects_hold = 1u;
			my.blink_timer = 0x2Du;
			my.saved_layer_mode = video_layer_mode;
			video_layer_mode = 0u;
			my.counter = 0u;
			saved33_layer_b_plane_x = layer3_cam_x;
			saved33_layer_b_plane_y = layer3_cam_y;
			saved33_layer_ctrl = cps_layer_ctrl;
			saved33_obj_pri = obj_pri;
			saved33_put_bank = put_bank;
			layer3_cam_x = 0u;
			layer3_cam_y = 0x600u;
			cps_layer_ctrl = 0xE4Eu;
			obj_pri = 0x6540u;
			put_bank = 0x4000u;
			players[0]->tile_bank = 0xE000u;
			players[1]->tile_bank = 0xE000u;
			cycles(346);
			sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
			cycles(54);
			sound_req_post(0xCBu, 0x71020u, 0x100u, kept_pointer);
			cycles(10);
			uint32_t ignored = 0;
			sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
			return;
		}
	}
	cycles(16);
}

/* The flash: at the end of its count, moves on to PALETTE and puts back what finish_wait saved (the
   players' tile banks 0, the holds off). Every frame, steps through the 0xF palette rows from 0x2F7000 and
   loads the row into 0x900C00. */
void hud_obj_21::layers_restore(void)
{
	const uint8_t blink_timer = my.blink_timer;
	my.blink_timer = blink_timer - 1u;
	cycles((blink_timer != 1u) ? 26 : 24);
	if (blink_timer == 1u)
	{
		my.menu_step += 2u;
		layer3_cam_x = saved33_layer_b_plane_x;
		layer3_cam_y = saved33_layer_b_plane_y;
		cps_layer_ctrl = saved33_layer_ctrl;
		obj_pri = saved33_obj_pri;
		put_bank = saved33_put_bank;
		players[0]->tile_bank = 0u;
		players[1]->tile_bank = 0u;
		takeover_camera_hold = 0u;
		takeover_effects_hold = 0u;
		video_layer_mode = my.saved_layer_mode;
		cycles(200);
	}
	my.counter++;
	cycles((int8_t)my.counter <= 0xE ? 42 : 40);
	if ((int8_t)my.counter > 0xE)
	{
		my.counter = 0u;
		cycles(16);
	}
	cycles(66);
	palette_row_merge_900c00(0x2F7000u + (uint16_t)((uint32_t)my.counter << 5));
}

/* Moves on to DONE and loads the stage's palette row (0x2F0400 by the stage) into 0x900C00. */
void hud_obj_21::palette_load(void)
{
	my.menu_step += 2u;
	const uint32_t row = 0x2F0400u + (int16_t)(((uint32_t)stage_number << 5) << 5);
	cycles(94);
	if (stage_pack_is(stage_number))
	{
		stage_pack_stage_row_restore();    /* (the stage made outside the ROM: its own row) */
		return;
	}
	palette_row_merge_900c00(row);
}

/* Does nothing. */
void hud_obj_21::nop(void)
{
	cycles(16);
}

/* Spawns the thirteen debug numbers (type 0x58, variants 0 to 0xC; the odd ones player 1's, the even ones
   player 2's), until none is free. D1 the next variant, p_count the loop's count, p_object the last object
   obj8_alloc gave. 'next_variant' the next variant (the original's D1). */
uint32_t hud_obj_21::objects_spawn(uint32_t &p_count, ram_ref<struct object> p_object)
{
	uint32_t next_variant = 0;
	ram_ptr<struct object> object = p_object;
	uint32_t variant = 0u;
	uint16_t count = 0xCu;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(12);
	do
	{
		bool none_free = false;

		cycles(18);
		ignored = obj8_alloc(ignored_2, object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (none_free)
			break;
		object->active = 1u;
		object->obj_type = OBJ_HUD_PART_58;
		object->variant = variant;
		uint16_t owner = 0x844Eu;    /* (player 1) */
		cycles((variant & 1u) != 0u ? 72 : 70);
		if ((variant & 1u) == 0u)
		{
			owner = 0x884Eu;    /* (player 2) */
			cycles(8);
		}
		object->owner = owner;
		variant = (uint16_t)(variant + 1u);
		count--;
		cycles((count != 0xFFFFu) ? 26 : 30);
	} while (count != 0xFFFFu);
	cycles(16);
	next_variant = variant;
	set_low_word(p_count, count);
	p_object = object;
	return next_variant;
}
