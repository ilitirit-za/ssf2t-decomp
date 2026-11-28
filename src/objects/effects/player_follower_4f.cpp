/**
 *    Name:        objects/effects/player_follower_4f.cpp
 *    Description: the object of type 0x4F: E. Honda's follower (spawned with him, players/hits.cpp), which
 *                 keeps to his place and facing and, while his animation frame says so, shows an animation
 *                 of its own and leaves an object 0x4D every 16 frames
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Spawns an object of type 0x4D at the record at 'source' (a player, or the follower): its position, facing and
   byte 0xB5 (the new object's direction), its variant 2 if the record's byte 0x22 is clear, 0 otherwise.
   Hands back the new object in p_object. 'source' the record the object is spawned at (a player, or the follower)
   (the original's A6). 'unused' unused pointer word (the original's A4). */
void player_follower_4f::spawn_object_4d(uint32_t source, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> spawned = p_object;
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	ignored = obj8_alloc(new_free_sp, spawned.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		spawned->active = 1u;
		spawned->obj_type = OBJ_PROJECTILE_OBJ_4D;
		spawned->pos_x = mem_read16(source + 6u);
		spawned->pos_y = mem_read16(source + 0xAu);
		spawned->facing = mem_read8(source + 0x12u);
		spawned->projectile_obj_4d.direction = mem_read8(source + 0xB5u);
		spawned->variant = 0u;
		cycles((mem_read8(source + 0x22u) != 0u) ? 150 : 148);
		if (mem_read8(source + 0x22u) == 0u)
		{
			spawned->variant += 2u;
			cycles(16);
		}
	}
	cycles(16);
	p_object = spawned;
}

/* The state handler (0x0553FC), called by the object loop: start, then follow. A4 its owner, as the
   original leaves A4 (or the object 0x4D it spawned). 'unused' unused word (the original's D0). 'frame_word' word
   whose low half takes the owner's frame word, handed back (the original's D1). 'owner_actor' owner actor pointer
   handed back (the original's A4). */
void player_follower_4f::step(uint32_t unused, uint32_t &frame_word, uint32_t &owner_actor)
{
	const uint16_t state = object->state;

	cycles(26);
	switch (state)
	{
	case START:
		start(frame_word, owner_actor);
		break;
	case FOLLOW:
		cycles(10);
		follow(frame_word, owner_actor);
		break;
	default:
		invalid_jump(0x55404u + state);
	}
}

/* Moves on to FOLLOW with its spawn count at 0x10; drawn in list 2 if spawned with a parameter, else in
   its owner's palette (1, player 2's 0x10) and list (8, player 2's 0xA). Then follows. 'frame_word' word whose low
   half takes the owner's frame word, handed back (the original's D1). 'owner_actor' owner actor pointer handed back
   (the original's A4). */
void player_follower_4f::start(uint32_t &frame_word, uint32_t &owner_actor)
{
	cycles(10);
	object->state += 4u;
	my.follow_timer = 0x10u;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	cycles((object->spawn_param == 0u) ? 66 : 64);
	if (object->spawn_param != 0u)
	{
		object->list_index = 2u;
		cycles(26);
	}
	else
	{
		object->palette_override = 1u;
		object->palette = 1u;
		object->list_index = 8u;
		cycles((owner->index == PLAYER_1) ? 70 : 68);
		if (owner->index != PLAYER_1)
		{
			object->palette = 0x10u;
			object->list_index = 0xAu;
			cycles(32);
		}
	}
	follow(frame_word, owner_actor);
}

/* While its owner is active: takes its place, facing and a byte of its record (at 0x77, as its direction),
   picks its substate by the owner's animation frame (frame_check) and runs it. Hands back the owner in
   p_actor (or the object 0x4D it spawned). 'frame_word' word whose low half takes the owner's frame word, handed
   back (the original's D1). */
void player_follower_4f::follow(uint32_t &frame_word, ram_ref<struct actor> p_actor)
{
	uint32_t frame = frame_word;
	ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);

	cycles((owner->active != 0u) ? 34 : 32);
	if (owner->active != 0u)
	{
		object->pos_x = owner->pos_x;
		object->pos_y = owner->pos_y;
		object->facing = owner->facing;
		my.tile_bank_copy = (uint8_t)ACTOR(address_of(owner) + 0x64u)->tile_bank;
		cycles(98);
		frame = frame_check(frame, owner);
		const uint16_t substate = object->substate;
		cycles(26);
		switch (substate)
		{
		case HIDDEN:
			cycles(10);
			cycles(16);
			break;
		case STILL:
			frame = still(frame);
			break;
		case ANIM_0:
			animation(0u, 0x554A8u, frame, owner.address);
			break;
		case ANIM_1:
			animation(1u, 0x554E2u, frame, owner.address);
			break;
		default:
			invalid_jump(0x5547Cu + substate);
		}
	}
	else
		cycles(16);
	set_low_word(frame_word, frame);
	p_actor = owner;
}

/* Shows the first frame of animation 0 (0x05558C), installing it again each frame, and hands itself to the
   cull service. 'cull_word' word handed to the cull service (the original's D1). */
uint32_t player_follower_4f::still(uint32_t cull_word)
{
	cycles(10);
	cycles(30);
	anim::install(0u, rom_pointer(player_follower_4f_anim_table_ADDRESS), object);
	cycles(10);
	return obj_cull_service(cull_word);
}

