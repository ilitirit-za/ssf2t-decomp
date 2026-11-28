/**
 *    Name:        characters/old/old_hawk.cpp
 *    Description: T. Hawk as the earlier version (the old roster) has him: his special moves' motions and
 *                 commits (the Tomahawk Buster, the Condor Dive, the Mexican Typhoon's half circle), his
 *                 normals and throws, and the special moves' states. Mostly the moves of characters/hawk.cpp
 *                 with older numbers, without the Double Typhoon
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1). */
void old_hawk::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	player->action_mode = ACTION_STAND;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_hawk_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_hawk_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), counted
   in attacks_started. p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked
   strength, then the jump table's offset (the original's D1). 'sound_pan' the normal's sound pan (the original's
   D2). 'third' the sound's third longword (the original's D3). 'kept_pointer' kept across the sound request (the
   original's A4). */
void old_hawk::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_hawk_input_edge_j_table[action_phase / 2u]);
	cycles(80);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		crouch_normal(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_hawk_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* The K bank's attack start: on an attack button's edge, a jumping normal (action mode ACTION_JUMP), the punch's
   or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge, else clear;
   p_negative cleared. 'picked_strength' the attack's picked strength, then the jump table's offset (the
   original's D1). 'anim_loader' the animation loader's address, cleared (the original's A4). */
void old_hawk::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		p_negative = false;
		return;
	}
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_hawk_input_edge_k_table[action_phase / 2u]);
	cycles(80);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_hawk_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(44);
	p_negative = false;
	p_zero = false;
}

/* The command reader: clears the reversal latch and reads the special moves' motions each frame (the Mexican
   Typhoon's half circle and the Tomahawk Buster's); then, high in a jump and still rising, the three punches
   pressed together (or released together) start the Condor Dive. 'motion_word' the motions' working word, handed
   back (the original's D1). 'held_direction' the direction held, in its low byte (the original's D2). */
void old_hawk::motion_driver(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	mexican_typhoon_motion(saved_pointer, motion_word, held_direction, one_way_dir, other_way_dir, kept_pointer);
	cycles(18);
	motion_word = tomahawk_buster_motion(motion_word);
	cycles(10);
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		const uint16_t height = player->pos_y;
		cycles((height < 0x38u) ? 26 : 24);
		if (height >= 0x38u)
		{
			const uint16_t vel_y = player->vel_y;
			cycles((int16_t)vel_y < 0 ? 22 : 20);
			if ((int16_t)vel_y >= 0)
			{
				/* (the three punches alone, of the six buttons) */
				const uint16_t pressed = ~player->prev_input & player->curr_input & (PUNCHES | KICKS);
				cycles((pressed == PUNCHES) ? 54 : 52);
				bool all_punches = pressed == PUNCHES;
				if (!all_punches)
				{
					const uint16_t released = ~player->curr_input & player->prev_input & (PUNCHES | KICKS);
					cycles((released != PUNCHES) ? 54 : 52);
					all_punches = released == PUNCHES;
				}
				if (all_punches)
				{
					bool zero = false;
					cycles(18);
					motion_word = action_hold_mode0_human(zero);
					cycles(zero ? 10 : 8);
					if (zero)
					{
						uint32_t ignored = 0, unused_table = 0;
						my.special_id = CONDOR_DIVE;
						cycles(16);
						condor_dive_commit(ignored, motion_word, unused_table, zero);
						return;
					}
				}
			}
		}
	}
	cycles(16);
}

/* The reversal entry: with the reversal flag set and the move's buttons still held (action_hold_plain),
   commits the special move the reversal id names (the table at 0x0A4FD8); else 0 and p_zero set. Returns
   nonzero once a move commits (the original's D0). 'scratch' the hold test's word, then the commit's scratch (the
   original's D1). */
uint32_t old_hawk::reversal_entry_e(uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	cycles(18);
	scratch = action_hold_plain(p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	my.special_id = player->reversal_id;
	uint32_t committed = my.special_id;
	scratch = old_hawk_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case TOMAHAWK_BUSTER:
		tomahawk_buster_commit(committed, scratch, strength_table, p_zero);
		break;
	case CONDOR_DIVE:
		condor_dive_commit(committed, scratch, strength_table, p_zero);
		break;
	case MEXICAN_TYPHOON:
		committed = mexican_typhoon_reversal(scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_hawk_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
	return committed;
}

/* The Tomahawk Buster's motion (forward, down, down-forward, then a punch): runs its step (0x0A4FEC). 'work' the
   step's working word, handed back (the original's D1). */
uint32_t old_hawk::tomahawk_buster_motion(uint32_t work)
{
	const uint8_t step = my.tomahawk_buster_motion_step;
	set_low_word(work, old_hawk_tomahawk_buster_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case BUSTER_MOTION_FORWARD:
		return tomahawk_buster_forward(work);
	case BUSTER_MOTION_DOWN:
		return tomahawk_buster_down(work);
	case BUSTER_MOTION_DOWN_FORWARD:
		return tomahawk_buster_down_forward(work);
	case BUSTER_MOTION_PUNCH:
		return tomahawk_buster_punch(work);
	default:
		invalid_jump(old_hawk_tomahawk_buster_motion_table_ADDRESS + (int16_t)work);
	}
}

/* Opens a motion's random window from its table of windows (inline in the original, in the Tomahawk Buster's
   first two steps and the half circle's first three). 'rng_taps' the random number's taps as rng leaves them (the
   original's D1). */
void old_hawk::motion_window_open(uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* The motion's first step: forward held opens a random window (0x0A5104) for the next. 'work' rng's taps, handed
   back (the original's D1). */
uint32_t old_hawk::tomahawk_buster_forward(uint32_t work)
{
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
		cycles(32);
		return work;
	}
	my.tomahawk_buster_motion_step += 2u;
	cycles(26);
	motion_window_open(my.tomahawk_buster_motion_window, old_hawk_move_windows, work);
	return work;
}

/* The second step: down, within the window, opens the next. 'work' rng's taps, handed back (the original's D1). */
uint32_t old_hawk::tomahawk_buster_down(uint32_t work)
{
	const uint8_t window = my.tomahawk_buster_motion_window;
	my.tomahawk_buster_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
		cycles(16);
		cycles(16);
		return work;
	}
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != DOWN) ? 38 : 36);
	if (direction != DOWN)
	{
		cycles(16);
		return work;
	}
	my.tomahawk_buster_motion_step += 2u;
	cycles(26);
	motion_window_open(my.tomahawk_buster_motion_window, old_hawk_move_windows, work);
	return work;
}

/* The third step: down-forward, within the window, leaves 0xC frames for the punch and reads it at once. 'work' the
   punches' mask, handed back (the original's D1). */
uint32_t old_hawk::tomahawk_buster_down_forward(uint32_t work)
{
	const uint8_t window = my.tomahawk_buster_motion_window;
	my.tomahawk_buster_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
		cycles(32);
		return work;
	}
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != DOWN_FORWARD) ? 38 : 36);
	if (direction != DOWN_FORWARD)
	{
		cycles(16);
		return work;
	}
	my.tomahawk_buster_motion_step += 2u;
	my.tomahawk_buster_motion_window = 0xCu;
	set_low_word(work, PUNCHES);
	cycles(58);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)work, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)work, buttons, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return work;
		}
	}
	return tomahawk_buster_strength_pick((uint8_t)buttons);
}

