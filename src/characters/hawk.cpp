/**
 *    Name:        characters/hawk.cpp
 *    Description: T. Hawk's own code: his special moves' motions and commits (the Double Typhoon's spin, the
 *                 Mexican Typhoon's half circle, the Tomahawk Buster, the Condor Dive), the specials' states,
 *                 his normals and throws, his win pose and the computer's play of him
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1). */
void hawk::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, hawk_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(hawk_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start (0x0943A6): on an attack button's edge, a crouching normal (action mode
   ACTION_CROUCH), counted in attacks_started. p_zero set where there was no edge, else clear. 'picked_strength'
   the attack's picked strength, then the jump table's offset (the original's D1). 'sound_pan' the normal's sound
   pan (the original's D2). 'third' the sound's third longword (the original's D3). 'kept_pointer' kept across the
   sound request (the original's A4). */
void hawk::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, hawk_input_edge_j_table[action_phase / 2u]);
	cycles(80);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		crouch_normal(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(hawk_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, a jumping normal (action mode ACTION_JUMP), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear; p_negative cleared. 'picked_strength' the attack's picked strength, then the jump table's offset
   (the original's D1). 'anim_loader' the animation loader's address, cleared (the original's A4). */
void hawk::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	set_low_word(picked_strength, hawk_input_edge_k_table[action_phase / 2u]);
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
		invalid_jump(hawk_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(44);
	p_negative = false;
}

/* The command reader: clears the reversal latch and reads the special moves' motions each frame (the Double
   Typhoon's spin, the Mexican Typhoon's half circle and the Tomahawk Buster's); then, high in a jump and still
   rising, the three punches pressed together (or released together) start the Condor Dive. 'motion_word' the
   motions' working word, handed back (the original's D1). 'held_direction' the direction held, in its low byte
   (the original's D2). */
void hawk::motion_driver(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	double_typhoon_motion(motion_word, held_direction, one_way_dir, other_way_dir, saved_pointer, kept_pointer);
	cycles(18);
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
						uint32_t unused_table = 0;
						my.special_id = CONDOR_DIVE;
						cycles(16);
						condor_dive_commit(motion_word, unused_table, zero);
						return;
					}
				}
			}
		}
	}
	cycles(16);
}

/* The reversal entry: with the reversal flag set and the move's buttons still held (the Double Typhoon's by
   action_hold, the others' by action_hold_plain), commits the special move the reversal id names; else
   committed 0 and p_zero set. 'committed' nonzero once a move commits, else 0 (the original's D0). 'scratch' the
   hold test's word, then the commit's scratch (the original's D1). */
void hawk::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	const uint8_t reversal_id = player->reversal_id;
	cycles((reversal_id != DOUBLE_TYPHOON) ? 26 : 24);
	cycles(18);
	if (reversal_id != DOUBLE_TYPHOON)
		scratch = action_hold_plain(p_zero);
	else
		scratch = action_hold(player, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	if (reversal_id == DOUBLE_TYPHOON)
		cycles(10);
	my.special_id = player->reversal_id;
	scratch = hawk_reversal_entry_e_table[my.special_id / 2u];
	cycles(64);
	switch (my.special_id)
	{
	case TOMAHAWK_BUSTER:
		committed = tomahawk_buster_commit(scratch, strength_table, p_zero);
		break;
	case CONDOR_DIVE:
		committed = condor_dive_commit(scratch, strength_table, p_zero);
		break;
	case MEXICAN_TYPHOON:
		committed = mexican_typhoon_reversal(scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	case DOUBLE_TYPHOON:
		double_typhoon_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(hawk_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* The Double Typhoon's motion (a full circle, then a punch): runs its step, outside a reaction. 'motion_word' the
   step's working word, handed back (the original's D1). 'held_direction' the direction held, in its low byte (the
   original's D2). 'saved_pointer' kept across the throw attempt (the original's A0). */
void hawk::double_typhoon_motion(uint32_t &motion_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	cycles(18);
	const bool free_to_act = reaction_gate();
	cycles((!free_to_act) ? 10 : 12);
	if (!free_to_act)
	{
		cycles(16);
		return;
	}
	const uint16_t step = my.double_typhoon_motion_step;
	set_low_word(motion_word, hawk_double_typhoon_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SPIN_DIR_1:
		spin_first_dir(motion_word, held_direction);
		break;
	case SPIN_DIR_2:
		spin_second_dir(held_direction, one_way_dir, other_way_dir);
		break;
	/* (the original's five copies of the next direction's step, with their branches' lengths) */
	case SPIN_DIR_3:
		held_direction = spin_next_dir(hawk_spin_dir_c_data, 0, 38, held_direction);
		break;
	case SPIN_DIR_4:
		held_direction = spin_next_dir(hawk_spin_next_dir_data, 0, 42, held_direction);
		break;
	case SPIN_DIR_5:
		held_direction = spin_next_dir(hawk_spin_dir_e_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_6:
		held_direction = spin_next_dir(hawk_spin_dir_f_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_7:
		held_direction = spin_next_dir(hawk_spin_dir_g_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_LAST:
		spin_last_dir(motion_word, held_direction, one_way_dir, other_way_dir, saved_pointer, kept_pointer);
		break;
	case SPIN_PUNCH:
		double_typhoon_strength_pick(motion_word, held_direction, one_way_dir, other_way_dir, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(hawk_double_typhoon_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Opens the spin's random window (8 frames and more) for its next step (inline in the original, in each of the
   first seven steps). 'rng_taps' the random number's taps as rng leaves them (the original's D1). */
void hawk::spin_window_open()
{
	uint32_t rng_taps = 0;
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	my.spin_window = hawk_spin_windows[random & 0x1Fu];
	my.spin_window += 8u;
	cycles(62);
}

/* The spin's first step: the first direction held (of the four) picks where the circle starts, and opens a
   random window (8 frames and more) for the next. 'rotation_word' the rotation picked, or rng's taps once the window
   opens (the original's D1). 'held_direction' the direction held, in its low byte (the original's D2). */
void hawk::spin_first_dir(uint32_t &rotation_word, uint32_t &held_direction)
{
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		my.double_typhoon_motion_step = SPIN_DIR_1;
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
	my.double_typhoon_motion_step += 2u;
	my.double_typhoon_rotation = rotation;
	cycles(38);
	spin_window_open();
	rotation_word = rotation;
	set_low_byte(held_direction, direction);
}

/* The spin's second step: within the window, the next direction one way round or the other; the way it
   goes (the rotation's low bit) is kept for the rest. 'held_direction' the direction held, in its low byte (the
   original's D2). 'one_way_dir' the next direction one way round, in its low byte (the original's D3).
   'other_way_dir' the next direction the other way round, in its low byte (the original's D4). */
void hawk::spin_second_dir(uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir)
{
	const uint8_t window = my.spin_window;
	my.spin_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.double_typhoon_motion_step = SPIN_DIR_1;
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
	const uint16_t rotation = my.double_typhoon_rotation;
	const uint8_t one_way = hawk_spin_second_dir_data[rotation];
	const uint8_t other_way = hawk_spin_dir_b_double_typhoon_rotation_data[rotation];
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
	my.double_typhoon_motion_step += 2u;
	my.double_typhoon_rotation += the_other_way;
	cycles(50);
	uint32_t ignored = 0;
	spin_window_open();
	set_low_byte(held_direction, direction);
	set_low_byte(one_way_dir, one_way);
	set_low_byte(other_way_dir, other_way);
}

/* A spin step (the third to the seventh): within the window, the next direction round, the one the step's
   table holds for the rotation, opens the next window. The original has it five times, its branches of
   two lengths: branch_extra (0 or 4) is what the window's and the direction's tests charge more when not
   taken, match_cycles what the match's test charges when it matches. 'held_direction' the direction held, in its low
   byte (the original's D2). */
uint32_t hawk::spin_next_dir(const uint8_t *next_dirs, int branch_extra, int match_cycles, uint32_t held_direction)
{
	const uint8_t window = my.spin_window;
	my.spin_window = window - 1u;
	cycles((window == 1u) ? 26 : 24 + branch_extra);
	if (window == 1u)
	{
		my.double_typhoon_motion_step = SPIN_DIR_1;
		cycles(20);
		cycles(16);
		return held_direction;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	set_low_byte(held_direction, direction);
	cycles((direction == 0u) ? 30 : 28 + branch_extra);
	if (direction == 0u)
	{
		cycles(16);
		return held_direction;
	}
	const uint8_t next_dir = next_dirs[my.double_typhoon_rotation];
	cycles((direction != next_dir) ? 40 : match_cycles);
	if (direction != next_dir)
	{
		cycles(16);
		return held_direction;
	}
	my.double_typhoon_motion_step += 2u;
	cycles(26);
	uint32_t ignored = 0;
	spin_window_open();
	return held_direction;
}

/* The spin's last direction: within the window, it closes the circle, leaves 0x12 frames for the punch
   and reads it at once. 'work' the punch read's working word (the original's D1). 'held_direction' the direction
   held, in its low byte (the original's D2). 'one_way_dir' the next direction one way round (the original's D3).
   'other_way_dir' the next direction the other way round (the original's D4). 'saved_pointer' kept across the throw
   attempt (the original's A0). */
void hawk::spin_last_dir(uint32_t &work, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t window = my.spin_window;
	my.spin_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.double_typhoon_motion_step = SPIN_DIR_1;
		cycles(20);
	}
	else
	{
		const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
		set_low_byte(held_direction, direction);
		cycles((direction == 0u) ? 30 : 32);
		if (direction != 0u)
		{
			const uint8_t last_dir = hawk_spin_last_dir_data[my.double_typhoon_rotation];
			cycles((direction != last_dir) ? 40 : 42);
			if (direction == last_dir)
			{
				my.double_typhoon_motion_step += 2u;
				my.spin_window = 0x12u;
				cycles(42);
				double_typhoon_strength_pick(work, held_direction, one_way_dir, other_way_dir, saved_pointer, kept_pointer);
				return;
			}
		}
	}
	cycles(16);
}

/* The spin's punch, within the window: a punch pressed or released picks the strength (light, medium,
   heavy: 0, 1, 2) and, the buttons still held, tries the throw and commits the Double Typhoon. Without a
   commit it is kept as the reversal to try (once the reversal flag is set). 'button_mask' the three punches' mask,
   then the hold's and throw's word (the original's D1). 'held_direction' the direction held, then the throw's sound
   pan (the original's D2). 'one_way_dir' the next direction one way round, then the throw's third (the original's
   D3). 'other_way_dir' the next direction the other way round, then the throw's reach (the original's D4).
   'saved_pointer' kept across the throw attempt (the original's A0). */
void hawk::double_typhoon_strength_pick(uint32_t &button_mask, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t window = my.spin_window;
	my.spin_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.double_typhoon_motion_step = SPIN_DIR_1;
		cycles(36);
		return;
	}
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
		cycles(zero ? 10 : 12);
		if (zero)
		{
			cycles(20);
			return;
		}
	}
	uint8_t strength = 0u;
	cycles((buttons & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((buttons & LIGHT_PUNCH) == 0u)
	{
		strength = 1u;
		cycles((buttons & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((buttons & MEDIUM_PUNCH) == 0u)
		{
			strength = 2u;
			cycles((buttons & HEAVY_PUNCH) == 0u ? 24 : 22);
			if ((buttons & HEAVY_PUNCH) == 0u)
			{
				cycles(20);
				return;
			}
		}
	}
	my.double_typhoon_strength = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = DOUBLE_TYPHOON;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	button_mask = action_hold(player, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		cycles(22);
		button_mask = throw_attempt(4u, held_direction, one_way_dir, other_way_dir, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(20);
			return;
		}
		uint32_t ignored = 0;
		ignored = double_typhoon_commit(button_mask, saved_pointer, zero);
		return;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch != 0u)
	{
		cycles(20);
		return;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		return;
	}
	player->reversal_commit_latch = 1u;
	cycles(16);
	cycles(20);
}

/* Commits the Double Typhoon: the special move's state with its substate and variant cleared, the motion
   reset, the opponent (left in p_opponent) let off the screen's clamp, the attack flag and the throw
   immunity set, the attack counted, then the difficulty event. 'committed' all ones once the move commits (the
   original's D0). */
uint32_t hawk::double_typhoon_commit(uint32_t &scratch, ram_ref<struct player> p_opponent, bool &p_zero)
{
	uint32_t committed = 0;
	my.special_id = DOUBLE_TYPHOON;
	player->state = PLAYER_SPECIAL_MOVE;
	my.double_typhoon_motion_step = SPIN_DIR_1;
	player->substate = 0u;
	player->state_variant = 0u;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->screen_clamp_off = 1u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(174);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, p_opponent.address);
	committed = 0xFFFFFFFFu;
	cycles(20);
	p_zero = false;
	return committed;
}

/* The Double Typhoon as the reversal (entry 6 of the reversal check's table at 0x093B54): the throw tried,
   and committed when it takes; else committed 0 and p_zero set. 'committed' nonzero once the move commits, else 0
   (the original's D0). 'sound_pan' the throw sound's pan (the original's D2). 'third' the throw sound's third
   longword (the original's D3). 'throw_reach' the throw's reach (the original's D4). 'strength_table' kept across
   the throw, then the opponent (the original's A0). */
void hawk::double_typhoon_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(22);
	scratch = throw_attempt(4u, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (p_zero)
	{
		cycles(10);
		committed = 0u;
		cycles(20);
		return;
	}
	committed = double_typhoon_commit(scratch, strength_table, p_zero);
}

/* The Tomahawk Buster's motion (forward, down, down-forward, then a punch): runs its step (0x093E1C). 'work' the
   step's working word, handed back (the original's D1). */
uint32_t hawk::tomahawk_buster_motion(uint32_t work)
{
	const uint8_t step = my.tomahawk_buster_motion_step;
	set_low_word(work, hawk_tomahawk_buster_motion_table[step / 2u]);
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
		invalid_jump(hawk_tomahawk_buster_motion_table_ADDRESS + (int16_t)work);
	}
}

/* Opens a motion's random window from its table of windows (inline in the original, in the Tomahawk Buster's
   first two steps and the half circle's first three). 'rng_taps' the random number's taps as rng leaves them (the
   original's D1). */
void hawk::motion_window_open(uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* The motion's first step: forward held opens a random window for the next. 'work' rng's taps, handed back (the
   original's D1). */
uint32_t hawk::tomahawk_buster_forward(uint32_t work)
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
	motion_window_open(my.tomahawk_buster_motion_window, hawk_move_8d_windows, work);
	return work;
}

/* The second step: down, within the window, opens the next. 'work' rng's taps, handed back (the original's D1). */
uint32_t hawk::tomahawk_buster_down(uint32_t work)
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
	motion_window_open(my.tomahawk_buster_motion_window, hawk_move_8d_windows, work);
	return work;
}

/* The third step: down-forward, within the window, leaves 0xC frames for the punch and reads it at once. 'work' the
   punches' mask, handed back (the original's D1). */
uint32_t hawk::tomahawk_buster_down_forward(uint32_t work)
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

/* The last step: within the window, a punch pressed or released. 'work' the punches' mask, handed back (the
   original's D1). */
uint32_t hawk::tomahawk_buster_punch(uint32_t work)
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
   enough of the window left for it, and the buttons held, commits the move. Without a commit it is kept as
   the reversal to try (once the reversal flag is set). Hands back the strength, or once the hold is tested its
   word (the original's D1). */
uint32_t hawk::tomahawk_buster_strength_pick(uint8_t buttons)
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
	const uint8_t window_needed = (uint8_t)hawk_tomahawk_buster_strength_pick_data[strength / 2u];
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
		uint32_t unused_table = 0;
		my.special_id = TOMAHAWK_BUSTER;
		my.tomahawk_buster_strength = my.tomahawk_buster_strength_pending;
		cycles(36);
		tomahawk_buster_commit(strength, unused_table, zero);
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

/* Commits the Tomahawk Buster (entry 0 of the reversal check's table at 0x093B54): the special move's state
   with its substate and variant cleared, the motion reset, the attack flag set and the attack counted,
   then 6 to the super meter and the difficulty event. Hands back 1 in the low byte once the move commits (the
   original's D0). 'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the
   difficulty range's scratch pointer (the original's A0). */
uint32_t hawk::tomahawk_buster_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.tomahawk_buster_motion_step = BUSTER_MOTION_FORWARD;
	player->attack_flag = 1u;
	attacks_started++;
	uint32_t committed = 6u;
	cycles(118);
	super_meter_add((uint8_t)committed);
	cycles(18);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
	return committed;
}

/* Commits the Condor Dive (entry 2 of the reversal check's table at 0x093B54): the special move's state
   with its substate and variant cleared, the hit flag cleared, the attack flag set and the attack counted,
   then the difficulty event and 8 to the super meter. Hands back 1 (the original's D0). 'scratch' the
   difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch pointer
   (the original's A0). */
uint32_t hawk::condor_dive_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_hit_landed = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(8u);
	cycles(24);
	p_zero = false;
	return 1u;
}

/* The Mexican Typhoon's motion (a half circle, then a punch): runs its step (0x093FDE). 'motion_word' the step's
   working word, handed back (the original's D1). 'held_direction' the direction held, in its low byte (the
   original's D2). 'one_way_dir' the next direction one way round (the original's D3). 'other_way_dir' the next
   direction the other way round (the original's D4). */
void hawk::mexican_typhoon_motion(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	const uint16_t step = my.mexican_typhoon_motion_step;
	set_low_word(motion_word, hawk_move_dispatch_92_table[step / 2u]);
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
		invalid_jump(hawk_move_dispatch_92_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The half circle's first step (entry 0 of the motion's table at 0x093FDE): the first direction held (of
   the four) picks where it starts, and opens a random window for the next. 'rotation_word' the rotation picked, or
   rng's taps once the window opens (the original's D1). 'held_direction' the direction held, in its low byte (the
   original's D2). */
void hawk::mexican_typhoon_first_dir(uint32_t &rotation_word, uint32_t &held_direction)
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
	motion_window_open(my.mexican_typhoon_window, hawk_move_windows, rotation);
	rotation_word = rotation;
	set_low_byte(held_direction, direction);
}

/* The second step (entry 2): within the window, the next direction one way round or the other; the way it
   goes (the rotation's low bit) is kept for the rest. 'held_direction' the direction held, in its low byte (the
   original's D2). 'one_way_dir' the next direction one way round, in its low byte (the original's D3).
   'other_way_dir' the next direction the other way round, in its low byte (the original's D4). */
void hawk::mexican_typhoon_second_dir(uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir)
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
	const uint8_t one_way = hawk_move_92_2_data[rotation];
	const uint8_t other_way = hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data[rotation];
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
	motion_window_open(my.mexican_typhoon_window, hawk_move_windows, ignored);
	set_low_byte(held_direction, direction);
	set_low_byte(one_way_dir, one_way);
	set_low_byte(other_way_dir, other_way);
}

/* The third step (entry 4): within the window, the next direction round opens the next window. 'held_direction' the
   direction held, in its low byte (the original's D2). */
uint32_t hawk::mexican_typhoon_third_dir(uint32_t held_direction)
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
	const uint8_t next_dir = hawk_move_92_4_data[my.mexican_typhoon_rotation];
	cycles((direction != next_dir) ? 40 : 38);
	if (direction != next_dir)
	{
		cycles(16);
		return held_direction;
	}
	my.mexican_typhoon_motion_step += 2u;
	cycles(26);
	uint32_t ignored = 0;
	motion_window_open(my.mexican_typhoon_window, hawk_move_windows, ignored);
	return held_direction;
}

/* The last direction (entry 6): within the window, it ends the half circle; the window starts over, now
   counting up, and the punch is read at once. 'work' the punch read's working word (the original's D1).
   'held_direction' the direction held, then the throw's sound pan (the original's D2). */
void hawk::mexican_typhoon_last_dir(uint32_t saved_pointer, uint32_t &work, uint32_t &held_direction, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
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
			const uint8_t last_dir = hawk_move_92_6_data[my.mexican_typhoon_rotation];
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
void hawk::mexican_typhoon_window_tick(void)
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

/* The half circle's punch (entry 8): a punch pressed or released picks the strength, the light one at any
   time, the medium up to 0xA frames, the heavy up to 8; with the buttons held, the throw is tried and the
   Mexican Typhoon committed. Without a commit it is kept as the reversal to try (once the reversal flag is
   set). 'button_mask' the three punches' mask, then the hold's and throw's word (the original's D1). */
void hawk::mexican_typhoon_strength_pick(uint32_t saved_pointer, uint32_t &button_mask, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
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
	ignored = mexican_typhoon_commit(button_mask, ignored_opponent, zero);
}

/* The Mexican Typhoon as the reversal (entry 4 of the reversal check's table at 0x093B54): the throw tried,
   and committed with the reversal's strength when it takes. Returns 1 once committed, else 0 with p_zero set (the
   original's D0). 'saved_pointer' kept across the throw, then the opponent (the original's A0). */
uint32_t hawk::mexican_typhoon_reversal(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	throw_kind = mexican_typhoon_commit(sound_id, saved_pointer, p_zero);
	return throw_kind;
}

/* Commits the Mexican Typhoon: the special move's state with its substate and variant cleared, the motion
   reset, the opponent (left in p_opponent) let off the screen's clamp, the attack flag and the throw
   immunity set, the attack counted, then the difficulty event and 0x14 to the super meter. 'committed' 1 once the
   move commits (the original's D0). */
uint32_t hawk::mexican_typhoon_commit(uint32_t &scratch, ram_ref<struct player> p_opponent, bool &p_zero)
{
	uint32_t committed = 0;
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
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, p_opponent.address);
	cycles(22);
	super_meter_add(0x14u);
	committed = 1u;
	cycles(24);
	p_zero = false;
	return committed;
}

/* The standing punch (entry 0 of the table at 0x0941F4): the light, medium or heavy one by the button. 'sound_id'
   the jump table's offset, then the normal's sound word (the original's D1). */
void hawk::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, hawk_stand_punch_pick_table[strength / 2u]);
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
		invalid_jump(hawk_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* What a standing normal keeps for its chain and its far version: its button (high byte the kicks', low
   byte the punches'), the far range (0x28) and the far version's action step; not a light chain. */
void hawk::stand_normal_setup(uint16_t button, uint8_t far_action_step)
{
	my.light_attack = 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.far_range_high = 0u;
	my.far_range_low = 0x28u;
	my.far_action_step = far_action_step;
}

/* The standing light punch (entry 0 of the table at 0x094204): action step 1, or 0 with left or right held
   (curr_input's bits 0 and 1), and its sound. 'sound_id' the light punch's sound word (the original's D1).
   'sound_pan' the sound's pan (the original's D2). 'third' the sound's third longword (the original's D3).
   'kept_pointer' kept across the sound request (the original's A4). */
void hawk::stand_punch_light(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   punches, the heavy kick: entries 2 and 4 of the table at 0x094204 and entry 4 of the one at 0x0942D8, the
   original's three copies): with the throw of throw_kind taken, action step throw_step; otherwise the far action
   step (near_step + 1), or near_step within near_gap of the opponent, with its sound. */
void hawk::stand_normal_or_throw(uint8_t curr_input, uint16_t button, uint8_t near_step, uint16_t near_gap, uint32_t throw_kind, uint8_t throw_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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

/* The standing kick (entry 2 of the table at 0x0941F4): the light, medium or heavy one by the button. 'sound_id' the
   jump table's offset, then the normal's sound word (the original's D1). */
void hawk::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, hawk_stand_kick_pick_table[strength / 2u]);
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
		invalid_jump(hawk_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light and medium kicks (entries 0 and 2 of the table at 0x0942D8): the far action step
   (near_step + 1), or near_step within 0x28 of the opponent, with its sound. 'sound_id' the kick's sound word (the
   original's D1). 'sound_pan' the sound's pan (the original's D2). 'third' the sound's third longword (the
   original's D3). 'kept_pointer' kept across the sound request (the original's A4). */
void hawk::stand_kick(uint16_t button, uint8_t near_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* A crouching normal (entries 0 and 2 of the table at 0x0943A6): the action step by the button, with its
   sound; the light punch chains (light_attack, with its button and animation group 0x46). 'sound_id' the normal's
   sound word (the original's D1). 'sound_pan' the sound's pan (the original's D2). 'third' the sound's third
   longword (the original's D3). 'kept_pointer' kept across the sound request (the original's A4). */
void hawk::crouch_normal(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The jumping punch (entry 0 of the table at 0x094408): its action step by the button and the jump (straight
   up, or moving), and its animation (group 0x4A). 'anim_group' the jump table's offset, then the punch's sound
   word, then the animation group 0x4A (the original's D1). 'third' the sound's third longword (the original's
   D3). 'anim_loader' the animation loader's address, kept across the sound request, then cleared (the original's
   A4). */
void hawk::jump_punch_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, hawk_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(kept_pointer, player, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_punch_step(curr_input, 1u, 7u, kept_pointer, anim_group, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		jump_punch_step(curr_input, 2u, 6u, kept_pointer, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump(hawk_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Au);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The jumping medium and heavy punches (entries 2 and 4 of the table at 0x094428, two copies in the
   original): action step step, or step + 3 in a moving jump, down_step then with down held (curr_input's bit 2);
   with its sound (variant step). 'kept_pointer' kept across the sound request (the original's A4). 'sound_id' the
   punch's sound word (the original's D1). 'sound_pan' the sound's pan (the original's D2). 'third' the sound's
   third longword (the original's D3). */
void hawk::jump_punch_step(uint8_t curr_input, uint8_t step, uint8_t down_step, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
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

/* The jumping kick (entry 2 of the table at 0x094408): its action step by the button and the jump (the
   shared action_step_0_or_3, _1_or_4 and _2_or_5, which the original has copies of here), and its
   animation (group 0x4C). 'anim_group' the jump table's offset, then the kick's sound word, then the animation
   group 0x4C (the original's D1). 'loader_facing' the sound's pan, then the low byte the animation's loader leaves
   (the original's D2). 'anim_loader' the animation loader's address, kept across the sound request, then cleared
   (the original's A4). */
void hawk::jump_kick_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, hawk_jump_kick_pick_table[strength / 2u]);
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
		invalid_jump(hawk_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Cu);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The normal attack's state (0x094510; as ryu::normal_state): while the hit freeze lasts, counts it down;
   otherwise runs the normal by the action mode: standing (normal_stand), crouching (normal_crouch).
   'char_x4' the register whose high byte the table index keeps (the original's D0). 'work' the jump table's
   offset, then the normal's word (the original's D1). */
void hawk::normal_state(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(work, hawk_normal_state_table[(int16_t)action_mode / 2]);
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
		invalid_jump(hawk_normal_state_table_ADDRESS + (int16_t)work);
	}
}

/* A standing normal (entry 0 of the table at 0x094510): the punch's or the kick's by the action phase. 'work' the
   jump table's offset, then the normal's word (the original's D1). */
void hawk::normal_stand(uint16_t action_mode, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(work, hawk_normal_stand_table[(int16_t)action_phase / 2]);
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
		invalid_jump(hawk_normal_stand_table_ADDRESS + (int16_t)work);
	}
}

/* A standing punch (entry 0 of the table at 0x094520), by its action step: the plain normals (0 to 5), the
   punch throw (STEP_THROW) and the hold (STEP_HOLD). 'work' the jump table's offset, then the normal's word (the
   original's D1). 'push_overlap' the push overlap word, or the throw's damage (the original's D4). */
void hawk::normal_stand_punch(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, hawk_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(hawk_normal_stand_punch_table_ADDRESS + (int16_t)work);
	}
}

/* A standing kick (entry 2 of the table at 0x094520), by its action step: the plain normals (0 to 5) and
   the hold (STEP_KICK_HOLD). 'work' the jump table's offset, then the normal's word (the original's D1). */
void hawk::normal_stand_kick(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, hawk_normal_stand_kick_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(hawk_normal_stand_kick_table_ADDRESS + (int16_t)work);
	}
}

/* A crouching normal (entry 2 of the table at 0x094510). The routine jumps by D0, the action phase itself, into its
   table (at 0x09456A) and not by the offset it read: the table's words run as code (an ORI.B into D4, then the
   step's own table), as normal_crouch_punch and normal_crouch_kick do. 'action_mode' the mode word, its high byte
   kept (the original's D0). 'work' the normal's word (the original's D1). 'push_overlap' the push overlap word, the
   table's code ORing into it (the original's D4). */
void hawk::normal_crouch(uint16_t action_mode, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
		invalid_jump(0x9456Au + (int16_t)action_phase);
	}
}

/* Where the crouching normal's jump lands for ATTACK_PUNCH: the ORI.B #4 into D4 the table's first word runs as,
   then the plain normal by the action step. 'action_phase' the phase word, its high byte kept (the original's D0).
   'work' the jump table's offset, then the normal's word (the original's D1). 'push_overlap' the push overlap word,
   ORed with 4 (the original's D4). */
void hawk::normal_crouch_punch(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	push_overlap |= 4u;
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(work, hawk_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(52);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_normal_crouch_table_ADDRESS + (int16_t)work);
	}
}

/* Where the crouching normal's jump lands for ATTACK_KICK: the ORI.B #0x2E into D4 and the BCLR of D0 (the bit D0's
   low five bits number) its words run as, then the plain normal by what is left of D0, doubled. 'action_phase' the
   phase word, its high byte kept (the original's D0). 'work' the jump table's offset, then the normal's word (the
   original's D1). 'push_overlap' the push overlap word, ORed with 0x2E (the original's D4). */
void hawk::normal_crouch_kick(uint16_t action_phase, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	push_overlap |= 0x2Eu;
	const uint32_t bit = action_phase & 0x1Fu;
	cycles(bit > 0xFu ? 2 : 0);
	const uint16_t step_x2 = (uint16_t)((action_phase & ~shl32(1u, (int)bit)) * 2u);
	set_low_word(work, hawk_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(48);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_normal_crouch_table_ADDRESS + (int16_t)work);
	}
}

/* A plain normal (the table at 0x094532's entries 0 to 0xA), by its substate: its start, then its animation.
   'step_x2' the action step doubled, its high byte kept (the original's D0). 'work' the jump table's offset, then
   the animation group or frame word (the original's D1). 'push_overlap' the push overlap word (the original's
   D4). */
void hawk::normal_plain(uint16_t step_x2, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = hawk(p_player).normal_plain_start(substate, work, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_normal_plain_table_ADDRESS + (int16_t)work);
	}
}

/* A plain normal's start: the next substate, and the animation group the table at
   hawk_normal_action_phase_animation_start_b_normal_anim_group holds for the action mode doubled plus the action
   phase (noted in normal_anim_group for a chain), at the action step. A copy of ken::normal_plain_start (the same
   code at its own addresses). 'substate_word' the register whose high byte the table index keeps (the original's
   D0). 'group_out' the animation group started, in its low word (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t hawk::normal_plain_start(uint16_t substate_word, uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = hawk_normal_action_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation (entry 2 of the table at 0x09458E): to neutral at its end; a light normal's button
   pressed again on a frame that allows it (and the stand checks passing) chains it again, the far version from the
   far range on, from the start of its animation. With the checks failing it goes to the neutral pose's handler at
   once (a light kick's press taking the punches out of the input). 'frame_word' the advance's frame word, or the
   chained animation group (the original's D1). 'push_overlap' the push overlap word (the original's D4). */
void hawk::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->hawk.light_attack == 0u) ? 22 : 20);
	if (player->hawk.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t button = ((uint32_t)player->hawk.attack_button_high << 8u) | player->hawk.attack_button_low;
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
		const uint16_t far_range = ((uint32_t)player->hawk.far_range_high << 8u) | player->hawk.far_range_low;
		cycles((x_gap < far_range) ? 34 : 32);
		if (far_range <= x_gap)
		{
			player->action_step = player->hawk.far_action_step;
			cycles(20);
		}
		set_low_word(frame_word, player->hawk.normal_anim_group);
		uint32_t anim_index = player->action_step;
		cycles(34);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	const uint16_t chained_button = ((uint32_t)player->hawk.attack_button_high << 8u) | player->hawk.attack_button_low;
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

/* The punch throw (entry 0xC of the table at 0x094532), by its substate: its start, its hit, then the animation to
   its end. 'anim_group' the jump table's offset, then the throw's animation word (the original's D1). */
void hawk::punch_throw(uint16_t step_x2, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(anim_group, hawk_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		hawk(p_player).punch_throw_start(anim_group, loader_facing, anim_loader);
		return;
	case THROW_HIT:
		hawk(p_player).punch_throw_hit(anim_group, loader_facing, third, damage, anim_loader);
		return;
	case THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(anim_group, loader_facing, third, damage, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_punch_throw_table_ADDRESS + (int16_t)anim_group);
	}
}

/* The punch throw's start (entry 0 of the table at 0x094642): with back held Hawk turns round (throwing the other
   way); the action step's animation of group 0x42. 'anim_group' the animation group started (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
void hawk::punch_throw_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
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

/* The punch throw's hit (entry 2 of the table at 0x094642), on its animation's marked frame: the sound 0x172009C
   and the hit (reaction 0, from Hawk's side, 0xB). 'sound_id' the hit sound's word, then Hawk's facing for the hit
   (the original's D1). 'sound_pan' the sound's pan, then the hit class (the original's D2). 'kept_pointer' kept
   across the sound, then the hit's effect object (the original's A4). */
void hawk::punch_throw_hit(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer)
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

/* The hold (the punch's entry 0xE and the kick's 0xC of the tables at 0x094532), by its substate: its start, the
   mashing, the release, then the animation to its end (the shared anim::high_byte_advance_or_neutral_b, which the
   original has a copy of here). 'work' the jump table's offset, then the hold's frame word (the original's D1). */
void hawk::hold_throw(uint16_t step_x2, uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_hold_throw_table[(int16_t)substate / 2]);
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
		work = hawk(p_player).hold_release(work);
		return;
	case HOLD_RECOVER:
		anim::high_byte_advance_or_neutral_b(work, loader_facing, frames_left, push_overlap, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_hold_throw_table_ADDRESS + (int16_t)work);
	}
}

/* The hold's start (entry 0 of the table at 0x0946AA): its record (at 0x09477C, the punch's, or 0x14 on, the
   kick's) kept in hold_record, its animation (group 0x42 or 0x44), the hold's time, the opponent's mashing armed
   and the mash timer; then the first frame of the mashing. 'frame_word' the jump table's offset, then the
   animation group, the record's word for the mash timer and the mashing's frame word (the original's D1).
   'frames_left' handed to the mashing (the original's D3). 'push_overlap' the push overlap word, handed to the
   mashing (the original's D4). Returns the animation loader's address (the original's A4). */
uint32_t hawk::hold_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &push_overlap, ram_ref<struct player> p_player)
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
	player->hawk.hold_record = 0x9477Cu + record_offset;
	uint32_t anim_index = player->action_step;
	cycles(66);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, ignored_2, negative);
	const uint32_t hold_record = player->hawk.hold_record;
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

/* The hold's mashing (entry 2 of the table at 0x0946AA): at the end of its time, or with the opponent mashed free,
   it ends (the punch's: the release's animation; the kick's: the opponent let go and back to neutral). Hawk's own
   mashing makes the animation run faster; on its marked frames the hold's hit (from the record, by his side), back
   to neutral should it not take. 'frame_word' the frame word, the animation group or the hit's facing (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, or the hit class (the original's D2).
   'frames_left' the record's hit word, or the frames left (the original's D3). 'throw_reach' the hit's x offset by
   the side (the original's D4). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	uint32_t at = player->hawk.hold_record + 8u;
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

/* The hold's release (entry 4 of the table at 0x0946AA), on its animation's marked frame: the opponent let go, from
   Hawk's side. 'frame_word' the advance's frame word, or the facing the release goes by (the original's D1). */
uint32_t hawk::hold_release(uint32_t frame_word)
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

/* The special moves' state (player_arm_special's row 13 of char_dispatch_f_reversal_state): during the
   hit freeze counts it down (keeping the count while it lasts in special_hit_landed); otherwise runs the
   move special_id names. 'work' the jump table's offset, then the move's word (the original's D1). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). */
void hawk::special_move_state(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles((p_player->hitfreeze_counter == 0u) ? 38 : 36);
		if (p_player->hitfreeze_counter != 0u)
		{
			p_player->hawk.special_hit_landed = p_player->hitfreeze_counter;
			cycles(20);
		}
		cycles(16);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->hawk.special_id);
	work = (work & ~0xFFFFu) | hawk_special_move_state_table[(int16_t)special / 2];
	cycles(40);
	switch ((uint32_t)(int16_t)special)
	{
	case DOUBLE_TYPHOON:
		double_typhoon(special, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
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
		invalid_jump(hawk_special_move_state_table_ADDRESS + (int16_t)work);
	}
}

/* The Double Typhoon (entry 6 of the table at 0x0947EC), by its substate (the table at 0x094800). From the
   grab on it is the computer's Double Typhoon (cpu_double_typhoon), which the original has a copy of here: the
   substates both run the same functions but for the rise and the fall (see double_typhoon_rise). 'work' the jump
   table's offset, then the substate's word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation
   loader's address (the original's A4). */
void hawk::double_typhoon(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	work = (work & ~0xFFFFu) | hawk_double_typhoon_table[(int16_t)substate / 2];
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case DT_START:
		hawk(p_player).double_typhoon_start(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_GRAB:
		hawk(p_player).double_typhoon_grab(work, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case DT_TAKE_OFF:
		hawk(p_player).double_typhoon_take_off(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_RISE:
		hawk(p_player).double_typhoon_rise(p_player->hawk.double_typhoon_landing, work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_FALL:
		hawk(p_player).double_typhoon_fall(p_player->hawk.double_typhoon_landing, work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_SLAM:
		work = hawk(p_player).double_typhoon_slam(loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case DT_LEAP_START:
		anim_loader = hawk(p_player).double_typhoon_leap_start(work, loader_facing, anim_record);
		return;
	case DT_LEAP:
		hawk(p_player).double_typhoon_leap(work, anim_record);
		return;
	case DT_RISE_AGAIN:
		hawk(p_player).double_typhoon_rise_again(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_FALL_AGAIN:
		hawk(p_player).double_typhoon_fall_again(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_THROW:
		work = hawk(p_player).double_typhoon_throw(loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case DT_LAND_START:
		anim_loader = hawk(p_player).double_typhoon_land_start(work, loader_facing, anim_record);
		return;
	case DT_LAND:
		landing_clamp_pair_sound(p_player, work, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case DT_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(hawk_double_typhoon_table_ADDRESS + (int16_t)work);
	}
}

/* The Double Typhoon's start (entry 0 of the table at 0x094800): the actions locked, the super's effect,
   and the move's first animation (group 0x54). 'anim_group' the effect's word, then the animation group 0x54 (the
   original's D1). */
void hawk::double_typhoon_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_lock = 1u;
	cycles(52);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x54u);
	uint32_t anim_index = 0u;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The grab (entry 2 of the tables at 0x094800 and 0x0B5682), once the hold gate is open: the actions
   unlocked, the throw (kind 4) taken, and both players leaving sprite trails; p_opponent is left on the
   opponent. 'sound_id' the throw's sound word, then the advance's frame word (the original's D1). */
void hawk::double_typhoon_grab(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer, ram_ref<struct player> p_opponent)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->action_lock = 0u;
	uint32_t throw_kind = 4u;
	bool zero = false;
	cycles(54);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, p_opponent.address, kept_pointer, zero);
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->sprite_trails = 1u;
	player->sprite_trails = 1u;
	cycles(54);
	anim::advance(player, sound_id, p_opponent.address);
}

/* The take-off (entry 4 of the tables at 0x094800 and 0x0B5682), on the animation's marked frame: the
   sound 0x171009B and the leap (forward 0x100, up 0x700). 'sound_id' the take-off sound's word, then the advance's
   frame word (the original's D1). */
void hawk::double_typhoon_take_off(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		sound_id = 0x171009Bu;
		cycles(46);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		player->air_state = 1u;
		player->vel_x = 0x100;
		player->vel_y = 0x700;
		player->accel_x = 0;
		player->accel_y = 0x28;
		cycles((player->facing != FACING_LEFT) ? 102 : 100);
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

/* The rise (entry 6 of the tables at 0x094800 and 0x0B5682): animating (with the spin's sound), up to the
   top, where the fall begins (straight down, faster) and its flag is cleared. The flag is
   double_typhoon_landing for the player's move and far_range_low for the computer's (the original's two
   copies differ in that only, and in their own copies of anim::frame_sound_59). 'sound_id' the spin sound's word or
   the frame word (the original's D1). */
void hawk::double_typhoon_rise(uint8_t &landing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		anim::frame_sound_59(player, sound_id, sound_pan, third, anim_record, kept_pointer);
		return;
	}
	player->substate += 2u;
	landing = 0u;
	player->vel_y = 0;
	player->accel_y = 0x90;
	player->vel_x = 0;
	player->accel_x = 0;
	cycles(106);
	cycles(16);
}

/* The fall (entry 8 of the tables at 0x094800 and 0x0B5682): animating; past the animation's first marked
   frame its second animation (once: the flag, as in double_typhoon_rise); at the floor the slam's
   animation. 'anim_group' the frame word, the animation group or the ground gap (the original's D1). */
void hawk::double_typhoon_fall(uint8_t &landing, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;    /* (one flag for both set_animation calls, as in the original) */

	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::frame_sound_59(player, anim_group, loader_facing, third, anim_record, anim_loader);
	cycles((landing != 0u) ? 22 : 20);
	if (landing == 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			landing = 1u;
			set_low_word(anim_group, 0x54u);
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
	set_low_word(anim_group, 0x54u);
	uint32_t anim_index = 2u;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The slam on the floor (entry 0xA of the tables at 0x094800 and 0x0B5682): its hit effect (by Hawk's
   side), a hit freeze of 8 and the camera's shake; returns the hit's attacker facing (the original's D1).
   'hit_class' the hit class (0xF) (the original's D2). 'effect_variant' the hit effect's variant (2) (the original's
   D3). 'offset_x' the hit's x offset by the side (the original's D4). 'new_free_sp' handed to the hit effect and to
   camera_shake_spawn_8_frames. 'effect_object' the hit's effect object (the original's A4). */
uint32_t hawk::double_typhoon_slam(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &new_free_sp, uint32_t &effect_object)
{
	player->substate += 2u;
	player->pending_damage_class = 0xFFu;
	set_low_word(hit_class, 0xFu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFDAu);
	const uint16_t offset_y = 0u;
	const uint32_t sounds = 0x1180050u;
	cycles((player->facing == FACING_LEFT) ? 98 : 96);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	const uint32_t attacker_facing = hit_apply_effect(offset_y, sounds, hit_class, effect_variant, offset_x, new_free_sp, effect_object);
	player->hitfreeze_counter = 8u;
	cycles(28);
	camera_shake_spawn_8_frames(new_free_sp, effect_object);
	return attacker_facing;
}

/* The second leap's start (entry 0xC of the tables at 0x094800 and 0x0B5682): its animation, then its
   first frame. 'group_word' the animation group 0x54 started, in its low word (the original's D1). 'anim_record' the
   animation record (the original's A0). */
uint32_t hawk::double_typhoon_leap_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = 3u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	double_typhoon_leap(anim_group, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The second leap (entry 0xE of the tables at 0x094800 and 0x0B5682): animating, and on the animation's
   marked frame the leap (forward 0x100, up 0x500). 'frame_slot' the advance's frame word (the original's D1). */
void hawk::double_typhoon_leap(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->vel_x = 0x100;
		player->vel_y = 0x500;
		player->accel_x = 0;
		player->accel_y = 0x28;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The second rise (entry 0x10 of the tables at 0x094800 and 0x0B5682): animating up to the top (still
   while the animation's frame is marked), where the second fall's animation starts. 'anim_group' the frame word, or
   the animation group 0x54 (the original's D1). */
void hawk::double_typhoon_rise_again(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles((int8_t)player->anim_frame >= 0 ? 22 : 24);
		if ((int8_t)player->anim_frame < 0)
		{
			cycles(16);
			return;
		}
		anim::frame_sound_59(player, anim_group, loader_facing, third, anim_record, anim_loader);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0;
	player->accel_y = 0x80;
	set_low_word(anim_group, 0x54u);
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(70);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The second fall (entry 0x12 of the tables at 0x094800 and 0x0B5682): animating down to the floor, where
   the throw's animation starts. 'anim_group' the ground gap, the frame word or the animation group 0x54 (the
   original's D1). */
void hawk::double_typhoon_fall_again(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles(18);
	uint32_t clamped = 0, spare_word = 0;
	bool zero = false;
	floor_clamp(player, clamped, anim_group, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		anim::frame_sound_59(player, anim_group, loader_facing, third, anim_record, anim_loader);
		return;
	}
	player->substate += 2u;
	set_low_word(anim_group, 0x54u);
	uint32_t anim_index = 2u;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The throw (entry 0x14 of the tables at 0x094800 and 0x0B5682): both players' hit freeze (0xC), the
   throw's damage (reaction 0xE, by Hawk's side), the opponent's trails off, Hawk's bounce back (0x380, up
   0x500) and the camera's shake; p_opponent is left on the opponent. 'attacker_facing' the hit's attacker facing
   (the original's D1). 'hit_class' the hit class (0xCD) (the original's D2). 'effect_variant' the hit effect's
   variant (2) (the original's D3). 'offset_x' the hit's x offset by the side (the original's D4). 'effect_object'
   the hit's effect object (the original's A4). */
uint32_t hawk::double_typhoon_throw(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	set_low_word(hit_class, 0xCDu);
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's hit freeze) */
	const uint8_t hit_reaction_major = 0xEu;
	uint32_t attacker_facing = player->facing;
	set_low_byte(effect_variant, 2u);
	const uint32_t sounds = 0x1180050u;
	player->damage_variance_row = 1u;
	player->damage_variance_row_hurt = 1u;
	set_low_word(offset_x, 0xFFDAu);
	const uint16_t offset_y = 0u;
	cycles((player->facing == FACING_LEFT) ? 174 : 172);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	uint32_t ignored = 0;
	hit_apply_damage_bit6(hit_reaction_major, offset_y, sounds, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->sprite_trails = 0u;
	player->vel_x = 0x380;
	player->vel_y = 0x500;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 114 : 112);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->anim_frame = 0u;
	cycles(28);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	return attacker_facing;
}

/* The landing's start (entry 0x16 of the tables at 0x094800 and 0x0B5682): the opponent's byte 0x1F5
   cleared and the landing's animation. 'group_word' the animation group 0x54 started, in its low word (the
   original's D1). */
uint32_t hawk::double_typhoon_land_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	mem_write8((int16_t)player->opponent + 0x1F5u, 0u);
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = 4u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(66);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Tomahawk Buster (entry 0 of the table at 0x0947EC), by its substate (the table at 0x094AC6). The
   computer's (cpu_punch) runs the same rise, top and landing, which the original has copies of. 'work' the jump
   table's offset, then the substate's word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). 'throw_reach' the recovery's kept word (the original's D4). 'anim_loader' the
   animation loader's address (the original's A4). */
void hawk::tomahawk_buster(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	work = (work & ~0xFFFFu) | hawk_tomahawk_buster_table[(int16_t)substate / 2];
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case TB_START:
		hawk(p_player).tomahawk_buster_start(substate, work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_TAKE_OFF:
		hawk(p_player).tomahawk_buster_take_off(work, anim_record);
		return;
	case TB_RISE:
		hawk(p_player).tomahawk_buster_rise(work, loader_facing, anim_record, anim_loader);
		return;
	case TB_TOP:
		hawk(p_player).tomahawk_buster_top(work, anim_record);
		return;
	case TB_LAND:
		hawk(p_player).tomahawk_buster_land(work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(hawk_tomahawk_buster_table_ADDRESS + (int16_t)work);
	}
}

/* The Tomahawk Buster's start (entry 0 of the table at 0x094AC6): the strength's animation (group 0x4E)
   and the sound 0x170009A. 'substate_word' its high byte kept above the strength (the original's D0). 'sound_id' the
   start sound's word (the original's D1). 'loader_facing' the low byte the animation's loader leaves, then the
   sound's pan (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::tomahawk_buster_start(uint32_t substate_word, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The take-off (entry 2 of the table at 0x094AC6), on the animation's marked frame: the strength's
   velocities and accelerations. 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void hawk::tomahawk_buster_take_off(uint32_t &frame_word, uint32_t &anim_record)
{

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)my.tomahawk_buster_strength << 2);
		player->vel_x = hawk_tomahawk_buster_sub_2_data[strength_x4 / 2u];
		player->accel_x = hawk_tomahawk_buster_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = hawk_tomahawk_buster_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = hawk_tomahawk_buster_takeoff_accel_y[strength_x4 / 2u];
		cycles(146);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The rise (entry 4 of the tables at 0x094AC6 and 0x0B5958): the motion integrated (its velocities, which
   face right, turned round for it when Hawk faces left) until the forward velocity turns, where the top's
   animation starts. The original's copy for the computer integrates by move_integrate_b5_a66, the same
   code as integrate_motion. 'frame_word' the advance's frame word, or the animation group 0x4E (the original's
   D1). 'anim_record' the animation record (the original's A0). */
void hawk::tomahawk_buster_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The top (entry 6 of the tables at 0x094AC6 and 0x0B5958): animating, and on the animation's marked frame
   the drop (down 0x180, straight). 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void hawk::tomahawk_buster_top(uint32_t &frame_word, uint32_t &anim_record)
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

/* The landing (entry 8 of the tables at 0x094AC6 and 0x0B5958): animating (to the animation's marked
   frame), down to the floor, where Hawk lands with the paired sound. 'frame_word' the frame word, the ground gap or
   the sound's word (the original's D1). */
void hawk::tomahawk_buster_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The Condor Dive (entry 2 of the table at 0x0947EC), by its substate (the table at 0x094C0E). 'work' the jump
   table's offset, then the substate's word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). 'third' the sound's third longword, or the frames left (the original's D3). */
void hawk::condor_dive(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_condor_dive_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case CD_START:
		hawk(p_player).condor_dive_start((uint8_t)substate, work, loader_facing, third, anim_record, anim_loader);
		return;
	case CD_WAIT:
		anim::advance_step_at_frame_zero(p_player, work, anim_record);    /* (the original has its own copy) */
		return;
	case CD_DIVE:
		hawk(p_player).condor_dive_dive(work, loader_facing, third, anim_record, anim_loader);
		return;
	case CD_SLIDE:
		condor_dive_slide(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CD_BOUNCE:
		condor_dive_bounce(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_condor_dive_table_ADDRESS + (int16_t)work);
	}
}

/* The Condor Dive's start (entry 0 of the table at 0x094C0E): the dive's motion (forward 0xB00, down
   0x300), its animation (group 0x50, reset) and the sound 0x170009A. 'sound_id' the start sound's word (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, then the sound's pan (the original's
   D2). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::condor_dive_start(uint8_t anim_index, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The dive (entry 4 of the table at 0x094C0E): having hit (special_hit_landed, from the hit freeze) Hawk
   bounces back off the opponent (0x200, up 0x5C0); otherwise he falls no slower than 0x40 down to the
   floor, where he slides on (the sound 0x1A30195 by his side, 0x300 slowing by 0x20) launching the slide's
   effects. 'frame_word' the frame word, the ground gap, the sound's word or the animation group (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, or the sound's pan (the original's D2). 'third' the
   slide sound's third longword (the original's D3). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader's address (the original's A4). */
void hawk::condor_dive_dive(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The slide (entry 6 of the table at 0x094C0E): to neutral once it stops (its velocity turned); every 0xD
   frames (3 the first time) an effect launched, of variant 4 and 0xA by turns. 'frame_word' the advance's frame word
   (the original's D1). 'launch_type' the effect's variant launched, or the loader's facing to neutral (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::condor_dive_slide(uint32_t &frame_word, uint32_t &launch_type, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->hawk.object_launch_timer != 0u) ? 22 : 20);
	if (player->hawk.object_launch_timer != 0u)
	{
		player->hawk.object_launch_timer--;
		cycles(26);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->hawk.object_launch_timer = 0xDu;
	launch_type = player->hawk.object_launch_type;
	player->hawk.object_launch_type = 0xAu;
	cycles((launch_type == 4u) ? 66 : 64);
	if (launch_type != 4u)
	{
		player->hawk.object_launch_type = 4u;
		cycles(16);
	}
	cycles(12);
	projectile_launch((uint8_t)launch_type, player, anim_record, anim_loader);
	p_player = player;
}

/* The bounce off the opponent (entry 8 of the table at 0x094C0E): animating, falling, until the floor,
   then to neutral. A copy of Honda's oicho_throw_land_recover (the same code at its own addresses). 'frame_word' the
   ground gap, or the advance's frame word (the original's D1). 'loader_facing' cleared for neutral (the original's
   D2). 'anim_record' the animation record (the original's A0). */
void hawk::condor_dive_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The Mexican Typhoon (entry 4 of the table at 0x0947EC), by its substate (the table at 0x094D90). The
   computer's (cpu_kick) runs the same fall and landing, which the original has copies of. 'work' the jump table's
   offset, then the substate's word (the original's D1). 'loader_facing' the low byte the animation's loader leaves
   (the original's D2). 'throw_reach' the slam's x offset, or the recovery's kept word (the original's D4).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's address (the
   original's A4). */
void hawk::mexican_typhoon(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_mexican_typhoon_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case MT_START:
		anim_loader = hawk(p_player).mexican_typhoon_start((uint8_t)substate, work, loader_facing, anim_record);
		return;
	case MT_TAKE_OFF:
		hawk(p_player).mexican_typhoon_take_off(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_RISE:
		hawk(p_player).mexican_typhoon_rise(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_FALL:
		hawk(p_player).mexican_typhoon_fall(p_player->hawk.mexican_typhoon_landing, work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_SLAM:
		hawk(p_player).mexican_typhoon_slam(work, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case MT_LAND_START:
		anim_loader = hawk(p_player).mexican_typhoon_land_start(work, loader_facing, third, anim_record);
		return;
	case MT_LAND:
		landing_clamp_pair_sound(p_player, work, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case MT_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(hawk_mexican_typhoon_table_ADDRESS + (int16_t)work);
	}
}

/* The Mexican Typhoon's start (entry 0 of the table at 0x094D90): its animation (group 0x52, reset). 'group_word'
   the animation group 0x52 started, in its low word (the original's D1). */
uint32_t hawk::mexican_typhoon_start(uint8_t anim_index, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	cycles(34);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The take-off (entry 2 of the table at 0x094D90), on the animation's marked frame: the sound 0x171009B
   and the strength's velocities and accelerations. 'sound_id' the take-off sound's word, then the advance's frame
   word (the original's D1). */
void hawk::mexican_typhoon_take_off(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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
		player->vel_x = hawk_mexican_typhoon_sub_2_data[strength_x4 / 2u];
		player->accel_x = hawk_mexican_typhoon_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = hawk_mexican_typhoon_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = hawk_mexican_typhoon_takeoff_accel_y[strength_x4 / 2u];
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

/* The rise (entry 4 of the table at 0x094D90): animating (with the spin's sound) up to the top, where the
   fall begins with the strength's velocity and its flag is cleared. 'sound_id' the spin sound's word or the frame
   word (the original's D1). */
void hawk::mexican_typhoon_rise(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		anim::frame_sound_59(player, sound_id, sound_pan, third, anim_record, kept_pointer);
		return;
	}
	player->substate += 2u;
	my.mexican_typhoon_landing = 0u;
	const uint16_t strength_x2 = (uint16_t)(my.mexican_typhoon_strength * 2u);
	player->vel_y = hawk_mexican_typhoon_sub_4_data[strength_x2 / 2u];
	player->accel_y = hawk_mexican_typhoon_ascend_accel_y[strength_x2 / 2u];
	player->vel_x = 0;
	player->accel_x = 0;
	cycles(140);
}

/* The fall (entry 6 of the tables at 0x094D90 and 0x0B5C40): animating; past the animation's first marked
   frame its second animation (once: the flag, mexican_typhoon_landing for the player's move and
   far_range_high for the computer's, the original's two copies differing in that only); at the floor the
   slam's animation. 'anim_group' the frame word, the animation group or the ground gap (the original's D1). */
void hawk::mexican_typhoon_fall(uint8_t &landing, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;    /* (one flag for both set_animation calls, as in the original) */

	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::frame_sound_59(player, anim_group, loader_facing, third, anim_record, anim_loader);
	cycles((landing != 0u) ? 22 : 20);
	if (landing == 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			landing = 1u;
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

/* The slam (entry 8 of the table at 0x094D90): both players' hit freeze (0xC), the throw's damage (the
   strength's, reaction 0xE, by Hawk's side), Hawk's bounce back (0x380, up 0x500) and the camera's shake;
   p_opponent is left on the opponent. 'attacker_facing' the hit's attacker facing (the original's D1). 'hit_class'
   the strength's hit class (the original's D2). 'effect_variant' the hit effect's variant (2) (the original's D3).
   'offset_x' the hit's x offset by the side (the original's D4). 'effect_object' the hit's effect object (the
   original's A4). 'p_opponent' the original's A0. */
void hawk::mexican_typhoon_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	hit_class = hawk_mexican_typhoon_sub_8_data[my.mexican_typhoon_strength / 2u];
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

/* The landing's start (entry 0xA of the tables at 0x094D90 and 0x0B5C40): the opponent's byte 0x1F5
   cleared, the landing's animation, then its first frame (landing_clamp_pair_sound; the computer's
   copy has its own copy of it, at 0x0B5E00, the same code as landing_clamp_pair_sound).
   'anim_group' the animation group 0x52, then the landing's word (the original's D1). */
uint32_t hawk::mexican_typhoon_land_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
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

/* One of his two win poses at random: animation 1 where the bit of 'mask' a random number picks is set,
   else 0 (the same code as ken::win_pose_pick). */
uint32_t hawk::win_pose_pick(uint32_t mask)
{
	uint32_t rng_taps = 0;
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) != 0u)
	{
		cycles(4);
		return 1u;
	}
	return 0u;
}

/* The win pose's start (entry 0 of hawk_win_pose's table at 0x094F78). Having won the
   match against the computer's final boss (Akuma, or M. Bison) at the ladder's last fight, the variant
   steps on once more (to the ending's pose). Otherwise Hawk faces his latched way and picks one of his two
   win poses: by a random bit of a mask (0x1044 after a first round's win, 0xEFBB after the others; 0xAAAA
   in a linked game, where the pose may also be forced to 1). 'anim_group' the win pose's animation group 0x40 (the
   original's D1). 'mask_word' the pose mask, in its low word (the original's D2). 'p_opponent' the opponent once
   the match is won, then the animation record set_animation leaves (the original's A0). */
void hawk::win_pose_start(uint32_t &anim_group, uint32_t &mask_word, uint32_t &anim_loader, ram_ref<struct player> p_opponent)
{
	player->state_variant += 2u;
	win_pose_begun = 1u;
	player->knockdown_latch = 1u;
	my.unread_99 = 0u;
	cycles((player->rounds_won != 2u) ? 90 : 88);
	if (player->rounds_won == 2u)
	{
		p_opponent = pointer_to((int16_t)player->opponent);
		cycles((p_opponent->human_controlled != 0u) ? 34 : 32);
		if (p_opponent->human_controlled == 0u)
		{
			my.opponent_akuma = p_opponent->char_akuma;
			cycles((p_opponent->char_akuma != 0u) ? 42 : 40);
			bool final_boss = p_opponent->char_akuma != 0u;
			if (!final_boss)
			{
				cycles((p_opponent->character != CHAR_DICTATOR) ? 26 : 24);
				final_boss = p_opponent->character == CHAR_DICTATOR;
			}
			if (final_boss)
			{
				cycles((ladder_final_fight == 0u) ? 22 : 20);
				if (ladder_final_fight != 0u)
				{
					player->state_variant += 2u;
					cycles(32);
					return;
				}
			}
		}
	}
	player->facing = player->facing_latch;
	uint32_t pose_mask = mask_word;
	set_low_word(pose_mask, 0xAAAAu);
	uint32_t anim_index = 1u;
	cycles((net_link_active == 0u) ? 54 : 52);
	if (net_link_active == 0u)
	{
		set_low_word(pose_mask, 0x1044u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEFBBu);
			cycles(8);
		}
		anim_index = win_pose_pick(pose_mask);
	}
	else
	{
		cycles((linked_pose_forced == 0u) ? 22 : 20);
		if (linked_pose_forced == 0u)
			anim_index = win_pose_pick(pose_mask);
		else
			cycles(14);
	}
	my.win_pose = anim_index;
	anim_group = 0x40u;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, anim_group, pose_mask, p_opponent.address, anim_loader, negative);
	set_low_word(mask_word, pose_mask);
}

/* The final win pose (entry 4 of hawk_win_pose's table at 0x094F78), by its step (the
   table at 0x09501C): the walk's start, the walk, then the shared end. 'variant' the pose's index (4), its high byte
   kept above the step's. 'anim_word' the step's word, in its low word (the original's D1).
   'anim_loader' the animation loader's address (the original's A4). */
void hawk::win_pose_final(uint16_t variant, uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t step = (variant & ~0xFFu) | my.final_pose_step;
	uint32_t work = winlose_character_pose_e_state_variant_4_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FINAL_WALK_START:
		win_pose_walk_start(work, loader_facing, anim_record, anim_loader);
		break;
	case FINAL_WALK:
		win_pose_walk(work, loader_facing, anim_record, anim_loader);
		break;
	case FINAL_DONE:
		hawk_win_pose_hold();
		break;
	default:
		invalid_jump(winlose_character_pose_e_state_variant_4_table_ADDRESS + (int16_t)work);
	}
	set_low_word(anim_word, work);
}

/* The walk's start (entry 0 of the table at 0x09501C), at the scene's cue 2: Hawk walks (0x190) towards
   the opponent (or, the opponent being Akuma, towards the opponent's scene object), with his first
   animation. 'anim_group' the animation group (low byte cleared) (the original's D1). */
void hawk::win_pose_walk_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((scene_cue != 2u) ? 26 : 24);
	if (scene_cue != 2u)
	{
		cycles(16);
		return;
	}
	my.final_pose_step += 2u;
	player->facing = FACING_RIGHT;
	player->vel_x = 0x190;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	ram_ptr<struct player> target = pointer_to((int16_t)player->opponent);
	cycles((my.opponent_akuma == 0u) ? 130 : 128);
	if (my.opponent_akuma != 0u)
	{
		target = pointer_to((int16_t)target->hawk.opponent_scene_object);
		cycles(12);
	}
	const uint16_t pos_x = (uint16_t)player->pos_x;
	const uint16_t target_x = mem_read16(address_of(target) + 6u);    /* (its pos_x) */
	cycles((int16_t)pos_x < (int16_t)target_x ? 34 : 32);
	if ((int16_t)target_x <= (int16_t)pos_x)
	{
		player->facing = FACING_LEFT;
		player->vel_x = 0u - player->vel_x;
		cycles(32);
	}
	uint32_t anim_index = 0u;
	anim_group &= ~0xFFu;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The walk (entry 2 of the table at 0x09501C): animating until within 0x30 of the target, then the
   target's state set (to 6, where its byte 0x22 is set) and its byte 1 cleared, and a player effect
   (OBJ_PLAYER_EFFECT_25, variant 0x12) at Hawk's place, owned by the target, with Hawk's animation 7 (a
   free slot permitting). 'anim_word' the advance's frame word, or the group of the animation started (the original's
   D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation
   record the advance or the loader leaves (the original's A0). 'effect' the player effect, then the animation
   loader entry set_animation leaves (the original's A4). */
void hawk::win_pose_walk(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record, ram_ref<struct object> effect)
{
	cycles(18);
	apply_friction(player);
	ram_ptr<struct player> target = pointer_to((int16_t)player->opponent);
	cycles((my.opponent_akuma == 0u) ? 34 : 32);
	if (my.opponent_akuma != 0u)
	{
		target = pointer_to((int16_t)target->hawk.opponent_scene_object);
		cycles(12);
	}
	const uint16_t distance = (uint16_t)(player->pos_x - mem_read16(address_of(target) + 6u) + 0x30u);
	cycles((distance > 0x60u) ? 50 : 52);
	if (distance > 0x60u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
	}
	else
	{
		my.final_pose_step += 2u;
		const uint8_t target_byte_22 = mem_read8(address_of(target) + 0x22u);
		cycles((target_byte_22 == 0u) ? 38 : 36);
		if (target_byte_22 != 0u)
		{
			mem_write8(address_of(target) + 2u, 6u);
			cycles(16);
		}
		mem_write8(address_of(target) + 1u, 0u);
		bool none_free = false;
		cycles(34);
		obj8_alloc(anim_record, effect.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
		{
			cycles(10);
			anim::advance(player, anim_word, anim_record);
		}
		else
		{
			effect->active = 1u;
			effect->obj_type = OBJ_PLAYER_EFFECT_25;
			effect->variant = 0x12u;
			effect->pos_x = player->pos_x;
			effect->pos_y = player->pos_y;
			effect->facing = player->facing;
			effect->owner = address_of(target);
			uint32_t anim_index = 7u;
			set_low_byte(anim_word, 0x42u);
			bool negative = false;
			cycles(142);
			set_animation(player, anim_index, anim_word, loader_facing, anim_record, effect.address, negative);
		}
	}
}

/* The computer's move, outside the hit freeze; during it counts it down (keeping that it hit in
   cpu_hit_landed while it lasts). 'work' the computer's move's working word (the original's D1). 'overlap_flag' the
   overlap flag word (the original's D4). */
void hawk::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter == 0u)
	{
		cpu_dispatch(char_x4, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t hitfreeze = player->hitfreeze_counter;
	player->hitfreeze_counter = hitfreeze - 1u;
	cycles((hitfreeze == 1u) ? 26 : 24);
	if (hitfreeze != 1u)
	{
		player->hawk.cpu_hit_landed = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The computer's move: a normal by its action mode (0x0B52A0) unless cpu_move_mode is set; then a special
   move by its action phase (the table at 0x0B566E): the Tomahawk Buster (0), the Mexican Typhoon (2), the
   Condor Dive (4, hawk_cpu_condor_dive) or the Double Typhoon (6). 'work' the jump table's offset, then the move's word
   (the original's D1). 'overlap_flag' the overlap flag word (the original's D4). */
void hawk::cpu_dispatch(uint16_t char_x4, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(work, hawk_cpu_dispatch_table[(int16_t)mode / 2]);
		cycles(40);
		switch (mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(mode, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch(mode, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(hawk_cpu_dispatch_table_ADDRESS + (int16_t)work);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(work, hawk_cpu_dispatch_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case CPU_DOUBLE_TYPHOON:
		cpu_double_typhoon(special, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_TOMAHAWK_BUSTER:
		cpu_tomahawk_buster(special, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_CONDOR_DIVE:
		hawk_cpu_condor_dive(special, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_MEXICAN_TYPHOON:
		cpu_mexican_typhoon(special, work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_dispatch_table_2_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing normal (entry 0 of the table at 0x0B52A0): the punch's or the kick's. 'work' the jump
   table's offset, then the normal's word (the original's D1). */
void hawk::cpu_stand_normal(uint16_t mode, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(work, hawk_cpu_stand_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(phase, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(phase, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_stand_normal_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing punch (entry 0 of the table at 0x0B52B0): the light, medium or heavy one. 'work' the jump
   table's offset, then the normal's word (the original's D1). */
void hawk::cpu_punch(uint16_t phase, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(work, hawk_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_punch_light(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_heavy(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_punch_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing light punch (entry 0 of the table at 0x0B52C0), by its substate (the table at
   0x0B52D2). 'work' the jump table's offset, then the normal's word (the original's D1). 'third' the sound's third
   longword (the original's D3). */
void hawk::cpu_punch_light(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = hawk(p_player).cpu_punch_light_start(work, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_punch_light_table_ADDRESS + (int16_t)work);
	}
}

/* The light punch's start: action step 1 (0 when trying a throw), its animation (group 0x42) and sound. 'anim_group'
   the animation group 0x42, then the sound's word (the original's D1). 'third' the sound's third longword (the
   original's D3). */
uint32_t hawk::cpu_punch_light_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->action_step = 1u;
	cycles((player->throw_try == 0u) ? 54 : 52);
	if (player->throw_try != 0u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	set_low_word(anim_group, 0x42u);
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(0u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* A computer's normal's start (the standing medium and heavy ones; the original's five copies): the far
   action step (near_step + 1), or near_step within near_gap of the opponent, its animation (of
   anim_group), then its sound (variant near_step / 2, after sound_cycles: the light kick's copy charges 18
   where the others charge 14). 'sound_id' the animation group, then the sound's word (the original's D1). 'third'
   the sound's third longword (the original's D3). */
uint32_t hawk::cpu_normal_start(uint8_t near_step, uint16_t near_gap, uint16_t anim_group, int sound_cycles, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->action_step = near_step + 1u;
	cycles((player->x_gap >= near_gap) ? 58 : 56);
	if (player->x_gap < near_gap)
	{
		player->action_step = near_step;
		cycles(16);
	}
	set_low_word(sound_id, anim_group);
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, sound_id, loader_facing, anim_record, anim_loader, negative);
	cycles(sound_cycles);
	sound_req_variant(near_step >> 1, player, sound_id, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's standing medium punch (entry 2 of the table at 0x0B52C0), by its substate (the table at
   0x0B530A): the normal, or the punch throw. 'work' the jump table's offset, then the normal's word (the original's
   D1). 'overlap_flag' the overlap flag word, or the throw's damage (the original's D4). */
void hawk::cpu_punch_medium(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		hawk(p_player).cpu_punch_medium_start(work, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		hawk(p_player).cpu_throw_start(work, loader_facing, anim_record, anim_loader);
		return;
	case CPU_THROW_HIT:
		hawk(p_player).cpu_throw_hit(work, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_RECOVER:
		cpu_throw_recover(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_punch_medium_table_ADDRESS + (int16_t)work);
	}
}

/* The medium punch's start: trying a throw, the punch throw (kind 0, action step 6) when it takes;
   otherwise the normal (near within 0x30, group 0x42). 'loader_facing' the throw's sound pan, or the loader's facing
   (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_punch_medium_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_kind = 0u;
		cycles(22);
		throw_attempt_grounded(throw_kind, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW_START;
			player->action_step = STEP_THROW;
			cycles(42);
			cpu_throw_start(sound_id, loader_facing, anim_record, anim_loader);
			return;
		}
	}
	anim_loader = cpu_normal_start(2u, 0x30u, 0x42u, 14, sound_id, loader_facing, third, anim_record);
}

/* The computer's standing heavy punch (entry 4 of the table at 0x0B52C0), by its substate (the table at
   0x0B5368): the normal, or the hold. 'work' the jump table's offset, then the normal's word (the original's D1). */
void hawk::cpu_punch_heavy(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		cpu_punch_heavy_start(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = cpu_hold_start(work, loader_facing, third, throw_reach, anim_record, p_player);
		return;
	case CPU_HOLD_MASH:
		cpu_hold_mash(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_RELEASE:
		hawk(p_player).cpu_hold_release(work, anim_record);
		return;
	case CPU_HOLD_RECOVER:
		cpu_hold_recover(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_punch_heavy_table_ADDRESS + (int16_t)work);
	}
}

/* The heavy punch's start: trying a throw, the hold (kind 1, action step 7) when it takes; otherwise the
   normal (near within 0x28, group 0x42). 'loader_facing' the throw's sound pan, or the loader's facing (the
   original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_punch_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_kind = 1u;
		cycles(22);
		player_methods(player).throw_attempt_grounded(throw_kind, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_HOLD_START;
			player->action_step = STEP_HOLD;
			cycles(42);
			p_player = player;
			anim_loader = cpu_hold_start(sound_id, loader_facing, third, throw_reach, anim_record, p_player);
			return;
		}
	}
	anim_loader = hawk(player).cpu_normal_start(4u, 0x28u, 0x42u, 14, sound_id, loader_facing, third, anim_record);
	p_player = player;
}

/* The computer's standing kick (entry 2 of the table at 0x0B52B0): the light, medium or heavy one. 'work' the jump
   table's offset, then the normal's word (the original's D1). */
void hawk::cpu_kick(uint16_t phase, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(work, hawk_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_kick_light(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_heavy(strength, work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_kick_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing light kick (entry 0 of the table at 0x0B53C8), by its substate (the table at
   0x0B53DA): the start (near within 0x28, group 0x44) and its animation. 'work' the jump table's offset, then the
   normal's word (the original's D1). 'third' the sound's third longword (the original's D3). */
void hawk::cpu_kick_light(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = hawk(p_player).cpu_normal_start(0u, 0x28u, 0x44u, 18, work, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_kick_light_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing medium kick (entry 2 of the table at 0x0B53C8), by its substate (the table at
   0x0B5416): the start (near within 0x28, group 0x44) and its animation. 'work' the jump table's offset, then the
   normal's word (the original's D1). 'third' the sound's third longword (the original's D3). */
void hawk::cpu_kick_medium(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = hawk(p_player).cpu_normal_start(2u, 0x28u, 0x44u, 14, work, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_kick_medium_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's standing heavy kick (entry 4 of the table at 0x0B53C8), by its substate (the table at
   0x0B5450): the normal, or the hold (the heavy punch's but for its recovery). 'work' the jump table's offset, then
   the normal's word (the original's D1). */
void hawk::cpu_kick_heavy(uint16_t strength, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		cpu_kick_heavy_start(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = cpu_hold_start(work, loader_facing, third, throw_reach, anim_record, p_player);
		return;
	case CPU_HOLD_MASH:
		cpu_hold_mash(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_RELEASE:
		hawk(p_player).cpu_hold_release(work, anim_record);
		return;
	default:
		invalid_jump(hawk_cpu_kick_heavy_table_ADDRESS + (int16_t)work);
	}
}

/* The heavy kick's start: trying a throw, the hold (kind 2, action step STEP_KICK_HOLD) when it takes; otherwise the
   normal (near within 0x48, group 0x44). 'loader_facing' the throw's sound pan, or the loader's facing (the
   original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_kick_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_kind = 2u;
		cycles(22);
		player_methods(player).throw_attempt_grounded(throw_kind, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_HOLD_START;
			player->action_step = STEP_KICK_HOLD;
			cycles(42);
			p_player = player;
			anim_loader = cpu_hold_start(sound_id, loader_facing, third, throw_reach, anim_record, p_player);
			return;
		}
	}
	anim_loader = hawk(player).cpu_normal_start(4u, 0x48u, 0x44u, 14, sound_id, loader_facing, third, anim_record);
	p_player = player;
}

/* The computer's crouching normal (entry 2 of the table at 0x0B52A0), by its substate (the table at
   0x0B54AE): its start and its animation. 'work' the jump table's offset, then the normal's word (the original's
   D1). 'third' the sound's third longword (the original's D3). 'anim_record' the animation record (the original's
   A0). */
void hawk::cpu_crouch(uint16_t mode, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		hawk(p_player).cpu_crouch_start(work, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_crouch_table_ADDRESS + (int16_t)work);
	}
}

/* The crouching normal's start: the action step by the button, its sound, its animation (group 0x46 for
   the punches, 0x48 for the kicks) and its first frame. 'work' the action step, the sound's word, then the frame
   word (the original's D1). 'third' the sound's third longword (the original's D3). 'anim_record' the animation
   record (the original's A0). */
void hawk::cpu_crouch_start(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	set_low_byte(work, player->action_anim_sel);
	set_low_byte(work, (uint8_t)work >> 1);
	player->action_step = work;
	const uint8_t sound_variant = (uint8_t)work;
	cycles(74);
	sound_req_variant(sound_variant, player, work, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x46u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 26 : 24);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x48u;
		cycles(4);
	}
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	work = anim_group;
	anim::advance(player, work, anim_record);
}

/* A computer's normal's animation (entry 2 of the normals' tables): at its end the computer's neutral
   pick; on its marked frames, with a projectile to answer, the stand checks and the next move at once
   (or the neutral pose's handler). 'third' the sound's third longword (the original's D3). 'anim_record' the
   animation record (the original's A0). */
void hawk::cpu_normal_animate(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		hawk_cpu_neutral_pick(frame_slot, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_slot, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->substate = 0u;
	cycles(36);
	uint32_t char_x4 = 0;
	player_methods(p_player).cpu_stand_checks(char_x4, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_slot, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	cpu_dispatch((uint16_t)char_x4, frame_slot, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's punch throw's start (entry 4 of the table at 0x0B530A): the action step's animation of
   group 0x42. 'anim_group' the animation group 0x42 (the original's D1). */
void hawk::cpu_throw_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	anim_group = 0x42u;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's punch throw's hit (entry 6 of the table at 0x0B530A), on its animation's marked frame:
   the sound 0x172009C and the hit (reaction 0, from Hawk's side, 0xB). The player's punch_throw_hit but
   for the animation record it hands back. 'sound_id' the hit sound's word, then Hawk's facing for the hit (the
   original's D1). 'sound_pan' the sound's pan, then the hit class (the original's D2). 'anim_record' the animation
   record the advance went on to (the original's A0). 'kept_pointer' kept across the sound, then the hit's effect
   object (the original's A4). */
void hawk::cpu_throw_hit(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, sound_id, anim_record);
		return;
	}
	player->substate += 2u;
	sound_id = 0x172009Cu;
	cycles(46);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	set_low_byte(sound_id, player->facing);
	sound_pan = 0xBu;
	cycles(30);
	hit_apply(0u, sound_id, sound_pan, damage, anim_record, kept_pointer);
}

/* The computer's punch throw's end (entry 8 of the table at 0x0B530A): animating until the animation's
   frame's high byte is set, then the computer's neutral pick. 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). */
void hawk::cpu_throw_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)(p_player->anim_frame >> 8u) != 0u) ? 22 : 24);
	if ((uint8_t)(p_player->anim_frame >> 8u) != 0u)
		hawk_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	else
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	}
}

/* The computer's hold's start (entry 4 of the tables at 0x0B5368 and 0x0B5450): its record (at 0x0B5616,
   the punch's, or 0x14 on, the kick's) kept across the bytes attack_button_high, attack_button_low and the
   word normal_anim_group (as a long), its animation (group 0x42 or 0x44), the hold's time, the opponent's
   mashing armed and the mash timer; then the first frame of the mashing. 'frame_word' the animation group, then the
   hold's frame word (the original's D1). 'third' handed to the mashing (the original's D3). 'throw_reach' handed to
   the mashing (the original's D4). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t hawk::cpu_hold_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	uint32_t anim_loader = 0;
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0;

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
	const uint32_t record = 0xB5616u + record_offset;
	player->hawk.attack_button_high = (uint8_t)(record >> 24u);
	player->hawk.attack_button_low = (uint8_t)(record >> 16u);
	player->hawk.normal_anim_group = (uint16_t)record;
	uint32_t anim_index = player->action_step;
	cycles(66);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, ignored, negative);
	const uint32_t hold_record = (((uint32_t)player->hawk.attack_button_high << 24u) | ((uint32_t)player->hawk.attack_button_low << 16u) | player->hawk.normal_anim_group);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((mem_read16(hold_record) & 0xFFu) << 8u);
	const uint8_t mash_count = (uint8_t)mem_read16(hold_record + 4u);
	cycles(70);
	player_methods(player).mash_arm_opponent(mash_count);
	set_low_word(frame_word, mem_read16(hold_record + 2u));
	cycles(50);
	anim_loader = player_methods(player).mash_timer(0xCu, frame_word);
	p_player = player;
	cpu_hold_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
	return anim_loader;
}

/* The computer's hold's mashing (entry 6 of the tables at 0x0B5368 and 0x0B5450): the player's hold_mash
   (see there) with its record where cpu_hold_start keeps it, and the computer's neutral pick for the
   neutral. 'frame_word' the frame word, the animation group or the hit's facing (the original's D1). 'loader_facing'
   the low byte the animation's loader leaves, or the hit class (the original's D2). 'third' the record's hit word,
   or the sound's third longword (the original's D3). 'throw_reach' the hit's x offset by the side (the original's
   D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's address (the
   original's A4). */
void hawk::cpu_hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;

	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time == 1u) ? 26 : 24);
	bool ended = time == 1u;
	if (!ended)
	{
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, third, anim_record, anim_loader, zero);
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
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			p_player = player;
			return;
		}
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		hawk_cpu_neutral_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, third, anim_record, anim_loader, zero);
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
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	/* (the record's hit: D2, D3, D4 (by the side), D5 and D6 for hit_apply_ko) */
	uint32_t at = (((uint32_t)player->hawk.attack_button_high << 24u) | ((uint32_t)player->hawk.attack_button_low << 16u) | player->hawk.normal_anim_group) + 8u;
	set_low_word(loader_facing, mem_read16(at));
	at += 2u;
	third = mem_read16(at);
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
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, anim_record, third, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		hawk_cpu_neutral_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase == ATTACK_PUNCH)
	{
		frame_word = 0x172009Cu;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The computer's hold's release (entry 8 of the tables at 0x0B5368 and 0x0B5450), on its animation's
   marked frame: the opponent let go, from Hawk's side. 'frame_word' the advance's frame word, or the facing the
   release goes by (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void hawk::cpu_hold_release(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	cycles(38);
	hit_apply_reaction((uint8_t)frame_word);
}

/* The computer's hold's end (entry 0xA of the table at 0x0B5368): animating until the animation's frame's
   high byte turns negative, then the computer's neutral pick. A copy of
   anim::high_byte_advance_or_cpu_pick (the same code at its own addresses) with Hawk's neutral pick. 'loader_facing'
   cleared for the neutral pick (the original's D2). */
void hawk::cpu_hold_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)(uint8_t)(p_player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)(p_player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	hawk_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Double Typhoon (entry 6 of the table at 0x0B566E), by its substate (the table at
   0x0B5682): its own start and recovery, and the player's move's functions between (the original's copy
   of them: see double_typhoon). 'work' the jump table's offset, then the substate's word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::cpu_double_typhoon(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_double_typhoon_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DT_START:
		work = cpu_double_typhoon_start(loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DT_GRAB:
		hawk(p_player).double_typhoon_grab(work, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case DT_TAKE_OFF:
		hawk(p_player).double_typhoon_take_off(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_RISE:
		/* (the computer's copy keeps its flag in far_range_low) */
		hawk(p_player).double_typhoon_rise(p_player->hawk.far_range_low, work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_FALL:
		hawk(p_player).double_typhoon_fall(p_player->hawk.far_range_low, work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_SLAM:
		work = hawk(p_player).double_typhoon_slam(loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case DT_LEAP_START:
		anim_loader = hawk(p_player).double_typhoon_leap_start(work, loader_facing, anim_record);
		return;
	case DT_LEAP:
		hawk(p_player).double_typhoon_leap(work, anim_record);
		return;
	case DT_RISE_AGAIN:
		hawk(p_player).double_typhoon_rise_again(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_FALL_AGAIN:
		hawk(p_player).double_typhoon_fall_again(work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_THROW:
		work = hawk(p_player).double_typhoon_throw(loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case DT_LAND_START:
		anim_loader = hawk(p_player).double_typhoon_land_start(work, loader_facing, anim_record);
		return;
	case DT_LAND:
		landing_clamp_pair_sound(p_player, work, loader_facing, third, anim_record, anim_loader);
		return;
	case DT_RECOVER:
		cpu_double_typhoon_recover(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_double_typhoon_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's Double Typhoon's start (entry 0 of the table at 0x0B5682): the throw tried (kind 4),
   the computer's neutral pick when it fails; otherwise the actions locked, the throw immunity, the
   super's effect, the move's first animation (group 0x54) and the grab at once. 'sound_id' the throw's sound word,
   then the animation group 0x54 (the original's D1). 'loader_facing' the throw's sound pan, then the loader's facing
   (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
uint32_t hawk::cpu_double_typhoon_start(uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool no_throw = false, negative = false;

	cycles(22);
	uint32_t sound_id = player_methods(player).throw_attempt(4u, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 12);
	if (no_throw)
		hawk_cpu_neutral_pick(sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, player);
	else
	{
		player->substate += 2u;
		player->action_lock = 1u;
		player->throw_immune = 1u;
		cycles(68);
		super_effect_start(player, sound_id, loader_facing, third, anim_loader);
		set_low_word(sound_id, 0x54u);
		uint32_t anim_index = 0u;
		cycles(34);
		set_animation(player, anim_index, sound_id, loader_facing, anim_record, anim_loader, negative);
		hawk(player).double_typhoon_grab(sound_id, loader_facing, third, throw_reach, anim_loader, anim_record);
	}
	p_player = player;
	return sound_id;
}

/* The computer's Double Typhoon's end (entry 0x1A of the table at 0x0B5682): animating until the
   animation's frame turns negative, then the computer's neutral pick. A copy of anim::advance_or_cpu_pick
   (the same code at its own addresses) with Hawk's neutral pick. 'loader_facing' cleared for the neutral pick (the
   original's D2). */
void hawk::cpu_double_typhoon_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	hawk_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Tomahawk Buster (entry 0 of the table at 0x0B566E), by its substate (the table at
   0x0B5958): its own start and take-off, the player's move's rise, top and landing (the original's copy
   of them), and its own end. 'work' the jump table's offset, then the substate's word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::cpu_tomahawk_buster(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_tomahawk_buster_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TB_START:
		hawk(p_player).cpu_tomahawk_buster_start(work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_TAKE_OFF:
		hawk(p_player).cpu_tomahawk_buster_take_off(work, anim_record);
		return;
	case TB_RISE:
		hawk(p_player).tomahawk_buster_rise(work, loader_facing, anim_record, anim_loader);
		return;
	case TB_TOP:
		hawk(p_player).tomahawk_buster_top(work, anim_record);
		return;
	case TB_LAND:
		hawk(p_player).tomahawk_buster_land(work, loader_facing, third, anim_record, anim_loader);
		return;
	case TB_RECOVER:
		cpu_special_recover(work, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_tomahawk_buster_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's Tomahawk Buster's start (entry 0 of the table at 0x0B5958): 6 to the super meter, the
   strength's animation (group 0x4E), the sound 0x170009A, and the take-off's first frame. 'sound_id' the start
   sound's word, then the frame word (the original's D1). 'loader_facing' the low byte the animation's loader leaves,
   then the sound's pan (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader'
   the animation loader's address (the original's A4). */
void hawk::cpu_tomahawk_buster_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	uint32_t anim_group = 0x4Eu;
	uint32_t anim_index = player->action_anim_sel >> 1;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x170009Au;
	cycles(30);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
	cpu_tomahawk_buster_take_off(sound_id, anim_record);
}

/* The computer's take-off (entry 2 of the table at 0x0B5958), on the animation's marked frame: the
   strength's (by the button) velocities and accelerations. 'frame_slot' the advance's frame word (the original's
   D1). 'anim_record' the animation record (the original's A0). */
void hawk::cpu_tomahawk_buster_take_off(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
		player->vel_x = hawk_cpu_punch_sub_2_data[strength_x4 / 2u];
		player->accel_x = hawk_cpu_punch_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = hawk_cpu_punch_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = hawk_cpu_punch_takeoff_accel_y[strength_x4 / 2u];
		cycles(146);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The end of the computer's Tomahawk Buster and Mexican Typhoon (entry 0xA of the table at 0x0B5958, 0xE
   of the one at 0x0B5C40): animating until the animation's frame turns negative, then the computer's
   neutral pick. Copies of player_neutral_anim_step (the same code at their own addresses) with Hawk's
   neutral pick. 'loader_facing' the low byte the animation's loader leaves (the original's D2). */
void hawk::cpu_special_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
		hawk_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	else
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	}
}

/* The computer's Condor Dive's start (entry 0 of hawk_cpu_condor_dive's table at 0x0B5AA4): 8 to the super
   meter, the hit flag cleared, the dive's motion (forward 0xB00, down 0x300), its animation (group 0x50,
   reset) and the sound 0x170009A. 'sound_id' the start sound's word (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, then the sound's pan (the original's D2). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_condor_dive_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t meter_amount = 8u;
	cycles(38);
	super_meter_add(meter_amount);
	my.cpu_hit_landed = 0u;
	player->vel_x = 0xB00;
	player->vel_y = -0x300;
	player->accel_x = 0;
	player->accel_y = 8;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x50u;
	cycles(26);
	/* (the animation's index is the meter's amount, still in D0: 8) */
	anim_loader = set_animation_reset(meter_amount, player, anim_group, loader_facing, anim_record);
	sound_id = 0x170009Au;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The computer's wait (entry 2 of hawk_cpu_condor_dive's table at 0x0B5AA4): the shared
   anim::advance_step_at_frame_zero (the original has a copy of it here). 'frame_word' the advance's frame word (the original's D1). */
void hawk::cpu_condor_dive_wait(uint32_t &frame_word, uint32_t &anim_record)
{
	anim::advance_step_at_frame_zero(player, frame_word, anim_record);    /* (the original has its own copy) */
}

/* The computer's dive (entry 4 of hawk_cpu_condor_dive's table at 0x0B5AA4): the player's condor_dive_dive
   with the computer's hit flag (cpu_hit_landed), the defence flag cleared on landing, the slide's timer
   and effect kept in light_attack and far_action_step, and its sound after its animation. 'frame_word' the frame
   word, the ground gap, the animation group or the sound's word (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, or the sound's pan (the original's D2). 'third' the slide sound's third longword
   (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_condor_dive_dive(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	cycles(18);
	apply_friction(player);
	cycles((my.cpu_hit_landed != 0u) ? 22 : 24);
	if (my.cpu_hit_landed != 0u)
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
	bool airborne = false;
	uint32_t ignored = 0, scratch = 0;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles(airborne ? 10 : 8);
	if (airborne)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0;
	player->accel_y = 0;
	player->air_state = 0u;
	player->ai_defense_flag = 0u;
	player->vel_x = 0x300;
	player->accel_x = 0x20;
	cycles((player->facing != FACING_LEFT) ? 134 : 132);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	my.light_attack = 3u;
	my.far_action_step = 4u;
	uint32_t anim_group = 0x50u;
	uint32_t anim_index = 1u;
	cycles(62);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x1A30195u;
	set_low_word(third, 0xA0u);
	cycles(30);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's slide (entry 6 of hawk_cpu_condor_dive's table at 0x0B5AA4): the player's condor_dive_slide
   with its timer and effect in light_attack and far_action_step, and the defence and special flags
   cleared before the computer's neutral pick. 'launch_type' the effect's variant launched, or the loader's facing
   (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::cpu_condor_dive_slide(uint32_t &frame_slot, uint32_t &launch_type, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	bool stopped;
	if (player->facing != FACING_LEFT)
	{
		cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
		stopped = (int16_t)player->vel_x < 0;
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		stopped = (int16_t)player->vel_x >= 0;
		if (stopped)
			cycles(10);
	}
	if (stopped)
	{
		player->ai_defense_flag = 0u;
		player->cpu_special_active = 0u;
		cycles(42);
		p_player = player;
		hawk_cpu_neutral_pick(frame_slot, launch_type, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles((player->hawk.light_attack != 0u) ? 22 : 20);
	if (player->hawk.light_attack != 0u)
	{
		player->hawk.light_attack--;
		cycles(26);
		anim::advance(player, frame_slot, anim_record);
		p_player = player;
		return;
	}
	player->hawk.light_attack = 0xDu;
	launch_type = player->hawk.far_action_step;
	player->hawk.far_action_step = 0xAu;
	cycles((launch_type == 4u) ? 66 : 64);
	if (launch_type != 4u)
	{
		player->hawk.far_action_step = 4u;
		cycles(16);
	}
	cycles(12);
	projectile_launch((uint8_t)launch_type, player, anim_record, anim_loader);
	p_player = player;
}

/* The computer's bounce (entry 8 of hawk_cpu_condor_dive's table at 0x0B5AA4): animating, falling, until the
   floor; then, the defence and special flags cleared, the computer's neutral jump. 'frame_word' the ground gap, or
   the advance's frame word (the original's D1). 'loader_facing' cleared for the neutral jump (the original's D2).
   'anim_record' the animation record (the original's A0). */
void hawk::cpu_condor_dive_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool airborne = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->ai_defense_flag = 0u;
			player->cpu_special_active = 0u;
			cycles(44);
			loader_facing = 0u;
			p_player = player;
			cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The computer's Mexican Typhoon (entry 2 of the table at 0x0B566E), by its substate (the table at
   0x0B5C40): its own start, take-off, rise and slam, the player's move's fall and landing (the original's
   copy of them), and its own end. 'work' the jump table's offset, then the substate's word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'throw_reach' the throw's reach,
   the slam's x offset or the recovery's word (the original's D4). 'anim_record' the animation record (the original's
   A0). 'anim_loader' the animation loader's address (the original's A4). */
void hawk::cpu_mexican_typhoon(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, hawk_cpu_mexican_typhoon_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case MT_START:
		cpu_mexican_typhoon_start(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case MT_TAKE_OFF:
		hawk(p_player).cpu_mexican_typhoon_take_off(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_RISE:
		hawk(p_player).cpu_mexican_typhoon_rise(work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_FALL:
		/* (the computer's copy keeps its flag in far_range_high) */
		hawk(p_player).mexican_typhoon_fall(p_player->hawk.far_range_high, work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_SLAM:
		/* (the opponent is left in anim_record) */
		cpu_mexican_typhoon_slam(p_player, work, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case MT_LAND_START:
		anim_loader = hawk(p_player).mexican_typhoon_land_start(work, loader_facing, third, anim_record);
		return;
	case MT_LAND:
		landing_clamp_pair_sound(p_player, work, loader_facing, third, anim_record, anim_loader);
		return;
	case MT_RECOVER:
		cpu_special_recover(work, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_mexican_typhoon_table_ADDRESS + (int16_t)work);
	}
}

/* The computer's Mexican Typhoon's start (entry 0 of the table at 0x0B5C40): the throw tried (kind 3),
   the computer's neutral pick when it fails; otherwise the throw immunity, 0x14 to the super meter, the
   opponent's byte 0x1F5 set and the move's animation (group 0x52, reset). 'sound_id' the throw's sound word, then
   the animation group 0x52 (the original's D1). 'loader_facing' the throw's sound pan, then the loader's facing (the
   original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void hawk::cpu_mexican_typhoon_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool no_throw = false;

	uint32_t throw_kind = 3u;
	cycles(22);
	player_methods(player).throw_attempt_grounded(throw_kind, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 12);
	if (no_throw)
		hawk_cpu_neutral_pick(sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, player);
	else
	{
		player->substate += 2u;
		player->throw_immune = 1u;
		const uint8_t meter_amount = 0x14u;
		cycles(54);
		player_methods(player).super_meter_add(meter_amount);
		mem_write8((int16_t)player->opponent + 0x1F5u, 1u);
		set_low_word(sound_id, 0x52u);
		cycles(46);
		/* (the animation's index is the meter's amount, still in D0: 0x14) */
		anim_loader = set_animation_reset(meter_amount, player, sound_id, loader_facing, anim_record);
	}
	p_player = player;
}

/* The computer's take-off (entry 2 of the table at 0x0B5C40), on the animation's marked frame: the sound
   0x171009B and the strength's (by the button) velocities and accelerations. 'sound_id' the take-off sound's word,
   then the advance's frame word (the original's D1). */
void hawk::cpu_mexican_typhoon_take_off(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		sound_id = 0x171009Bu;
		cycles(46);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
		player->vel_x = hawk_cpu_kick_sub_2_data[strength_x4 / 2u];
		player->accel_x = hawk_cpu_kick_takeoff_accel_x[strength_x4 / 2u];
		player->vel_y = hawk_cpu_kick_takeoff_vel_y[strength_x4 / 2u];
		player->accel_y = hawk_cpu_kick_takeoff_accel_y[strength_x4 / 2u];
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

/* The computer's rise (entry 4 of the table at 0x0B5C40): animating (with the spin's sound, the shared
   anim::frame_sound_59, which the original has a copy of here) up to the top, where the fall begins with
   the strength's velocity and its flag (far_range_high) is cleared. 'sound_id' the spin sound's word or the frame
   word (the original's D1). */
void hawk::cpu_mexican_typhoon_rise(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		anim::frame_sound_59(player, sound_id, sound_pan, third, anim_record, kept_pointer);
		return;
	}
	player->substate += 2u;
	my.far_range_high = 0u;
	const uint16_t strength_x2 = (uint16_t)(player->action_anim_sel * 2u);
	player->vel_y = hawk_cpu_kick_sub_4_data[strength_x2 / 2u];
	player->accel_y = hawk_cpu_kick_ascend_accel_y[strength_x2 / 2u];
	player->vel_x = 0;
	player->accel_x = 0;
	cycles(140);
}

/* The computer's slam (entry 8 of the table at 0x0B5C40): the player's mexican_typhoon_slam with the
   damage of the strength by the button; p_opponent is left on the opponent. 'attacker_facing' the hit's attacker
   facing (the original's D1). 'hit_class' the strength's hit class (the original's D2). 'effect_variant' the hit
   effect's variant (2) (the original's D3). 'offset_x' the hit's x offset by the side (the original's D4).
   'effect_object' the hit's effect object (the original's A4). 'p_opponent' the original's A0. */
void hawk::cpu_mexican_typhoon_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	hit_class = hawk_cpu_kick_sub_8_data[player->action_anim_sel / 2u];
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
	player_methods(player).hit_apply_damage(hit_reaction_major, offset_y, sounds, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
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