/* Shows animation anim (0 or 1 of 0x05558C), starting it again when the substate changed: installs it
   (step INSTALL), then animates (step ANIMATE). The original has this twice, for animation 0 and for
   animation 1; jump_table is the address of each one's jump table on the step. 'dispatch_word' the frame word the
   animation advance leaves, then the cull service's result (the original's D1). 'gate_object' the object whose count
   step gates the animation, the held one handed back (the original's A4). */
void player_follower_4f::animation(uint32_t anim, uint32_t jump_table, uint32_t &dispatch_word, uint32_t &gate_object)
{
	cycles(10);
	cycles(18);
	state_change_substate_reset();
	const uint16_t step = object->step;
	cycles(26);
	switch (step)
	{
	case INSTALL:
		cycles(10);
		object->step += 4u;
		cycles(46);
		anim::install(anim, rom_pointer(player_follower_4f_anim_table_ADDRESS), object);
		animate(dispatch_word, gate_object);
		break;
	case ANIMATE:
		cycles(10);
		animate(dispatch_word, gate_object);
		break;
	default:
		invalid_jump(jump_table + step);
	}
}

/* Notes the substate, counts down to the next object 0x4D (count_step), advances the animation unless byte
   0x47 of the record in A4 is set, and hands itself to the cull service. A quirk of the original: when
   count_step spawned an object 0x4D, A4 is that object, and its byte 0x47 is the one tested, not the
   owner's. The original has this four times: twice after an install and twice alone. 'dispatch_word' the draw
   dispatch's jump table word in its low word (the original's D1). 'gate_object' the record whose byte 0x47 gates the
   animation, then the one count_step held (the original's A4). */
void player_follower_4f::animate(uint32_t &dispatch_word, uint32_t &gate_object)
{

	my.seen_substate = object->substate;
	cycles(38);
	const uint32_t held = count_step(pointer_to(gate_object), object);
	cycles((mem_read8(held + 0x47u) != 0u) ? 22 : 20);
	if (mem_read8(held + 0x47u) == 0u)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, dispatch_word, ignored);
	}
	cycles(10);
	dispatch_word = obj_cull_service(dispatch_word);
	gate_object = held;
}

/* Picks the substate by the owner's animation frame: HIDDEN unless the frame's flags (bits 12-14) are all
   set; STILL if its direction byte is clear; else ANIM_0 or ANIM_1 by whether the direction's sign agrees
   with its facing (facing right: ANIM_1 if negative; facing left: ANIM_1 if not). Hands back D1 with the
   masked frame word. 'frame_word' word whose low half takes the owner's frame word, handed back (the original's D1). */
uint32_t player_follower_4f::frame_check(uint32_t frame_word, ram_ptr<struct actor> owner)
{
	frame_word = (frame_word & ~0xFFFFu) | ANIM_RECORD(owner->anim_ptr)->frame;
	frame_word = frame_word & ~0x8FFFu;
	cycles((uint16_t)frame_word != 0x7000u ? 54 : 52);
	if ((uint16_t)frame_word != 0x7000u)
	{
		object->substate = HIDDEN;
		cycles(32);
		return frame_word;
	}
	cycles((my.tile_bank_copy != 0u) ? 22 : 20);
	if (my.tile_bank_copy == 0u)
	{
		object->substate = STILL;
		cycles(32);
		return frame_word;
	}
	cycles((object->facing != FACING_LEFT) ? 22 : 24);
	if (object->facing != FACING_LEFT)
	{
		object->substate = ANIM_0;
		cycles((int8_t)my.tile_bank_copy >= 0 ? 38 : 36);
		if ((int8_t)my.tile_bank_copy < 0)
		{
			object->substate = ANIM_1;
			cycles(16);
		}
		cycles(16);
		return frame_word;
	}
	object->substate = ANIM_0;
	cycles((int8_t)my.tile_bank_copy < 0 ? 38 : 36);
	if ((int8_t)my.tile_bank_copy >= 0)
	{
		object->substate = ANIM_1;
		cycles(16);
	}
	cycles(16);
	return frame_word;
}

/* Starts the animation's steps again (step INSTALL) when the substate changed since the last frame. */
void player_follower_4f::state_change_substate_reset(void)
{
	cycles((object->substate == my.seen_substate) ? 34 : 32);
	if (object->substate != my.seen_substate)
	{
		object->step = INSTALL;
		cycles(16);
	}
	cycles(16);
}

/* Counts the follower's spawn count down; at its end, back to 0x10, and spawns an object 0x4D where the
   follower is. Hands back held (the owner, as A4 was), or the object spawned. */
uint32_t player_follower_4f::count_step(ram_ptr<struct object> held, ram_ptr<struct object> follower)
{
	const uint8_t count = follower->player_follower_4f.follow_timer;
	follower->player_follower_4f.follow_timer = count - 1u;
	cycles((count != 1u) ? 26 : 24);
	if (count != 1u)
	{
		cycles(16);
		return address_of(held);
	}
	follower->player_follower_4f.follow_timer = 0x10u;
	uint32_t ignored = 0;
	cycles(28);
	{ uint32_t scratch = 0; spawn_object_4d(address_of(follower), ignored, held); }
	return address_of(held);
}
