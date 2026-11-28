/**
 *    Name:        objects/effects/player_effect_99.cpp
 *    Description: the object of type 0x99, of a win pose (player_methods::akuma_win_pose_effect): the
 *                 winner's stand-in (variant 0), which hides its owner, runs at the loser, spawns the loser's
 *                 stand-in (variant 1) and then flies into it, knocking it down where its hit box meets it
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Frees the object's slot. */
void player_effect_99::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x06D9C8), called by the object loop: init, run and its end. 'unused' unused word (the
   original's D0). 'jump_offset' step's jump-table offset handed on (the original's D1). 'anim_facing' animation
   loader facing word (the original's D2). 'third' sound request's third word (the original's D3). 'box_value'
   vulnerability box value byte handed back (the original's D4). */
void player_effect_99::step(uint32_t unused, uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &box_value, uint32_t &anim_loader)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, player_effect_99_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return;
	case INIT:
		anim_loader = init(jump_offset, anim_facing, third, box_value);
		return;
	case RUN:
		run(jump_offset, anim_facing, third, box_value, anim_loader);
		return;
	default:
		invalid_jump(player_effect_99_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The winner's stand-in (STAND_IN) hides its owner and takes its place, in its palette (1, player 2's
   0x10), running at 0x300 towards the opponent, with animation group 0, index 0. The loser's (VICTIM), in
   list 6, hides the record its owner's word 0x39E points to (the loser), takes palette 0x10 (1 if that
   record's byte 0x381 is clear) and animation group 0x1A, index 0. Then either runs. 'group_word' animation group
   word, then the run's jump offset (the original's D1). 'third' sound request's third word (the original's D3).
   'box_value' vulnerability box value byte handed back (the original's D4). */
uint32_t player_effect_99::init(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &box_value)
{
	uint32_t anim_loader = 0;
	object->state += 2u;
	cycles((object->variant == STAND_IN) ? 38 : 36);
	if (object->variant == STAND_IN)
	{
		const uint32_t owner_address = (int16_t)object->owner;
		const ram_ptr<struct actor> owner = pointer_to(owner_address);
		const ram_ptr<struct player> owner_player = pointer_to(owner_address);
		owner->onscreen = 0u;
		object->hitfreeze_counter = 0u;
		object->list_index = 0u;
		object->hitbox_ptr = player_effect_99_init_data;
		object->palette_override = 1u;
		object->palette = 1u;
		cycles((owner_player->index == PLAYER_1) ? 170 : 168);
		if (owner_player->index != PLAYER_1)
		{
			object->palette = 0x10u;
			cycles(16);
		}
		object->pos_x = owner->pos_x;
		object->pos_y = owner->pos_y;
		const ram_ptr<struct player> opponent = pointer_to((int16_t)owner_player->opponent);
		object->vel_x = 0x300u;
		object->vel_y = 0u;
		object->facing = FACING_RIGHT;
		cycles(((uint16_t)object->pos_x < (uint16_t)opponent->pos_x) ? 134 : 132);
		if ((uint16_t)opponent->pos_x <= (uint16_t)object->pos_x)
		{
			object->facing = FACING_LEFT;
			object->vel_x = 0u - object->vel_x;
			cycles(32);
		}
		group_word &= ~0xFFFFu;
		cycles(42);
		set_animation_a(0u, 0x10u, address_of(object), group_word, loader_facing, anim_loader);
		run(group_word, loader_facing, third, box_value, anim_loader);
		return anim_loader;
	}
	uint32_t loser = (int16_t)mem_read16((int16_t)object->owner + 0x26u);
	object->hitfreeze_counter = 0u;
	object->hitbox_ptr = player_effect_99_init_data;
	object->list_index = 6u;
	loser = (int16_t)mem_read16(loser + 0x39Eu);
	mem_write8(loser + 1u, 0u);
	object->palette_override = 1u;
	object->palette = 0x10u;
	cycles((mem_read8(loser + 0x381u) != 0u) ? 194 : 192);
	if (mem_read8(loser + 0x381u) == 0u)
	{
		object->palette = 1u;
		cycles(16);
	}
	set_low_word(group_word, 0x1Au);
	cycles(42);
	set_animation_a(0u, 0x10u, address_of(object), group_word, loader_facing, anim_loader);
	cycles(10);
	run(group_word, loader_facing, third, box_value, anim_loader);
	return anim_loader;
}

/* Runs its variant (stand_in or victim) and hands itself to the cull service. 'jump_offset' step's jump-table
   offset, then the cull's word handed back (the original's D1). 'third' sound request's third word (the original's
   D3). 'box_value' vulnerability box value byte handed back (the original's D4). */
void player_effect_99::run(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &box_value, uint32_t &anim_loader)
{
	const uint8_t variant = object->variant;
	uint32_t offset = jump_offset;
	set_low_word(offset, player_effect_99_step_state_2_table[variant]);

	cycles(56);
	switch (variant)
	{
	case STAND_IN:
		stand_in(offset, anim_facing, third, box_value, anim_loader);
		break;
	case VICTIM:
		victim(offset, anim_facing, anim_loader);
		break;
	default:
		invalid_jump(player_effect_99_step_state_2_table_ADDRESS + (int16_t)offset);
	}
	cycles(10);
	jump_offset = obj_cull_service(offset);
}

/* The winner's stand-in: charges, holds, makes its impact, and stays (DONE). 'jump_offset' step's jump-table offset
   handed on (the original's D1). 'anim_facing' animation loader facing word (the original's D2). 'third' sound
   request's third word (the original's D3). 'box_value' vulnerability box value byte handed back (the original's
   D4). 'spawn_slot' slot pointer of the object spawned last (the original's A4). */
void player_effect_99::stand_in(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &box_value, uint32_t &spawn_slot)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_99_step_state_2_variant_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case CHARGE:
		charge(jump_offset, anim_facing, spawn_slot);
		return;
	case HOLD:
		hold();
		return;
	case IMPACT:
		impact(jump_offset, anim_facing, third, box_value, spawn_slot);
		return;
	case DONE:
		idle();
		return;
	default:
		invalid_jump(player_effect_99_step_state_2_variant_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Runs on (and animates) until it is within 0x10 of the loser (the record its owner's word 0x39E points
   to); there it holds (HOLD, for 0x3C frames), facing the middle of the screen, sets scene_cue 4, spawns the
   loser's stand-in (variant 1, its owner this object, as this object's owner_low) 0x1E behind it, facing
   it, and takes animation group 0x42, index 2. 'frame_slot' frame slot word, then the animation group handed back
   (the original's D1). 'anim_facing' loader facing word whose low byte is handed back (the original's D2).
   'p_spawned' the object spawned, then the animation loader set_animation_a leaves (the original's A4). */
void player_effect_99::charge(uint32_t &frame_slot, uint32_t &anim_facing, ram_ref<struct object> p_spawned)
{
	uint32_t slot = frame_slot;
	uint32_t facing_word = anim_facing;
	ram_ptr<struct object> spawned = p_spawned;
	uint32_t ignored = 0;

	cycles(18);
	apply_velocity(object);
	const uint16_t distance = (uint16_t)(object->pos_x
		- mem_read16((int16_t)mem_read16((int16_t)object->owner + 0x39Eu) + 6u) + 0x10u);
	cycles((distance > 0x20u) ? 74 : 72);
	if (distance > 0x20u)
	{
		cycles(10);
		anim::advance(object, slot, ignored);
	}
	else
	{
		object->substate += 2u;
		object->facing = FACING_RIGHT;
		const uint16_t middle = (uint16_t)(screen_x + 0xC0u);
		cycles(((uint16_t)object->pos_x <= middle) ? 74 : 72);
		if (middle < (uint16_t)object->pos_x)
		{
			object->facing = FACING_LEFT;
			cycles(16);
		}
		scene_cue = 4u;
		object->timer = 0x3Cu;
		cycles(50);
		bool none_free = false;
		obj8_alloc(ignored, spawned.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			spawned->active = 1u;
			spawned->obj_type = OBJ_PLAYER_EFFECT_99;
			spawned->variant = VICTIM;
			spawned->owner = address_of(object);
			object->owner_low = address_of(spawned);
			spawned->pos_x = object->pos_x;
			spawned->pos_y = object->pos_y;
			uint16_t behind = 0x1Eu;
			spawned->facing = object->facing;
			const uint8_t facing = spawned->facing ^ 1u;
			spawned->facing = facing;
			cycles((facing == FACING_LEFT) ? 170 : 168);
			if (facing != FACING_LEFT)
			{
				behind = (uint16_t)-behind;
				cycles(4);
			}
			spawned->pos_x += behind;
			cycles(16);
		}
		slot = 0x42u;
		cycles(30);
		set_animation_a(2u, 0x10u, address_of(object), slot, facing_word, spawned.address);
	}
	set_low_word(frame_slot, slot);
	set_low_byte(anim_facing, facing_word);
	p_spawned = spawned;
}

/* Holds: in region 0, until the script task has ended (its timer cleared); elsewhere, for its timer. Then
   makes its impact (IMPACT). */
void player_effect_99::hold(void)
{
	cycles((region == 0u) ? 22 : 20);
	if (region == 0u)
	{
		cycles((script_task_running != 0u) ? 22 : 20);
		if (script_task_running == 0u)
		{
			object->timer = 0u;
			object->substate += 2u;
			cycles(32);
		}
		cycles(16);
		return;
	}
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	cycles(32);
}

/* The impact, frozen while its hitfreeze lasts: runs its step (launch, rise, move, fall, land, pose,
   stop), then, where its hit box meets one of the loser's stand-in's (its owner_low) that is new, hits it:
   marks it hit (its byte 0x24, which victim reads), freezes both for 0xF frames, leaves a hit effect (type
   0x20, variant 2) at the impact's middle, and plays sound 0x4B (0x10B if its owner's byte 0x381 is set)
   on the stand-in's side. 'jump_offset' jump offset word, cleared for the sound restore (the original's D1).
   'anim_facing' loader facing word, kept around the sound request (the original's D2). 'third' sound request's
   third word, kept around the request (the original's D3). 'box_value' vulnerability box value byte handed back
   (the original's D4). 'p_object' the hit effect, or as the step left it (the original's A4). */
void player_effect_99::impact(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &box_value, ram_ref<struct object> p_object)
{
	uint32_t work = jump_offset;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
	if (object->hitfreeze_counter != 0u)
	{
		object->hitfreeze_counter--;
		cycles(32);
		jump_offset = work;
		return;
	}
	const uint8_t step = object->step;
	set_low_word(work, player_effect_99_step_state_2_variant_0_sub_4_table[step / 2u]);
	cycles(48);
	switch (step)
	{
	case LAUNCH:
		launch(work, anim_facing, third, p_object.address);
		break;
	case RISE:
		work = rise(work);
		break;
	case MOVE:
		work = move(work);
		break;
	case FALL:
		work = fall(work);
		break;
	case LAND:
		work = land(work);
		break;
	case POSE:
		pose(work, anim_facing, p_object.address);
		break;
	case STOP:
		idle();
		break;
	default:
		invalid_jump(player_effect_99_step_state_2_variant_0_sub_4_table_ADDRESS + (int16_t)work);
	}

	cycles(10);
	const uint32_t victim_address = (int16_t)object->owner_low;
	rom_ptr<struct hitbox> hitbox;
	bool zero = false;
	cycles(32);
	get_box(address_of(object), work, hitbox.address, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		mem_write8(victim_address + 0x4Au, 0u);
		cycles(32);
		jump_offset = work;
		return;
	}
	set_low_byte(box_value, hitbox->hval2);
	cycles((int8_t)hitbox->hval2 >= 0 ? 22 : 20);
	if ((int8_t)hitbox->hval2 < 0)
	{
		set_low_byte(box_value, (uint8_t)hitbox->hval);
		cycles(12);
	}
	cycles((uint8_t)box_value == mem_read8(victim_address + 0x4Au) ? 22 : 24);
	if ((uint8_t)box_value == mem_read8(victim_address + 0x4Au))
	{
		cycles(16);
		jump_offset = work;
		return;
	}
	cycles(20);
	player_methods(pointer_to(victim_address)).pick_vulnerability_box(hitbox, object, work, anim_facing, third, box_value,
		p_object.address, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(16);
		jump_offset = work;
		return;
	}
	mem_write8(victim_address + 0x4Au, hitbox->hval2);
	cycles((int8_t)hitbox->hval2 >= 0 ? 30 : 28);
	if ((int8_t)hitbox->hval2 < 0)
	{
		mem_write8(victim_address + 0x4Au, hitbox->hval);
		cycles(20);
	}
	mem_write8(victim_address + 0x24u, 1u);
	object->hitfreeze_counter = 0xFu;
	mem_write8(victim_address + 0x47u, 0xFu);
	cycles(66);
	obj8_alloc(ignored, p_object.address, zero);
	cycles(zero ? 10 : 12);
	if (!zero)
	{
		cycles(20);
		impact_midpoint();
		p_object->active = 1u;
		p_object->obj_type = OBJ_HIT_EFFECT_20;
		p_object->spawn_param = 1u;
		p_object->pos_x = impact_x;
		p_object->pos_y = impact_y;
		p_object->owner = address_of(object);
		p_object->facing = object->facing;
		p_object->variant = 2u;
		cycles(136);
	}

	cycles(18);
	sound_req_save(work, anim_facing, third, 0u, address_of(p_object));
	uint16_t sound_id = 0x4Bu;
	cycles((mem_read8((int16_t)object->owner + 0x381u) == 0u) ? 42 : 40);
	if (mem_read8((int16_t)object->owner + 0x381u) != 0u)
	{
		sound_id = 0x10Bu;
		cycles(8);
	}
	uint32_t sound_pan = 0x41020u;
	cycles((mem_read8(victim_address + 0x12u) == 0u) ? 34 : 32);
	if (mem_read8(victim_address + 0x12u) != 0u)
	{
		sound_pan = 0x31020u;
		cycles(12);
	}
	set_low_word(third, 0x1E0u);
	cycles(26);
	sound_req_post(sound_id, sound_pan, third, address_of(p_object));
	cycles(10);
	jump_offset = 0u;    /* (the original's D1 as the restore takes it) */
	sound_request_restore(jump_offset, anim_facing, third, ignored_2, p_object.address);
}

/* Plays sound 0x97 (0x16D if the byte obj_work_81 of the record 0x300 on is set) on its side, sets off
   (speeds 0x800 on and 0x900 up, slowing by 0x80 and 0x60) with animation group 0x4E, index 2, and moves on
   (RISE). 'anim_group' the animation group set_animation_a is handed (0x4E) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
void player_effect_99::launch(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	uint32_t ignored = 0, ignored_2 = 0;

	object->step += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, sound_third, 0u, anim_loader);
	uint16_t sound_id = 0x97u;
	cycles((OBJECT(address_of(object) + 0x300u)->obj_work_81 == 0u) ? 34 : 32);
	if (OBJECT(address_of(object) + 0x300u)->obj_work_81 != 0u)
	{
		sound_id = 0x16Du;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((object->facing == FACING_LEFT) ? 34 : 32);
	if (object->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	uint32_t third = 0x1800054u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	uint32_t group = 0;
	cycles(18);
	sound_request_restore(group, loader_facing, third, ignored, ignored_2);
	object->vel_x = 0x800u;
	object->vel_y = 0x900u;
	object->accel_x = 0x80u;
	object->accel_y = 0x60u;
	set_low_word(group, 0x4Eu);
	cycles(98);
	anim_group = group;
	set_animation_a(2u, 0x10u, address_of(object), anim_group, loader_facing, anim_loader);
	sound_third = third;
}

/* Animates; when its animation's frame byte is clear, moves on (MOVE). 'frame_slot' frame slot word handed to the
   advance (the original's D1). */
uint32_t player_effect_99::rise(uint32_t frame_slot)
{
	cycles(((uint8_t)object->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame == 0u)
	{
		object->step += 2u;
		cycles(16);
	}
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* Moves by its speeds (as facing right, its speeds turned for the move when it faces left) until its x
   speed turns negative; then stops its x and falls (FALL). Animates. 'frame_slot' frame slot word handed to the
   advance (the original's D1). */
uint32_t player_effect_99::move(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles((int16_t)object->vel_x < 0 ? 22 : 20);
	if ((int16_t)object->vel_x < 0)
	{
		object->vel_x = 0u;
		object->accel_x = 0u;
		object->step += 2u;
		cycles(58);
		anim::advance(object, frame_slot, ignored);
		return frame_slot;
	}
	cycles((object->facing == FACING_LEFT) ? 22 : 20);
	if (object->facing == FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(50);
		obj_motion_step();
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		obj_motion_step();
		cycles(10);
	}
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* Moves by its speeds; falling (its y speed negative), sets scene_cue 3 and lands (LAND) at the floor.
   Animates while its animation's frame byte is clear, and always on landing. 'frame_slot' frame slot word handed to
   the floor clamp and advance (the original's D1). */
uint32_t player_effect_99::fall(uint32_t frame_slot)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const auto animate_while_frame_clear = [&] {
		cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)object->anim_frame == 0u)
		{
			cycles(10);
			anim::advance(object, frame_slot, ignored_2);
			return;
		}
		cycles(16);
	};

	cycles(18);
	obj_motion_step();
	cycles((int16_t)object->vel_y >= 0 ? 22 : 20);
	if ((int16_t)object->vel_y >= 0)
	{
		animate_while_frame_clear();
		return frame_slot;
	}
	scene_cue = 3u;
	bool zero = false;
	cycles(34);
	floor_clamp(object, ignored, frame_slot, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		object->step += 2u;
		cycles(26);
		anim::advance(object, frame_slot, ignored_2);
		return frame_slot;
	}
	animate_while_frame_clear();
	return frame_slot;
}

/* Animates until its animation ends, then moves on (POSE). 'frame_slot' frame slot word handed to the advance (the
   original's D1). */
uint32_t player_effect_99::land(uint32_t frame_slot)
{
	cycles((int8_t)(uint8_t)(object->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)(object->anim_frame >> 8u) >= 0)
	{
		uint32_t ignored = 0;
		cycles(10);
		anim::advance(object, frame_slot, ignored);
		return frame_slot;
	}
	object->step += 2u;
	object->sub_step = 0u;
	cycles(48);
	return frame_slot;
}

/* Sets scene_cue 3, takes animation group 0, index 2, and stops (STOP). 'anim_group' the animation group set_animation_a
   leaves, low word handed back (the original's D1). 'loader_facing' the facing set_animation_a's loader leaves, low
   byte handed back (the original's D2). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void player_effect_99::pose(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t facing = loader_facing;
	uint32_t group = 0u;

	object->step += 2u;
	scene_cue = 3u;
	cycles(62);
	set_animation_a(2u, 0x10u, address_of(object), group, facing, anim_loader);
	set_low_word(anim_group, group);
	set_low_byte(loader_facing, facing);
}

/* Does nothing (the original's three empty entries: DONE, STOP and the loser's STAND). */
void player_effect_99::idle(void)
{
	cycles(16);
}

/* The loser's stand-in: stands, and when the winner's has hit it (its byte unk24 set) is hit (HIT) and
   knocked down (KNOCKED), back to standing when it lands. 'jump_offset' word whose low half takes the step's
   jump-table offset (the original's D1). */
void player_effect_99::victim(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &anim_loader)
{
	const uint8_t substate = object->substate;
	uint32_t offset = player_effect_99_step_state_2_variant_2_table[substate / 2u];

	cycles(48);
	switch (substate)
	{
	case STAND:
		idle();
		break;
	case HIT:
		victim_hit(offset, anim_facing, anim_loader);
		break;
	case KNOCKED:
		offset = victim_knocked(offset);
		break;
	default:
		invalid_jump(player_effect_99_step_state_2_variant_2_table_ADDRESS + (int16_t)offset);
	}
	cycles((object->unk24 == 0u) ? 22 : 20);
	if (object->unk24 != 0u)
	{
		object->unk24 = 0u;
		object->substate = HIT;
		cycles(32);
	}
	cycles(16);
	set_low_word(jump_offset, offset);
}

/* Takes animation group 0x32, index 4, and is knocked back (speeds 0x200 back and 0x600 up, falling by 0x48),
   moving on (KNOCKED). 'anim_group' the animation's group, handed back (the original's D1). 'anim_facing' the facing
   byte the animation's prologue leaves (the original's D2). 'anim_loader' the animation loader table's address (the
   original's A4). */
void player_effect_99::victim_hit(uint32_t &anim_group, uint32_t &anim_facing, uint32_t &anim_loader)
{
	anim_group = 0x32u;

	object->substate += 2u;
	cycles(58);
	set_animation_a(4u, 0x10u, address_of(object), anim_group, anim_facing, anim_loader);
	object->vel_x = 0x200u;
	object->vel_y = 0x600u;
	object->accel_x = 0u;
	object->accel_y = 0x48u;
	cycles((object->facing == FACING_LEFT) ? 86 : 84);
	if (object->facing != FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* Frozen while its hitfreeze lasts; else moves by its speeds and, falling, stands again (STAND) at the
   floor. Animates. 'frame_slot' frame slot word handed to the floor clamp and advance (the original's D1). */
uint32_t player_effect_99::victim_knocked(uint32_t frame_slot)
{
	cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
	if (object->hitfreeze_counter != 0u)
	{
		object->hitfreeze_counter--;
		cycles(32);
		return frame_slot;
	}
	uint32_t ignored = 0, ignored_2 = 0;
	cycles(18);
	apply_friction(object);
	cycles((int16_t)object->vel_y >= 0 ? 22 : 20);
	if ((int16_t)object->vel_y < 0)
	{
		bool zero = false;
		cycles(18);
		floor_clamp(object, ignored, frame_slot, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			object->substate = STAND;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(object, frame_slot, ignored_2);
	return frame_slot;
}