/* The last step: within the window, a punch pressed or released. (The release test's charges are 10/8 the other
   way round from the step before's, as in the original.) 'work' the punches' mask, handed back (the original's
   D1). */
uint32_t old_hawk::tomahawk_buster_punch(uint32_t work)
{
	const uint8_t window = my.tomahawk_buster_motion_window;
	my.tomahawk_buster_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
		cycles(32);
		return work;
	}
	set_low_word(work, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)work, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)work, buttons, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return work;
		}
	}
	return tomahawk_buster_strength_pick((uint8_t)buttons);
}

/* Picks the Tomahawk Buster's strength (STRENGTH_LIGHT, _MEDIUM or _HEAVY) from the punch in buttons; with
   enough of the window left for it (0x0A505C), and the buttons held, commits the move. Without a commit it is
   kept as the reversal to try (once the reversal flag is set). Hands back the strength, or once the hold is
   tested its word (the original's D1). */
uint32_t old_hawk::tomahawk_buster_strength_pick(uint8_t buttons)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((buttons & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((buttons & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((buttons & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((buttons & MEDIUM_PUNCH) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(4);
		}
	}
	const uint8_t window_needed = (uint8_t)old_hawk_tomahawk_buster_strength_pick_data[strength / 2u];
	const uint8_t window = my.tomahawk_buster_motion_window;
	cycles((window < window_needed) ? 36 : 34);
	if (window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.tomahawk_buster_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = TOMAHAWK_BUSTER;
		player->reversal_strength = strength;
		cycles(28);
	}
	/* (strength's register, D1, is action_hold_plain's and what this hands back) */
	bool zero = false;
	cycles(18);
	strength = action_hold_plain(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		uint32_t ignored = 0, unused_table = 0;
		my.special_id = TOMAHAWK_BUSTER;
		my.tomahawk_buster_strength = my.tomahawk_buster_strength_pending;
		cycles(36);
		tomahawk_buster_commit(ignored, strength, unused_table, zero);
		return strength;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		cycles((player->reversal_flag == 0u) ? 22 : 20);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return strength;
}

/* Commits the Tomahawk Buster (entry 0 of the reversal entry's table): the special move's state with its
   substate and variant cleared, the motion reset, the attack flag set and the attack counted, then the difficulty
   event. 'committed' 1 in its low byte once the move commits (the original's D0). 'scratch' the difficulty
   range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch pointer (the
   original's A0). */
void old_hawk::tomahawk_buster_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* Commits the Condor Dive (entry 2 of the reversal entry's table): the special move's state with its substate
   and variant cleared, the hit flag cleared, the attack flag set and the attack counted, then the difficulty
   event. 'committed' 1 in its low byte once the move commits (the original's D0). 'scratch' the difficulty
   range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch pointer (the
   original's A0). */
void old_hawk::condor_dive_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_hit_landed = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* The Mexican Typhoon's motion (a half circle, then a punch): runs its step (0x0A51A2). 'motion_word' the step's
   working word, handed back (the original's D1). 'held_direction' the direction held, in its low byte (the
   original's D2). 'one_way_dir' the next direction one way round (the original's D3). 'other_way_dir' the next
   direction the other way round (the original's D4). */
void old_hawk::mexican_typhoon_motion(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	const uint16_t step = my.mexican_typhoon_motion_step;
	set_low_word(motion_word, old_hawk_move_dispatch_9a_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case HALF_CIRCLE_DIR_1:
		mexican_typhoon_first_dir(motion_word, held_direction);
		break;
	case HALF_CIRCLE_DIR_2:
		mexican_typhoon_second_dir(held_direction, one_way_dir, other_way_dir);
		break;
	case HALF_CIRCLE_DIR_3:
		held_direction = mexican_typhoon_third_dir(held_direction);
		break;
	case HALF_CIRCLE_DIR_LAST:
		mexican_typhoon_last_dir(saved_pointer, motion_word, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	case HALF_CIRCLE_PUNCH:
		mexican_typhoon_strength_pick(saved_pointer, motion_word, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	default:
		invalid_jump(old_hawk_move_dispatch_9a_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The half circle's first step: the first direction held (of the four) picks where it starts, and opens a random
   window (0x0A532C) for the next. 'rotation_word' the rotation picked, or rng's taps once the window opens (the
   original's D1). 'held_direction' the direction held, in its low byte (the original's D2). */
void old_hawk::mexican_typhoon_first_dir(uint32_t &rotation_word, uint32_t &held_direction)
{
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
		cycles(36);
		set_low_byte(held_direction, direction);
		return;
	}
	uint32_t rotation = 0u;
	cycles((direction == 1u) ? 22 : 20);
	if (direction != 1u)
	{
		rotation = 2u;
		cycles((direction == 2u) ? 22 : 20);
		if (direction != 2u)
		{
			rotation = 4u;
			cycles((direction == 8u) ? 22 : 20);
			if (direction != 8u)
			{
				rotation = 6u;
				cycles((direction == 4u) ? 22 : 20);
				if (direction != 4u)
				{
					cycles(16);
					rotation_word = rotation;
					set_low_byte(held_direction, direction);
					return;
				}
			}
		}
	}
	my.mexican_typhoon_motion_step += 2u;
	my.mexican_typhoon_rotation = rotation;
	cycles(38);
	motion_window_open(my.mexican_typhoon_window, old_hawk_move_9a_windows, rotation);
	rotation_word = rotation;
	set_low_byte(held_direction, direction);
}

/* The second step: within the window, the next direction one way round (0x0A5224 by the rotation) or the other
   (0x0A5225); the way it goes (the rotation's low bit) is kept for the rest. 'held_direction' the direction held,
   in its low byte (the original's D2). 'one_way_dir' the next direction one way round, in its low byte (the
   original's D3). 'other_way_dir' the next direction the other way round, in its low byte (the original's D4). */
void old_hawk::mexican_typhoon_second_dir(uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir)
{
	const uint8_t window = my.mexican_typhoon_window;
	my.mexican_typhoon_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
		cycles(20);
		cycles(16);
		return;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		set_low_byte(held_direction, direction);
		return;
	}
	const uint16_t rotation = my.mexican_typhoon_rotation;
	const uint8_t one_way = old_hawk_move_9a_2_data[rotation];
	const uint8_t other_way = old_hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data[rotation];
	uint8_t the_other_way = 0u;
	cycles((direction == one_way) ? 58 : 56);
	if (direction != one_way)
	{
		the_other_way = 1u;
		cycles((direction != other_way) ? 18 : 16);
		if (direction != other_way)
		{
			cycles(16);
			set_low_byte(held_direction, direction);
			set_low_byte(one_way_dir, one_way);
			set_low_byte(other_way_dir, other_way);
			return;
		}
	}
	my.mexican_typhoon_motion_step += 2u;
	my.mexican_typhoon_rotation += the_other_way;
	cycles(50);
	uint32_t ignored = 0;
	motion_window_open(my.mexican_typhoon_window, old_hawk_move_9a_windows, ignored);
	set_low_byte(held_direction, direction);
	set_low_byte(one_way_dir, one_way);
	set_low_byte(other_way_dir, other_way);
}

/* The third step: within the window, the next direction round (0x0A5250 by the rotation) opens the next window.
   'held_direction' the direction held, in its low byte (the original's D2). */
uint32_t old_hawk::mexican_typhoon_third_dir(uint32_t held_direction)
{
	const uint8_t window = my.mexican_typhoon_window;
	my.mexican_typhoon_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
		cycles(20);
		cycles(16);
		return held_direction;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	set_low_byte(held_direction, direction);
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		return held_direction;
	}
	const uint8_t next_dir = old_hawk_move_9a_4_data[my.mexican_typhoon_rotation];
	cycles((direction != next_dir) ? 40 : 38);
	if (direction != next_dir)
	{
		cycles(16);
		return held_direction;
	}
	my.mexican_typhoon_motion_step += 2u;
	cycles(26);
	uint32_t ignored = 0;
	motion_window_open(my.mexican_typhoon_window, old_hawk_move_9a_windows, ignored);
	return held_direction;
}

/* The last direction: within the window, the last direction round (0x0A5282 by the rotation) ends the half
   circle; the window starts over, now counting up, and the punch is read at once. 'work' the punch read's working
   word (the original's D1). 'held_direction' the direction held, then the throw's sound pan (the original's D2). */
void old_hawk::mexican_typhoon_last_dir(uint32_t saved_pointer, uint32_t &work, uint32_t &held_direction, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	const uint8_t window = my.mexican_typhoon_window;
	my.mexican_typhoon_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
		cycles(20);
	}
	else
	{
		const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
		set_low_byte(held_direction, direction);
		cycles((direction == 0u) ? 30 : 28);
		if (direction != 0u)
		{
			const uint8_t last_dir = old_hawk_move_9a_6_data[my.mexican_typhoon_rotation];
			cycles((direction != last_dir) ? 40 : 42);
			if (direction == last_dir)
			{
				my.mexican_typhoon_motion_step += 2u;
				my.mexican_typhoon_window = 0u;
				cycles(42);
				mexican_typhoon_strength_pick(saved_pointer, work, held_direction, third, throw_reach, kept_pointer);
				return;
			}
		}
	}
	cycles(16);
}

/* A frame of the half circle's punch gone by without the move: the window counts up, and at 0xE the motion
   starts over. (The original has it four times.) */
void old_hawk::mexican_typhoon_window_tick(void)
{
	my.mexican_typhoon_window++;
	cycles((my.mexican_typhoon_window >= 0xEu) ? 42 : 44);
	if (my.mexican_typhoon_window >= 0xEu)
	{
		my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
		cycles(36);
	}
	else
		cycles(20);
}

/* The half circle's punch: a punch pressed or released picks the strength, the light one at any time, the medium
   up to 0xA frames, the heavy up to 8; with the buttons held, the throw is tried (throw_attempt_grounded, 3) and
   the Mexican Typhoon committed. Without a commit it is kept as the reversal to try (once the reversal flag is
   set). 'button_mask' the three punches' mask, then the hold's and throw's word (the original's D1). */
void old_hawk::mexican_typhoon_strength_pick(uint32_t saved_pointer, uint32_t &button_mask, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	set_low_word(button_mask, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)button_mask, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_mask, buttons, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			mexican_typhoon_window_tick();
			return;
		}
	}
	uint8_t strength = STRENGTH_LIGHT;
	cycles((buttons & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((buttons & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((my.mexican_typhoon_window > 0xAu) ? 30 : 28);
		/* (past 0xA frames even the medium punch goes to the heavy one's test, which then fails) */
		bool heavy = my.mexican_typhoon_window > 0xAu;
		if (!heavy)
		{
			cycles((buttons & MEDIUM_PUNCH) != 0u ? 20 : 18);
			heavy = (buttons & MEDIUM_PUNCH) == 0u;
		}
		if (heavy)
		{
			strength = STRENGTH_HEAVY;
			cycles((my.mexican_typhoon_window > 8u) ? 30 : 28);
			if (my.mexican_typhoon_window > 8u)
			{
				cycles(20);
				return;
			}
			cycles((buttons & HEAVY_PUNCH) != 0u ? 20 : 18);
			if ((buttons & HEAVY_PUNCH) == 0u)
			{
				mexican_typhoon_window_tick();
				return;
			}
		}
	}
	my.mexican_typhoon_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = MEXICAN_TYPHOON;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	button_mask = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			cycles((player->reversal_flag == 0u) ? 22 : 20);
			if (player->reversal_flag != 0u)
			{
				player->reversal_commit_latch = 1u;
				cycles(16);
			}
		}
		cycles(20);
		return;
	}
	uint32_t throw_kind = 3u;
	cycles(22);
	throw_attempt_grounded(throw_kind, button_mask, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		mexican_typhoon_window_tick();
		return;
	}
	my.mexican_typhoon_strength = my.mexican_typhoon_strength_pending;
	my.special_id = MEXICAN_TYPHOON;
	cycles(46);
	uint32_t ignored = 0, ignored_opponent = 0;
	mexican_typhoon_commit(ignored, button_mask, ignored_opponent, zero);
}

/* The Mexican Typhoon as the reversal (entry 4 of the reversal entry's table): the throw tried, and committed with
   the reversal's strength when it takes. Returns 1 once committed, else 0 with p_zero set (the original's D0).
   'saved_pointer' kept across the throw, then the opponent (the original's A0). */
uint32_t old_hawk::mexican_typhoon_reversal(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	uint32_t throw_kind = 3u;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (p_zero)
	{
		cycles(20);
		return 0u;
	}
	my.mexican_typhoon_strength = player->reversal_strength;
	cycles(20);
	mexican_typhoon_commit(throw_kind, sound_id, saved_pointer, p_zero);
	return throw_kind;
}

/* Commits the Mexican Typhoon: the special move's state with its substate and variant cleared, the motion reset,
   the opponent (left in p_opponent) let off the screen's clamp, the attack flag and the throw immunity set, the
   attack counted, then the difficulty event. 'committed' 1 in its low byte once the move commits (the original's
   D0). 'scratch' the difficulty range's scratch word (the original's D1). */
void old_hawk::mexican_typhoon_commit(uint32_t &committed, uint32_t &scratch, ram_ref<struct player> p_opponent, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.mexican_typhoon_motion_step = HALF_CIRCLE_DIR_1;
	player->substate = 0u;
	player->state_variant = 0u;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->screen_clamp_off = 1u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(158);
	difficulty_event(committed, scratch, p_opponent.address);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* The standing punch (0x0A53C2): the light, medium or heavy one by the button. 'sound_id' the jump table's offset,
   then the normal's sound word (the original's D1). */
void old_hawk::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_hawk_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_punch_light(curr_input, sound_id, sound_pan, third, kept_pointer);
		break;
	case STRENGTH_MEDIUM:
		/* (towards the opponent: Hawk's throw of kind 0) */
		stand_normal_or_throw(curr_input, MEDIUM_PUNCH, 2u, 0x30u, 0u, STEP_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(curr_input, HEAVY_PUNCH, 4u, 0x28u, 1u, STEP_HOLD, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_hawk_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* What a standing normal keeps for its chain and its far version: its button (high byte the kicks', low byte the
   punches'), the far range (0x28) and the far version's action step; not a light chain. */
void old_hawk::stand_normal_setup(uint16_t button, uint8_t far_action_step)
{
	my.light_attack = 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.far_range_high = 0u;
	my.far_range_low = 0x28u;
	my.far_action_step = far_action_step;
}

/* The standing light punch: action step 1, or 0 with left or right held (curr_input's bits 0 and 1), and its
   sound. 'sound_id' the light punch's sound word (the original's D1). 'sound_pan' the sound's pan (the original's
   D2). 'third' the sound's third longword (the original's D3). 'kept_pointer' kept across the sound request (the
   original's A4). */
void old_hawk::stand_punch_light(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	stand_normal_setup(LIGHT_PUNCH, 0u);
	player->action_step = 1u;
	cycles(((curr_input & 3u) == 0u) ? 98 : 96);
	if ((curr_input & 3u) != 0u)
	{
		/* (light_attack written 0 again: the light punch never chains) */
		my.light_attack = 0u;
		player->action_step = 0u;
		cycles(32);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing normal that left or right held (curr_input's bits 0 and 1) makes a throw (the medium and heavy
   punches, the heavy kick: the original's three copies): with the throw of throw_kind taken, action step
   throw_step; otherwise the far action step (near_step + 1), or near_step within near_gap of the opponent, with its
   sound. */
void old_hawk::stand_normal_or_throw(uint8_t curr_input, uint16_t button, uint8_t near_step, uint16_t near_gap, uint32_t throw_kind, uint8_t throw_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	stand_normal_setup(button, near_step);
	cycles(((curr_input & 3u) == 0u) ? 82 : 80);
	if ((curr_input & 3u) != 0u)
	{
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			player->action_step = throw_step;
			cycles(32);
			return;
		}
	}
	player->action_step = near_step + 1u;
	cycles((player->x_gap >= near_gap) ? 42 : 40);
	if (player->x_gap < near_gap)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(near_step >> 1, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing kick (0x0A5496): the light, medium or heavy one by the button. 'sound_id' the jump table's offset,
   then the normal's sound word (the original's D1). */
void old_hawk::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_hawk_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_kick(LIGHT_KICK, 0u, sound_id, sound_pan, third, kept_pointer);
		break;
	case STRENGTH_MEDIUM:
		stand_kick(MEDIUM_KICK, 2u, sound_id, sound_pan, third, kept_pointer);
		break;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(curr_input, HEAVY_KICK, 4u, 0x48u, 2u, STEP_KICK_HOLD, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_hawk_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light and medium kicks: the far action step (near_step + 1), or near_step within 0x28 of the
   opponent, with its sound. 'sound_id' the kick's sound word (the original's D1). 'sound_pan' the sound's pan (the
   original's D2). 'third' the sound's third longword (the original's D3). 'kept_pointer' kept across the sound
   request (the original's A4). */
void old_hawk::stand_kick(uint16_t button, uint8_t near_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	stand_normal_setup(button, near_step);
	player->action_step = near_step + 1u;
	cycles((player->x_gap >= 0x28u) ? 106 : 104);
	if (player->x_gap < 0x28u)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(near_step >> 1, player, sound_id, sound_pan, third, kept_pointer);
}

/* A crouching normal: the action step by the button, with its sound; the light punch chains (light_attack, with
   its button and animation group 0x46). 'sound_id' the normal's sound word (the original's D1). 'sound_pan' the
   sound's pan (the original's D2). 'third' the sound's third longword (the original's D3). 'kept_pointer' kept
   across the sound request (the original's A4). */
void old_hawk::crouch_normal(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	cycles((player->action_phase != ATTACK_PUNCH) ? 54 : 52);
	if (player->action_phase == ATTACK_PUNCH)
	{
		cycles((player->action_anim_sel != STRENGTH_LIGHT) ? 22 : 20);
		if (player->action_anim_sel == STRENGTH_LIGHT)
		{
			my.light_attack = 1u;
			my.attack_button_high = 0u;
			my.attack_button_low = (uint8_t)LIGHT_PUNCH;
			my.normal_anim_group = 0x46u;
			my.far_action_step = 0u;
			cycles(64);
		}
	}
	const uint8_t action_step = (uint8_t)(player->action_anim_sel >> 1);
	player->action_step = action_step;
	cycles(42);
	sound_req_variant(action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The jumping punch (0x0A55E6): its action step by the button and the jump (straight up, or moving; the light
   one the shared action_step_0_or_3, which the original has a copy of here), and its animation (group 0x4A).
   'anim_group' the jump table's offset, then the punch's sound word, then the animation group 0x4A (the
   original's D1). 'third' the sound's third longword (the original's D3). 'anim_loader' the animation loader's
   address, kept across the sound request, then cleared (the original's A4). */
void old_hawk::jump_punch_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_hawk_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(kept_pointer, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	case STRENGTH_MEDIUM:
		jump_punch_step(curr_input, 1u, 7u, kept_pointer, anim_group, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		jump_punch_step(curr_input, 2u, 6u, kept_pointer, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump(old_hawk_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Au);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The jumping medium and heavy punches (two copies in the original): action step step, or step + 3 in a moving
   jump, down_step then with down held (curr_input's bit 2); with its sound (variant step). 'kept_pointer' kept
   across the sound request (the original's A4). 'sound_id' the punch's sound word (the original's D1).
   'sound_pan' the sound's pan (the original's D2). 'third' the sound's third longword (the original's D3). */
void old_hawk::jump_punch_step(uint8_t curr_input, uint8_t step, uint8_t down_step, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = step;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = step + 3u;
		cycles(((curr_input & 4u) == 0u) ? 34 : 32);
		if ((curr_input & 4u) != 0u)
		{
			player->action_step = down_step;
			cycles(16);
		}
	}
	cycles(14);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The jumping kick (0x0A5668): its action step by the button and the jump (the shared action_step_0_or_3, _1_or_4
   and _2_or_5, which the original has copies of here), and its animation (group 0x4C). 'anim_group' the jump
   table's offset, then the kick's sound word, then the animation group 0x4C (the original's D1). 'loader_facing'
   the sound's pan, then the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address, kept across the sound request, then cleared (the original's A4). */
void old_hawk::jump_kick_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_hawk_jump_kick_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(kept_pointer, player, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		action_step_1_or_4(kept_pointer, player, anim_group, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		action_step_2_or_5(kept_pointer, player, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump(old_hawk_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Cu);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The normal attack's state (0x0A56CE): while the hit freeze lasts, counts it down; otherwise runs the normal by
   the action mode: standing (normal_stand), crouching (normal_crouch). 'char_x4' the register whose high byte the
   table index keeps (the original's D0). 'work' the jump table's offset, then the normal's word (the original's
   D1). */
void old_hawk::normal_state(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(work, old_hawk_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_state_table_ADDRESS + (int16_t)work);
	}
}

/* A standing normal (0x0A56DE): the punch's or the kick's by the action phase. 'work' the jump table's offset, then
   the normal's word (the original's D1). */
void old_hawk::normal_stand(uint16_t action_mode, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(work, old_hawk_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_stand_table_ADDRESS + (int16_t)work);
	}
}

/* A standing punch (0x0A56F0), by its action step: the plain normals (0 to 5), the punch throw (STEP_THROW) and
   the hold (STEP_HOLD). 'work' the jump table's offset, then the normal's word (the original's D1). 'push_overlap'
   the push overlap word, or the throw's damage (the original's D4). */
void old_hawk::normal_stand_punch(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, old_hawk_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case 2 * STEP_THROW:
		punch_throw(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case 2 * STEP_HOLD:
		hold_throw(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_stand_punch_table_ADDRESS + (int16_t)work);
	}
}

/* A standing kick (0x0A570E), by its action step: the plain normals (0 to 5) and the hold (STEP_KICK_HOLD). 'work'
   the jump table's offset, then the normal's word (the original's D1). */
void old_hawk::normal_stand_kick(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, old_hawk_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case 2 * STEP_KICK_HOLD:
		hold_throw(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_stand_kick_table_ADDRESS + (int16_t)work);
	}
}

/* A crouching normal. The routine jumps by D0, the action phase itself, into its table (at 0x0A5728) and not by
   the offset it read: the table's words run as code (an ORI.B into D4, then the step's own table), as
   normal_crouch_punch and normal_crouch_kick do. 'action_mode' the mode word, its high byte kept (the original's
   D0). 'work' the normal's word (the original's D1). 'push_overlap' the push overlap word, the table's code ORing
   into it (the original's D4). */
void old_hawk::normal_crouch(uint16_t action_mode, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(action_phase, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(action_phase, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(0xA5728u + (int16_t)action_phase);
	}
}

/* Where the crouching normal's jump lands for ATTACK_PUNCH: the ORI.B #4 into D4 the table's first word runs as,
   then the plain normal by the action step (0x0A573A). 'action_phase' the phase word, its high byte kept (the
   original's D0). 'work' the jump table's offset, then the normal's word (the original's D1). 'push_overlap' the
   push overlap word, ORed with 4 (the original's D4). */
void old_hawk::normal_crouch_punch(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	push_overlap |= 4u;
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, old_hawk_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(52);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_crouch_table_ADDRESS + (int16_t)work);
	}
}

/* Where the crouching normal's jump lands for ATTACK_KICK: the ORI.B #0x2E into D4 and the BCLR of D0 (the bit D0's
   low five bits number) its words run as, then the plain normal by what is left of D0, doubled. 'action_phase' the
   phase word, its high byte kept (the original's D0). 'work' the jump table's offset, then the normal's word (the
   original's D1). 'push_overlap' the push overlap word, ORed with 0x2E (the original's D4). */
void old_hawk::normal_crouch_kick(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	push_overlap |= 0x2Eu;
	const uint32_t bit = action_phase & 0x1Fu;
	cycles(bit > 0xFu ? 2 : 0);
	const uint16_t step_x2 = (uint16_t)((action_phase & ~shl32(1u, (int)bit)) * 2u);
	set_low_word(work, old_hawk_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(48);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_crouch_table_ADDRESS + (int16_t)work);
	}
}

/* A plain normal (0x0A574C), by its substate: its start, then its animation. 'step_x2' the action step doubled,
   its high byte kept (the original's D0). 'work' the jump table's offset, then the animation group or frame word
   (the original's D1). 'push_overlap' the push overlap word (the original's D4). */
void old_hawk::normal_plain(uint16_t step_x2, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(work, old_hawk_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_hawk(p_player).normal_plain_start(substate, work, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_normal_plain_table_ADDRESS + (int16_t)work);
	}
}

/* A plain normal's start: the next substate, and the animation group the table at 0x0A5772 holds for the action
   mode doubled plus the action phase (noted in normal_anim_group for a chain), at the action step. A copy of
   ken::normal_plain_start (the same code at its own addresses). 'substate_word' the register whose high byte the
   table index keeps (the original's D0). 'group_out' the animation group started, in its low word (the original's
   D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). Returns the animation
   loader's address (the original's A4). */
uint32_t old_hawk::normal_plain_start(uint16_t substate_word, uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = old_hawk_normal_action_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation: to neutral at its end; a light normal's button pressed again on a frame that allows
   it (and the stand checks passing) chains it again, the far version from the far range on, from the start of its
   animation. With the checks failing it goes to the neutral pose's handler at once (a light kick's press taking
   the punches out of the input). 'frame_word' the advance's frame word, or the chained animation group (the
   original's D1). 'push_overlap' the push overlap word (the original's D4). */
void old_hawk::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, push_overlap, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles((player->old_hawk.light_attack == 0u) ? 22 : 20);
	if (player->old_hawk.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t button = ((uint32_t)player->old_hawk.attack_button_high << 8u) | player->old_hawk.attack_button_low;
	const uint16_t pressed = ~player->prev_input & player->curr_input & button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool chain = player_methods(player).player_stand_checks();
	cycles(chain ? 10 : 8);
	if (chain)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		const uint16_t x_gap = player->x_gap;
		const uint16_t far_range = ((uint32_t)player->old_hawk.far_range_high << 8u) | player->old_hawk.far_range_low;
		cycles((x_gap < far_range) ? 34 : 32);
		if (far_range <= x_gap)
		{
			player->action_step = player->old_hawk.far_action_step;
			cycles(20);
		}
		set_low_word(frame_word, player->old_hawk.normal_anim_group);
		uint32_t anim_index = player->action_step;
		cycles(34);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	const uint16_t chained_button = ((uint32_t)player->old_hawk.attack_button_high << 8u) | player->old_hawk.attack_button_low;
	cycles((chained_button != LIGHT_KICK) ? 26 : 24);
	if (chained_button == LIGHT_KICK)
	{
		player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(30);
	}
	cycles(12);
	const uint8_t pose = player->neutral_pose;
	set_low_word(frame_word, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case 0:
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, push_overlap, ignored, anim_loader, p_player);
		return;
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 4:
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, push_overlap, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, push_overlap, ignored, anim_loader);
		p_player = player;
		return;
	case 8:
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw (0x0A5800), by its substate: its start, its hit, then the animation to its end
   (anim::high_byte_zero_advance_or_neutral). 'anim_group' the jump table's offset, then the throw's
   animation word (the original's D1). */
void old_hawk::punch_throw(uint16_t step_x2, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(anim_group, old_hawk_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		old_hawk(p_player).punch_throw_start(anim_group, loader_facing, anim_loader);
		return;
	case THROW_HIT:
		old_hawk(p_player).punch_throw_hit(anim_group, loader_facing, third, damage, anim_loader);
		return;
	case THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(anim_group, loader_facing, third, damage, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_hawk_punch_throw_table_ADDRESS + (int16_t)anim_group);
	}
}

/* The punch throw's start: with back held Hawk turns round (throwing the other way); the action step's animation of
   group 0x42. 'anim_group' the animation group started (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's
   A4). */
void old_hawk::punch_throw_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 46 : 44);
	if (back != 0u)
	{
		player->facing_latch ^= 1u;
		player->facing ^= 1u;
		cycles(40);
	}
	uint32_t anim_index = player->action_step;
	anim_group = 0x42u;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The punch throw's hit, on its animation's marked frame: the sound 0x172009C and the hit (reaction 0, from Hawk's
   side, 0xB). 'sound_id' the frame word, then the hit sound's word, then Hawk's facing for the hit (the original's
   D1). 'sound_pan' the sound's pan, then the hit class (the original's D2). 'kept_pointer' kept across the sound,
   then the hit's effect object (the original's A4). */
void old_hawk::punch_throw_hit(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, sound_id, ignored);
		return;
	}
	player->substate += 2u;
	sound_id = 0x172009Cu;
	cycles(46);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	set_low_byte(sound_id, player->facing);
	sound_pan = 0xBu;
	cycles(30);
	hit_apply(0u, sound_id, sound_pan, damage, ignored, kept_pointer);
}

/* The hold (the punch's step STEP_HOLD and the kick's STEP_KICK_HOLD; the table at 0x0A5868), by its substate: its
   start, the mashing, the release, then the animation to its end (the shared
   anim::high_byte_advance_or_neutral_b, which the original has a copy of here). 'work' the jump table's offset,
   then the hold's frame word (the original's D1). */
void old_hawk::hold_throw(uint16_t step_x2, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(work, old_hawk_hold_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOLD_START:
		anim_loader = hold_start(work, loader_facing, frames_left, push_overlap, p_player);
		return;
	case HOLD_MASH:
		hold_mash(work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	case HOLD_RELEASE:
		work = old_hawk(p_player).hold_release(work);
		return;
	case HOLD_RECOVER:
		anim::high_byte_advance_or_neutral_b(work, loader_facing, frames_left, push_overlap, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_hawk_hold_throw_table_ADDRESS + (int16_t)work);
	}
}

/* The hold's start: its record (at 0x0A593A, the punch's, or 0x14 on, the kick's) kept in hold_record, its
   animation (group 0x42 or 0x44), the hold's time, the opponent's mashing armed and the mash timer; then the first
   frame of the mashing. 'frame_word' the jump table's offset, then the animation group, the record's word for the
   mash timer and the mashing's frame word (the original's D1). 'frames_left' handed to the mashing (the original's
   D3). 'push_overlap' the push overlap word, handed to the mashing (the original's D4). Returns the animation
   loader's address (the original's A4). */
uint32_t old_hawk::hold_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, ram_ref<struct player> p_player)
{
	uint32_t anim_loader = 0;
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	uint16_t record_offset = 0u;
	set_low_word(frame_word, 0x42u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 50 : 48);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(frame_word, 0x44u);
		record_offset = 0x14u;
		cycles(12);
	}
	player->old_hawk.hold_record = 0xA593Au + record_offset;
	uint32_t anim_index = player->action_step;
	cycles(66);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, ignored_2, negative);
	const uint32_t hold_record = player->old_hawk.hold_record;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((mem_read16(hold_record) & 0xFFu) << 8u);
	const uint8_t mash_count = (uint8_t)mem_read16(hold_record + 4u);
	cycles(70);
	player_methods(player).mash_arm_opponent(mash_count);
	set_low_word(frame_word, mem_read16(hold_record + 2u));
	cycles(50);
	anim_loader = player_methods(player).mash_timer(0xCu, frame_word);
	p_player = player;
	hold_mash(frame_word, loader_facing, frames_left, push_overlap, anim_loader, p_player);
	return anim_loader;
}

/* The hold's mashing: at the end of its time, or with the opponent mashed free, it ends (the punch's: the release's
   animation; the kick's: the opponent let go and back to neutral). Hawk's own mashing makes the animation run
   faster; on its marked frames the hold's hit (from the record, by his side), back to neutral should it not take.
   'frame_word' the frame word, the animation group or the hit's facing (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves, or the hit class (the original's D2). 'frames_left' the record's hit
   word, or the frames left (the original's D3). 'throw_reach' the hit's x offset by the side (the original's D4).
   'anim_loader' the animation loader's address (the original's A4). */
void old_hawk::hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	/* (the hold's time, in the high byte of speed_select_timer) */
	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time == 1u) ? 26 : 24);
	bool ended = time == 1u;
	if (!ended)
	{
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		ended = !zero;
	}
	if (ended)
	{
		cycles((player->action_phase == ATTACK_PUNCH) ? 22 : 20);
		if (player->action_phase == ATTACK_PUNCH)
		{
			player->substate += 2u;
			set_low_word(frame_word, 0x42u);
			uint32_t anim_index = 8u;
			cycles(38);
			set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
			p_player = player;
			return;
		}
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	/* (the record's hit: D2, D3, D4 (by the side), D5 and D6 for hit_apply_ko) */
	uint32_t at = player->old_hawk.hold_record + 8u;
	set_low_word(loader_facing, mem_read16(at));
	at += 2u;
	frames_left = mem_read16(at);
	at += 2u;
	set_low_word(throw_reach, mem_read16(at));
	at += 2u;
	const uint16_t offset_y = mem_read16(at);
	const uint32_t sounds = mem_read32(at + 2u);
	cycles((player->facing == FACING_LEFT) ? 106 : 104);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	cycles(18);
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase == ATTACK_PUNCH)
	{
		frame_word = 0x172009Cu;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The hold's release, on its animation's marked frame: the opponent let go, from Hawk's side. 'frame_word' the
   advance's frame word, or the facing the release goes by (the original's D1). */
uint32_t old_hawk::hold_release(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return frame_word;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	cycles(38);
	hit_apply_reaction((uint8_t)frame_word);
	return frame_word;
}

/* The special moves' state (player_arm_special's row 30 of char_dispatch_f_reversal_state): during the hit freeze
   counts it down (keeping the count while it lasts in special_hit_landed); otherwise runs the move special_id names
   (0x0A59AA). 'work' the jump table's offset, then the move's word (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves (the original's D2). */
void old_hawk::special_move_state(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles((p_player->hitfreeze_counter == 0u) ? 38 : 36);
		if (p_player->hitfreeze_counter != 0u)
		{
			p_player->old_hawk.special_hit_landed = p_player->hitfreeze_counter;
			cycles(20);
		}
		cycles(16);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_hawk.special_id);
	set_low_word(work, old_hawk_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)special)
	{
	case TOMAHAWK_BUSTER:
		tomahawk_buster(special, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CONDOR_DIVE:
		condor_dive(special, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case MEXICAN_TYPHOON:
		mexican_typhoon(special, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_special_move_state_table_ADDRESS + (int16_t)work);
	}
}

/* The Tomahawk Buster, by its substate (the table at 0x0A59BC). 'work' the jump table's offset, then the
   substate's word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's
   D2). 'throw_reach' the recovery's kept word (the original's D4). 'anim_loader' the animation loader's address
   (the original's A4). */
void old_hawk::tomahawk_buster(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, old_hawk_tomahawk_buster_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case TB_START:
		old_hawk(p_player).tomahawk_buster_start(substate, work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_TAKE_OFF:
		old_hawk(p_player).tomahawk_buster_take_off(work, anim_record);
		return;
	case TB_RISE:
		old_hawk(p_player).tomahawk_buster_rise(work, loader_facing, anim_record, anim_loader);
		return;
	case TB_TOP:
		old_hawk(p_player).tomahawk_buster_top(work, anim_record);
		return;
	case TB_LAND:
		old_hawk(p_player).tomahawk_buster_land(work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_hawk_tomahawk_buster_table_ADDRESS + (int16_t)work);
	}
}

/* The Tomahawk Buster's start: the strength's animation (group 0x4E) and the sound 0x170009A. 'substate_word' its
   high byte kept above the strength (the original's D0). 'sound_id' the start sound's word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, then the sound's pan (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void old_hawk::tomahawk_buster_start(uint32_t substate_word, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x4Eu;
	uint32_t anim_index = ((substate_word & ~0xFFu) | my.tomahawk_buster_strength) >> 1;
	cycles(62);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x170009Au;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The take-off, on the animation's marked frame: the strength's velocities and accelerations (0x0A5A18, a row of
   four words). 'frame_word' the frame word of the record the advance left (the original's D1). 'anim_record' the
   animation record the advance went on to (the original's A0). */
void old_hawk::tomahawk_buster_take_off(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)my.tomahawk_buster_strength << 2);
		player->vel_x = old_hawk_tomahawk_buster_sub_2_data[strength_x4 / 2u];
		player->accel_x = old_hawk_tomahawk_buster_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = old_hawk_tomahawk_buster_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = old_hawk_tomahawk_buster_takeoff_accel_y[strength_x4 / 2u];
		cycles(146);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The rise: the motion integrated (integrate_motion; its velocities, which face right, turned round for it
   when Hawk faces left) until the forward velocity turns, where the top's animation starts. 'frame_word' the
   advance's frame word, or the animation group 0x4E (the original's D1). 'anim_record' the animation record (the
   original's A0). */
void old_hawk::tomahawk_buster_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	cycles((int16_t)player->vel_x < 0 ? 22 : 20);
	if ((int16_t)player->vel_x < 0)
	{
		player->substate += 2u;
		frame_word = 0x4Eu;
		uint32_t anim_index = 3u;
		cycles(38);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		integrate_motion(player);    /* (the original has its own copy) */
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		integrate_motion(player);    /* (the original has its own copy) */
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The top: animating, and on the animation's marked frame the drop (down 0x180, straight). A copy of
   hawk::tomahawk_buster_top (the same code at its own addresses). 'frame_word' the frame word of the record the
   advance left (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void old_hawk::tomahawk_buster_top(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->vel_y = -0x180;
		player->accel_y = 0x4C;
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(80);
	}
	cycles(16);
}

/* The landing: animating (to the animation's marked frame), down to the floor, where Hawk lands with the paired
   sound. A copy of hawk::tomahawk_buster_land (the same code at its own addresses). 'frame_word' the frame word,
   the ground gap or the sound's word (the original's D1). */
void old_hawk::tomahawk_buster_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	uint32_t clamped = 0, spare_word = 0;
	bool zero = false;
	floor_clamp(player, clamped, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Condor Dive, by its substate (the table at 0x0A5B04). 'work' the jump table's offset, then the substate's
   word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'third'
   the sound's third longword, or the frames left (the original's D3). */
void old_hawk::condor_dive(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, old_hawk_condor_dive_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case CD_START:
		old_hawk(p_player).condor_dive_start((uint8_t)substate, work, loader_facing, third, anim_record, anim_loader);
		return;
	case CD_WAIT:
		anim::advance_step_at_frame_zero(p_player, work, anim_record);    /* (the original has its own copy) */
		return;
	case CD_DIVE:
		old_hawk(p_player).condor_dive_dive(work, loader_facing, third, anim_record, anim_loader);
		return;
	case CD_SLIDE:
		condor_dive_slide(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CD_BOUNCE:
		condor_dive_bounce(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_hawk_condor_dive_table_ADDRESS + (int16_t)work);
	}
}

/* The Condor Dive's start: the hit flag cleared, the dive's motion (forward 0xB00, down 0x300), its animation
   (group 0x50, reset) and the sound 0x170009A. 'sound_id' the start sound's word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, then the sound's pan (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void old_hawk::condor_dive_start(uint8_t anim_index, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.special_hit_landed = 0u;
	player->vel_x = 0xB00;
	player->vel_y = -0x300;
	player->accel_x = 0;
	player->accel_y = 8;
	cycles((player->facing != FACING_LEFT) ? 118 : 116);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x50u;
	cycles(26);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	sound_id = 0x170009Au;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The dive: having hit (special_hit_landed, from the hit freeze) Hawk bounces back off the opponent (0x200, up
   0x5C0); otherwise he falls no slower than 0x40 down to the floor, where he slides on (the sound 0x1A30195 by his
   side, 0x300 slowing by 0x20) launching the slide's effects. 'frame_word' the frame word, the ground gap, the
   sound's word or the animation group (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, or the sound's pan (the original's D2). 'third' the slide sound's third longword (the original's D3).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's address (the
   original's A4). */
void old_hawk::condor_dive_dive(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((my.special_hit_landed != 0u) ? 22 : 24);
	if (my.special_hit_landed != 0u)
	{
		player->substate = CD_BOUNCE;
		player->vel_x = 0x200;
		player->vel_y = 0x5C0;
		player->accel_x = 0;
		player->accel_y = 0x48;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		set_low_word(frame_word, 0x50u);
		uint32_t anim_index = 2u;
		bool negative = false;
		cycles(26);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles((int16_t)player->vel_y <= -0x40 ? 38 : 36);
	if ((int16_t)player->vel_y > -0x40)
	{
		player->vel_y = -0x40;
		player->accel_y = 0;
		cycles(32);
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	uint32_t clamped = 0, spare_word = 0;
	bool zero = false;
	floor_clamp(player, clamped, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	frame_word = 0x1A30195u;
	set_low_word(third, 0xA0u);
	cycles(54);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
	player->vel_y = 0;
	player->accel_y = 0;
	player->air_state = 0u;
	player->vel_x = 0x300;
	player->accel_x = 0x20;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	my.object_launch_timer = 3u;
	my.object_launch_type = 4u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The slide: to neutral once it stops (its velocity turned); every 0xD frames (3 the first time) an effect
   launched, of variant 4 and 0xA by turns. 'frame_word' the advance's frame word (the original's D1).
   'launch_type' the effect's variant launched, or the loader's facing to neutral (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void old_hawk::condor_dive_slide(uint32_t &frame_word, uint32_t &launch_type, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
		{
			cycles(10);
			p_player = player;
			return_to_neutral(frame_word, launch_type, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x >= 0)
		{
			cycles(10);
			cycles(10);
			p_player = player;
			return_to_neutral(frame_word, launch_type, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles((player->old_hawk.object_launch_timer != 0u) ? 22 : 20);
	if (player->old_hawk.object_launch_timer != 0u)
	{
		player->old_hawk.object_launch_timer--;
		cycles(26);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->old_hawk.object_launch_timer = 0xDu;
	launch_type = player->old_hawk.object_launch_type;
	player->old_hawk.object_launch_type = 0xAu;
	cycles((launch_type == 4u) ? 66 : 64);
	if (launch_type != 4u)
	{
		player->old_hawk.object_launch_type = 4u;
		cycles(16);
	}
	cycles(12);
	projectile_launch((uint8_t)launch_type, player, anim_record, anim_loader);
	p_player = player;
}

/* The bounce off the opponent: animating, falling, until the floor, then to neutral. A copy of Honda's
   oicho_throw_land_recover (the same code at its own addresses). 'frame_word' the ground gap, or the advance's frame
   word (the original's D1). 'loader_facing' cleared for neutral (the original's D2). 'anim_record' the animation
   record (the original's A0). */
void old_hawk::condor_dive_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	apply_friction(p_player);
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		cycles(18);
		uint32_t clamped = 0, spare_word = 0;
		bool zero = false;
		floor_clamp(p_player, clamped, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(12);
			loader_facing = 0u;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Mexican Typhoon, by its substate (the table at 0x0A5C86). 'work' the jump table's offset, then the
   substate's word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's
   D2). 'throw_reach' the slam's x offset, or the recovery's kept word (the original's D4). 'anim_record' the
   animation record (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void old_hawk::mexican_typhoon(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, old_hawk_mexican_typhoon_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case MT_START:
		anim_loader = old_hawk(p_player).mexican_typhoon_start((uint8_t)substate, work, loader_facing, anim_record);
		return;
	case MT_TAKE_OFF:
		old_hawk(p_player).mexican_typhoon_take_off(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_RISE:
		old_hawk(p_player).mexican_typhoon_rise(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_FALL:
		old_hawk(p_player).mexican_typhoon_fall(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_SLAM:
		old_hawk(p_player).mexican_typhoon_slam(work, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case MT_LAND_START:
		anim_loader = old_hawk(p_player).mexican_typhoon_land_start(work, loader_facing, third, anim_record);
		return;
	case MT_LAND:
		landing_clamp_pair_sound(p_player, work, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case MT_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_hawk_mexican_typhoon_table_ADDRESS + (int16_t)work);
	}
}

/* The Mexican Typhoon's start: its animation (group 0x52, reset). 'group_word' the animation group 0x52 started, in
   its low word (the original's D1). */
uint32_t old_hawk::mexican_typhoon_start(uint8_t anim_index, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	cycles(34);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The take-off, on the animation's marked frame: the sound 0x171009B and the strength's velocities and
   accelerations (0x0A5CEE, a row of four words). 'sound_id' the take-off sound's word, then the advance's frame
   word (the original's D1). */
void old_hawk::mexican_typhoon_take_off(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		sound_id = 0x171009Bu;
		cycles(46);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)my.mexican_typhoon_strength << 2);
		player->vel_x = old_hawk_mexican_typhoon_sub_2_data[strength_x4 / 2u];
		player->accel_x = old_hawk_mexican_typhoon_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = old_hawk_mexican_typhoon_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = old_hawk_mexican_typhoon_takeoff_accel_y[strength_x4 / 2u];
		cycles((player->facing != FACING_LEFT) ? 152 : 150);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	anim::advance(player, sound_id, anim_record);
}

/* The rise: animating (with the spin's sound, anim::frame_sound_59) up to the top, where the fall begins
   with the strength's velocity (0x0A5D06) and its flag is cleared. 'sound_id' the spin sound's word or the frame
   word (the original's D1). */
void old_hawk::mexican_typhoon_rise(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		anim::frame_sound_59(player, sound_id, sound_pan, third, anim_record, kept_pointer);    /* (the original has its own copy) */
		return;
	}
	player->substate += 2u;
	my.mexican_typhoon_landing = 0u;
	const uint16_t strength_x2 = (uint16_t)(my.mexican_typhoon_strength * 2u);
	player->vel_y = old_hawk_mexican_typhoon_sub_4_data[strength_x2 / 2u];
	player->accel_y = old_hawk_mexican_typhoon_ascend_accel_y[strength_x2 / 2u];
	player->vel_x = 0;
	player->accel_x = 0;
	cycles(140);
}

/* The fall: animating (with the spin's sound); past the animation's first marked frame its second animation (once:
   the flag mexican_typhoon_landing); at the floor the slam's animation. 'anim_group' the frame word, the animation
   group or the ground gap (the original's D1). */
void old_hawk::mexican_typhoon_fall(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;    /* (one flag for both set_animation calls, as in the original) */

	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::frame_sound_59(player, anim_group, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
	cycles((my.mexican_typhoon_landing != 0u) ? 22 : 20);
	if (my.mexican_typhoon_landing == 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			my.mexican_typhoon_landing = 1u;
			set_low_word(anim_group, 0x52u);
			uint32_t anim_index = 1u;
			cycles(46);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		}
	}
	cycles(18);
	uint32_t clamped = 0, spare_word = 0;
	bool zero = false;
	floor_clamp(player, clamped, anim_group, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	set_low_word(anim_group, 0x52u);
	uint32_t anim_index = 2u;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The slam: both players' hit freeze (0xC), the throw's damage (the strength's, 0x0A5E08; reaction 0xE, by Hawk's
   side), Hawk's bounce back (0x380, up 0x500) and the camera's shake; p_opponent is left on the opponent.
   'attacker_facing' the hit's attacker facing (the original's D1). 'hit_class' the strength's hit class (the
   original's D2). 'effect_variant' the hit effect's variant (2) (the original's D3). 'offset_x' the hit's x offset
   by the side (the original's D4). 'effect_object' the hit's effect object (the original's A4). 'p_opponent' the
   original's A0. */
void old_hawk::mexican_typhoon_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	hit_class = old_hawk_mexican_typhoon_sub_8_data[my.mexican_typhoon_strength / 2u];
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	const uint8_t hit_reaction_major = 0xEu;
	attacker_facing = player->facing;
	set_low_byte(effect_variant, 2u);
	const uint32_t sounds = 0x1180050u;
	set_low_word(offset_x, 0xFFDAu);
	const uint16_t offset_y = 0u;
	cycles((player->facing == FACING_LEFT) ? 164 : 162);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	hit_apply_damage(hit_reaction_major, offset_y, sounds, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x380;
	player->vel_y = 0x500;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->anim_frame = 0u;
	cycles(28);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The landing's start: the opponent's byte 0x1F5 cleared, the landing's animation, then its first frame
   (landing_clamp_pair_sound). 'anim_group' the animation group 0x52, then the landing's word (the
   original's D1). */
uint32_t old_hawk::mexican_typhoon_land_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	mem_write8((int16_t)player->opponent + 0x1F5u, 0u);
	set_low_word(anim_group, 0x52u);
	uint32_t anim_index = 3u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	landing_clamp_pair_sound(player, anim_group, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
	return anim_loader;
}
