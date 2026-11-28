/**
 *    Name:        players/character_shared.cpp
 *    Description: the characters' shared pieces, the new and old versions': the normals' picks by strength
 *                 and reach (with the throw tried first) and their dispatch by action step, the slide move,
 *                 the landings, the win poses, the throws' placing by the opponent, the recovery timers, the
 *                 tests of the floor's nearness, and the code the original has again in several characters'
 *                 (integrate_motion, the animation's advance or return to neutral with other cycles)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace {

/* The directions other than down (curr_input bits 0, 1 and 3): held with a button, a throw is tried first. */
constexpr uint16_t THROW_DIRECTIONS = 0xBu;

/* Sets the action step to far_step, or to near_step while the opponent is nearer than reach (x_gap), and
   requests the move's sound variant. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan'
   the sound request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void step_by_reach(ram_ptr<struct player> player, uint8_t far_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* step_by_reach with a second pick when near: near_held_step while a direction other than down is held in
   curr_input, else near_step; then the sound variant. 'sound_id' the sound request's id it leaves (the original's
   D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's
   A4). */
void step_by_reach_and_direction(ram_ptr<struct player> player, uint16_t curr_input, uint8_t far_step, uint8_t near_held_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap < reach)
	{
		player->action_step = near_held_step;
		const uint16_t direction = curr_input & THROW_DIRECTIONS;
		cycles((direction != 0u) ? 34 : 32);
		if (direction == 0u)
		{
			player->action_step = near_step;
			cycles(16);
		}
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* Sets the action step to step, or to held_step while the player holds a direction other than down now
   (player->curr_input), and requests the sound variant. 'sound_id' the sound request's id it leaves (the original's
   D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's
   A4). */
void step_by_held_direction(ram_ptr<struct player> player, uint8_t step, uint8_t held_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = step;
	const uint16_t direction = player->curr_input & THROW_DIRECTIONS;
	cycles((direction == 0u) ? 46 : 44);
	if (direction != 0u)
	{
		player->action_step = held_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* Sets the action step to still_step, or to moving_step while the player moves (vel_x not zero), and
   requests the sound variant. 'kept_pointer' the caller's pointer kept across the sound request (the original's A4).
   'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across
   it (the original's D2). 'third' the sound request's third longword (the original's D3). */
void step_by_motion(ram_ptr<struct player> player, uint8_t still_step, uint8_t moving_step, uint8_t sound_variant, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = still_step;
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 38 : 36);
	if (vel_x != 0u)
	{
		player->action_step = moving_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* With a direction held (`direction`: the input masked by the directions the move tests), tries the throw
   of the given kind (throw_attempt_grounded): when it takes, sets the action step to throw_step and returns
   true. False without a direction or when the throw missed: the caller picks its normal. */
bool throw_taken(ram_ptr<struct player> player, uint16_t direction, uint32_t kind, uint8_t throw_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const bool directed = direction != 0u;
	cycles(directed ? 16 : 18);
	if (!directed)
	{
		return false;
	}
	bool missed = false;
	cycles(22);
	player_methods(player).throw_attempt_grounded(kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
	cycles(missed ? 10 : 8);
	if (missed)
	{
		return false;
	}
	player->action_step = throw_step;
	cycles(32);
	return true;
}

} /* namespace */

/* Honda's J bank's attack start (char_dispatch_j_predicate's row 1, dc.l $00080b7c at 0x07B20A): on an attack
   button's edge (attack_edge_decode), a crouching normal (action mode ACTION_CROUCH), its action step the
   strength halved for the punch and the kick alike, counted in attacks_started. p_zero set where there was no
   edge, else clear. 'picked_strength' the decoded strength, then the dispatch entry and the sound request's id
   (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void player_methods::honda_input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, honda_input_edge_j_table[action_phase / 2u]);
	cycles(68);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		action_step_from_anim_sel(player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(honda_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* Honda's standing punches by strength (the table at 0x08132A, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void honda_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, honda_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		honda(player).action_anim_sel_i_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		player_methods(player).honda_stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		player_methods(player).honda_stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(honda_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Honda's standing medium punch: with a direction other than down, the throw of kind 0 first (taken: the hand
   throw, honda::STEP_HAND_THROW); else step 1, or 6 within 0x20 of the opponent, with sound variant 1. */
void player_methods::honda_stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 0u, honda::STEP_HAND_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 1u, 6u, 0x20u, 1u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Honda's standing heavy punch: with a direction other than down, the throw of kind 1 first (taken: the head
   throw, honda::STEP_HEAD_THROW); else step 7, or 2 within 0x30 of the opponent, with sound variant 2. */
void player_methods::honda_stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 1u, honda::STEP_HEAD_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 7u, 2u, 0x30u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Honda's standing kicks by strength (the table at 0x0813BC, by the action_anim_sel). 'sound_id' the dispatch entry,
   then the sound request's id (the original's D1). */
void player_methods::honda_stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, honda_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		honda_stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		honda_stand_medium_kick(curr_input, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		honda_stand_heavy_kick(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(honda_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Honda's standing light kick: step 3, or 0 within 0x0B of the opponent, with sound variant 0. 'sound_id' the sound
   request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::honda_stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 3u, 0u, 0xBu, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Honda's standing medium kick: step 4, or within 0x0B of the opponent 6 (1 without a direction other than
   down), with sound variant 1. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound
   request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void player_methods::honda_stand_medium_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach_and_direction(player, curr_input, 4u, 6u, 1u, 0xBu, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* Honda's standing heavy kick: with a direction other than down, the throw of kind 2 first (taken: the head
   throw's code, honda::STEP_KICK_THROW); else step 2 (5 while a direction other than down is held now) with sound
   variant 2. */
void player_methods::honda_stand_heavy_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 2u, honda::STEP_KICK_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_held_direction(player, 2u, 5u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Sets the action step to the action animation selector halved and requests that sound variant. 'sound_id' the sound
   request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept
   across the sound request (the original's A4). */
void action_step_from_anim_sel(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t action_step = player->action_anim_sel >> 1;

	player->action_step = action_step;
	cycles(42);
	sound_req_variant(action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* Sets the action step to 0, or to 3 while the player moves, then requests sound variant 0. 'kept_pointer' the
   caller's pointer kept across the sound request (the original's A4). 'sound_id' the sound request's id it leaves
   (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void action_step_0_or_3(uint32_t kept_pointer, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	step_by_motion(player, 0u, 3u, 0u, kept_pointer, sound_id, sound_pan, third);
}

/* Sets the action step to 1, or to 4 while the player moves, then requests sound variant 1. 'sound_id' the sound
   request left by the sound variant (the original's D1). 'sound_pan' the pan left by the sound request (the
   original's D2). 'third' the sound request's third value (the original's D3). 'kept_pointer' the caller's pointer
   kept across the sound request (the original's A4). */
void action_step_1_or_4(uint32_t kept_pointer, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	step_by_motion(player, 1u, 4u, 1u, kept_pointer, sound_id, sound_pan, third);
}

/* Honda's jumping kicks by strength (the table at 0x08152A, by the action_anim_sel; honda::input_edge_k's
   kick), then the animation of group 0x4A the action step picks. 'group_word' the dispatch entry, then the sound
   request's id, then the animation group 0x4A in its low word (the original's D1). 'loader_facing' the sound
   request's pan, then the facing the loader leaves (the original's D2). 'anim_loader' the caller's pointer, then
   the animation loader entry set_animation leaves (the original's A4). */
void honda_jump_kick_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(group_word, honda_jump_kick_pick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(kept_pointer, player, group_word, loader_facing, third);    /* (the original has its own copy, at 0x081530) */
		break;
	case STRENGTH_MEDIUM:
		honda_jump_medium_kick(curr_input, kept_pointer, player, group_word, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		action_step_2_or_5(kept_pointer, player, group_word, loader_facing, third);
		break;
	default:
		invalid_jump(honda_jump_kick_pick_table_ADDRESS + (int16_t)group_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, 0x4Au);
	cycles(30);
	anim_loader = 0u;    /* (0, as the decompiled C hands it on) */
	bool negative = false;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* Honda's jumping medium kick: step 1 straight up, or while moving 4 (6 with down held), with sound variant 1. 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). 'sound_id' the sound request's id it leaves (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void honda_jump_medium_kick(uint8_t curr_input, uint32_t kept_pointer, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = 1u;
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 38 : 36);
	if (vel_x != 0u)
	{
		player->action_step = 4u;
		const uint16_t down = curr_input & 4u;
		cycles((down == 0u) ? 34 : 32);
		if (down != 0u)
		{
			player->action_step = 6u;
			cycles(16);
		}
	}
	cycles(14);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
}

/* Sets the action step to 2, or to 5 while the player moves, then requests sound variant 2. 'sound_id' the sound
   request left by the sound variant (the original's D1). 'sound_pan' the pan left by the sound request (the
   original's D2). 'third' the sound request's third value (the original's D3). 'kept_pointer' the caller's pointer
   kept across the sound request (the original's A4). */
void action_step_2_or_5(uint32_t kept_pointer, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	step_by_motion(player, 2u, 5u, 2u, kept_pointer, sound_id, sound_pan, third);
}

namespace {

/* Steps the substate and starts the animation the table anim_groups holds for the action mode doubled plus
   the action phase, at the action step. The index keeps the high byte of substate_word, as the
   original's does. 'group_word' low word: the animation's group (the original's D1). 'loader_facing' low byte: the
   facing the loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4).
   'substate_word' the word whose high byte the substate index keeps (the original's D0). */
void action_animation_start(const uint16_t *anim_groups, uint16_t substate_word, ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t facing_copy = loader_facing;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint16_t mode_x2 = (uint16_t)((substate_word & ~0xFFu) | player->action_mode);
	mode_x2 = (uint16_t)((mode_x2 & ~0xFFu) | (uint8_t)(mode_x2 * 2u));
	uint32_t anim_group = anim_groups[(int16_t)((mode_x2 & ~0xFFu) | (uint8_t)(mode_x2 + player->action_phase)) / 2];
	uint32_t anim_index = player->action_step;
	cycles(92);
	set_animation(player, anim_index, anim_group, facing_copy, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	set_low_byte(loader_facing, facing_copy);
}

} /* namespace */

/* Steps the substate and starts the normal's animation from the table at 0x08164E, by the action mode and
   phase, at the action step. 'group_word' low word: the animation's group (the original's D1). 'loader_facing' low
   byte: the facing the loader leaves (the original's D2). 'anim_loader' the loader's address (the original's A4). */
uint32_t action_phase_animation_start(uint16_t substate, ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	action_animation_start(honda_normal_plain_animate_or_neutral_anim_group, substate, player, group_word, loader_facing, anim_loader);
	return anim_loader;
}

/* Honda's crouching normal (honda::normal_state's ACTION_CROUCH) by the action phase (the table at 0x081876:
   the punch and the kick both lead on to honda_normal_crouch_step). The index keeps the high byte of 'mode' (the
   original's D0). 'frame_word' the dispatch entry, then the frame word the step leaves (the original's D1).
   'throw_reach' the push separation's overlap, passed through (the original's D4). */
void honda_normal_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, honda_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		break;
	default:
		invalid_jump(honda_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	honda_normal_crouch_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* Honda's crouching normal by the action step (the table at 0x081888: steps 0 to 2 all lead on to
   honda::normal_plain, which gets the step doubled). 'frame_word' the dispatch entry, then the frame word the step
   leaves (the original's D1). 'throw_reach' the push separation's overlap, passed through (the original's D4). */
void honda_normal_crouch_step(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, honda_normal_crouch_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(honda_normal_crouch_step_table_ADDRESS + (int16_t)frame_word);
	}
	honda::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

namespace {

/* Turns the player to face the opponent (whose x is at +6 of its record): left, or right when the
   opponent is further right. The original's copies differ in the test's cycles (turn_cycles when not
   turning right, two less when turning). */
void face_opponent(ram_ptr<struct player> player, int turn_cycles)
{
	player->facing = FACING_LEFT;
	const uint16_t pos_x = (uint16_t)player->pos_x;
	const uint16_t opponent_x = mem_read16((int16_t)player->opponent + 6u);
	cycles((opponent_x <= pos_x) ? turn_cycles : turn_cycles - 2);
	if (pos_x < opponent_x)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
}

/* Picks pose 1 when the bit of the 16-bit mask a random number (0 to 15) selects is set, else pose 0. */
uint32_t random_pose(uint32_t mask)
{
	cycles(18);
	uint32_t ignored = 0;
	bool zero = false;
	const uint32_t random = rng(ignored, zero);
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) != 0u)
	{
		cycles(4);
		return 1u;
	}
	return 0u;
}

/* The win pose start's common end: picks pose 0 or 1 and starts it from the animation group anim_group.
   Alone, at random: half and half (0xAAAA) on the first round won, else mostly pose 1 (0x1044 and its
   complement 0xEFBB as the mask). In the linked game half and half, or forced_pose when the link forces
   it. The original's copies differ in the link test's cycles (link_cycles when linked, two more alone). 'group_word'
   the animation group, left in its low word (the original's D1). 'pose_mask' the win pose's random mask, then the
   facing the loader leaves (the original's D2). */
void win_pose_pick(ram_ptr<struct player> player, int link_cycles, uint32_t anim_group, uint32_t forced_pose, uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t anim_index = 0;

	set_low_word(pose_mask, 0xAAAAu);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? link_cycles + 2 : link_cycles);
	if (linked == 0u)
	{
		set_low_word(pose_mask, 0x1044u);
		const uint8_t rounds_won = player->rounds_won;
		cycles((rounds_won == 1u) ? 34 : 32);
		if (rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEFBBu);
			cycles(8);
		}
		anim_index = random_pose(pose_mask);
	}
	else
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced == 0u)
		{
			anim_index = random_pose(pose_mask);
		}
		else
		{
			anim_index = forced_pose;
			cycles(14);
		}
	}
	group_word = anim_group;
	cycles(14);
	set_animation(player, anim_index, group_word, pose_mask, anim_record, anim_loader, negative);
}

/* Edge-tests the button row (input_edge, then input_newly_released): true with the newly pressed or
   released buttons in `buttons`, false with neither. The original's copies differ in the release test's
   cycles when a button was released (release_cycles). */
bool button_edge(ram_ptr<struct player> player, uint16_t row, int release_cycles, uint32_t &buttons)
{
	bool none = false;

	cycles(26);
	player_methods(player).input_edge(row, buttons, none);
	cycles((!none) ? 10 : 8);
	if (!none)
	{
		return true;
	}
	cycles(18);
	player_methods(player).input_newly_released(row, buttons, none);
	cycles(none ? 10 : release_cycles);
	return !none;
}

} /* namespace */

/* E. Honda's win pose by its state variant (the table at 0x082088): the start, then the animation. 'selector'
   the word whose high byte the variant index keeps (the original's D0). 'frame_word' the dispatch entry, then the
   frame word the pose leaves (the original's D1). */
void honda_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, honda_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case honda::WIN_POSE_START:
		player_methods(player).honda_win_pose_start(frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case honda::WIN_POSE_ANIMATE:
		player_methods(player).honda_win_pose_animate(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	default:
		invalid_jump(honda_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* E. Honda's win pose start: faces the opponent, marks the pose begun and starts pose 0 or 1 of group 0x4C
   (win_pose_pick; the link forcing it: pose 1). 'group_word' the animation group, left in its low word (the
   original's D1). 'pose_mask' the win pose's random mask, then the facing the loader leaves (the original's D2). */
void player_methods::honda_win_pose_start(uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	face_opponent(player, 78);
	win_pose_begun = 1u;
	win_pose_pick(player, 44, 0x4Cu, 1u, group_word, pose_mask, anim_record, anim_loader);
}

/* E. Honda's win pose animation: on each frame with a sound mark (the low byte of anim_frame) requests sound
   0x79 (mark 0x4A) or 0x78 (any other mark), then advances. 'frame_word' the voice's sound id, then the frame word
   the advance leaves (the original's D1). */
void player_methods::honda_win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	player->knockdown_latch = 1u;
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 38 : 40);
	if (mark == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = 0x790079u;
	cycles((mark == 0x4Au) ? 30 : 28);
	if (mark != 0x4Au)
	{
		frame_word = 0x780078u;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Blanka's Backstep Rolling's button step (blanka::CHARGE_BUTTON), on the kick row (blanka::KICKS): newly
   pressed or released kicks pick the strength (blanka::backstep_rolling_strength_pick), else the press window
   steps (blanka::backstep_rolling_press_window_step). 'row_word' the button row word, handed back when no button
   changed (the original's D1). */
uint32_t player_methods::blanka_backstep_rolling_button(uint32_t row_word)
{
	uint32_t buttons = 0;

	set_low_word(row_word, blanka::KICKS);
	if (!button_edge(player, blanka::KICKS, 8, buttons))
	{
		blanka(player).backstep_rolling_press_window_step();
		return row_word;
	}
	return blanka(player).backstep_rolling_strength_pick((uint16_t)buttons);
}

/* Blanka's Rolling Attack's button step (blanka::CHARGE_BUTTON), on the punch row (blanka::PUNCHES): newly
   pressed or released punches pick the strength (blanka::rolling_attack_strength_pick), else the press window
   steps (blanka::rolling_attack_press_window_step). 'row_word' the button row word, handed back when no button
   changed (the original's D1). */
uint32_t player_methods::blanka_rolling_attack_button(uint32_t row_word)
{
	uint32_t buttons = 0;

	set_low_word(row_word, blanka::PUNCHES);
	if (!button_edge(player, blanka::PUNCHES, 8, buttons))
	{
		blanka(player).rolling_attack_press_window_step();
		return row_word;
	}
	return blanka(player).rolling_attack_strength_pick((uint8_t)buttons);
}

/* Blanka's standing light punch: step 3, or 0 within 0x28 of the opponent, with sound variant 0. 'sound_id' the
   sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::blanka_stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 3u, 0u, 0x28u, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Blanka's standing medium punch: step 4, or within 0x28 of the opponent 6 (1 without a direction other than
   down), with sound variant 0. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound
   request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void player_methods::blanka_stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach_and_direction(player, curr_input, 4u, 6u, 1u, 0x28u, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Blanka's standing heavy punch: with a direction other than down, the throw of kind 0 first (taken:
   blanka::STEP_THROW); else step 5 with sound variant 2 (the original tests the reach 0x32 and picks step 5 either
   way). */
void player_methods::blanka_stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 0u, blanka::STEP_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 5u, 5u, 0x32u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Blanka's standing kicks by strength (the table at 0x082A14, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::blanka_stand_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, blanka_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		blanka_stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		blanka_stand_medium_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		blanka_stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(blanka_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Blanka's standing light kick: step 3, or 0 within 0x2B of the opponent, with sound variant 0. 'sound_id' the
   sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::blanka_stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 3u, 0u, 0x2Bu, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Blanka's standing medium kick: step 4, or 1 within 0x2E of the opponent, with sound variant 1. 'sound_id' the
   sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::blanka_stand_medium_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 4u, 1u, 0x2Eu, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* Blanka's standing heavy kick: step 5 with sound variant 2 (the original tests the reach 0x32 and picks step 5
   either way). 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::blanka_stand_heavy_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 5u, 5u, 0x32u, 2u, sound_id, sound_pan, third, kept_pointer);
}

/* Blanka's shiver in his Ground Shave Rolling's roll (blanka::ground_shave_rolling_roll), the human's copy of
   blanka_cpu_shiver (cpu_characters.cpp) with its own table: on even frames sets the draw offset x to one of
   eight random values. 'rng_taps' the random routine's taps, handed back (the original's D1). */
uint32_t player_methods::blanka_shiver(uint32_t rng_taps)
{
	const uint16_t odd_frame = frame_number & 1u;
	cycles((odd_frame != 0u) ? 30 : 28);
	if (odd_frame == 0u)
	{
		cycles(18);
		bool zero = false;
		const uint32_t random = rng(rng_taps, zero);
		player->draw_offset_x = (int8_t)blanka_shiver_data[random & 7u];
		cycles(38);
	}
	cycles(16);
	return rng_taps;
}

/* Blanka's win pose by its state variant (the table at 0x083AC0): the start, the animation, and the final
   fight's win (its knockdown effect, its pose, the animation's end). 'selector' the word whose high byte the variant index keeps (the original's D0). 'frame_word' the dispatch
   entry, then the frame word the pose leaves (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). 'anim_loader' the animation loader entry the pose leaves (the original's A4). */
void blanka_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, blanka_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case blanka::WIN_POSE_START:
		player_methods(player).blanka_win_pose_start(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case blanka::WIN_POSE_ANIMATE:
		player_methods(player).blanka_win_pose_animate(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case blanka::WIN_POSE_SPAWN_PIECE:
		blanka(player).win_pose_spawn_piece(frame_word, anim_record, anim_loader);
		return;
	case blanka::WIN_POSE_WAIT_PIECE:
		blanka(player).win_pose_wait_piece(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case blanka::WIN_POSE_FINAL_ANIMATE:
		anim::advance_keep_frame_word(player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(blanka_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Blanka's win pose start: on the final fight's second round won goes on to its own win
   (blanka::WIN_POSE_SPAWN_PIECE); faces the opponent, marks the pose begun and starts pose 0 or 1 of group 0x4C (win_pose_pick; the
   link forcing it: pose 0). 'group_word' the animation group, left in its low word (the original's D1). 'pose_mask'
   the win pose's random mask, then the facing the loader leaves (the original's D2). */
void player_methods::blanka_win_pose_start(uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	const uint8_t rounds_won = player->rounds_won;
	cycles((rounds_won != 2u) ? 42 : 40);
	if (rounds_won == 2u)
	{
		const uint8_t final_fight = ladder_final_fight;
		cycles((final_fight == 0u) ? 22 : 20);
		if (final_fight != 0u)
		{
			player->state_variant += 2u;
			cycles(16);
		}
	}
	face_opponent(player, 62);
	win_pose_begun = 1u;
	win_pose_pick(player, 44, 0x4Cu, 0u, group_word, pose_mask, anim_record, anim_loader);
}

/* Blanka's win pose animation: on a frame with a sound mark (the low byte of anim_frame) clears the mark
   and requests sound 0x7C, then advances. 'frame_word' the voice's sound id, then the frame word the advance leaves
   (the original's D1). */
void player_methods::blanka_win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	player->knockdown_latch = 1u;
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 38 : 36);
	if (mark != 0u)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x7C007Cu;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Guile's Sonic Boom's button step (guile::BOOM_PUNCH), on the punch row (guile::PUNCHES): newly pressed or
   released punches pick its strength (guile::sonic_boom_strength_pick), else its press window steps. 'row_word'
   the button row word, handed back when no button changed (the original's D1). */
uint32_t player_methods::guile_sonic_boom_button(uint32_t row_word)
{
	uint32_t buttons = 0;

	set_low_word(row_word, guile::PUNCHES);
	if (!button_edge(player, guile::PUNCHES, 12, buttons))
	{
		guile(player).sonic_boom_press_window_step();
		return row_word;
	}
	return guile(player).sonic_boom_strength_pick((uint8_t)buttons);
}

namespace {

/* Sets the action step and requests that sound variant; p_zero clear (no action taken). 'sound_id' the sound
   request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept
   across the sound request (the original's A4). */
void action_step_sound(ram_ptr<struct player> player, uint8_t step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	player->action_step = step;
	cycles(42);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
	p_zero = false;
}

/* Steps the substate and starts the animation of group anim_group at the player's action step. 'group_word' low
   word: the animation's group (the original's D1). 'loader_facing' low byte: the facing the loader leaves (the
   original's D2). 'anim_loader' the loader's address (the original's A4). */
uint32_t stand_animation_set(ram_ptr<struct player> player, uint32_t anim_group, uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

} /* namespace */

/* Guile's light normal (the standing and crouching punch's, the standing and crouching kick's): action step 0
   and sound variant 0; p_zero clear. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept
   across the sound request (the original's A4). */
void guile_light_normal(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	action_step_sound(player, 0u, sound_id, sound_pan, third, kept_pointer, p_zero);
}

/* Guile's crouching medium normal (the punch's and the kick's): action step 1 and sound variant 1; p_zero
   clear. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept
   across the sound request (the original's A4). */
void guile_medium_normal(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	action_step_sound(player, 1u, sound_id, sound_pan, third, kept_pointer, p_zero);
}

/* Steps the substate and starts animation 0x40 with the player's action step. 'group_word' low word: the animation's
   group (the original's D1). 'loader_facing' low byte: the facing the loader leaves (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void stand_animation_40_set(ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	anim_loader = stand_animation_set(player, 0x40u, group_word, loader_facing);
}

/* Steps the substate and starts animation 0x42 with the player's action step. 'group_word' low word: the animation's
   group (the original's D1). 'loader_facing' low byte: the facing the loader leaves (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void stand_animation_42_set(ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	anim_loader = stand_animation_set(player, 0x42u, group_word, loader_facing);
}

/* Steps the substate and starts animation 0x44 with the player's action step. 'group_word' low word: the animation's
   group (the original's D1). 'loader_facing' low byte: the facing the loader leaves (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void stand_animation_44_set(ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	anim_loader = stand_animation_set(player, 0x44u, group_word, loader_facing);
}

/* Steps the substate and starts animation 0x46 with the player's action step. 'group_word' low word: the animation's
   group (the original's D1). 'loader_facing' low byte: the facing the loader leaves (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void stand_animation_46_set(ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	anim_loader = stand_animation_set(player, 0x46u, group_word, loader_facing);
}

/* Guile's win pose by its state variant (the table at 0x084F78): the start, the animation and the final
   pose. 'selector' the word whose high byte the variant index keeps (the
   original's D0). 'frame_word' the dispatch entry, then the frame word the pose leaves (the original's D1).
   'loader_facing' the facing the loader leaves (the original's D2). 'anim_record' the animation record the advance
   goes on to (the original's A0). 'anim_loader' the animation loader entry the pose leaves (the original's A4). */
void guile_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, guile_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case guile::WIN_POSE_START:
		guile::win_pose_start(player, frame_word, loader_facing, anim_loader, anim_record);
		return;
	case guile::WIN_POSE_ANIMATE:
		player_methods(player).guile_win_pose_animate(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case guile::WIN_POSE_FINAL:
		guile(player).win_pose_final(variant, frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(guile_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Guile's win pose animation: on a frame with a sound mark (the low byte of anim_frame) requests sound
   0x47, then advances. 'frame_word' the voice's sound id, then the frame word the advance leaves (the original's
   D1). */
void player_methods::guile_win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 22 : 20);
	if (mark != 0u)
	{
		frame_word = 0x470047u;
		cycles(30);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Guile's final pose's hold (guile::FINAL_POSE_HOLD, the table at 0x085028's entry 4): does nothing. */
void guile_win_pose_hold(void)
{
	cycles(16);
}

/* Ken's standing punches by strength (the table at 0x085BDE, by the action_anim_sel). 'sound_id' the dispatch entry,
   then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ken_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, ken_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ken(player).action_anim_sel_ken_a_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		ken(player).action_anim_sel_ken_a_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		ken(player).action_anim_sel_ken_a_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(ken_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Ken's standing kicks by strength (the table at 0x085CB2, by the action_anim_sel). 'sound_id' the dispatch entry,
   then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ken_stand_kick_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, ken_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ken(player).action_anim_sel_ken_b_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		ken(player).action_anim_sel_ken_b_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		ken(player).action_anim_sel_ken_b_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(ken_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Moves the player by its velocity (8.8 fixed point onto the 16.16 position) and takes its acceleration
   off the velocity. The original has this in several characters' code. */
void integrate_motion(ram_ptr<struct player> player)
{
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)player->vel_y << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
	player->vel_x -= player->accel_x;
	player->vel_y -= player->accel_y;
	cycles(216);
}

/* Ken's copy of integrate_motion: moves him by his velocity and takes his acceleration off it. */
void player_methods::ken_integrate_motion(void)
{
	integrate_motion(player);
}

/* Chun-Li's standing punches by strength (the table at 0x087712, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void chun_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, chun_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		chun(player).stand_light_punch(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		chun_stand_medium_punch(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		chun_stand_heavy_punch(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(chun_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Chun-Li's standing medium punch: with a direction other than down, the throw of kind 0 first (taken:
   chun::THROW_MEDIUM); else step 3, or 2 within 0x24 of the opponent, with sound variant 1. */
void chun_stand_medium_punch(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 0u, chun::THROW_MEDIUM, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 3u, 2u, 0x24u, 1u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Chun-Li's standing heavy punch: with a direction other than down, the throw of kind 0 first (taken:
   chun::THROW_HEAVY); else step 5, or 4 within 0x29 of the opponent, with sound variant 2. */
void chun_stand_heavy_punch(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 0u, chun::THROW_HEAVY, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 5u, 4u, 0x29u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Chun-Li's standing kicks by strength (the table at 0x0877BC, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void chun_stand_kick_pick(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, chun_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		chun(player).stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		player_methods(player).chun_stand_medium_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		player_methods(player).chun_stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(chun_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Chun-Li's standing medium kick: step 3, or 2 within 0x29 of the opponent, with sound variant 1. 'sound_id' the sound
   request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept
   across the sound request (the original's A4). */
void player_methods::chun_stand_medium_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 3u, 2u, 0x29u, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* Chun-Li's standing heavy kick: step 5, or within 0x38 of the opponent step 4 with her voice (0x6B, side
   0x141) first; then sound variant 2. 'sound_id' the sound request's id it leaves (the original's D1). */
void player_methods::chun_stand_heavy_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 5u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x38u) ? 42 : 40);
	if (x_gap < 0x38u)
	{
		player->action_step = 4u;
		sound_id = 0x141006Bu;
		cycles(46);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	}
	cycles(14);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
}

/* Zangief's standing punches by strength (the table at 0x08915E, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). */
void zangief_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, zangief_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		zangief(player).stand_punch_light(sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case STRENGTH_MEDIUM:
		player_methods(player).zangief_stand_punch_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case STRENGTH_HEAVY:
		zangief(player).stand_punch_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(zangief_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Zangief's standing medium punch: with left or right held (curr_input & 3), the throw of kind 0 (taken: the leap,
   zangief::STEP_LEAP; missed: the slide, zangief::STEP_SLIDE; neither with a sound); else step 2 after sound
   variant 1. p_zero clear. */
void player_methods::zangief_stand_punch_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool missed = p_zero;

	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		uint32_t kind = 0u;
		cycles(22);
		throw_attempt_grounded(kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles((!missed) ? 10 : 8);
		player->action_step = (!missed) ? zangief::STEP_LEAP : zangief::STEP_SLIDE;
		cycles(36);
		p_zero = false;
		return;
	}
	cycles(22);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 2u;
	cycles(36);
	p_zero = false;
}

/* Zangief's standing kicks by strength (the table at 0x089216, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). */
void zangief_stand_kick_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, zangief_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		zangief_stand_kick_light(player, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case STRENGTH_MEDIUM:
		zangief_stand_kick_medium(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case STRENGTH_HEAVY:
		zangief(player).stand_kick_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(zangief_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

namespace {

/* Zangief's kicks' pick after their sound variant: step far_step, or near_step within reach of the
   opponent (the gap at most reach). 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the
   sound request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void sound_then_step_by_reach(ram_ptr<struct player> player, uint8_t sound_variant, uint8_t far_step, uint8_t near_step, uint16_t reach, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(22);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap > reach) ? 42 : 40);
	if (x_gap <= reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(20);
}

} /* namespace */

/* Zangief's standing light kick: sound variant 0, then step 0, or 1 within 0x20 of the opponent. p_zero clear. 'sound_id' the
   sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void zangief_stand_kick_light(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	sound_then_step_by_reach(player, 0u, 0u, 1u, 0x20u, sound_id, sound_pan, third, kept_pointer);
	p_zero = false;
}

/* Zangief's standing medium kick: with left or right held (curr_input & 3), the throw of kind 4 first (taken:
   zangief::STEP_KICK_THROW); else sound variant 1, then step 3, or 2 within 0x38 of the opponent. p_zero clear. */
void zangief_stand_kick_medium(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		uint32_t kind = 4u;
		bool missed = p_zero;
		cycles(22);
		player_methods(player).throw_attempt_grounded(kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (!missed)
		{
			player->action_step = zangief::STEP_KICK_THROW;
			cycles(36);
			p_zero = false;
			return;
		}
	}
	sound_then_step_by_reach(player, 1u, 3u, 2u, 0x38u, sound_id, sound_pan, third, kept_pointer);
	p_zero = false;
}

/* Zangief's standing normal (zangief::normal_state's ACTION_STAND) by the action phase (the table at 0x089602):
   the punch, the kick. The index keeps the high byte of 'mode' (the original's D0). 'frame_word' the dispatch
   entry, then the frame word the step leaves (the original's D1). */
void zangief_normal_stand(uint16_t mode, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		zangief::normal_stand_punch(action_phase, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		zangief::normal_stand_kick(action_phase, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Applies friction and, falling (vel_y negative), once the floor clamps the player (it has landed) steps
   the substate and requests the paired sound; then advances the animation. 'frame_word' the ground gap, then the
   frame word the advance leaves (the original's D1). */
void landing_clamp_pair_sound_b(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		bool airborne = false;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			cycles(34);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, ignored_2);
}

/* Advances the animation on a frame without a mark (the low byte of anim_frame), applies friction and,
   falling, once the player lands (floor_clamp) steps the substate, leaves one frame of the animation,
   advances and requests the paired sound. 'frame_word' the ground gap, then the frame word the advance leaves (the
   original's D1). */
void landing_clamp_pair_sound(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark != 0u) ? 22 : 20);
	if (mark == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		bool airborne = false;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(50);
			anim::advance(player, frame_word, anim_record);
			cycles(10);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			return;
		}
	}
	cycles(16);
}

namespace {

/* Places player_2 by the opponent for the pose player_2 holds: the ROM table `offsets` holds, by the
   opponent's character, a list of (x, y) word pairs 8 bytes apart by the held pose; x is mirrored when
   player_2 faces right. p_d1's low word gets the new y, p_player the opponent. The original has this at
   several addresses, each with its own table. 'new_y' low word: the new y (the original's D1). */
void place_from_opponent_frame(uint32_t offsets, ram_ptr<struct player> player_2, uint32_t &new_y, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player_2->opponent);
	const uint32_t by_character = offsets + (int16_t)mem_read16(offsets + (int16_t)((int8_t)opponent->character * 2u));
	const uint16_t pose = (uint16_t)((uint32_t)ANIM_RECORD(player_2->anim_ptr)->held_pose << 3);
	uint16_t offset_x = mem_read16(by_character + pose);
	const uint8_t facing = player_2->facing;
	cycles((facing == 0u) ? 166 : 164);
	if (facing != 0u)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	player_2->pos_x = 0u - (offset_x - opponent->pos_x);
	const uint16_t pos_y = (uint16_t)(0u - (mem_read16(by_character + 2u + pose) - opponent->pos_y));
	player_2->pos_y = pos_y;
	cycles(86);
	new_y = (new_y & 0xFFFF0000u) | pos_y;
	p_player = opponent;
}

/* The same placing for `player` itself, worked in 'placed_pos's low word as the original's Fei Long's throw
   (fei_throw_place_by_opponent) does: returns 'placed_pos' with the new y in its low word. 'placed_pos' the placed x, then the placed y, handed back (the
   original's D1). */
uint32_t place_by_opponent(uint32_t offsets, uint32_t placed_pos, ram_ptr<struct player> player)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint32_t by_character = offsets + (int16_t)mem_read16(offsets + (int16_t)((int8_t)opponent->character * 2u));
	const uint16_t pose = (uint16_t)((uint32_t)ANIM_RECORD(player->anim_ptr)->held_pose << 3);
	set_low_word(placed_pos, mem_read16(by_character + pose));
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 166 : 164);
	if (facing != 0u)
	{
		set_low_word(placed_pos, 0u - placed_pos);
		cycles(4);
	}
	set_low_word(placed_pos, placed_pos - opponent->pos_x);
	set_low_word(placed_pos, 0u - placed_pos);
	player->pos_x = placed_pos;
	set_low_word(placed_pos, mem_read16(by_character + 2u + pose));
	set_low_word(placed_pos, placed_pos - opponent->pos_y);
	set_low_word(placed_pos, 0u - placed_pos);
	player->pos_y = placed_pos;
	cycles(86);
	return placed_pos;
}

} /* namespace */

/* place_from_opponent_frame with Zangief's table: places player_2 by the opponent for the pose it holds
   (Zangief's throws). */
void zangief_player_place_from_opponent_frame(ram_ptr<struct player> player_2, uint32_t &new_y, ram_ref<struct player> p_player)
{
	place_from_opponent_frame(zangief_cpu_player_place_from_opponent_frame_data_2, player_2, new_y, p_player);
}

namespace {

/* Sets the action step to step, or to other_step when `other` (an input bit's test the caller made) holds,
   and requests the sound variant. The original's copies differ in the test's cycles (kept_cycles when
   keeping step, two less when not). 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the
   sound request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void step_by_input_bit(ram_ptr<struct player> player, bool other, int kept_cycles, uint8_t step, uint8_t other_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = step;
	cycles(other ? kept_cycles - 2 : kept_cycles);
	if (other)
	{
		player->action_step = other_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

} /* namespace */

/* Dhalsim's standing punches by strength (the table at 0x08B66A, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). */
void dhalsim_stand_punch_pick(uint8_t curr_input_facing, uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, dhalsim_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		player_methods(player).dhalsim_stand_light_punch(curr_input_facing, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		player_methods(player).dhalsim_stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		player_methods(player).dhalsim_stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(dhalsim_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Dhalsim's standing light punch: step 0 toward the opponent (curr_input_facing bit 0), else 1; sound variant 0. 'sound_id'
   the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::dhalsim_stand_light_punch(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_input_bit(player, (curr_input_facing & 1u) == 0u, 34, 0u, 1u, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Dhalsim's standing medium punch: with left or right held (curr_input & 3), the throw of kind 0 first (taken:
   the noogie, dhalsim::STEP_NOOGIE); else step 2 toward the opponent (the player's curr_input_facing bit 0), else
   3; sound variant 1. */
void player_methods::dhalsim_stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & 3u, 0u, dhalsim::STEP_NOOGIE, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_input_bit(player, (player->curr_input_facing & 1u) == 0u, 46, 2u, 3u, 1u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Dhalsim's standing heavy punch: with left or right held, the throw of kind 1 first (taken: the toss,
   dhalsim::STEP_TOSS); else step 4 toward the opponent, else 5; sound variant 2. */
void player_methods::dhalsim_stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & 3u, 1u, dhalsim::STEP_TOSS, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_input_bit(player, (player->curr_input_facing & 1u) == 0u, 46, 4u, 5u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* Dhalsim's standing kicks by strength (the table at 0x08B6F8, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void dhalsim_stand_kick_pick(uint8_t curr_input_facing, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, dhalsim_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		player_methods(player).dhalsim_stand_light_kick(curr_input_facing, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		player_methods(player).dhalsim_stand_medium_kick(curr_input_facing, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		player_methods(player).dhalsim_stand_heavy_kick(curr_input_facing, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(dhalsim_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Dhalsim's standing light kick: step 0, or 1 away from the opponent (curr_input_facing bit 1); sound variant 0. 'sound_id'
   the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::dhalsim_stand_light_kick(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_input_bit(player, (curr_input_facing & 2u) != 0u, 34, 0u, 1u, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* Dhalsim's standing medium kick: step 2 toward the opponent (curr_input_facing bit 0), else 3; sound variant 1. 'sound_id'
   the sound request's id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::dhalsim_stand_medium_kick(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_input_bit(player, (curr_input_facing & 1u) == 0u, 34, 2u, 3u, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* Dhalsim's standing heavy kick: step 4 toward the opponent, else 5; sound variant 2. 'sound_id' the sound request's id it
   leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::dhalsim_stand_heavy_kick(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_input_bit(player, (curr_input_facing & 1u) == 0u, 34, 4u, 5u, 2u, sound_id, sound_pan, third, kept_pointer);
}

/* Dhalsim's standing normal (dhalsim::normal_state's ACTION_STAND) by the action phase (the table at
   0x08B8EE): the punch, the kick. 'frame_word' the dispatch entry, then the frame word the step leaves (the
   original's D1). */
void dhalsim_normal_stand(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, dhalsim_normal_stand_table[action_phase / 2u]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		dhalsim::normal_stand_punch(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		dhalsim::normal_stand_kick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* M. Bison's standing punches by strength (the table at 0x08C96A, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void dictator_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, dictator_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		dictator(player).stand_light_punch(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		dictator(player).stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		dictator(player).stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(dictator_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* M. Bison's standing kicks by strength (the table at 0x08CA4E, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void dictator_stand_kick_pick(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, dictator_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		dictator(player).stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		dictator(player).stand_medium_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		dictator(player).stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(dictator_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

namespace {

/* A slide move by its substate, shared by the original's two copies (dictator_slide and
   old_dictator_slide): each has its own jump table (jump_table at jump_table_address) and its own
   speeds and decelerations for slide_move_launch. The index keeps 'substate_word's high byte. 'frame_word' the jump word, then
   the frame word the slide substate leaves (the original's D1). 'loader_facing' the facing the loader leaves (the
   original's D2). 'push_scratch' the push separation leftover (the original's D3). 'overlap_flag' whether the push
   boxes overlapped (the original's D4). 'anim_loader' the animation loader's address (the original's A4).
   'substate_word' the word whose high byte the substate index keeps (the original's D0). */
void slide_move(const uint16_t *jump_table, uint32_t jump_table_address, const uint16_t *speeds, const uint16_t *decelerations, uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((substate_word & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, jump_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case 0:
		anim_loader = player_methods(p_player).slide_move_start(frame_word, loader_facing);
		return;
	case 2:
		frame_word = player_methods(p_player).slide_move_launch(speeds, decelerations, substate, frame_word);
		return;
	case 4:
		player_methods(p_player).slide_move_stop(frame_word, loader_facing);
		return;
	case 6:
		slide_move_end(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(jump_table_address + (int16_t)frame_word);
	}
}

} /* namespace */

/* M. Bison's slide (dictator::normal_crouch's, by the crouching normal's action step) by its substate (the
   table at 0x08CDA8): its start, launch, stop and end. 'substate_word' the word whose high byte the substate index keeps (the original's D0). */
void dictator_slide(uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	slide_move(dictator_slide_table, dictator_slide_table_ADDRESS, slide_move_launch_vel_x, slide_move_launch_accel_x, substate_word, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);
}

/* Steps the substate and starts the slide's animation (group 0x4A) at the step the strength gives (the
   action_anim_sel halved). 'group_word' low word: the animation's group (the original's D1). 'loader_facing' low
   byte: the facing the loader leaves (the original's D2). 'anim_loader' the loader's address (the original's A4). */
uint32_t player_methods::slide_move_start(uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	uint32_t anim_group = 0x4Au;
	cycles(66);
	set_animation(player, action_step, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* On a marked frame (the low byte of anim_frame) steps the substate and sets the slide's speed and
   deceleration by its strength from the tables given, toward the facing (negated facing left); then
   advances the animation. The index keeps 'substate_word's high byte. 'substate_word' the word whose high byte the strength
   index keeps (the original's D0). */
uint32_t player_methods::slide_move_launch(const uint16_t *speeds, const uint16_t *decelerations, uint16_t substate_word, uint32_t frame_word)
{
	uint32_t frame_copy = frame_word;
	uint32_t ignored = 0;

	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 22 : 20);
	if (mark != 0u)
	{
		player->substate += 2u;
		const uint16_t strength_x2 = (uint16_t)(((substate_word & ~0xFFu) | player->action_anim_sel) * 2u);
		player->vel_x = speeds[(int16_t)strength_x2 / 2];
		player->accel_x = decelerations[(int16_t)strength_x2 / 2];
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 98 : 96);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	anim::advance(player, frame_copy, ignored);
	return frame_copy;
}

/* Slows the slide (apply_friction_x_stop) and, stopped, steps the substate and moves the animation on to
   its next record (0x18 bytes on). 'positive_mask' the positive mask the friction leaves (the original's D1).
   'kept_sign' the sign the friction keeps (the original's D2). */
void player_methods::slide_move_stop(uint32_t &positive_mask, uint32_t &kept_sign)
{
	positive_mask = 0;
	kept_sign = 0;
	cycles(18);
	bool zero = false;
	apply_friction_x_stop(positive_mask, kept_sign, zero);
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x != 0u) ? 22 : 24);
	if (vel_x == 0u)
	{
		player->substate += 2u;
		const rom_ptr<struct anim_record> anim_record = rom_pointer(player->anim_ptr + 0x18u);
		player->anim_ptr = address_of(anim_record);
		player->anim_frames_left = anim_record->duration;
		player->anim_frame = anim_record->frame;
		cycles(96);
	}
	cycles(16);
}

/* Advances the animation; at its end (anim_frame negative) goes back to the crouch, the computer's
   (clearing its attack and projectile requests) or the human's. 'frame_word' the frame word the advance or the
   crouch leaves (the original's D1). 'push_scratch' the push separation's scratch the crouch leaves (the original's
   D3). 'overlap_flag' whether the push boxes overlapped, left by the crouch (the original's D4). */
void slide_move_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const int16_t anim_frame = (int16_t)p_player->anim_frame;
	cycles(anim_frame >= 0 ? 22 : 20);
	if (anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(10);
	const uint8_t human_controlled = p_player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled == 0u)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, ignored, anim_loader, p_player);
		return;
	}
	cycles(12);
	loader_facing = human_neutral_crouch(frame_word, push_scratch, overlap_flag, ignored, anim_loader, p_player);
}

/* Advances the animation on a frame without a mark (the low byte of anim_frame), applies friction and,
   once the player lands (floor_clamp), steps the substate, clears the air state and requests the paired
   sound. 'frame_word' the ground gap, then the frame word the advance leaves (the original's D1). */
void landing_clamp_air_state_pair_sound(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool airborne = false;
	uint32_t ignored = 0;

	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark != 0u) ? 22 : 20);
	if (mark == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
	cycles(airborne ? 10 : 8);
	if (airborne)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(42);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

namespace {

/* landing_clamp_air_state_pair_sound's landing that also leaves one frame of the animation and advances it
   before the sound. The original's copies differ in two tests' cycles: the mark test when advancing and
   floor_clamp's when landed take 4 more in the copies with long_tests. 'frame_word' the ground gap, then the frame
   word the advance leaves (the original's D1). */
void landing_air_state_advance_pair_sound(ram_ptr<struct player> player, bool long_tests, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool airborne = false;
	uint32_t ignored = 0;

	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark != 0u) ? 22 : (long_tests ? 24 : 20));
	if (mark == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
	cycles(airborne ? 10 : (long_tests ? 12 : 8));
	if (airborne)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->anim_frames_left = 1u;
	cycles(66);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

} /* namespace */

/* anim::advance_or_return_neutral as the original has it again in several characters' code, with 20
   cycles in place of 24 on the advancing path: advances the animation, or at its end (anim_frame
   negative) returns to neutral with D2 clear. 'frame_word' the frame word the advance leaves, in its low word (the
   original's D1). 'loader_facing' the facing the loader leaves on the return to neutral (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void advance_or_return_neutral_copy(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	const int16_t anim_frame = (int16_t)p_player->anim_frame;
	cycles(anim_frame < 0 ? 22 : 20);
	if (anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, p_anim_record);
}

/* anim::advance_or_return_neutral_b as the original has it again in several characters' code (Cammy's, the
   new and old, Guile's, Fei Long's, M. Bison's, Zangief's and others'), with 10 cycles in place of 12 on the
   returning path: advances the animation, or at its end returns to neutral with D2 clear. 'frame_word' the frame
   word the advance leaves, in its low word (the original's D1). 'loader_facing' the facing the loader leaves on the
   return to neutral (the original's D2). 'frames_left' the scratch the return to neutral leaves (the original's
   D3). 'throw_reach' the push separation's overlap the return to neutral leaves (the original's D4). 'anim_loader'
   the animation loader entry the neutral leaves (the original's A4). */
void advance_or_return_neutral_b_copy(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;
	const int16_t anim_frame = (int16_t)p_player->anim_frame;
	cycles(anim_frame >= 0 ? 22 : 20);
	if (anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* landing_clamp_air_state_pair_sound's landing that also leaves one frame of the animation and advances
   it. 'frame_word' the ground gap, then the frame word the advance leaves (the original's D1). */
void landing_clamp_air_state_advance_pair_sound(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	landing_air_state_advance_pair_sound(player, true, frame_word, sound_pan, third, anim_record, kept_pointer);
}

/* Applies friction, steps the state variant while the player falls (vel_y negative) and advances the
   animation, D1's low word only. 'frame_word' low word: the frame word of the record left (the original's D1).
   'anim_record' the animation record gone on to (the original's A0). */
void friction_variant_and_advance(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		player->state_variant += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* place_from_opponent_frame with Vega's table. 'new_y' low word: the new
   y (the original's D1). */
void claw_player_place_from_opponent_frame(ram_ptr<struct player> player_2, uint32_t &new_y, ram_ref<struct player> p_player)
{
	place_from_opponent_frame(claw_cpu_player_place_from_opponent_frame_data_2, player_2, new_y, p_player);
}

/* Cammy's normal by the action step (the table at 0x092660): steps 0 to 5 her plain normals, 6
   (cammy::STEP_THROW) her kick throw. The index keeps the high byte of 'action_phase' (the original's D0).
   'frame_word' the dispatch entry, then the frame word the step leaves (the original's D1). */
void cammy_normal_step(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, cammy_normal_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		cammy::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		cammy::kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_normal_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Places player_2 by its opponent for the pose it holds, from Cammy's table (place_from_opponent_frame);
   D1's low word gets the new y, p_player the opponent. 'new_y' low word: the new y (the original's D1). */
void cammy_player_place_from_opponent_frame(ram_ptr<struct player> player_2, uint32_t &new_y, ram_ref<struct player> p_player)
{
	place_from_opponent_frame(cammy_cpu_player_place_from_opponent_frame_data_2, player_2, new_y, p_player);
}

namespace {

/* Cammy's kick throw's leap (cammy::KICK_THROW_LEAP of the table at 0x0929AC; the old Cammy's copy with old):
   advances the animation; until the frame's mark (the low byte of anim_frame) keeps her placed by the
   opponent (cammy_player_place_from_opponent_frame, the old one's own copy old_cammy_throw_place_by_opponent).
   On the mark steps the substate and leaps (x speed 0x100 toward the facing, y 0x400, gravity 0x70) with
   her voice (0xA9, side 0x17F). 'frame_word' the frame word the advance leaves, then the voice's sound id (the
   original's D1). */
void cammy_throw_leap(ram_ptr<struct player> player, bool old, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 22 : 20);
	if (mark == 0u)
	{
		cycles(10);
		if (old)
		{
			frame_word = player_methods(player).old_cammy_throw_place_by_opponent(frame_word);
		}
		else
		{
			cammy_player_place_from_opponent_frame(player, frame_word, ignored);
		}
		return;
	}
	player->substate += 2u;
	player->vel_x = 0x100;
	player->vel_y = 0x400;
	player->accel_x = 0;
	player->accel_y = 0x70;
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 102 : 100);
	if (facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	frame_word = 0x17F00A9u;
	cycles(22);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

} /* namespace */

/* Cammy's kick throw's leap (cammy_throw_leap). 'frame_word' the frame word the advance leaves, then the voice's
   sound id (the original's D1). */
void player_methods::cammy_kick_throw_leap(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cammy_throw_leap(player, false, frame_word, sound_pan, third, kept_pointer);
}

/* Cammy's kick throw's landing (cammy::KICK_THROW_LAND of the table at 0x0929AC; the old Cammy's code has it
   again): advances the animation except on mark 2, applies friction and, falling, once she lands
   (floor_clamp) steps the substate, leaves one frame of the animation and advances it. 'frame_word' the ground gap,
   then the frame word the advance leaves, handed back (the original's D1). */
uint32_t player_methods::cammy_kick_throw_land(uint32_t frame_word)
{
	uint32_t anim_record = 0;
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 2u) ? 26 : 24);
	if (mark != 2u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		cycles(18);
		bool airborne = false;
		{ uint32_t ignored = 0, scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_word, anim_record);
			return frame_word;
		}
	}
	cycles(16);
	return frame_word;
}

/* landing_clamp_air_state_advance_pair_sound's copy in Cammy's code, with the shorter tests. 'frame_word' the ground
   gap, then the frame word the advance leaves (the original's D1). */
void player_methods::cammy_landing_clamp_air_state_advance_pair_sound(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	landing_air_state_advance_pair_sound(player, false, frame_word, sound_pan, third, anim_record, kept_pointer);
}

/* Cammy's win pose by its state variant (the table at 0x093928): the start, the animation and the final pose.
   'selector' the word whose high byte the variant index keeps (the original's D0). 'frame_word' the dispatch
   entry, then the frame word the pose leaves (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void cammy_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, cammy_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case cammy::WIN_POSE_START:
		cammy::win_pose_start(player, frame_word, loader_facing, anim_loader, anim_record);
		return;
	case cammy::WIN_POSE_ANIMATE:
		cammy(player).win_pose_animate(variant, frame_word, anim_record);
		return;
	case cammy::WIN_POSE_FINAL:
		cammy(player).win_pose_final(variant, frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(cammy_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* anim::advance_keep_frame_word as Cammy's win pose has it again (her first pose, the first entry of the
   table at 0x0939C4), with 26 cycles in place of 10 before the advance: advances the animation. 'frame_word' low word: the
   frame word of the record left (the original's D1). */
void cammy_win_pose_advance(ram_ptr<struct actor> actor, uint32_t &frame_word, uint32_t &p_anim_record)
{
	cycles(26);
	anim::advance(actor, frame_word, p_anim_record);
}

/* Cammy's second win pose (the second entry of the table at 0x0939C4): advances the animation; a negative mark (the
   low byte of anim_frame, signed) moves her by it toward the facing; then clears the mark. 'frame_word' low word:
   the frame word of the record left (the original's D1). */
void player_methods::cammy_win_pose_advance_nudge(uint32_t &frame_word, uint32_t &p_anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((int8_t)mark >= 0 ? 22 : 20);
	if ((int8_t)mark < 0)
	{
		uint16_t nudge = (uint16_t)(int8_t)mark;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 26 : 24);
		if (facing == 0u)
		{
			nudge = (uint16_t)(0u - nudge);
			cycles(4);
		}
		player->pos_x += nudge;
		cycles(16);
	}
	const uint8_t mark_now = (uint8_t)player->anim_frame;
	cycles((mark_now == 0u) ? 22 : 20);
	if (mark_now != 0u)
	{
		player->anim_frame &= 0xFF00u;
		cycles(16);
	}
	cycles(16);
}

/* T. Hawk's win pose by its state variant (the table at 0x094F78): the start, the animation (the original's own
   copy of anim::advance_keep_frame_word) and the final pose. 'selector' the word whose high byte the variant index
   keeps (the original's D0). 'frame_word' the dispatch entry, then the frame word the pose leaves (the original's
   D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void hawk_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, hawk_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case hawk::WIN_POSE_START:
		hawk(player).win_pose_start(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case hawk::WIN_POSE_ANIMATE:
		anim::advance_keep_frame_word(player, frame_word, anim_record);
		return;
	case hawk::WIN_POSE_FINAL:
		hawk(player).win_pose_final(variant, frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(hawk_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* T. Hawk's final win pose once done (hawk::FINAL_DONE, entry 4 of the table at 0x09501C): does nothing. */
void hawk_win_pose_hold(void)
{
	cycles(16);
}

/* Fei Long's standing punches by strength (the table at 0x095740, by the action_anim_sel). 'sound_id' the dispatch
   entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void player_methods::fei_stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		fei(player).normal_near_far_a(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		fei(player).punch_throw_attempt(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		fei(player).punch_throw_attempt_b(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(fei_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Places the thrower by the opponent for the pose it holds, from Fei Long's table (place_by_opponent):
   returns 'placed_pos' with the new y in its low word. 'placed_pos' the placed x, then the placed y, handed back (the
   original's D1). */
uint32_t fei_throw_place_by_opponent(uint32_t placed_pos, ram_ptr<struct player> player)
{
	return place_by_opponent(fei_cpu_player_place_from_opponent_frame_data_2, placed_pos, player);
}

/* Fei Long's win pose start: the latched facing, then pose 0 or 1 of group 0x40 (win_pose_pick; the link
   forcing it: pose 0). 'group_word' the animation group, left in its low word (the original's D1). 'pose_mask' the
   win pose's random mask, then the facing the loader leaves (the original's D2). */
void player_methods::fei_win_pose_start(uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	player->facing = player->facing_latch;
	win_pose_pick(player, 68, 0x40u, 0u, group_word, pose_mask, anim_record, anim_loader);
}

namespace {

/* The start of Fei Long's and Dee Jay's win pose frames: on the final fight's second round won, with the
   scene's cue at 2, steps the state variant on (to the final win); marks the pose begun and the
   knockdown latch; returns the frame's sound mark (the low byte of anim_frame). */
uint8_t win_pose_frame_mark(ram_ptr<struct player> player)
{
	const uint8_t rounds_won = player->rounds_won;
	cycles((rounds_won != 2u) ? 26 : 24);
	if (rounds_won == 2u)
	{
		const uint8_t final_fight = ladder_final_fight;
		cycles((final_fight == 0u) ? 22 : 20);
		if (final_fight != 0u)
		{
			const uint8_t cue = scene_cue;
			cycles((cue != 2u) ? 26 : 24);
			if (cue == 2u)
			{
				player->state_variant += 2u;
				cycles(16);
			}
		}
	}
	win_pose_begun = 1u;
	player->knockdown_latch = 1u;
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((mark == 0u) ? 54 : 52);
	return mark;
}

} /* namespace */

/* Fei Long's win pose frame (win_pose_frame_mark): on a frame with a sound mark clears it and requests his
   voice, 0x46 (mark 0x45), 0x175 (mark 0x46) or 0xA2 (any other); then advances the animation. 'frame_word' the
   voice's sound id, then the frame word the advance leaves (the original's D1). */
void player_methods::fei_win_pose_step(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t mark = win_pose_frame_mark(player);
	if (mark == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = 0x460046u;
	cycles((mark == 0x45u) ? 30 : 28);
	if (mark != 0x45u)
	{
		frame_word = 0x1750175u;
		cycles((mark == 0x46u) ? 30 : 28);
		if (mark != 0x46u)
		{
			frame_word = 0xA200A2u;
			cycles(12);
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(34);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Applies friction and, falling, once the player lands (floor_clamp) steps the substate, requests sound
   variant 1, clears the air state, leaves one frame of the animation and advances it. Else advances the
   animation until a negative mark (the low byte of anim_frame, signed), where it holds. 'frame_word' the ground gap,
   then the frame word the advance leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void landing_clamp_land(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		cycles(18);
		bool airborne = false;
		{ uint32_t ignored = 0, scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			cycles(38);
			sound_req_variant(1u, player, frame_word, sound_pan, third, kept_pointer);
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(42);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	const uint8_t mark = (uint8_t)player->anim_frame;
	cycles((int8_t)mark >= 0 ? 22 : 20);
	if ((int8_t)mark >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* Dee Jay's win pose by its state variant (the table at 0x0980F4): the start, then the frames. 'selector' the
   word whose high byte the variant index keeps (the original's D0). 'frame_word' the dispatch entry, then the frame
   word the pose leaves (the original's D1). */
void deejay_win_pose(uint16_t selector, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, deejay_win_pose_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case deejay::WIN_POSE_START:
		player_methods(player).deejay_win_pose_start(frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case deejay::WIN_POSE_STEP:
		player_methods(player).deejay_win_pose_step(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	default:
		invalid_jump(deejay_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Dee Jay's win pose start: the latched facing, then pose 0 or 1 of group 0x40 (win_pose_pick; the link
   forcing it: pose 1). 'group_word' the animation group, left in its low word (the original's D1). 'pose_mask' the
   win pose's random mask, then the facing the loader leaves (the original's D2). */
void player_methods::deejay_win_pose_start(uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	player->facing = player->facing_latch;
	win_pose_pick(player, 68, 0x40u, 1u, group_word, pose_mask, anim_record, anim_loader);
}

/* Dee Jay's win pose frame (win_pose_frame_mark): on a frame with a sound mark clears it and requests his
   voice, 0x1B4 (mark 1), 0x1B6 (mark 2) or else one of 0x1FD and its pair at random; then advances the
   animation. 'frame_word' the voice's sound id, then the frame word the advance leaves (the original's D1). */
void player_methods::deejay_win_pose_step(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t mark = win_pose_frame_mark(player);
	if (mark == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	uint32_t voice = 0x1B401B4u;
	cycles((mark == 1u) ? 30 : 28);
	if (mark != 1u)
	{
		voice = 0x1B601B6u;
		cycles((mark == 2u) ? 30 : 28);
		if (mark != 2u)
		{
			cycles(18);
			uint32_t ignored = 0;
			bool zero = false;
			const uint32_t random = rng(ignored, zero);
			voice = 0x1FD01FDu;
			cycles((random & 1u) == 0u ? 32 : 30);
			if ((random & 1u) != 0u)
			{
				voice = (voice << 16) | (voice >> 16);    /* (the same either way: its halves are equal) */
				cycles(4);
			}
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(34);
	sound_req_player_saved(player, voice, sound_pan, third, kept_pointer);
	cycles(10);
	frame_word = voice;
	anim::advance(player, frame_word, anim_record);
}

namespace {

/* Loads the high byte of the speed select timer from a character's table of timers (bytes) by the
   strength (the action_anim_sel halved); returns the table's address (the original's A0). */
uint32_t anim_timer_load(ram_ptr<struct player> player, const uint8_t *timers, uint32_t timers_address)
{
	const uint16_t strength_x2 = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timers[strength_x2 >> 1] & 0xFFu) << 8u);
	cycles(70);
	return timers_address;
}

} /* namespace */

/* Ken's timers (anim_timer_load, the table at 0x0981B2). */
uint32_t player_methods::ken_player_anim_timer_load(void)
{
	return anim_timer_load(player, ken_player_anim_timer_load_data, ken_player_anim_timer_load_data_ADDRESS);
}

/* Chun-Li's timers (anim_timer_load). */
uint32_t player_methods::chun_player_anim_timer_load(void)
{
	return anim_timer_load(player, chun_player_anim_timer_load_data, chun_player_anim_timer_load_data_ADDRESS);
}

/* Dhalsim's timers (anim_timer_load). */
uint32_t player_methods::dhalsim_player_anim_timer_load(void)
{
	return anim_timer_load(player, dhalsim_player_anim_timer_load_data, dhalsim_player_anim_timer_load_data_ADDRESS);
}

/* The old Chun-Li's timers (anim_timer_load). */
uint32_t player_methods::old_chun_player_anim_timer_load(void)
{
	return anim_timer_load(player, old_chun_player_anim_timer_load_data, old_chun_player_anim_timer_load_data_ADDRESS);
}

/* The old Dhalsim's timers (anim_timer_load). */
uint32_t player_methods::old_dhalsim_player_anim_timer_load(void)
{
	return anim_timer_load(player, old_dhalsim_player_anim_timer_load_data, old_dhalsim_player_anim_timer_load_data_ADDRESS);
}

/* The old Ryu's and old Ken's normal by the action step (character 0, Ryu: the table at 0x098CD4; any
   other: its second table): steps 0 to 5 the plain normals, 6 (old_ryu::STEP_THROW) the throw (Ryu's punch
   throw, Ken's kick throw old_ken_kick_throw). The index keeps the high byte of 'phase' (the original's D0).
   'frame_word' the dispatch entry, then the frame word the step leaves (the original's D1). 'throw_reach' the push
   separation's overlap, passed through (the original's D4). */
void old_ryu_normal_step(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	const uint8_t character = p_player->character;
	cycles((character != CHAR_RYU) ? 38 : 36);
	if (character != CHAR_RYU)
	{
		set_low_word(frame_word, old_ryu_normal_step_table_2[(int16_t)step_x2 / 2]);
		cycles(28);
		switch (step_x2)
		{
		case 12:
			old_ken_kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case 0:
		case 2:
		case 4:
		case 6:
		case 8:
		case 10:
			old_ryu::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_ryu_normal_step_table_2_ADDRESS + (int16_t)frame_word);
		}
	}
	else
	{
		set_low_word(frame_word, old_ryu_normal_step_table[(int16_t)step_x2 / 2]);
		cycles(28);
		switch (step_x2)
		{
		case 12:
			old_ryu::throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case 0:
		case 2:
		case 4:
		case 6:
		case 8:
		case 10:
			old_ryu::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_ryu_normal_step_table_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* The old Ken's kick throw by its substate (the table at 0x098DA0; Ken's substates, ken::KICK_THROW_*): the
   start, the animation's steps at frame zero, the flight and hit, the landing, and the return to neutral turned
   round. The index keeps the high byte of 'step_x2' (the original's D0). 'frame_word' the dispatch entry, then the
   frame word the substate leaves (the original's D1). 'throw_reach' the hit's damage, or the push overlap the
   neutral leaves (the original's D4). 'anim_loader' the throw's effect object, or the animation loader entry the
   neutral leaves (the original's A4). */
void old_ken_kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ken_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ken::KICK_THROW_START:
		ken(p_player).kick_throw_start_h2(frame_word, loader_facing, anim_loader);
		return;
	case ken::KICK_THROW_WAIT:
		frame_word = anim::advance_step_at_frame_zero_keep_frame_word_h2(frame_word, p_player);
		return;
	case ken::KICK_THROW_HIT:
		player_methods(p_player).old_ken_kick_throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case ken::KICK_THROW_LAND:
		player_methods(p_player).old_ken_kick_throw_land(frame_word, anim_loader);
		return;
	case ken::KICK_THROW_END:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_ken_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's flight: moves the thrower (integrate_motion) and, falling, clamps it to the floor. On a
   frame without a mark advances the animation; on a negative mark clears it and requests the throw's sound
   (0x68, side 0x13E, panned 0x80); on a positive one steps the substate and hits the opponent
   (hit_apply: reaction 0, the side away from the facing, strength 0xB). 'frame_word' the ground gap and the hit's
   side on the way, then the frame word the advance leaves (the original's D1). 'hit_class' the sound request's pan,
   then the hit's strength 0xB (the original's D2). 'third' the sound request's third longword, its pan 0x80 in the
   low word (the original's D3). 'damage' the hit's damage (the original's D4). 'effect_object' the throw's
   effect object, handed to the sound request and the hit (the original's A4). */
void player_methods::old_ken_kick_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	cycles(18);
	integrate_motion(player);    /* (the original has its own copy) */
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		cycles(18);
		bool airborne = false;
		{ uint32_t ignored = 0, scratch = 0; floor_clamp(player, ignored, frame_word, airborne); }
	}
	uint32_t anim_record = 0;
	const uint8_t mark = (uint8_t)player->anim_frame;
	const bool negative = mark >> 7;
	cycles((mark == 0u) ? 22 : 20);
	if (mark == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(negative ? 10 : 8);
	if (negative)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x13E0068u;
		set_low_word(third, 0x80u);
		cycles(54);
		sound_req_object_panned(address_of(player), frame_word, hit_class, third, effect_object);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint8_t hit_reaction_major = 0u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	hit_class = 0xBu;
	cycles(62);
	hit_apply(hit_reaction_major, frame_word, hit_class, damage, anim_record, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The old Ken's kick throw's landing (ken::KICK_THROW_LAND): moves the thrower and, falling, once it lands
   (floor_clamp) steps the substate and spawns object 0x36 once (camera_shake_spawn_8_frames). Only the low word of the
   ground gap is handed back. 'p_ground_gap' low word: the ground gap (the original's D1). 'p_object' the object
   camera_shake_spawn_8_frames leaves (the original's A4). */
void player_methods::old_ken_kick_throw_land(uint32_t &p_ground_gap, uint32_t &p_object)
{
	uint32_t ground_gap = p_ground_gap;
	cycles(18);
	integrate_motion(player);    /* (the original has its own copy) */
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y >= 0 ? 22 : 20);
	if (vel_y < 0)
	{
		cycles(18);
		bool airborne = false;
		{ uint32_t ignored = 0, scratch = 0; floor_clamp(player, ignored, ground_gap, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			cycles(36);
			uint32_t ignored = 0;
			camera_shake_spawn_8_frames(ignored, p_object);
		}
	}
	cycles(16);
	set_low_word(p_ground_gap, ground_gap);
}

/* The old E. Honda's standing light kick: step 3, or 0 within 0x39 of the opponent, with sound variant 0. 'sound_id' the sound request's
   id it leaves (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void player_methods::old_honda_stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach(player, 3u, 0u, 0x39u, 0u, sound_id, sound_pan, third, kept_pointer);
}

/* The old E. Honda's standing medium kick: step 4, or within 0x46 of the opponent 6 (1 without a direction
   other than down), with sound variant 1. 'sound_id' the sound request's id it leaves (the original's D1). 'sound_pan' the sound
   request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void player_methods::old_honda_stand_medium_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	step_by_reach_and_direction(player, curr_input, 4u, 6u, 1u, 0x46u, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* The old E. Honda's standing heavy kick: with a direction other than down, the throw of kind 2 first (taken:
   old_honda::STEP_KICK_THROW); else step 5, or 2 within 0x46 of the opponent, with sound variant 2. */
void player_methods::old_honda_stand_heavy_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!throw_taken(player, curr_input & THROW_DIRECTIONS, 2u, old_honda::STEP_KICK_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		step_by_reach(player, 5u, 2u, 0x46u, 2u, sound_id, sound_pan, third, kept_pointer);
	}
}

/* The old Blanka's standing kick by the action step (old_blanka::normal_stand's kick; the table at 0x09ACD2:
   steps 0 to 5 all lead on to old_blanka::normal_plain, which gets the step doubled). 'phase_word' the word whose
   high byte the step index keeps (the original's D0). 'frame_word' the dispatch entry, then the frame word the step
   leaves (the original's D1). 'throw_reach' the push separation's overlap, passed through (the original's D4). */
void old_blanka_stand_kick_step(uint16_t phase_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase_word & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_blanka_stand_kick_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		break;
	default:
		invalid_jump(old_blanka_stand_kick_step_table_ADDRESS + (int16_t)frame_word);
	}
	old_blanka::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The same for the old Blanka's crouching normals (old_blanka::normal_crouch), steps 0 to 2 (the table at
   0x09ACFC). 'phase_word' the word whose high byte the step index keeps (the original's D0). 'frame_word' the
   dispatch entry, then the frame word the step leaves (the original's D1). 'throw_reach' the push separation's
   overlap, passed through (the original's D4). */
void old_blanka_crouch_step(uint16_t phase_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase_word & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_blanka_crouch_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_blanka_crouch_step_table_ADDRESS + (int16_t)frame_word);
	}
	old_blanka::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The old Blanka's landing: runs the landing recovery (old_blanka::roll_land_pose) and, once it
   reports done (zero), returns the player to neutral. 'frames_left' the recovery's scratch, handed to the return to
   neutral (the original's D3). */
void old_blanka_landing_to_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(18);
	bool done = false;
	old_blanka(pointer_to(p_player)).roll_land_pose(frame_word, loader_facing, frames_left, anim_record, anim_loader, done);
	cycles((!done) ? 10 : 8);
	if (!done)
	{
		cycles(16);
		return;
	}
	cycles(12);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

namespace {

/* Says whether the player's y is near the floor line 0x28: within 0x30 above it when falling (vel_y
   negative), within rising_reach when not. */
bool near_ground(ram_ptr<struct player> player, uint16_t rising_reach)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	const int16_t vel_y = (int16_t)player->vel_y;
	cycles(vel_y < 0 ? 42 : 40);
	if (vel_y < 0)
	{
		cycles((height < 0x30u) ? 18 : 16);
		cycles(20);
		return height < 0x30u;
	}
	cycles((height < rising_reach) ? 18 : 16);
	if (height < rising_reach)
	{
		cycles(20);
		return true;
	}
	cycles(10);
	cycles(20);
	return false;
}

} /* namespace */

/* Says whether the player is near the floor: within 0x30 of it falling, 0x20 not (near_ground; 0x0843B8
   holds the same C). */
bool player_ground_proximity_test(ram_ptr<struct player> player)
{
	return near_ground(player, 0x20u);
}

/* Says whether the player is within 0x30 of the floor, falling or not (near_ground). */
bool player_ground_proximity_test_30(ram_ptr<struct player> player)
{
	return near_ground(player, 0x30u);
}

/* The old Dhalsim's standing light kick: step 1, or 0 within 0x33 of the opponent, with sound variant 0. 'frame_word' the frame word,
   saved around the sound request (the original's D1). 'loader_facing' saved around the sound request (the original's
   D2). 'third' the sound request's third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound
   request (the original's A4). */
void player_methods::old_dhalsim_stand_light_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	step_by_reach(player, 1u, 0u, 0x33u, 0u, frame_word, loader_facing, third, anim_loader);
}

/* The old Dhalsim's standing medium kick: step 3, or 2 within 0x38 of the opponent, with sound variant 1. 'frame_word' the frame word,
   saved around the sound request (the original's D1). 'loader_facing' saved around the sound request (the original's
   D2). 'third' the sound request's third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound
   request (the original's A4). */
void player_methods::old_dhalsim_stand_medium_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	step_by_reach(player, 3u, 2u, 0x38u, 1u, frame_word, loader_facing, third, anim_loader);
}

/* The old Dhalsim's standing heavy kick: step 5, or 4 within 0x42 of the opponent, with sound variant 2. 'frame_word' the frame word,
   saved around the sound request (the original's D1). 'loader_facing' saved around the sound request (the original's
   D2). 'third' the sound request's third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound
   request (the original's A4). */
void player_methods::old_dhalsim_stand_heavy_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	step_by_reach(player, 5u, 4u, 0x42u, 2u, frame_word, loader_facing, third, anim_loader);
}

/* The old Dhalsim's crouching light punch: step 1, or 0 within 0x2F of the opponent, with sound variant 0. 'frame_word' the frame word,
   saved around the sound request (the original's D1). 'loader_facing' saved around the sound request (the original's
   D2). 'third' the sound request's third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound
   request (the original's A4). */
void player_methods::old_dhalsim_crouch_light_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	step_by_reach(player, 1u, 0u, 0x2Fu, 0u, frame_word, loader_facing, third, anim_loader);
}

/* The old Dhalsim's crouching medium punch: step 3, or 2 within 0x2F of the opponent, with sound variant 1. 'frame_word' the frame word,
   saved around the sound request (the original's D1). 'loader_facing' saved around the sound request (the original's
   D2). 'third' the sound request's third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound
   request (the original's A4). */
void player_methods::old_dhalsim_crouch_medium_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	step_by_reach(player, 3u, 2u, 0x2Fu, 1u, frame_word, loader_facing, third, anim_loader);
}

/* The old Dhalsim's crouching heavy punch: step 4 with sound variant 2. 'frame_word' the frame word, saved around the sound request (the
   original's D1). 'loader_facing' saved around the sound request (the original's D2). 'third' the sound request's
   third word, left 0x120 (the original's D3). 'anim_loader' saved around the sound request (the original's A4). */
void player_methods::old_dhalsim_crouch_heavy_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->action_step = 4u;
	cycles(30);
	sound_req_variant(2u, player, frame_word, loader_facing, third, anim_loader);
}

/* The old M. Bison's standing punches by strength (the table at 0x0A02C4, by the action_anim_sel). 'sound_id' the
   jump word from the table, then handed to the strength's handler (the original's D1). 'sound_pan' handed to the
   strength's handler (the original's D2). 'third' handed to the strength's handler (the original's D3).
   'kept_pointer' handed to the strength's handler (the original's A4). */
void old_dictator_stand_punch_pick(uint8_t curr_input, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_dictator_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		old_dictator(player).stand_light_punch(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		old_dictator(player).stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		old_dictator(player).stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_dictator_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The old M. Bison's standing kicks by strength (the table at 0x0A03A8, by the action_anim_sel). 'sound_id' the jump
   word from the table, then handed to the strength's handler (the original's D1). 'sound_pan' handed to the
   strength's handler (the original's D2). 'third' handed to the strength's handler (the original's D3).
   'kept_pointer' handed to the strength's handler (the original's A4). */
void old_dictator_stand_kick_pick(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_dictator_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		old_dictator(player).stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		old_dictator(player).stand_medium_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		old_dictator(player).stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(old_dictator_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The old M. Bison's slide move (old_dictator.cpp's): dictator_slide's code, which the original has again
   here with its own jump table (0x0A068A) and its own speeds and decelerations. 'action_phase' its high byte kept in
   the substate index (the original's D0). */
void old_dictator_slide(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	slide_move(old_dictator_slide_table, old_dictator_slide_table_ADDRESS, slide_move_launch_b_vel_x, slide_move_launch_b_accel_x, action_phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);
}

/* The old Cammy's normal by the action step (the table at 0x0A4456): steps 0 to 5 her plain normals, 6
   (old_cammy::STEP_THROW) her kick throw (cammy_normal_step's code with the old Cammy's). The index keeps the high
   byte of 'action_phase' (the original's D0). 'frame_word' the jump word from the table, then the frame word the
   handler leaves (the original's D1). */
void old_cammy_normal_step(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_cammy_normal_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		old_cammy::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		old_cammy::kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_cammy_normal_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The old Cammy's placing by the opponent: fei_throw_place_by_opponent with Cammy's table (place_by_opponent); returns 'new_y' with the new y in its low
   word. 'new_y' its low word replaced by the new y in the result (the original's D1). */
uint32_t player_methods::old_cammy_throw_place_by_opponent(uint32_t new_y)
{
	return place_by_opponent(cammy_cpu_player_place_from_opponent_frame_data_2, new_y, player);
}

/* The old Cammy's kick throw's leap (cammy_throw_leap). 'frame_word' the frame word the animation step leaves
   (low word), then the voice's sound id (the original's D1). */
void player_methods::old_cammy_kick_throw_leap(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cammy_throw_leap(player, true, frame_word, sound_pan, third, kept_pointer);
}

/* Adds 3 to the action step while the player moves (vel_x not zero): the moving version of the normal. The
   original has it in the old Fei Long's and the old Dee Jay's code (0x0976B4 and 0x095ADC hold the same C). */
void step_bump_if_moving(ram_ptr<struct player> player)
{
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 22 : 20);
	if (vel_x != 0u)
	{
		player->action_step += 3u;
		cycles(16);
	}
	cycles(16);
}

/* The old Fei Long's normal by the substate (the table at 0x0A65EE): its start (the normal's animation
   from the table at 0x0A6610, action_animation_start's code which the original has again here), then
   its animation. The index keeps the high byte of 'step_x2' (the original's D0). 'group_word' the jump word from the
   table, then the animation group word the handler leaves (the original's D1). 'throw_reach' the push separation
   leftover, handed on to the neutral (the original's D4). */
void old_fei_normal_plain(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, old_fei_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case old_fei::NORMAL_START:
		action_animation_start(character_shared_action_phase_animation_start_substate_arm_data, substate, p_player, group_word, loader_facing, anim_loader);
		return;
	case old_fei::NORMAL_ANIMATE:
		old_fei::normal_plain_animate(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_normal_plain_table_ADDRESS + (int16_t)group_word);
	}
}

/* Akuma's normal by the action step (the table at 0x0A89BC): steps 0 to 5 his plain normals, 6
   (akuma::STEP_THROW) his throw. The index keeps the high byte of 'phase' (the original's D0). 'frame_word' the
   jump word from the table, then the frame word the handler leaves (the original's D1). 'throw_reach' the push
   separation leftover, handed on to the neutral (the original's D4). */
void akuma_normal_step(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, akuma_normal_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 12:
		akuma::throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		akuma::normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_normal_step_table_ADDRESS + (int16_t)frame_word);
	}
}
