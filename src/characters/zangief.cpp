/**
 *    Name:        characters/zangief.cpp
 *    Description: Zangief's own code: his special moves' motions and commits (the Double Lariat's and the Quick
 *                 Double Lariat's three buttons, the Banishing Flat's, the Spinning Pile Driver's, the Flying
 *                 Power Bomb's and the Final Atomic Buster's spins), the specials' states, his normals and
 *                 throws, his win pose and the computer's play of him
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (char_dispatch_i_predicate's row 6): on an attack button's edge, a standing normal
   (action mode ACTION_STAND), the punch's or the kick's by the action phase (the shared action_anim_sel
   dispatchers), counted in attacks_started. p_zero set where there was no edge, else as the normal leaves it.
   'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1). */
void zangief::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.hold_timer &= 0xFF00u;
	attacks_started++;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, zangief_input_edge_i_table[action_phase / 2u]);
	cycles(100);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		zangief_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case ATTACK_KICK:
		zangief_stand_kick_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(zangief_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge, else
   as the normal leaves it. 'picked_strength' the attack's picked strength, then the jump table's offset (the
   original's D1). */
void zangief::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.hold_timer &= 0xFF00u;
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, zangief_input_edge_j_table[action_phase / 2u]);
	cycles(100);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(action_phase, curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(zangief_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The K bank's attack start: on an attack button's edge, a jumping normal (action mode ACTION_JUMP), the
   punch's or the kick's by the action phase, counted in attacks_started (twice); a plain jump attack (the one
   the normal left my.plain_jump_attack set for) is a normal attack's state, and the result negative. p_zero set
   where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the jump table's
   offset (the original's D1). 'third' handed to the punch and kick handlers (the original's D3). 'throw_reach'
   likewise (the original's D4). 'anim_record' likewise (the original's A0). 'anim_loader' likewise (the
   original's A4). */
void zangief::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.plain_jump_attack = 0u;
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, zangief_input_edge_k_table[action_phase / 2u]);
	cycles(108);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(action_phase, curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(action_phase, curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(zangief_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	/* (counted twice, as the original does) */
	attacks_started++;
	cycles((my.plain_jump_attack != 0u) ? 38 : 36);
	if (my.plain_jump_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		cycles(40);
		p_negative = true;
		return;
	}
	cycles(20);
	p_negative = false;
}

/* Reads the special moves' motions each frame (char_dispatch_h_reaction's row 6): the Double Lariat's three
   punches, the Quick Double Lariat's three kicks, the Final Atomic Buster's, the Spinning Pile Driver's and the
   Flying Power Bomb's spins, then the Banishing Flat's step (the low byte of my.cpu_slide_velocity).
   'strength_table' strength table handed to the motion checks (the original's A0). 'work_word' working word the
   motion checks leave behind (the original's D1). 'third' third value threaded through the motion checks (the
   original's D3). 'kicks' word whose low half takes the spin direction the motion checks leave (the original's D4).
   'kept_pointer' pointer kept across the motion checks (the original's A4). */
void zangief::motion_driver(uint32_t strength_table, uint32_t &work_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kicks, uint32_t &kept_pointer)
{
	uint32_t work = work_word;
	uint32_t other_way_dir = kicks;

	player->reversal_commit_latch = 0u;
	cycles(34);
	punch_triple(work, sound_pan, third, strength_table, kept_pointer);
	cycles(18);
	kick_triple(work, sound_pan, third, strength_table, kept_pointer);
	cycles(18);
	final_atomic_buster_motion(work, sound_pan, third, other_way_dir, strength_table, kept_pointer);
	cycles(18);
	spinning_pile_driver_motion(strength_table, work, sound_pan, third, other_way_dir, kept_pointer);
	cycles(18);
	flying_power_bomb_motion(work, sound_pan, third, other_way_dir, kept_pointer);
	cycles(10);
	const uint8_t step = (uint8_t)my.cpu_slide_velocity;
	set_low_word(work, zangief_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case BF_FORWARD:
		work = banishing_flat_motion_forward(work);
		break;
	case BF_DOWN_FORWARD:
		work = banishing_flat_motion_down_forward(work);
		break;
	case BF_DOWN:
		work = banishing_flat_motion_down_punch(work);
		break;
	case BF_PUNCH:
		work = banishing_flat_motion_punch(work);
		break;
	default:
		invalid_jump(zangief_motion_driver_table_ADDRESS + (int16_t)work);
	}
	work_word = work;
	set_low_word(kicks, other_way_dir);
}

/* Advances the Banishing Flat's motion to its next step and opens a random window for it. 'rng_taps' value the
   random draw works in, handed back (the original's D1). */
uint32_t zangief::banishing_flat_next_step(uint32_t rng_taps)
{
	set_low_byte(my.cpu_slide_velocity, (uint8_t)my.cpu_slide_velocity + 2u);
	cycles(26);
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	my.banishing_flat_motion_window = zangief_motion_b3_windows[random & 0x1Fu];
	cycles(46);
	return rng_taps;
}

/* Counts the Banishing Flat's window down: when it runs out the motion starts again (true). */
bool zangief::banishing_flat_window_out(void)
{
	const uint8_t window = my.banishing_flat_motion_window;
	my.banishing_flat_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.cpu_slide_velocity &= 0xFFFFFF00u;
		cycles(32);
		return true;
	}
	return false;
}

/* The Banishing Flat's motion, first step: forward starts it with a random window. 'work' working word handed
   back unchanged (the original's D1). */
uint32_t zangief::banishing_flat_motion_forward(uint32_t work)
{
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		my.cpu_slide_velocity &= 0xFFFFFF00u;
		cycles(32);
		return work;
	}
	return banishing_flat_next_step(work);
}

/* The next step: within the window, down-forward. 'work' working word handed back unchanged (the original's
   D1). */
uint32_t zangief::banishing_flat_motion_down_forward(uint32_t work)
{
	if (banishing_flat_window_out())
		return work;
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != DOWN_FORWARD) ? 38 : 36);
	if (direction != DOWN_FORWARD)
	{
		cycles(16);
		return work;
	}
	cycles(10);
	return banishing_flat_next_step(work);
}

/* The next step: within the window, down leaves 0xC frames for a punch, and one pressed or released at once
   commits it. 'button_mask' working word, set to the punches' mask (the original's D1). */
uint32_t zangief::banishing_flat_motion_down_punch(uint32_t button_mask)
{
	if (banishing_flat_window_out())
		return button_mask;
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != DOWN) ? 38 : 36);
	if (direction != DOWN)
	{
		cycles(16);
		return button_mask;
	}
	set_low_byte(my.cpu_slide_velocity, (uint8_t)my.cpu_slide_velocity + 2u);
	my.banishing_flat_motion_window = 0xCu;
	set_low_word(button_mask, PUNCHES);
	cycles(58);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)button_mask, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(button_mask, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)button_mask, buttons, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return banishing_flat_strength_pick((uint8_t)buttons);
}

/* The last step: within the window, a punch pressed or released. 'button_mask' working word, set to the
   punches' mask (the original's D1). */
uint32_t zangief::banishing_flat_motion_punch(uint32_t button_mask)
{
	if (banishing_flat_window_out())
		return button_mask;
	set_low_word(button_mask, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)button_mask, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(button_mask, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)button_mask, buttons, zero);
		/* (the other way round from the step before's charge) */
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return banishing_flat_strength_pick((uint8_t)buttons);
}

/* Picks the Banishing Flat's strength (STRENGTH_LIGHT, _MEDIUM or _HEAVY) by the punch pressed (light, medium,
   else the heavy), which needs as much of the window left as the strength's entry says; keeps it as the
   reversal to try and, where action_hold_plain lets the action go, commits it. Hands back the strength, or what
   action_hold_plain and the commit leave in its register (D1). */
uint32_t zangief::banishing_flat_strength_pick(uint8_t buttons)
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
	const uint8_t window_needed = (uint8_t)zangief_strength_pick_data[strength / 2u];
	cycles((my.banishing_flat_motion_window < window_needed) ? 36 : 34);
	if (my.banishing_flat_motion_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.banishing_flat_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = BANISHING_FLAT;
		player->reversal_strength = strength;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t unused_table = 0;
		banishing_flat_commit(strength, unused_table, released);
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

/* The Banishing Flat as the reversal: its strength from the reversal's, then the commit. Hands back 1 in the low
   byte: a move was committed (the original's D0). 'scratch' what difficulty_event leaves in D1 (the original's
   D1). 'strength_table' the strength table difficulty_event may leave (the original's A0). */
uint32_t zangief::banishing_flat_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.banishing_flat_strength_pending = player->reversal_strength;
	cycles(20);
	return banishing_flat_commit(scratch, strength_table, p_zero);
}

/* Commits the Banishing Flat: the special move's state, its motion started again, its strength from the
   pending one, the attack flag set, 6 into the super meter. Hands back 1 in the low byte: a move was committed
   (the original's D0), p_zero clear. 'scratch' what difficulty_event leaves in D1 (the original's D1).
   'strength_table' the strength table difficulty_event may leave (the original's A0). */
uint32_t zangief::banishing_flat_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.cpu_slide_velocity &= 0xFFFFFF00u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_id = BANISHING_FLAT;
	my.banishing_flat_strength = my.banishing_flat_strength_pending;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(150);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(6u);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Final Atomic Buster's motion (two circles, then a punch), outside a reaction: runs its step. 'work_word'
   working word the motion step leaves behind (the original's D1). 'held_direction' direction the spin steps leave in
   the low byte (the original's D2). */
void zangief::final_atomic_buster_motion(uint32_t &work_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &strength_table, uint32_t &kept_pointer)
{
	cycles(18);
	const bool free_to_act = reaction_gate();
	cycles((!free_to_act) ? 10 : 12);
	if (!free_to_act)
	{
		cycles(16);
		return;
	}
	const spin_motion spin = final_atomic_buster_spin();
	const uint16_t step = my.final_atomic_buster_motion_step;
	set_low_word(work_word, zangief_final_atomic_buster_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SPIN_DIR_1:
		spin_first_dir(spin, work_word, held_direction);
		break;
	case SPIN_DIR_2:
		spin_second_dir(spin, zangief_spin_dir_b_data, zangief_spin_dir_b_final_atomic_buster_first_dir_data, held_direction, one_way_dir, other_way_dir);
		break;
	/* (the original's five copies of the next direction's step, with their branches' lengths) */
	case SPIN_DIR_3:
		held_direction = spin_next_dir(spin, zangief_spin_dir_c_data, 0, 38, held_direction);
		break;
	case SPIN_DIR_4:
		held_direction = spin_next_dir(spin, zangief_spin_dir_d_data, 0, 42, held_direction);
		break;
	case SPIN_DIR_5:
		held_direction = spin_next_dir(spin, zangief_spin_dir_e_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_6:
		held_direction = spin_next_dir(spin, zangief_spin_dir_f_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_7:
		held_direction = spin_next_dir(spin, zangief_spin_dir_g_data, 4, 42, held_direction);
		break;
	case SPIN_DIR_LAST:
		/* the last direction leaves 0x12 frames for the punch, and reads it at once */
		if (spin_last_dir(spin, zangief_spin_last_dir_data, 0x12u, 4, held_direction))
			final_atomic_buster_strength_pick(work_word, held_direction, one_way_dir, other_way_dir, strength_table, kept_pointer);
		break;
	case SPIN_PUNCH:
		final_atomic_buster_strength_pick(work_word, held_direction, one_way_dir, other_way_dir, strength_table, kept_pointer);
		break;
	default:
		invalid_jump(zangief_final_atomic_buster_motion_table_ADDRESS + (int16_t)work_word);
	}
}

/* The spin motions' records: the Final Atomic Buster's (its windows 8 frames longer), the Spinning Pile
   Driver's and the Flying Power Bomb's. */
zangief::spin_motion zangief::final_atomic_buster_spin(void)
{
	return { my.final_atomic_buster_motion_step, my.final_atomic_buster_first_dir, my.spin_window, zangief_spin_windows, 8u };
}

zangief::spin_motion zangief::spinning_pile_driver_spin(void)
{
	return { my.spinning_pile_driver_motion_step, my.spinning_pile_driver_first_dir, my.spinning_pile_driver_window,
		zangief_spinning_pile_driver_motion_windows, 0u };
}

zangief::spin_motion zangief::flying_power_bomb_spin(void)
{
	return { my.flying_power_bomb_motion_step, my.flying_power_bomb_first_dir, my.flying_power_bomb_window,
		zangief_flying_power_bomb_motion_flying_power_bomb_window, 0u };
}

/* Opens a spin's random window for its next step (the Final Atomic Buster's 8 frames longer). 'rng_taps' the random
   number's taps as rng leaves them (the original's D1). */
void zangief::spin_window_open(const spin_motion &spin)
{
	uint32_t rng_taps = 0;
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	spin.window = spin.windows[random & 0x1Fu];
	if (spin.window_extra != 0u)
	{
		spin.window += spin.window_extra;
		cycles(62);
	}
	else
		cycles(46);
}

/* A spin's first step: the first direction held (of the four) picks where the circle starts (the rotation:
   0, 2, 4 or 6), and opens a random window for the next. The original has it three times, one for each spin.
   'rotation_out' rotation the first direction starts the spin at (the original's D1). 'held_direction' takes the
   direction read in its low byte (the original's D2). */
void zangief::spin_first_dir(const spin_motion &spin, uint32_t &rotation_out, uint32_t &held_direction)
{
	/* (the stick as read, not by facing) */
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		spin.step = 0u;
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
					rotation_out = rotation;
					set_low_byte(held_direction, direction);
					return;
				}
			}
		}
	}
	spin.step += 2u;
	spin.rotation = rotation;
	cycles(38);
	spin_window_open(spin);
	rotation_out = rotation;
	set_low_byte(held_direction, direction);
}


/* A spin's second step: within the window, the next direction one way round or the other; the way it goes
   (the rotation's low bit) is kept for the rest. The original has it three times. 'held_direction' the stick
   direction read, in its low byte (the original's D2). 'one_way_dir' the direction the spin's one way expects, in
   its low byte (the original's D3). 'other_way_dir' the direction the spin's other way expects, in its low byte (the
   original's D4). */
void zangief::spin_second_dir(const spin_motion &spin, const uint8_t *one_way_dirs, const uint8_t *other_way_dirs, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		spin.step = 0u;
		cycles(20);
		cycles(16);
		return;
	}
	/* (the stick as read, not by facing) */
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		set_low_byte(held_direction, direction);
		return;
	}
	const uint16_t rotation = spin.rotation;
	const uint8_t one_way = one_way_dirs[rotation];
	const uint8_t other_way = other_way_dirs[rotation];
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
	spin.step += 2u;
	spin.rotation += the_other_way;
	cycles(50);
	uint32_t rng_taps = 0;
	spin_window_open(spin);
	set_low_byte(held_direction, direction);
	set_low_byte(one_way_dir, one_way);
	set_low_byte(other_way_dir, other_way);
}

/* A spin's next step: within the window, the next direction round, the one the step's table holds for the
   rotation, opens the next window. The original has it seven times, its branches of two lengths: branch_extra
   (0 or 4) is what the window's and the direction's tests charge more when not taken, match_cycles what the
   match's test charges when it matches. Hands back held_direction with the stick direction read in its low byte
   (the original's D2). */
uint32_t zangief::spin_next_dir(const spin_motion &spin, const uint8_t *next_dirs, int branch_extra, int match_cycles, uint32_t held_direction)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24 + branch_extra);
	if (window == 1u)
	{
		spin.step = 0u;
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
	const uint8_t next_dir = next_dirs[spin.rotation];
	cycles((direction != next_dir) ? 40 : match_cycles);
	if (direction != next_dir)
	{
		cycles(16);
		return held_direction;
	}
	spin.step += 2u;
	cycles(26);
	uint32_t rng_taps = 0;
	spin_window_open(spin);
	return held_direction;
}

/* A spin's last direction: within the window, it closes the circle and leaves the button's window (true:
   the caller reads the button at once). The original has it three times (branch_extra as in spin_next_dir).
   'held_direction' the stick direction read, in its low byte (the original's D2). */
bool zangief::spin_last_dir(const spin_motion &spin, const uint8_t *last_dirs, uint8_t button_window, int branch_extra, uint32_t &held_direction)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24 + branch_extra);
	if (window == 1u)
	{
		spin.step = 0u;
		cycles(20);
		cycles(16);
		return false;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	set_low_byte(held_direction, direction);
	cycles((direction == 0u) ? 30 : 28 + branch_extra);
	if (direction == 0u)
	{
		cycles(16);
		return false;
	}
	const uint8_t last_dir = last_dirs[spin.rotation];
	cycles((direction != last_dir) ? 40 : 42);
	if (direction != last_dir)
	{
		cycles(16);
		return false;
	}
	spin.step += 2u;
	spin.window = button_window;
	cycles(42);
	return true;
}

/* The Final Atomic Buster's punch, within the window: a punch pressed or released picks the strength (light,
   medium, heavy: 0, 1, 2) and, where action_hold lets the action go, tries the throw (box 0xF) and commits the
   Final Atomic Buster when it connects. Otherwise it is kept as the reversal to try (once the reversal flag is
   set). 'scratch' working word: the punches' mask, then the hold and throw scratch (the original's D1).
   'sound_pan' value threaded to the throw attempt (the original's D2). 'one_way_dir' one spin direction, threaded to
   the throw attempt (the original's D3). 'other_way_dir' other spin direction, threaded to the throw attempt (the
   original's D4). */
void zangief::final_atomic_buster_strength_pick(uint32_t &scratch, uint32_t &sound_pan, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const uint8_t window = my.spin_window;
	my.spin_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.final_atomic_buster_motion_step = 0u;
		cycles(36);
		return;
	}
	set_low_word(scratch, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)scratch, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)scratch, buttons, zero);
		cycles(zero ? 10 : 12);
		if (zero)
		{
			cycles(20);
			return;
		}
	}
	/* (this strength counts 0, 1, 2, not the STRENGTH_ values) */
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
	/* (the strength in byte 0x34D, the second of my.cpu_slide_velocity) */
	my.cpu_slide_velocity = (my.cpu_slide_velocity & 0xFF00FFFFu) | ((strength & 0xFFu) << 16u);
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FINAL_ATOMIC_BUSTER;
		player->reversal_strength = strength;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	scratch = action_hold(player, released);
	cycles((!released) ? 10 : 12);
	if (released)
	{
		cycles(22);
		/* (set, as action_hold left the flag throw_attempt is handed) */
		bool missed = true;
		scratch = throw_attempt(0xFu, sound_pan, one_way_dir, other_way_dir, strength_table, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (missed)
		{
			cycles(20);
			return;
		}
		final_atomic_buster_commit(scratch, strength_table);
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

/* Commits the Final Atomic Buster: the special move's state, its motion started again, the attack flag set,
   immune to throws. 'scratch' what difficulty_event leaves in D1 (the original's D1). 'strength_table' the strength
   table difficulty_event may leave (the original's A0). */
void zangief::final_atomic_buster_commit(uint32_t &scratch, uint32_t &strength_table)
{
	my.special_id = FINAL_ATOMIC_BUSTER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.final_atomic_buster_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(146);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
}

/* The Final Atomic Buster as the reversal: tries its throw (box 0xF) and commits it when it connects. 'committed'
   set to 1 when the throw commits, else 0 (the original's D0); p_zero set when it does not. 'sound_pan' value
   threaded to the throw attempt (the original's D2). 'third' value threaded to the throw attempt (the original's
   D3). 'throw_reach' reach value threaded to the throw attempt (the original's D4). */
void zangief::final_atomic_buster_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(26);
	scratch = throw_attempt(0xFu, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles(p_zero ? 10 : 8);
	if (p_zero)
	{
		committed = 0u;
		cycles(20);
		return;
	}
	cycles(18);
	final_atomic_buster_commit(scratch, strength_table);
	committed = 1u;
	cycles(20);
}

/* The Double Lariat's motion: the three punches pressed together, kept as the reversal to try and, where
   action_hold_plain lets the action go, committed. */
void zangief::punch_triple(uint32_t &held, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & PUNCHES;
	cycles((pressed != PUNCHES) ? 54 : 52);
	if (pressed == PUNCHES)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			player->reversal_id = DOUBLE_LARIAT;
			player->reversal_strength = 0u;
			cycles(32);
		}
		bool released = false;
		cycles(18);
		held = action_hold_plain(released);
		cycles(released ? 10 : 8);
		if (released)
		{
			held = lariat_commit(DOUBLE_LARIAT, sound_pan, third, strength_table, kept_pointer);
			return;
		}
		/* (no test of the commit latch here, unlike the kicks') */
		cycles((player->reversal_flag == 0u) ? 22 : 24);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
}

/* Commits a lariat (special DOUBLE_LARIAT or QUICK_DOUBLE_LARIAT): the special move's state, its sound
   (0x157/0x81) and 6 into the super meter. The original has it twice, one for each. Hands back the lariat's sound
   request (the original's D1). */
uint32_t zangief::lariat_commit(uint8_t special, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(98);
	uint32_t ignored = 0, scratch = 0;
	difficulty_event(ignored, scratch, strength_table);
	my.lariat_timer = 0u;
	uint32_t sound_id = 0x1570081u;
	cycles(46);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	cycles(22);
	super_meter_add(6u);
	my.special_id = special;
	cycles(36);
	return sound_id;
}

/* The Quick Double Lariat's motion: the three kicks pressed together, kept as the reversal to try and, where
   action_hold_plain lets the action go, committed. */
void zangief::kick_triple(uint32_t &held, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & KICKS;
	cycles((pressed != KICKS) ? 54 : 52);
	if (pressed == KICKS)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			player->reversal_id = QUICK_DOUBLE_LARIAT;
			player->reversal_strength = 0u;
			cycles(32);
		}
		bool released = false;
		cycles(18);
		held = action_hold_plain(released);
		cycles(released ? 10 : 8);
		if (released)
		{
			held = lariat_commit(QUICK_DOUBLE_LARIAT, sound_pan, third, strength_table, kept_pointer);
			return;
		}
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			cycles((player->reversal_flag == 0u) ? 22 : 24);
			if (player->reversal_flag != 0u)
			{
				player->reversal_commit_latch = 1u;
				cycles(16);
			}
		}
	}
	cycles(16);
}

/* The reversal check (char_dispatch_e_reversal_entry's row 6): with the reversal flag set and the move's
   buttons let go (the Final Atomic Buster's by action_hold, which then tries its throw, the others' by
   action_hold_plain), commits the special move the reversal id names. Hands back p_zero set (and D0 = 0) when
   none is. 'committed' whether a reversal committed (the original's D0). 'scratch' hold scratch, then the jump-table
   word (the original's D1). 'kept_pointer' pointer kept across the reversal handlers (the original's A4). */
void zangief::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 24);
	if (player->reversal_flag != 0u)
	{
		const uint8_t reversal_id = player->reversal_id;
		cycles((reversal_id != FINAL_ATOMIC_BUSTER) ? 26 : 24);
		if (reversal_id != FINAL_ATOMIC_BUSTER)
		{
			cycles(18);
			scratch = action_hold_plain(p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				my.special_id = player->reversal_id;
				scratch = zangief_reversal_entry_e_table[my.special_id / 2u];
				cycles(64);
				switch (my.special_id)
				{
				case DOUBLE_LARIAT:
				case QUICK_DOUBLE_LARIAT:
					lariat_reversal(my.special_id, committed, scratch, sound_pan, third, strength_table, kept_pointer, p_zero);
					break;
				case SPINNING_PILE_DRIVER:
					spinning_pile_driver_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
					break;
				case FLYING_POWER_BOMB:
					flying_power_bomb_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
					break;
				case FINAL_ATOMIC_BUSTER:
					final_atomic_buster_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
					break;
				case BANISHING_FLAT:
					committed = banishing_flat_reversal(scratch, strength_table, p_zero);
					break;
				default:
					invalid_jump(zangief_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
				}
				return;
			}
		}
		else
		{
			cycles(18);
			scratch = action_hold(player, p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				cycles(10);
				final_atomic_buster_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
				return;
			}
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* A lariat as the reversal (special DOUBLE_LARIAT or QUICK_DOUBLE_LARIAT): commits it and hands back D0 = 1,
   not zero. The original has it twice. 'committed' set to 1: the reversal committed (the original's D0). 'sound_id'
   takes the lariat sound request (the original's D1). */
void zangief::lariat_reversal(uint8_t special, uint32_t &committed, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(18);
	sound_id = lariat_commit(special, sound_pan, third, strength_table, kept_pointer);
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Flying Power Bomb as the reversal: its strength from the reversal's, its throw tried (the box by the
   strength): the Flying Power Bomb committed when it connects, else its miss. Hands back D0 = 1, not
   zero. 'committed' throw kind for the attempt, then 1: the reversal committed (the original's D0). 'sound_id' value
   threaded to the throw attempt and commit (the original's D1). 'strength_table' set to the strength throw table's
   address (the original's A0). */
void zangief::flying_power_bomb_reversal(uint32_t &committed, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	strength_table = zangief_throw_by_strength_flying_power_bomb_strength_data_ADDRESS;
	my.flying_power_bomb_strength = player->reversal_strength;
	committed = zangief_throw_by_strength_flying_power_bomb_strength_data[my.flying_power_bomb_strength];
	cycles(80);
	throw_attempt_grounded(committed, sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(18);
		flying_power_bomb_commit(sound_id, strength_table);
	}
	else
	{
		cycles(18);
		flying_power_bomb_miss();
		cycles(10);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Spinning Pile Driver's motion (a circle, then a punch): runs its step. 'work_word' working word the motion
   step leaves behind (the original's D1). 'held_direction' direction the spin steps leave in the low byte (the
   original's D2). 'one_way_dir' one spin direction (the original's D3). 'other_way_dir' other spin direction (the
   original's D4). */
void zangief::spinning_pile_driver_motion(uint32_t saved_pointer, uint32_t &work_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	const spin_motion spin = spinning_pile_driver_spin();
	const uint16_t step = my.spinning_pile_driver_motion_step;
	set_low_word(work_word, zangief_spinning_pile_driver_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case PILE_DRIVER_DIR_1:
		spin_first_dir(spin, work_word, held_direction);
		break;
	case PILE_DRIVER_DIR_2:
		spin_second_dir(spin, zangief_spin_second_dir_data,
			zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data, held_direction, one_way_dir, other_way_dir);
		break;
	case PILE_DRIVER_DIR_3:
		held_direction = spin_next_dir(spin, zangief_spin_next_dir_data, 0, 38, held_direction);
		break;
	case PILE_DRIVER_DIR_LAST:
		/* the last direction reads the punch at once, the window counting up from 0 */
		if (spin_last_dir(spin, zangief_spinning_pile_driver_motion_6_data, 0u, 0, held_direction))
			spinning_pile_driver_strength_pick(saved_pointer, work_word, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	case PILE_DRIVER_PUNCH:
		spinning_pile_driver_strength_pick(saved_pointer, work_word, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	default:
		invalid_jump(zangief_spinning_pile_driver_motion_table_ADDRESS + (int16_t)work_word);
	}
}

/* Counts a spin's button window up after the circle (the Spinning Pile Driver's, the Flying Power Bomb's):
   at 0xE the motion starts again. */
void zangief::spin_button_window_tick(const spin_motion &spin)
{
	spin.window++;
	cycles((spin.window >= 0xEu) ? 42 : 44);
	if (spin.window >= 0xEu)
	{
		spin.step = 0u;
		cycles(36);
	}
	else
		cycles(20);
}

/* A spin's button after the circle (the Spinning Pile Driver's punch, the Flying Power Bomb's kick): the
   light one (light_bit) at any time of the window, the medium one (light_bit << 1) only within its first 0xA
   frames, the heavy one (light_bit << 2) within its first 8 (the window counts up); a medium pressed late is a
   heavy. Hands back the strength (0, 1, 2), or -1 when none counts. The original has it twice. 'button_word' the
   buttons tested, in its low word (the original's D1). */
int zangief::spin_button_strength(const spin_motion &spin, uint16_t light_bit, uint32_t &button_word)
{
	bool none = false;
	uint32_t buttons = 0;

	set_low_word(button_word, light_bit * 7u);
	cycles(26);
	input_edge((uint16_t)button_word, buttons, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released((uint16_t)button_word, buttons, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			spin_button_window_tick(spin);
			return -1;
		}
	}
	cycles((buttons & light_bit) != 0u ? 24 : 22);
	if ((buttons & light_bit) != 0u)
		return 0;
	cycles((spin.window > 0xAu) ? 30 : 28);
	if (spin.window <= 0xAu)
	{
		cycles((buttons & (light_bit << 1)) != 0u ? 20 : 18);
		if ((buttons & (light_bit << 1)) != 0u)
			return 1;
	}
	/* the heavy one */
	cycles((spin.window > 8u) ? 30 : 28);
	if (spin.window > 8u)
	{
		cycles(20);
		return -1;
	}
	cycles((buttons & (light_bit << 2)) != 0u ? 20 : 18);
	if ((buttons & (light_bit << 2)) == 0u)
	{
		spin_button_window_tick(spin);
		return -1;
	}
	return 2;
}

/* The Spinning Pile Driver's punch (spin_button_strength): kept as the reversal to try (with the window
   left) and, the punch still held, its throw tried (the box by the strength, the window left kept): the
   Spinning Pile Driver committed when it connects, else its miss. 'button_word' button word the strength read and
   hold check use (the original's D1). */
void zangief::spinning_pile_driver_strength_pick(uint32_t saved_pointer, uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	bool zero = false;

	const int strength = spin_button_strength(spinning_pile_driver_spin(), 0x10u, button_word);
	if (strength < 0)
		return;
	my.spinning_pile_driver_strength_pending = (uint8_t)strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SPINNING_PILE_DRIVER;
		player->reversal_strength = (uint8_t)strength;
		my.grab_window_snapshot = my.spinning_pile_driver_window;
		cycles(48);
	}
	cycles(18);
	button_word = action_hold_plain(zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		uint32_t throw_box = zangief_spinning_pile_driver_strength_pick_grab_throw_id[strength];
		my.grab_throw_id = throw_box;
		my.grab_strength = my.spinning_pile_driver_strength_pending;
		my.grab_window_left = my.spinning_pile_driver_window;
		cycles(88);
		throw_attempt_grounded(throw_box, button_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 8);
		if (zero)
			spinning_pile_driver_miss();
		else
		{
			uint32_t ignored = 0;
			spinning_pile_driver_commit(button_word, ignored);
		}
		return;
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
	cycles(20);
}

/* Commits the Spinning Pile Driver (its throw connected): the special move's state, my.grab_connected
   clear (the throw itself), my.whiff_input_forward by the stick, the attack flag set, immune to throws, 0x14
   into the super meter. 'scratch' what difficulty_event leaves in D1 (the original's D1). 'strength_table' the
   strength table difficulty_event may leave (the original's A0). */
void zangief::spinning_pile_driver_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.whiff_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 80 : 78);
	if ((input & 1u) == 0u)
	{
		my.whiff_input_forward = 1u;
		cycles(16);
	}
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.spinning_pile_driver_strength_pending;
	my.spinning_pile_driver_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(166);
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(0x14u);
	cycles(20);
}

/* Commits the Spinning Pile Driver's miss (its throw did not connect): the special move's state with
   my.grab_connected set (a grab at the air, during which another punch tries the throw again:
   punch_throw_check), my.grab_input_forward by the stick, the window left. */
void zangief::spinning_pile_driver_miss(void)
{
	my.grab_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 48 : 46);
	if ((input & 1u) == 0u)
	{
		my.grab_input_forward = 1u;
		cycles(16);
	}
	my.grab_quick = 0u;
	my.grab_window_left = my.spinning_pile_driver_window;
	my.grab_connected = 1u;
	my.grab_caught = 0u;
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.spinning_pile_driver_strength_pending;
	my.spinning_pile_driver_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	attacks_started++;
	cycles(204);
}

/* The Spinning Pile Driver as the reversal: its strength from the reversal's, its throw tried (the box by the
   strength): the Spinning Pile Driver committed when it connects, else its miss (with the window it was kept
   with). Hands back D0 = 1, not zero. 'committed' set to 1: the reversal committed (the original's D0). 'sound_id'
   value threaded to the throw attempt and commit (the original's D1). 'strength_table' set to the grab throw table's
   address (the original's A0). */
void zangief::spinning_pile_driver_reversal(uint32_t &committed, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	bool zero = p_zero;

	strength_table = zangief_spinning_pile_driver_strength_pick_grab_throw_id_ADDRESS;
	my.spinning_pile_driver_strength = player->reversal_strength;
	uint32_t throw_box = zangief_spinning_pile_driver_strength_pick_grab_throw_id[my.spinning_pile_driver_strength];
	my.grab_throw_id = throw_box;
	my.grab_strength = my.spinning_pile_driver_strength;
	cycles(112);
	throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(18);
		spinning_pile_driver_commit(sound_id, strength_table);
	}
	else
	{
		cycles(18);
		spinning_pile_driver_miss();
		my.grab_window_left = my.grab_window_snapshot;
		cycles(30);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Flying Power Bomb's motion (a circle, then a kick): runs its step. 'work' working word the motion step leaves
   behind (the original's D1). 'held_direction' direction the spin steps leave in the low byte (the original's D2). */
void zangief::flying_power_bomb_motion(uint32_t &work, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &kept_pointer)
{
	const spin_motion spin = flying_power_bomb_spin();
	const uint16_t step = my.flying_power_bomb_motion_step;
	set_low_word(work, zangief_flying_power_bomb_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case POWER_BOMB_DIR_1:
		spin_first_dir(spin, work, held_direction);
		break;
	case POWER_BOMB_DIR_2:
		spin_second_dir(spin, zangief_flying_power_bomb_motion_2_data,
			zangief_flying_power_bomb_motion_2_flying_power_bomb_first_dir_data, held_direction, one_way_dir, other_way_dir);
		break;
	case POWER_BOMB_DIR_3:
		held_direction = spin_next_dir(spin, zangief_flying_power_bomb_motion_4_data, 0, 38, held_direction);
		break;
	case POWER_BOMB_DIR_LAST:
		/* the last direction reads the kick at once, the window counting up from 0 */
		if (spin_last_dir(spin, zangief_flying_power_bomb_motion_6_data, 0u, 0, held_direction))
			flying_power_bomb_strength_pick(work, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	case POWER_BOMB_KICK:
		flying_power_bomb_strength_pick(work, held_direction, one_way_dir, other_way_dir, kept_pointer);
		break;
	default:
		invalid_jump(zangief_flying_power_bomb_motion_table_ADDRESS + (int16_t)work);
	}
}

/* The Flying Power Bomb's kick (spin_button_strength): kept as the reversal to try and, the kick still held,
   its throw tried (the box by the strength): the Flying Power Bomb committed when it connects, else its
   miss. 'button_word' button word the strength read and hold check use (the original's D1). */
void zangief::flying_power_bomb_strength_pick(uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	bool zero = false;

	const int strength = spin_button_strength(flying_power_bomb_spin(), 0x100u, button_word);
	if (strength < 0)
		return;
	my.flying_power_bomb_strength_pending = (uint8_t)strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FLYING_POWER_BOMB;
		player->reversal_strength = (uint8_t)strength;
		cycles(28);
	}
	cycles(18);
	button_word = action_hold_plain(zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		uint32_t strength_table = zangief_throw_by_strength_flying_power_bomb_strength_data_ADDRESS;
		uint32_t throw_box = zangief_throw_by_strength_flying_power_bomb_strength_data[strength];
		cycles(44);
		throw_attempt_grounded(throw_box, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, zero);
		cycles(zero ? 10 : 12);
		if (zero)
			flying_power_bomb_miss();
		else
		{
			uint32_t ignored = 0;
			flying_power_bomb_commit(button_word, ignored);
		}
		return;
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
	cycles(20);
}

/* Commits the Flying Power Bomb (its throw connected): my.fab_input_forward by the stick, my.grab_connected
   clear, the special move's state, the attack flag set, immune to throws, 0x18 into the super meter. 'scratch' what
   difficulty_event leaves in D1 (the original's D1). 'strength_table' the strength table difficulty_event may leave
   (the original's A0). */
void zangief::flying_power_bomb_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	my.fab_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 48 : 46);
	if ((input & 1u) == 0u)
	{
		my.fab_input_forward = 1u;
		cycles(16);
	}
	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.special_id = FLYING_POWER_BOMB;
	player->state = PLAYER_SPECIAL_MOVE;
	my.flying_power_bomb_strength = my.flying_power_bomb_strength_pending;
	my.flying_power_bomb_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(202);
	super_meter_add(0x18u);
	cycles(18);
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
}

/* Commits the Flying Power Bomb's miss (its throw did not connect): the special move's state with
   my.grab_connected set (the run at the opponent). */
void zangief::flying_power_bomb_miss(void)
{
	my.grab_connected = 1u;
	my.grab_caught = 0u;
	my.special_id = FLYING_POWER_BOMB;
	player->state = PLAYER_SPECIAL_MOVE;
	my.flying_power_bomb_strength = my.flying_power_bomb_strength_pending;
	my.flying_power_bomb_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	attacks_started++;
	cycles(168);
}

/* The standing light punch (zangief_stand_punch_pick's entry 0): its sound, the far step (1) or
   within 0x30 the near one (0), and the chain's record (the near range 0x30, the button LIGHT_PUNCH). 'sound_id'
   sound request word (the original's D1). 'sound_pan' sound pan threaded to the request (the original's D2). 'third' third
   value threaded to the request (the original's D3). 'kept_pointer' pointer kept across the request (the original's
   A4). */
void zangief::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 1u;
	cycles((player->x_gap > 0x30u) ? 42 : 40);
	if (player->x_gap <= 0x30u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	set_low_byte(my.hold_timer, 1u);
	my.near_range = 0x30u;
	my.near_action_step = 0u;
	my.far_action_step = 1u;
	my.attack_button = LIGHT_PUNCH;
	cycles(100);
	p_zero = false;
}

/* The standing heavy punch (zangief_stand_punch_pick's entry 4): with the stick left or right
   (curr_input & 3), the throw (box 3): when it connects the hold (HOLD_PUNCH, STEP_HOLD), else the slide
   (STEP_HEAVY_SLIDE); without, the punch (its sound, step 3). */
void zangief::stand_punch_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool missed = p_zero;

	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		uint32_t throw_box = 3u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles((!missed) ? 10 : 8);
		if (!missed)
		{
			my.hold_move = HOLD_PUNCH;
			player->action_step = STEP_HOLD;
			cycles(52);
		}
		else
		{
			player->action_step = STEP_HEAVY_SLIDE;
			cycles(36);
		}
		p_zero = false;
		return;
	}
	cycles(22);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 3u;
	cycles(36);
	p_zero = false;
}

/* The standing heavy kick without its throw: its sound, step 4, within 0x38 step 5. 'sound_id' sound request word (the original's
   D1). 'sound_pan' sound pan threaded to the request (the original's D2). 'third' third value threaded to the
   request (the original's D3). 'kept_pointer' pointer kept across the request (the original's A4). */
void zangief::heavy_kick_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(22);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 4u;
	cycles((player->x_gap > 0x38u) ? 42 : 40);
	if (player->x_gap <= 0x38u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(20);
}

/* The standing heavy kick (zangief_stand_kick_pick's entry 4): with the stick left or right
   (curr_input & 3), the throw (box 1): when it connects the hold (HOLD_KICK, STEP_KICK_HOLD, my.hold_timer
   0xB4); else, and without, the kick (heavy_kick_start). */
void zangief::stand_kick_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool missed = p_zero;

	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways == 0u)
		heavy_kick_start(sound_id, sound_pan, third, kept_pointer);
	else
	{
		uint32_t throw_box = 1u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (missed)
			heavy_kick_start(sound_id, sound_pan, third, kept_pointer);
		else
		{
			my.hold_move = HOLD_KICK;
			my.hold_timer = 0xB4u;
			player->action_step = STEP_KICK_HOLD;
			cycles(68);
		}
	}
	p_zero = false;
}

/* The crouching punch: the light's, the medium's or the heavy's by the action_anim_sel. 'work_word' jump-table word,
   then what the strength handlers leave (the original's D1). */
void zangief::crouch_punch_pick(uint16_t action_phase, uint8_t curr_input, uint32_t &work_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | player->action_anim_sel);
	set_low_word(work_word, zangief_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_punch_light(work_word, sound_pan, third, kept_pointer, p_zero);
		break;
	case STRENGTH_MEDIUM:
		crouch_punch_or_throw(1u, curr_input, work_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case STRENGTH_HEAVY:
		crouch_punch_or_throw(2u, curr_input, work_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(zangief_crouch_punch_pick_table_ADDRESS + (int16_t)work_word);
	}
}

/* The crouching light punch: its sound, step 0, and the chain's record (the button LIGHT_PUNCH). 'sound_id' sound request
   word (the original's D1). 'sound_pan' sound pan threaded to the request (the original's D2). 'third' third value
   threaded to the request (the original's D3). 'kept_pointer' pointer kept across the request (the original's A4). */
void zangief::crouch_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 0u;
	set_low_byte(my.hold_timer, 1u);
	my.near_range = 0u;
	my.near_action_step = 0u;
	my.far_action_step = 0u;
	my.attack_button = LIGHT_PUNCH;
	cycles(116);
	p_zero = false;
}

/* The crouching medium or heavy punch (strength 1 or 2): with the stick left, right or down (curr_input & 7),
   the throw (box 8), its hold (HOLD_CROUCH_PUNCH, STEP_CROUCH_HOLD) when it connects; else the punch (its sound
   and step by the strength). The original has it twice, one for each. */
void zangief::crouch_punch_or_throw(uint8_t strength, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool missed = p_zero;

	const uint16_t stick = curr_input & 7u;
	cycles((stick == 0u) ? 18 : 16);
	if (stick != 0u)
	{
		uint32_t throw_box = 8u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (!missed)
		{
			my.hold_move = HOLD_CROUCH_PUNCH;
			player->action_step = STEP_CROUCH_HOLD;
			cycles(52);
			p_zero = false;
			return;
		}
	}
	cycles(22);
	sound_req_variant(strength, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = strength;
	cycles(36);
	p_zero = false;
}

/* The crouching kick: its sound and step by the strength (action_anim_sel / 2); the light one keeps the
   chain's record (the button LIGHT_KICK). 'sound_id' sound request word (the original's D1). 'sound_pan' sound pan
   threaded to the request (the original's D2). 'third' third value threaded to the request (the original's D3).
   'kept_pointer' pointer kept across the request (the original's A4). */
void zangief::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = (uint8_t)(uint16_t)((int16_t)player->action_anim_sel >> 1);
	cycles(42);
	sound_req_variant(strength, player, sound_id, sound_pan, third, kept_pointer);
	my.hold_timer &= 0xFF00u;
	const uint8_t step = (uint8_t)((int8_t)player->action_anim_sel >> 1);
	player->action_step = step;
	cycles((step == 0u) ? 58 : 56);
	if (step != 0u)
	{
		cycles(20);
		p_zero = false;
		return;
	}
	my.hold_timer &= 0xFF00u;
	my.near_range = 0u;
	my.near_action_step = 0u;
	my.far_action_step = 0u;
	my.attack_button = LIGHT_KICK;
	cycles(100);
	p_zero = false;
}

/* The jumping punch: the light's, the medium's or the heavy's by the action_anim_sel, then its animation
   (group 0x48, by the step). 'anim_group' jump-table word, then the animation group set (the original's D1). 'third'
   third value threaded to the strength handlers (the original's D3). 'throw_reach' reach value threaded to the jump
   throw attempt (the original's D4). 'kept_record' animation record threaded to the throw attempt and animation set
   (the original's A0). 'anim_loader' kept pointer in; takes the animation loader set (the original's A4). */
void zangief::jump_punch_pick(uint16_t action_phase, uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_record, uint32_t &anim_loader)
{
	my.hold_timer &= 0xFF00u;
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | player->action_anim_sel);
	set_low_word(anim_group, zangief_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_punch_light(anim_loader, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_punch_medium(curr_input, kept_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_punch_heavy(curr_input, kept_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(zangief_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_record = 0;
	bool negative = false;
	set_low_word(anim_group, 0x48u);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, kept_record, anim_record, negative);
	cycles(20);
	anim_loader = anim_record;
}

/* The jumping light punch: its sound, step 0, or 7 in a jump forward or back. 'kept_pointer' pointer kept across the
   sound request (the original's A4). 'sound_id' sound request word (the original's D1). 'loader_facing' loader
   facing, used as the sound pan (the original's D2). 'third' third value threaded to the request (the original's
   D3). */
void zangief::jump_punch_light(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
	player->action_step = 0u;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = 7u;
		cycles(16);
	}
	cycles(16);
}

/* A jumping throw's try (the medium and heavy punch's, box 6, and kick's, box 9): away from the ground and
   with the stick held, the throw; when it connects, a plain jump attack (my.plain_jump_attack) of the step
   given (true). 'sound_id' value threaded to the throw attempt (the original's D1). 'loader_facing' loader facing
   threaded to the throw attempt (the original's D2). 'third' third value threaded to the throw attempt (the
   original's D3). 'throw_reach' reach value threaded to the throw attempt (the original's D4). 'anim_record'
   animation record threaded to the throw attempt (the original's A0). */
bool zangief::jump_throw_try(uint8_t curr_input, uint32_t throw_box, uint8_t throw_step, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	bool zero = player_ground_proximity_test_30(player);
	cycles(zero ? 10 : 8);
	if (zero)
		return false;
	const uint16_t stick = curr_input & 7u;
	cycles((stick == 0u) ? 18 : 16);
	if (stick == 0u)
		return false;
	bool negative = false;
	cycles(22);
	sound_id = throw_attempt_air_ok(throw_box, loader_facing, third, throw_reach, anim_record, kept_pointer, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
		return false;
	my.plain_jump_attack = 1u;
	player->action_step = throw_step;
	cycles(48);
	return true;
}

/* The jumping medium punch: the throw (jump_throw_try, step 9); else in a jump forward or back step 1 with
   its sound, straight up step 2, or with the stick not up step 8 with its sound. 'anim_record' animation record
   handed to the throw attempt (the original's A0). 'sound_id' sound request word (the original's D1).
   'loader_facing' loader facing, used as the sound pan (the original's D2). 'third' third value threaded to the
   requests (the original's D3). 'throw_reach' reach value threaded to the throw attempt (the original's D4). */
void zangief::jump_punch_medium(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (jump_throw_try(curr_input, 6u, 9u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
		return;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((player->vel_x != 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 1u;
		cycles(32);
		return;
	}
	player->action_step = 2u;
	cycles(((input & 8u) != 0u) ? 34 : 32);
	if ((input & 8u) == 0u)
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 8u;
		cycles(16);
	}
	cycles(16);
}

/* The jumping heavy punch: the throw (jump_throw_try, step 9); else in a jump forward or back step 6, with the
   stick not down step 5 with its sound; straight up step 4, with the stick not up step 3 with its sound.
   'anim_record' animation record handed to the throw attempt (the original's A0). 'sound_id' sound request word (the
   original's D1). 'loader_facing' loader facing, used as the sound pan (the original's D2). 'third' third value
   threaded to the requests (the original's D3). 'throw_reach' reach value threaded to the throw attempt (the
   original's D4). */
void zangief::jump_punch_heavy(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (jump_throw_try(curr_input, 6u, 9u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
		return;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((player->vel_x != 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		player->action_step = 6u;
		cycles(((input & 4u) != 0u) ? 34 : 32);
		if ((input & 4u) == 0u)
		{
			cycles(22);
			sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
			player->action_step = 5u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	player->action_step = 4u;
	cycles(((input & 8u) != 0u) ? 34 : 32);
	if ((input & 8u) == 0u)
	{
		cycles(22);
		sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 3u;
		cycles(16);
	}
	cycles(16);
}

/* The jumping kick: the light's, the medium's or the heavy's by the action_anim_sel, then its animation
   (group 0x4A, by the step). 'anim_group' jump-table word, then the animation group set (the original's D1). 'third'
   third value threaded to the strength handlers (the original's D3). 'throw_reach' reach value threaded to the jump
   throw attempt (the original's D4). 'kept_record' animation record threaded to the throw attempt and animation set
   (the original's A0). 'anim_loader' kept pointer in; takes the animation loader set (the original's A4). */
void zangief::jump_kick_pick(uint16_t action_phase, uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_record, uint32_t &anim_loader)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | player->action_anim_sel);
	set_low_word(anim_group, zangief_jump_kick_pick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_kick_light(anim_loader, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_kick_medium(curr_input, kept_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_kick_heavy(curr_input, kept_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(zangief_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_record = 0;
	bool negative = false;
	set_low_word(anim_group, 0x4Au);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, kept_record, anim_record, negative);
	cycles(20);
	anim_loader = anim_record;
}

/* The jumping light or medium kick's step after its sound: base_step straight up; in a jump forward or back
   base_step + 3, with the stick down base_step + 6. */
void zangief::jump_kick_step(uint8_t base_step)
{
	player->action_step = base_step;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = base_step + 3u;
		const uint16_t down = player->curr_input & 4u;
		cycles((down == 0u) ? 46 : 44);
		if (down != 0u)
		{
			player->action_step = base_step + 6u;
			cycles(16);
		}
	}
	cycles(16);
}

/* The jumping light kick: its sound, its step (jump_kick_step from 0). 'kept_pointer' pointer kept across the sound
   request (the original's A4). 'sound_id' sound request word (the original's D1). 'loader_facing' loader facing,
   used as the sound pan (the original's D2). 'third' third value threaded to the request (the original's D3). */
void zangief::jump_kick_light(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
	jump_kick_step(0u);
}

/* The jumping medium kick: the throw (jump_throw_try, box 9, step 8); else its sound, its step (jump_kick_step
   from 1). 'anim_record' animation record handed to the throw attempt (the original's A0). 'sound_id' sound request
   word (the original's D1). 'loader_facing' loader facing, used as the sound pan (the original's D2). 'third' third
   value threaded to the requests (the original's D3). 'throw_reach' reach value threaded to the throw attempt (the
   original's D4). */
void zangief::jump_kick_medium(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (!jump_throw_try(curr_input, 9u, 8u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		jump_kick_step(1u);
	}
}

/* The jumping heavy kick: the throw (jump_throw_try, box 9, step 8); else its sound, step 2, or 5 in a jump
   forward or back. 'anim_record' animation record handed to the throw attempt (the original's A0). 'sound_id' sound
   request word (the original's D1). 'loader_facing' loader facing, used as the sound pan (the original's D2).
   'third' third value threaded to the requests (the original's D3). 'throw_reach' reach value threaded to the throw
   attempt (the original's D4). */
void zangief::jump_kick_heavy(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (!jump_throw_try(curr_input, 9u, 8u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
	{
		cycles(22);
		sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 2u;
		cycles((player->vel_x == 0u) ? 38 : 36);
		if (player->vel_x != 0u)
		{
			player->action_step = 5u;
			cycles(16);
		}
		cycles(16);
	}
}

/* The normal attack's state (char_dispatch_c_action's row 6; as hawk::normal_state): while the hit freeze lasts,
   counts it down; otherwise runs the normal by the action mode: standing (zangief_normal_stand),
   crouching (normal_crouch), jumping (normal_jump). 'char_x4' the register whose high byte the table index keeps
   (the original's D0). 'frame_word' jump-table word, then what the mode handlers leave (the original's D1). */
void zangief::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, zangief_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_STAND:
		zangief_normal_stand(action_mode, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		normal_jump(action_mode, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch, by its action step (the table is read by the step times two): the plain normals (steps
   0 to 3), the leap (STEP_LEAP), the hold (STEP_HOLD), the slides (STEP_SLIDE, STEP_HEAVY_SLIDE). 'frame_word'
   jump-table word, then what the step handlers leave (the original's D1). */
void zangief::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, zangief_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
		normal_plain(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_LEAP:
		punch_leap(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_HOLD:
		hold_throw(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_SLIDE:
	case 2 * STEP_HEAVY_SLIDE:
		punch_slide(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal, by its substate: its start, then its animation (with the light punch's and kick's chain
   on a new press). 'frame_word' jump-table word, then what the substate handlers leave (the original's D1).
   'throw_reach' reach value threaded to the animate step (the original's D4). */
void zangief::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = zangief(p_player).normal_plain_start(frame_word, anim_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: the next substate, and the animation of the action's mode and phase (the group) at
   its step. 'group_word' the animation's group in its low word, handed back (the original's D1). 'anim_facing' the
   facing byte the animation's prologue leaves (the original's D2). 'anim_loader' the animation loader table's
   address (the original's A4). */
uint32_t zangief::normal_plain_start(uint32_t &group_word, uint32_t &anim_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	uint32_t anim_group = zangief_action_anim_set_by_mode_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u];
	uint32_t anim_index = player->action_step;
	cycles(84);
	set_animation(player, anim_index, anim_group, anim_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral. With the hold's timer set (the light punch's and
   kick's), on a frame past the first, a new press of the attack's button chains it again (the stand checks
   passing): counted, its sound, the opponent's byte 0x4A cleared, the step by the range (the near step within
   my.near_range), its animation again; with the checks failing the neutral pose's handler ends it (a light
   kick's press taking the punches out of the input). The original has a copy in old Zangief's code.
   'frame_word' frame word the animation advance and set work in (the original's D1). 'throw_reach' reach value
   threaded to the neutral handlers (the original's D4). */
void zangief::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->zangief.hold_timer == 0u) ? 22 : 20);
	if ((uint8_t)player->zangief.hold_timer == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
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
	const uint16_t pressed = ~player->prev_input & player->curr_input & player->zangief.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool standing = player_methods(player).player_stand_checks();
	cycles(standing ? 10 : 8);
	if (standing)
	{
		const uint8_t sound_variant = (uint8_t)(uint16_t)((int16_t)player->action_phase >> 1);
		cycles(42);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		attacks_started++;
		mem_write8(AT32(player->opponent, -2) + 0x4Au, 0u);
		player->action_step = player->zangief.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = player->zangief.near_range;
		cycles((near_range <= x_gap) ? 102 : 104);
		if (x_gap < near_range)
		{
			player->action_step = player->zangief.near_action_step;
			cycles(30);
		}
		const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
		set_low_word(frame_word, zangief_action_anim_set_by_mode_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(68);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->zangief.attack_button != LIGHT_KICK) ? 26 : 24);
	if (player->zangief.attack_button == LIGHT_KICK)
	{
		player->curr_input &= 0x70Fu;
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
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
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
		state_decide_chain(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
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

/* A hold (the punch's, the kick's and the crouching punch's), by its substate: its start, the mashing, the
   recovery. 'frame_word' jump-table word, then what the substate handlers leave (the original's D1). */
void zangief::hold_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_hold_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOLD_START:
		anim_loader = zangief(p_player).hold_start(frame_word, loader_facing);
		return;
	case HOLD_MASH:
		zangief(p_player).hold_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case HOLD_RECOVER:
		hold_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_hold_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hold's start: the next substate, the opponent's mashing armed and timed (by my.hold_move's entries:
   the mash counts, the damage class), the hold's time, its animation (the group by my.hold_move, at the
   step). 'frame_word' takes the animation group in its low word (the original's D1). Returns the animation
   loader's address (the original's A4). */
uint32_t zangief::hold_start(uint32_t &frame_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	const uint8_t opponent_mash = zangief_action_phase_a_punch_action_step_a_start_mash_counter[(int16_t)my.hold_move];
	cycles(60);
	mash_arm_opponent(opponent_mash);
	const uint8_t mash_count = zangief_action_phase_a_punch_action_step_a_start_hold_move_mash_counter[(int16_t)my.hold_move];
	uint32_t damage_class = zangief_action_phase_a_punch_action_step_a_start_pending_damage_class[(int16_t)my.hold_move];
	cycles(70);
	ignored = mash_timer(mash_count, damage_class);
	const uint16_t hold_move_x2 = (uint16_t)(my.hold_move * 2u);
	my.hold_timer = zangief_action_phase_a_punch_action_step_a_start_hold_timer[(int16_t)hold_move_x2 / 2];
	uint32_t anim_group = zangief_action_phase_a_punch_action_step_a_start_anim_group[(int16_t)hold_move_x2 / 2];
	uint32_t anim_index = player->action_step;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, ignored_2, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The hold's mashing: at the end of its time, or with the opponent mashed free, the opponent's reaction (by the facing)
   and on to the recovery (0x10 frames). Else, the player's mash speeding the animation, on each new frame the hold's
   hit (my.hold_move's entries: its damage, its push away by the facing; HOLD_KICK's effect); with hit_apply_ko's zero
   flag clear on to the recovery, else the next frame (HOLD_PUNCH's and HOLD_CROUCH_PUNCH's with a sound, 0x15A/0x84 and
   0x157/0x81). 'frame_word' working word: facing, sound request, frame advance (the original's D1). 'loader_facing'
   loader facing; takes the knockdown data byte (the original's D2). 'frames_left' frames value; takes the hold move's
   hit data (the original's D3). 'throw_reach' reach value; takes the hold move's x offset (the original's D4).
   'anim_loader' animation loader threaded to the mash and hit routines (the original's A4). */
void zangief::hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint16_t timer = my.hold_timer;
	my.hold_timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	bool ended = timer == 1u;
	if (!ended)
	{
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		ended = !zero;
	}
	if (ended)
	{
		set_low_byte(frame_word, player->facing);
		cycles(30);
		hit_apply_reaction((uint8_t)frame_word);
		player->substate += 2u;
		my.hold_timer = 0x10u;
		cycles(48);
		return;
	}
	cycles(18);
	mash_tick_self(frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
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
		return;
	}
	player->anim_frame &= 0xFF00u;
	const uint16_t hold_move = my.hold_move;
	set_low_byte(loader_facing, zangief_hold_mash_data_5[(int16_t)hold_move]);
	frames_left = zangief_hold_mash_data[(int16_t)hold_move];
	set_low_word(throw_reach, (uint16_t)(int8_t)zangief_hold_mash_data_2[(int16_t)hold_move]);
	const uint16_t offset_y = (uint16_t)(int8_t)zangief_hold_mash_data_3[(int16_t)hold_move];
	const uint32_t sounds = PROGRAM32(zangief_hold_mash_data_4_ADDRESS + (int16_t)((uint32_t)hold_move << 2));
	cycles((player->facing == FACING_LEFT) ? 146 : 144);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	cycles((my.hold_move != HOLD_KICK) ? 22 : 20);
	if (my.hold_move == HOLD_KICK)
	{
		cycles(20);
		{ uint32_t scratch = 0; spawn_throw_mash_effect((uint16_t)address_of(player), ignored, anim_loader); }
	}
	cycles(18);
	frame_word = hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->substate += 2u;
		my.hold_timer = 0x10u;
		cycles(48);
		return;
	}
	cycles((my.hold_move == HOLD_KICK) ? 22 : 20);
	if (my.hold_move == HOLD_KICK)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	frame_word = 0x15A0084u;
	cycles((my.hold_move == HOLD_PUNCH) ? 38 : 36);
	if (my.hold_move != HOLD_PUNCH)
	{
		frame_word = 0x1570081u;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The hold's recovery: at the end of its time, back to neutral. */
void zangief::hold_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const uint16_t timer = p_player->zangief.hold_timer;
	p_player->zangief.hold_timer = timer - 1u;
	cycles((timer != 1u) ? 30 : 28);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The standing punch's slides (STEP_SLIDE and STEP_HEAVY_SLIDE: a hop forward), by its substate. 'frame_word'
   jump-table word, then what the substate handlers leave (the original's D1). 'frames_left' frames value threaded to
   the land and recover steps (the original's D3). */
void zangief::punch_slide(uint16_t step_x2, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_punch_slide_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		anim_loader = zangief(p_player).punch_slide_start(frame_word, anim_facing);
		return;
	case SLIDE_TAKE_OFF:
		frame_word = zangief(p_player).punch_slide_take_off(frame_word);
		return;
	case SLIDE_MOVE:
		frame_word = zangief(p_player).punch_slide_move(frame_word);
		return;
	case SLIDE_LAND:
		zangief(p_player).punch_slide_land(frame_word, anim_facing, frames_left, anim_loader);
		return;
	case SLIDE_RECOVER:
		punch_slide_recover(frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_punch_slide_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start: the next substate, its animation (group 0x40, at the step), and its take-off at once.
   'group_word' the animation's group in its low word, handed back (the original's D1). 'anim_facing' the facing byte
   the animation's prologue leaves (the original's D2). 'anim_loader' the animation loader table's address (the
   original's A4). */
uint32_t zangief::punch_slide_start(uint32_t &group_word, uint32_t &anim_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	cycles(54);
	set_animation(player, anim_index, anim_group, anim_facing, ignored, anim_loader, negative);
	anim_group = punch_slide_take_off(anim_group);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The slide's take-off, on its animation's marked frame: in the air, the hop's speed towards the facing (STEP_SLIDE's,
   x 0xA00, shorter than the odd step's, leap_velocity_set). Before it the longer hop's speed (quirk: set on every frame
   until then, for both steps). 'frame_word' frame word for the animation advance, handed back (the original's D1). */
uint32_t zangief::punch_slide_take_off(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
		return leap_velocity_set(frame_word);
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->air_state = 1u;
	cycles((player->action_step & 1u) != 0u ? 74 : 72);
	if ((player->action_step & 1u) != 0u)
		return leap_velocity_set(frame_word);
	player->vel_x = 0xA00;
	player->vel_y = 0x480;
	player->accel_x = 0x10;
	player->accel_y = 0x60;
	cycles(74);
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The longer hop's speed (x 0x1200, y 0x480; their accelerations 0x10, 0x60) towards the facing, and the
   animation advanced. 'frame_word' frame word for the animation advance, handed back (the original's D1). */
uint32_t zangief::leap_velocity_set(uint32_t frame_word)
{
	uint32_t ignored = 0;

	player->vel_x = 0x1200;
	player->vel_y = 0x480;
	player->accel_x = 0x10;
	player->accel_y = 0x60;
	cycles((player->facing != FACING_LEFT) ? 86 : 84);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The slide in the air: friction, then the drift of slide_velocity_set; on the frame it starts falling, the next
   substate, and for STEP_SLIDE a slower drift (x 0x200) in its place. 'frame_word' frame word for the animation
   advance, handed back (the original's D1). */
uint32_t zangief::punch_slide_move(uint32_t frame_word)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		cycles((player->action_step & 1u) != 0u ? 42 : 40);
		if ((player->action_step & 1u) == 0u)
		{
			player->vel_x = 0x200;
			player->accel_x = 8;
			cycles(42);
			return velocity_face_advance(frame_word);
		}
	}
	return slide_velocity_set(frame_word);
}

/* The slide's drift: x 0x240, acceleration 8, towards the facing (velocity_face_advance). 'frame_word' frame word
   for the animation advance, handed back (the original's D1). */
uint32_t zangief::slide_velocity_set(uint32_t frame_word)
{
	player->vel_x = 0x240;
	player->accel_x = 8;
	cycles(32);
	return velocity_face_advance(frame_word);
}

/* Turns the x velocity and acceleration towards the facing, and advances the animation on its frame's end.
   'frame_word' frame word for the animation advance, handed back (the original's D1). */
uint32_t zangief::velocity_face_advance(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return frame_word;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The slide's landing: on the floor, the next substate, on the ground, the landing's sound and the
   animation's next frame; still in the air, its drift. 'frame_word' frame word for the floor clamp, sound and
   advance (the original's D1). */
void zangief::punch_slide_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		frame_word = slide_velocity_set(frame_word);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, ignored_2);
}

/* The slide's recovery: at the animation's end back to neutral; before it the leap velocity again (as the
   take-off). 'frame_word' frame word for the velocity step or return to neutral (the original's D1). */
void zangief::punch_slide_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame >= 0)
		frame_word = zangief(p_player).leap_velocity_set(frame_word);
	else
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	}
}

/* The standing punch's leap (STEP_LEAP: a jump that lands on the opponent), by its substate. 'frame_word'
   jump-table word, then what the substate handlers leave (the original's D1). 'frames_left' frames value threaded to
   the substate handlers (the original's D3). */
void zangief::punch_leap(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_punch_leap_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LEAP_START:
		zangief(p_player).punch_leap_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case LEAP_TAKE_OFF:
		frame_word = zangief(p_player).punch_leap_take_off(frame_word);
		return;
	case LEAP_HIT:
		zangief(p_player).punch_leap_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case LEAP_BOUNCE:
		frame_word = zangief(p_player).punch_leap_bounce(frame_word);
		return;
	case LEAP_LAND:
		punch_leap_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_punch_leap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The leap's start: the next substate, its animation (group 0x40, at the step), its sound (0x15A/0x84). 'sound_id'
   takes the leap sound request (the original's D1). 'loader_facing' loader facing for the animation set, then the
   sound pan (the original's D2). 'anim_loader' takes the animation loader set (the original's A4). */
void zangief::punch_leap_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x15A0084u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The leap's take-off, on its animation's marked frame: the jump's speed (x 0x200, y 0x600, gravity 0x48), x negated
   without the stick's bit 0 (curr_input, not by the facing). 'frame_word' frame word for the animation advance, handed
   back (the original's D1). */
uint32_t zangief::punch_leap_take_off(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		my.leap_frame_reached = 0u;
		player->vel_x = 0x200;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		const uint8_t input = (uint8_t)player->curr_input;
		cycles((input & 1u) != 0u ? 128 : 126);
		if ((input & 1u) == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(16);
	return frame_word;
}

/* The leap in the air: the animation up to its frame 2 (my.leap_frame_reached); falling onto the floor, the
   hit: both players frozen 0xC frames, the animation's frame 2 if not yet reached, the damage (0x1180050, the
   push 0x10 away by the facing), and the camera's shake. 'frame_word' frame word for the advance and floor clamp;
   takes the attacker facing (the original's D1). 'hit_class' takes the hit class in its low byte (the original's
   D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x
   offset, mirrored by facing (the original's D4). 'effect_object' object the hit and effect spawn leave (the
   original's A4). */
void zangief::punch_leap_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles((my.leap_frame_reached != 0u) ? 22 : 20);
	if (my.leap_frame_reached == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, ignored);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			my.leap_frame_reached = 1u;
			cycles(16);
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored_2, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->hitfreeze_counter = 0xCu;
			mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's freeze) */
			cycles((my.leap_frame_reached != 0u) ? 82 : 80);
			if (my.leap_frame_reached == 0u)
			{
				player->anim_frames_left = 1u;
				cycles(34);
				anim::advance(player, ignored_3, ignored);
			}
			player->facing_latch = player->facing;
			frame_word = player->facing;
			set_low_byte(hit_class, 0xBu);
			set_low_byte(effect_variant, 2u);
			const uint32_t damage = 0x1180050u;
			set_low_word(offset_x, 0xFFF0u);
			cycles((player->facing == FACING_LEFT) ? 94 : 92);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(26);
			hit_apply_damage(2u, 0u, damage, frame_word, hit_class, effect_variant, offset_x, ignored, effect_object);
			cycles(12);
			camera_shake_spawn_8_frames(ignored, effect_object);
			return;
		}
	}
	cycles(16);
}

/* The leap's bounce off the opponent: the next substate, the animation's next frame, a small hop back (x
   0x280 away from the facing, y 0x280). 'frame_word' frame word for the animation advance, handed back (the
   original's D1). */
uint32_t zangief::punch_leap_bounce(uint32_t frame_word)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_word, ignored);
	player->vel_x = 0x280;
	player->vel_y = 0x280;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(16);
	return frame_word;
}

/* The leap's landing: falling onto the floor, back to neutral. 'frame_word' frame word for the floor clamp and
   return to neutral (the original's D1). */
void zangief::punch_leap_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* A standing kick, by its action step (the table is read by the step times two): the plain normals (steps 0 to 5), the
   hold (STEP_KICK_HOLD), the kick throw (STEP_KICK_THROW). 'frame_word' jump-table word, then what the step handlers
   leave (the original's D1). 'frames_left' frames value threaded to the step handlers (the original's D3).
   'throw_reach' reach value threaded to the step handlers (the original's D4). */
void zangief::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, zangief_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_KICK_HOLD:
		hold_throw(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_KICK_THROW:
		kick_throw(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw (STEP_KICK_THROW: the opponent carried up and slammed), by its substate. 'frame_word' jump-table
   word, then what the substate handlers leave (the original's D1). 'frames_left' and 'throw_reach' handed to the
   substate handlers (the original's D3 and D4). */
void zangief::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		zangief(p_player).kick_throw_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_LEAP:
		frame_word = zangief(p_player).kick_throw_leap(frame_word);
		return;
	case KICK_THROW_LAND:
		frame_word = zangief(p_player).kick_throw_land(frame_word);
		return;
	case KICK_THROW_SLAM:
		frame_word = zangief(p_player).kick_throw_slam(loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case KICK_THROW_WAIT:
		frame_word = zangief(p_player).kick_throw_wait(frame_word);
		return;
	case KICK_THROW_END:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(zangief_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's start: the next substate, its animation (group 0x42, 9), its sound (0x158/0x82). 'sound_id' takes
   the throw sound request (the original's D1). 'loader_facing' loader facing for the animation set, then the sound
   pan (the original's D2). 'anim_loader' takes the animation loader set (the original's A4). */
void zangief::kick_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = 9u;
	uint32_t anim_group = 0x42u;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1580082u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The kick throw's leap, on its animation's marked frame: the jump's speed (x 0xA0, y 0x600, gravity 0x80)
   from 0x27 up and 0xC along x, both x turned facing right (away from the facing, as punch_leap_bounce).
   'frame_word' frame word for the animation advance, handed back (the original's D1). */
uint32_t zangief::kick_throw_leap(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->vel_x = 0xA0;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x += 0xCu;
		player->pos_y += 0x27u;
		cycles((player->facing == FACING_LEFT) ? 142 : 140);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->pos_x -= 0x18u;
			cycles(36);
		}
	}
	cycles(16);
	return frame_word;
}

/* Advances the animation on its frame's end. 'frame_word' frame word for the animation advance, handed back (the
   original's D1). */
uint32_t zangief::anim_advance_on_frame_end(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return frame_word;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The kick throw in the air: falling onto the floor, the next substate and the animation's next frame;
   else the animation on its frame's end. 'frame_word' frame word for the floor clamp and advance, handed back (the
   original's D1). */
uint32_t zangief::kick_throw_land(uint32_t frame_word)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
		return anim_advance_on_frame_end(frame_word);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_word, ignored_2);
		return frame_word;
	}
	return anim_advance_on_frame_end(frame_word);
}

/* The kick throw's slam: both players frozen 0xC frames, the damage (0x1180050, the push 0x77 by the
   facing), a wait of 0x14 frames (in the high byte of speed_select_timer) and the camera's shake. Returns the
   slam's attacker facing, the facing's back (the original's D1). 'hit_class' takes the hit class in its low byte
   (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3). 'offset_x'
   takes the hit x offset, mirrored by facing (the original's D4). 'effect_object' object the hit and effect spawn
   leave (the original's A4). */
uint32_t zangief::kick_throw_slam(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's freeze) */
	player->facing_latch = player->facing;
	uint32_t attacker_facing = player->facing ^ 1u;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	const uint32_t damage = 0x1180050u;
	set_low_word(offset_x, 0x77u);
	cycles((player->facing == FACING_LEFT) ? 162 : 160);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	hit_apply_damage(0u, 0u, damage, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x1400u;
	cycles(28);
	camera_shake_spawn_8_frames(ignored, effect_object);
	return attacker_facing;
}

/* The kick throw's wait: at its end, the next substate and the animation's next frame. 'frame_word' frame word for
   the animation advance, handed back (the original's D1). */
uint32_t zangief::kick_throw_wait(uint32_t frame_word)
{
	uint32_t ignored = 0;

	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((wait - 1u) & 0xFFu) << 8u);
	cycles((wait != 1u) ? 26 : 24);
	if (wait != 1u)
	{
		cycles(16);
		return frame_word;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* A crouching normal, by its action phase: the punch's or the kick's. 'frame_word' jump-table word, then what the
   phase handlers leave (the original's D1). */
void zangief::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(action_phase, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(action_phase, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch, by its action step (read by the step times two): the plain normals (0 to 2), the
   hold (STEP_CROUCH_HOLD). 'frame_word' jump-table word, then what the step handlers leave (the original's D1). */
void zangief::normal_crouch_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, zangief_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_CROUCH_HOLD:
		hold_throw(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching kick, by its action step (read by the step times two): all plain normals. 'frame_word' jump-table
   word, then what the plain normal leaves (the original's D1). 'throw_reach' reach value threaded to the plain
   normal (the original's D4). */
void zangief::normal_crouch_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &anim_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, zangief_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(zangief_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, anim_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A jumping normal, by its action phase: the punch's air throw or the kick's. 'frame_word' jump-table word, then
   what the phase handlers leave (the original's D1). */
void zangief::normal_jump(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_normal_jump_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		punch_air_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		kick_air_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_normal_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jumping punch's throw (the air throw), by its substate: its start, the fall to the slam, the landing,
   the recovery. 'frame_word' jump-table word, then what the substate handlers leave (the original's D1).
   'loader_facing' loader facing threaded to the substate handlers (the original's D2). 'frames_left' frames value
   threaded to the substate handlers (the original's D3). 'throw_reach' reach value threaded to the substate handlers
   (the original's D4). 'anim_loader' animation loader threaded to the substate handlers (the original's A4). */
void zangief::punch_air_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_punch_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		zangief(p_player).punch_air_throw_start();
		return;
	case AIR_THROW_FALL:
		zangief(p_player).punch_air_throw_fall(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_RECOVER:
		loader_facing = air_throw_recover(frame_word, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_punch_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* An air throw's start: the next substate, facing right with the stick's bit 1 (curr_input), else left, frozen
   0xC frames. */
void zangief::air_throw_turn(void)
{
	player->substate += 2u;
	player->facing = FACING_RIGHT;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 2u) != 0u ? 64 : 62);
	if ((input & 2u) == 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	player->hitfreeze_counter = 0xCu;
}

/* The punch's air throw's start (air_throw_turn). */
void zangief::punch_air_throw_start(void)
{
	air_throw_turn();
	cycles(32);
}

/* An air throw's hit (reaction major class, the hit's sub-byte in D2): the next substate, the facing latched
   and its back handed on as the attacker's. 'attacker_facing' takes the turned facing the hit is applied with (the
   original's D1). 'hit_class' takes the hit class byte (the original's D2). */
void zangief::air_throw_hit(uint8_t reaction, uint8_t hit_byte, int hit_cycles, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	uint32_t facing_latch = (attacker_facing & ~0xFFu) | player->facing;
	player->facing_latch = facing_latch;
	facing_latch = facing_latch ^ 1u;
	set_low_byte(hit_class, hit_byte);
	cycles(hit_cycles);
	attacker_facing = facing_latch;
	hit_apply(reaction, attacker_facing, hit_class, damage, ignored, effect_object);
}

/* The punch's air throw falling: on the animation's marked frame (in the air, or on the floor) the throw's
   hit (class 8) and the next substate. Landed before it, the landing's sound and, on the marked frame, the
   hit on the ground (class 4) to the recovery with the camera's shake. 'frame_word' frame word for the floor clamp
   and advance; takes the turned facing (the original's D1). 'hit_class' sound pan for the landing sound; takes the
   hit class byte (the original's D2). 'effect_object' kept pointer for the sound; object the hit and effect spawn
   leave (the original's A4). */
void zangief::punch_air_throw_fall(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t facing_latch = frame_word;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool in_air = (int16_t)player->vel_y >= 0;
	if (!in_air)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, facing_latch, zero); }
		cycles(zero ? 10 : 8);
		in_air = zero;
	}
	if (in_air)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			frame_word = facing_latch;
			anim::advance(player, frame_word, ignored_2);
			return;
		}
		player->substate += 2u;
		frame_word = facing_latch;
		air_throw_hit(8u, 0xEu, 70, frame_word, hit_class, damage, effect_object);
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		player->air_state = 0u;
		cycles(34);
		sound_req_pair(player, facing_latch, hit_class, third, effect_object);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = facing_latch;
		anim::advance(player, frame_word, ignored_2);
		return;
	}
	player->substate = AIR_THROW_RECOVER;
	set_low_byte(facing_latch, player->facing);
	player->facing_latch = facing_latch;
	facing_latch = facing_latch ^ 1u;
	set_low_byte(hit_class, 0xCu);
	cycles(78);
	hit_apply(4u, facing_latch, hit_class, damage, ignored_2, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(ignored_2, effect_object);
	frame_word = facing_latch;
}

/* An air throw's recovery: turned round, back to neutral standing. 'frame_word' takes the turned facing, then what
   the neutral stand leaves (the original's D1). */
uint32_t zangief::air_throw_recover(uint32_t &frame_word, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	uint32_t facing = ((frame_word & ~0xFFu) | player->facing) ^ 1u;
	player->facing = facing;
	player->facing_latch = facing;
	cycles(56);
	frame_word = facing;
	p_player = player;
	human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	return loader_facing;
}

/* The jumping kick's throw (the other air throw), by its substate: its start, the fall to the slam, the
   landing, the recovery. 'frame_word' jump-table word, then what the substate handlers leave (the original's D1). */
void zangief::kick_air_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_kick_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = zangief(p_player).kick_air_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_FALL:
		zangief(p_player).kick_air_throw_fall(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_RECOVER:
	{
		uint32_t ignored = 0;
		cycles(12);
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player.address);
		return;
	}
	default:
		invalid_jump(zangief_kick_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick's air throw's start (air_throw_turn), with its sound (0x157/0x81). Returns the sound request (the
   original's D1). */
uint32_t zangief::kick_air_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	air_throw_turn();
	uint32_t sound_id = 0x1570081u;
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* The kick's air throw falling: on the animation's marked frame the throw's hit (class 6) and the next
   substate; landed before it, the landing's sound and, on the marked frame, the same hit to the recovery.
   'frame_word' frame word for the floor clamp and advance; takes the turned facing (the original's D1). 'hit_class'
   sound pan for the landing sound; takes the hit class byte (the original's D2). 'effect_object' kept pointer for
   the sound; object the hit leaves (the original's A4). */
void zangief::kick_air_throw_fall(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t facing_latch = frame_word;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool in_air = (int16_t)player->vel_y >= 0;
	if (!in_air)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, facing_latch, zero); }
		cycles(zero ? 10 : 8);
		in_air = zero;
	}
	if (!in_air)
	{
		cycles((player->air_state == 0u) ? 22 : 20);
		if (player->air_state != 0u)
		{
			player->air_state = 0u;
			cycles(34);
			sound_req_pair(player, facing_latch, hit_class, third, effect_object);
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = facing_latch;
		anim::advance(player, frame_word, ignored_2);
		return;
	}
	if (in_air)
		player->substate += 2u;
	else
		player->substate = AIR_THROW_RECOVER;
	/* (the latch written after the facing's back, unlike the punch's) */
	facing_latch = ((facing_latch & ~0xFFu) | player->facing) ^ 1u;
	set_low_byte(hit_class, 0xCu);
	player->facing_latch = facing_latch;
	cycles(70);
	frame_word = facing_latch;
	hit_apply(6u, frame_word, hit_class, damage, ignored_2, effect_object);
}

/* The special move's state (entered from player_arm_special): out of a hit's freeze, the special move
   my.special_id names. 'frame_word' jump-table word, then what the special handlers leave (the original's D1). */
void zangief::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->zangief.special_id);
	set_low_word(frame_word, zangief_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case BANISHING_FLAT:
		banishing_flat(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FINAL_ATOMIC_BUSTER:
		final_atomic_buster(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DOUBLE_LARIAT:
		double_lariat(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case QUICK_DOUBLE_LARIAT:
		quick_double_lariat(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPINNING_PILE_DRIVER:
		spinning_pile_driver(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLYING_POWER_BOMB:
		flying_power_bomb(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Banishing Flat, by its substate: its start, then its animation to its end. 'frame_word' jump-table word, then
   what the substate handlers leave (the original's D1). */
void zangief::banishing_flat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_banishing_flat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case BF_START:
		anim_loader = zangief(p_player).banishing_flat_start(frame_word, loader_facing, anim_record);
		return;
	case BF_RECOVER:
		banishing_flat_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_banishing_flat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Banishing Flat's start: the next substate, its animation (group 0x54, by the strength), the nudge
   forward. 'frame_word' takes the animation group in its low word (the original's D1). */
uint32_t zangief::banishing_flat_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = my.banishing_flat_strength >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(66);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	cpu_anim_nudge_x(player);    /* (the original has its own copy) */
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Banishing Flat's animation, with the nudge forward on each frame; at its end back to neutral. 'frame_word'
   frame word for the advance and return to neutral (the original's D1). 'loader_facing' cleared to 0 before the
   return to neutral (the original's D2). */
void zangief::banishing_flat_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cpu_anim_nudge_x(p_player);    /* (the original has its own copy) */
		return;
	}
	cycles(10);
	loader_facing = 0;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Final Atomic Buster, by its substate: from the grab on the same steps as the computer's
   (cpu_final_atomic_buster), which the original has a copy of here. 'frame_word' jump-table word, then what the
   substate handlers leave (the original's D1); the rest handed to the substate handlers. */
void zangief::final_atomic_buster(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_final_atomic_buster_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FAB_START:
		zangief(p_player).final_atomic_buster_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case FAB_GRAB:
		final_atomic_buster_grab(p_player, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
		return;
	case FAB_SQUEEZE:
		zangief(p_player).final_atomic_buster_squeeze(2u, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case FAB_HOLD:
		zangief(p_player).final_atomic_buster_hold(frame_word, anim_record);
		return;
	case FAB_SQUEEZE_AGAIN:
		zangief(p_player).final_atomic_buster_squeeze(6u, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case FAB_HOLD_TURN:
		zangief(p_player).final_atomic_buster_hold_turn(frame_word, anim_record);
		return;
	case FAB_TAKE_OFF:
		zangief(p_player).final_atomic_buster_take_off(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case FAB_RISE:
		zangief(p_player).throw_leap_rise(frame_word, loader_facing, frames_left, anim_loader, anim_record);
		return;
	case FAB_FALL:
		zangief(p_player).final_atomic_buster_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case FAB_SLAM:
		frame_word = final_atomic_buster_slam(p_player, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
		return;
	case FAB_LAND:
		final_atomic_buster_land_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_final_atomic_buster_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Final Atomic Buster's start: the next substate, the action lock, the super's effect, its animation
   (group 0x4C, 3). 'anim_group' super effect scratch, then the animation group set (the original's D1). */
void zangief::final_atomic_buster_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_lock = 1u;
	cycles(52);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x4Cu);
	uint32_t anim_index = 3u;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Final Atomic Buster's grab (the player's and the computer's; the original has it twice): once the hold
   gate is clear, the next substate, the action lock off, the throw (box 0xF) taken, both players' sprite
   trails on (the opponent left in p_opponent). */
void zangief::final_atomic_buster_grab(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer, ram_ref<struct player> p_opponent)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		uint32_t throw_box = 0xFu;
		bool zero = false;
		cycles(54);
		player_methods(player).throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, p_opponent.address, kept_pointer, zero);
		p_opponent = pointer_to((int16_t)player->opponent);
		p_opponent->sprite_trails = 1u;
		player->sprite_trails = 1u;
		cycles(44);
	}
	cycles(16);
}

/* The Final Atomic Buster's squeeze (the player's and the computer's; the original has it four times, two
   with each freeze), on its animation's marked frame: the next substate, the hit's effect (0x1180050, the
   push 0x64 back by the facing, sub-byte 4), and freeze frames. 'hit_class' takes the hit class (the original's D2).
   'effect_variant' takes the hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x
   offset, mirrored by facing (the original's D4). 'effect_object' object the hit effect leaves (the original's A4). */
void zangief::final_atomic_buster_squeeze(uint8_t freeze, uint32_t &frame_slot, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->pending_damage_class = 0xFFu;
	hit_class = 4u;
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF9Cu);
	cycles((player->facing == 0u) ? 118 : 116);
	if (player->facing != 0u)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	frame_slot = hit_apply_effect(0u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, effect_object);
	player->hitfreeze_counter = freeze;
	cycles(32);
}

/* The Final Atomic Buster's hold (the player's and the computer's): the animation, the player placed by the
   opponent's frame; on its frame 2 the next substate, on the ground. 'anim_record' animation record the advance and
   placement use (the original's A0). */
void zangief::final_atomic_buster_hold(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_slot, anim_record);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			player->substate += 2u;
			player->pos_y = stage_ground_y;
			cycles(36);
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(32);
}

/* The Final Atomic Buster's second hold (the player's and the computer's): as the first, but on its frame 2
   turned round and placed again. 'anim_record' animation record the advance and placement use (the original's A0). */
void zangief::final_atomic_buster_hold_turn(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_slot, anim_record);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			player->substate += 2u;
			player->facing ^= 1u;
			cycles(54);
			zangief_player_place_from_opponent_frame(player, frame_slot, anim_record);
			player->pos_y = stage_ground_y;
			cycles(30);
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(32);
}

/* The Final Atomic Buster's take-off (the player's and the computer's), on its animation's marked frame: in
   the air (x 0x100 towards the facing, y 0x700, gravity 0x28), its sound (0x158/0x82). 'frame_word' frame word for
   the advance; takes the take-off sound request (the original's D1). */
void zangief::final_atomic_buster_take_off(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->vel_x = 0x100;
		player->vel_y = 0x700;
		player->accel_x = 0;
		player->accel_y = 0x28;
		cycles((player->facing == 0u) ? 118 : 116);
		if (player->facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		frame_word = 0x1580082u;
		cycles(30);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(16);
}

/* A throw's leap rising (the Final Atomic Buster's and the Spinning Pile Driver's, the player's and the
   computer's; the original has it four times): at the top the next substate and a heavier fall (gravity
   0x90); the animation's sound frame, the animation. 'loader_facing', 'third' and 'anim_loader' handed to the frame
   sound check (the original's D2, D3 and A4). 'anim_record' the animation record the advance uses (the original's
   A0). */
void zangief::throw_leap_rise(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		player->vel_y = 0;
		player->accel_y = 0x90;
		cycles(48);
	}
	cycles(18);
	anim::frame_clear_sound_2(player, frame_slot, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Final Atomic Buster falling (the player's and the computer's): on the floor the next substate and the
   slam's animation (group 0x4C, 4); else the animation's sound frame, the animation. 'frame_word' frame word for the
   floor clamp and advance; takes the animation group (the original's D1). 'third' value threaded to the frame sound
   check (the original's D3). 'anim_record' animation record the advance and animation set use (the original's A0). */
void zangief::final_atomic_buster_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(18);
		anim::frame_clear_sound_2(player, frame_word, loader_facing, third, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = 4u;
	set_low_word(frame_word, 0x4Cu);
	cycles(42);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Final Atomic Buster's slam (the player's and the computer's): both frozen 0xC frames, the damage
   (class 0xE, 0x1180050, sub-byte 0xD0, damage rows 1), the opponent's trail off (left in p_opponent), a hop
   back (x 0x300 by the facing, y 0x800), the camera's shake. 'attacker_facing' takes the slam's attacker facing (the
   original's D1). 'hit_class' takes the hit class in its low byte (the original's D2). 'effect_variant' takes the
   hit effect variant in its low byte (the original's D3). 'offset_x' takes a zero hit x offset (the original's D4).
   'effect_object' object the hit and effect spawn leave (the original's A4). */
uint32_t zangief::final_atomic_buster_slam(ram_ptr<struct player> player, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's freeze) */
	uint32_t attacker_facing = player->facing;
	player->damage_variance_row = 1u;
	player->damage_variance_row_hurt = 1u;
	set_low_byte(hit_class, 0xD0u);
	set_low_byte(effect_variant, 2u);
	offset_x &= ~0xFFFFu;
	uint32_t ignored = 0;
	cycles(170);
	player_methods(player).hit_apply_damage_bit6(0xEu, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->sprite_trails = 0u;
	player->vel_x = 0x300;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing == 0u) ? 114 : 112);
	if (player->facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	return attacker_facing;
}

/* The Final Atomic Buster's landing: the animation; falling onto the floor, back to neutral. 'frame_word' frame word
   for the advance, floor clamp and return to neutral (the original's D1). 'anim_record' animation record the advance
   and return to neutral use (the original's A0). */
void zangief::final_atomic_buster_land_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* The Double Lariat, by its substate: its start, then its spin. 'frame_word' jump-table word, then what the substate
   handlers leave (the original's D1). 'frames_left' frames value threaded to the spin step (the original's D3).
   'anim_loader' animation loader threaded to the substate handlers (the original's A4). */
void zangief::double_lariat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_double_lariat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LARIAT_START:
		zangief(p_player).double_lariat_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case LARIAT_SPIN:
		double_lariat_spin(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_double_lariat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A lariat's whirl effect: every 0x1C frames (my.lariat_timer) a new one (object 0x35). */
void zangief::lariat_effect(uint32_t p_object)
{
	uint32_t ignored = 0;

	cycles((my.lariat_timer != 0u) ? 38 : 36);
	if (my.lariat_timer == 0u)
	{
		my.lariat_timer = 0x1Cu;
		cycles(36);
		{ uint32_t scratch = 0; hit_spark_spawn_variant_2(player, ignored, p_object); }
	}
	my.lariat_timer--;
}

/* The Double Lariat's start: the next substate, its whirl's effect (lariat_effect), its time (0x3C frames, in
   the high byte of speed_select_timer), its animation (group 0x52, 0). 'frame_word' takes the animation group in its
   low word (the original's D1). 'anim_loader' lariat effect object, then the animation loader set (the original's
   A4). */
void zangief::double_lariat_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	lariat_effect(anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3C00u;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x52u;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* A lariat spinning on the spot: moved by the stick (walk_by_stick), off the floor a jump's end; else the
   floor clamp. 'frame_word' frame word for the floor clamp and jump entry (the original's D1). */
bool zangief::lariat_move(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	walk_by_stick();
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(20);
	ignored = player_methods(player).pos_y_floor_clamp(zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return true;
	}
	return false;
}

/* The Double Lariat's spin (lariat_move): at the end of its time back to neutral; its sound every 0x10
   frames (0x104/0x48), the animation. 'frame_word' frame word for the move, advance and spin sound (the original's
   D1). 'loader_facing' loader facing threaded to the move, neutral and sound (the original's D2). 'frames_left'
   frames value threaded to the neutral return and sound (the original's D3). 'anim_record' animation record the move
   and advance use (the original's A0). 'anim_loader' animation loader threaded to the move, neutral and sound (the
   original's A4). */
void zangief::double_lariat_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	if (zangief(player).lariat_move(frame_word, loader_facing, anim_record, anim_loader))
	{
		p_player = player;
		return;
	}
	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time != 1u) ? 26 : 24);
	if (time == 1u)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t sixteenth = frame_number & 0xFu;
	cycles((sixteenth != 0u) ? 30 : 28);
	if (sixteenth == 0u)
	{
		frame_word = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* Moves 1.25 pixels left with the stick held left (bit 1 of curr_input), right with it held right (bit 0). The
   original has it twice, one for each lariat. */
void zangief::walk_by_stick(void)
{
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 2u) == 0u ? 32 : 30);
	if ((input & 2u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x14000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(32);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x14000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(32);
	}
	cycles(16);
}

/* The Quick Double Lariat, by its substate: its start, then its spin. 'frame_word' jump-table word, then what the
   substate handlers leave (the original's D1). */
void zangief::quick_double_lariat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_quick_double_lariat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LARIAT_START:
		zangief(p_player).quick_double_lariat_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case LARIAT_SPIN:
		quick_double_lariat_spin(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_quick_double_lariat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Quick Double Lariat's start: the next substate, its whirl's effect (lariat_effect), its animation (group
   0x52, 1). 'frame_word' takes the animation group in its low word (the original's D1). 'anim_loader' lariat effect
   object, then the animation loader set (the original's A4). */
void zangief::quick_double_lariat_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	lariat_effect(anim_loader);
	uint32_t anim_index = 1u;
	uint32_t anim_group = 0x52u;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* The Quick Double Lariat's spin (lariat_move): at the animation's end back to neutral; its sound every 0x10
   frames, the animation. 'frame_word' frame word for the move, advance and spin sound (the original's D1).
   'anim_record' animation record the move and advance use (the original's A0). */
void zangief::quick_double_lariat_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (zangief(p_player).lariat_move(frame_word, loader_facing, anim_record, anim_loader))
		return;
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t sixteenth = frame_number & 0xFu;
	cycles((sixteenth != 0u) ? 30 : 28);
	if (sixteenth != 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(26);
	sound_req_variant(2u, p_player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Spinning Pile Driver: after its miss (my.grab_connected), a punch may try the throw again
   (punch_throw_check) until my.grab_quick; else the miss's grab at the air by its substate. After its
   throw, the leap with the opponent by its substate; from the take-off on the same steps as the computer's
   (cpu_spinning_pile_driver), which the original has copies of here. 'frame_word' jump-table word, then what the
   substate handlers leave (the original's D1); the rest handed to the substate handlers. */
void zangief::spinning_pile_driver(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t work = frame_word;
	ram_ptr<struct player> player = p_player;

	cycles((player->zangief.grab_connected != 0u) ? 22 : 24);
	if (player->zangief.grab_connected != 0u)
	{
		cycles((player->zangief.grab_quick != 0u) ? 22 : 20);
		if (player->zangief.grab_quick == 0u)
		{
			bool zero = false;
			cycles(18);
			zangief(player).punch_throw_check(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, zero);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				cycles(16);
				frame_word = work;
				p_player = player;
				return;
			}
		}
		const uint16_t substate = player->substate;
		set_low_word(work, zangief_spinning_pile_driver_table[substate / 2u]);
		cycles(44);
		switch (substate)
		{
		case MISS_START:
			anim_loader = zangief(player).spinning_pile_driver_miss_start(work, loader_facing, anim_record);
			break;
		case MISS_HOLD:
			zangief(player).grab_miss_hold(player->zangief.spinning_pile_driver_timer, work, anim_record);
			break;
		case MISS_END:
			{ uint32_t spare_record = 0; anim::advance_or_neutral(work, loader_facing, frames_left, throw_reach, anim_loader, anim_record, player); }    /* (the original has its own copy) */
			break;
		default:
			invalid_jump(zangief_spinning_pile_driver_table_ADDRESS + (int16_t)work);
		}
	}
	else
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | player->substate);
		set_low_word(work, zangief_spinning_pile_driver_table_2[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case SPD_START:
			zangief(player).spinning_pile_driver_start(work, loader_facing, frames_left, anim_record, anim_loader);
			break;
		case SPD_TAKE_OFF:
			zangief(player).spd_take_off(false, substate, work, anim_record);
			break;
		case SPD_RISE:
			zangief(player).throw_leap_rise(work, loader_facing, frames_left, anim_loader, anim_record);
			break;
		case SPD_FALL:
			zangief(player).spd_fall(work, loader_facing, frames_left, anim_loader, anim_record);
			break;
		case SPD_SLAM:
			spd_slam(false, player, work, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
			break;
		case SPD_BOUNCE:
			zangief(player).spd_bounce(work, anim_record);
			break;
		case SPD_LAND:
			spinning_pile_driver_land_recover(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
			break;
		default:
			invalid_jump(zangief_spinning_pile_driver_table_2_ADDRESS + (int16_t)work);
		}
	}
	frame_word = work;
	p_player = player;
}

/* The Spinning Pile Driver's start: the next substate, its animation (group 0x4C, 0), its sound
   (0x158/0x82). 'sound_id' takes the start sound request (the original's D1). 'loader_facing' loader facing for the
   animation set, then the sound pan (the original's D2). 'anim_loader' takes the animation loader set (the
   original's A4). */
void zangief::spinning_pile_driver_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x1580082u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The Spinning Pile Driver's take-off (the player's and the computer's, each reading its own copy of the
   tables: cpu_tables), on its animation's marked frame: in the air with the speed of its strength, backwards
   with my.whiff_input_forward. 'strength_high' word whose high byte goes with the strength (the original's D0). */
void zangief::spd_take_off(bool cpu_tables, uint16_t strength_high, uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x8 = (uint16_t)((uint32_t)(uint16_t)((strength_high & ~0xFFu) | my.spinning_pile_driver_strength) << 3);
		if (cpu_tables)
		{
			player->vel_x = zangief_cpu_kick_takeoff_vel_x[(int16_t)strength_x8 / 2];
			player->accel_x = zangief_cpu_kick_takeoff_accel_x[(int16_t)strength_x8 / 2];
			player->vel_y = zangief_cpu_kick_takeoff_vel_y[(int16_t)strength_x8 / 2];
			player->accel_y = zangief_cpu_kick_takeoff_accel_y[(int16_t)strength_x8 / 2];
		}
		else
		{
			player->vel_x = zangief_cpu_kick_takeoff_copy_vel_x[(int16_t)strength_x8 / 2];
			player->accel_x = zangief_cpu_kick_takeoff_copy_accel_x[(int16_t)strength_x8 / 2];
			player->vel_y = zangief_cpu_kick_takeoff_copy_vel_y[(int16_t)strength_x8 / 2];
			player->accel_y = zangief_cpu_kick_takeoff_copy_accel_y[(int16_t)strength_x8 / 2];
		}
		cycles((my.whiff_input_forward == 0u) ? 166 : 164);
		if (my.whiff_input_forward != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Spinning Pile Driver falling (the player's and the computer's): on the floor the next substate and the
   slam's animation (group 0x4C, 1); else the animation's sound frame, the animation. 'frame_word' frame word for the
   floor clamp and advance; takes the animation group (the original's D1). 'third' value threaded to the frame sound
   check (the original's D3). */
void zangief::spd_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		uint32_t anim_index = 1u;
		set_low_word(frame_word, 0x4Cu);
		cycles(38);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(18);
	anim::frame_clear_sound_2(player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Spinning Pile Driver's slam (the player's and the computer's, each reading its own copy of the
   tables: cpu_tables): both frozen 0xC frames (the opponent left in p_opponent), the damage (class 0xE,
   0x1180050, the damage rows and the sub-byte by the strength), a hop back (x 0x300 by the facing, y 0x800),
   the camera's shake. 'attacker_facing' takes the slam's attacker facing (the original's D1). 'hit_class' strength
   index, then the hit class byte (the original's D2). 'effect_variant' takes the strength as the hit effect variant
   (the original's D3). 'offset_x' takes a zero hit x offset (the original's D4). 'effect_object' object the hit and
   effect spawn leave (the original's A4). */
void zangief::spd_slam(bool cpu_tables, ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	attacker_facing = player->facing;
	hit_class = (uint16_t)(player->zangief.spinning_pile_driver_strength * 2u);
	player->damage_variance_row = cpu_tables ? zangief_cpu_kick_hit_damage_variance_row[hit_class] : zangief_cpu_kick_hit_copy_damage_variance_row[hit_class];
	player->damage_variance_row_hurt = cpu_tables ? zangief_cpu_kick_hit_damage_variance_row_hurt[hit_class] : zangief_cpu_kick_hit_copy_damage_variance_row_hurt[hit_class];
	hit_class = hit_class >> 1;
	hit_class = (hit_class & ~0xFFu) | (cpu_tables ? zangief_cpu_kick_sub_8_data[hit_class] : zangief_cpu_normal_e_phase_2_sub_8_data[hit_class]);
	effect_variant = (effect_variant & ~0xFFu) | player->zangief.spinning_pile_driver_strength;
	offset_x &= ~0xFFFFu;
	cycles(220);
	player_methods(player).hit_apply_damage_bit6(0xEu, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x300;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing == 0u) ? 86 : 84);
	if (player->facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The Spinning Pile Driver's bounce (the player's and the computer's): the next substate, the animation's
   next frame. */
void zangief::spd_bounce(uint32_t &frame_slot, uint32_t &anim_record)
{
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_slot, anim_record);
}

/* The Spinning Pile Driver's landing: falling onto the floor, back to neutral. 'frame_word' frame word for the floor
   clamp and return to neutral (the original's D1). */
void zangief::spinning_pile_driver_land_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* After the Spinning Pile Driver's miss, a punch pressed or released tries the throw again
   (punch_throw_light/_medium/_heavy by the strength); without one, the window's step (grab_window_tick).
   Hands back zero when the move goes on as the miss. 'button_word' punch button mask, then the jump-table word
   handed to the throw (the original's D1). 'strength_table' strength table threaded to the throw (the original's
   A0). */
void zangief::punch_throw_check(uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	uint32_t buttons = 0;
	set_low_word(button_word, PUNCHES);
	cycles(26);
	input_edge((uint16_t)button_word, buttons, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (p_zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_word, buttons, p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero)
		{
			p_zero = grab_window_tick();
			return;
		}
	}
	const uint32_t strength_x2 = (uint16_t)(my.grab_strength * 2u);
	button_word = zangief_punch_throw_check_table[strength_x2 / 2u];
	cycles(48);
	switch (strength_x2)
	{
	case STRENGTH_LIGHT:
		punch_throw_light((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	case STRENGTH_MEDIUM:
		punch_throw_medium((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	case STRENGTH_HEAVY:
		punch_throw_heavy((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(zangief_punch_throw_check_table_ADDRESS + (int16_t)button_word);
	}
}

/* Counts the miss's window up: at 0xE no more tries (my.grab_quick). Hands back true (zero). The original has
   a copy in old Zangief's code. */
bool zangief::grab_window_tick(void)
{
	my.grab_window_left++;
	cycles((my.grab_window_left >= 0xEu) ? 42 : 40);
	if (my.grab_window_left >= 0xEu)
	{
		my.grab_quick = 1u;
		cycles(36);
		return true;
	}
	cycles(20);
	return true;
}

/* The light punch's try: with the light punch (0x10), the throw (throw_try); else the window's step. 'sound_id'
   value threaded to the throw attempt (the original's D1). 'strength_table' strength table threaded to the throw
   (the original's A0). */
void zangief::punch_throw_light(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((buttons & LIGHT_PUNCH) != 0u ? 20 : 18);
	if ((buttons & LIGHT_PUNCH) != 0u)
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	else
	{
		cycles(10);
		p_zero = grab_window_tick();
	}
}

/* The medium punch's try: past 0xA frames of the window no more tries (my.grab_quick); else with the medium
   punch (0x20) the throw, without the window's step. 'sound_id' value threaded to the throw attempt (the original's
   D1). 'strength_table' strength table threaded to the throw (the original's A0). */
void zangief::punch_throw_medium(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((my.grab_window_left > 0xAu) ? 26 : 24);
	if (my.grab_window_left > 0xAu)
	{
		my.grab_quick = 1u;
		p_zero = true;
		cycles(36);
		return;
	}
	cycles((buttons & MEDIUM_PUNCH) != 0u ? 20 : 18);
	if ((buttons & MEDIUM_PUNCH) != 0u)
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	else
	{
		cycles(10);
		p_zero = grab_window_tick();
	}
}

/* The heavy punch's try: past 8 frames of the window no more tries (my.grab_quick); else with the heavy
   punch (0x40) the throw, without the window's step. 'sound_id' value threaded to the throw attempt (the original's
   D1). 'strength_table' strength table threaded to the throw (the original's A0). */
void zangief::punch_throw_heavy(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((my.grab_window_left > 8u) ? 26 : 24);
	if (my.grab_window_left > 8u)
	{
		my.grab_quick = 1u;
		p_zero = true;
		cycles(36);
		return;
	}
	cycles((buttons & HEAVY_PUNCH) == 0u ? 20 : 18);
	if ((buttons & HEAVY_PUNCH) == 0u)
		p_zero = grab_window_tick();
	else
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
}

/* The throw tried again (my.grab_throw_id), unless in the air, hit this frame (life under its backup), with
   a hit landed, the round decided or a throw held; when it connects, the Spinning Pile Driver (the special
   move's state from its start, my.whiff_input_forward from the grab's, its strength from the grab's) and not
   zero. Else the window's step. 'sound_id' value threaded to the throw attempt and difficulty event (the original's
   D1). 'strength_table' strength table threaded to the throw and difficulty event (the original's A0). */
void zangief::throw_try(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->air_state != 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint16_t life = player->life;
	const uint16_t life_backup = player->life_backup;
	cycles((life != life_backup) ? 34 : 32);
	if (life != life_backup)
	{
		p_zero = grab_window_tick();
		return;
	}
	cycles((player->hit_landed != 0u) ? 22 : 20);
	if (player->hit_landed != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 20);
	if (winner != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint8_t held = throw_hold_mask;
	cycles((held != 0u) ? 22 : 20);
	if (held != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	uint32_t throw_box = my.grab_throw_id;
	cycles(30);
	throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles(p_zero ? 10 : 12);
	if (p_zero)
	{
		p_zero = grab_window_tick();
		return;
	}
	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.whiff_input_forward = my.grab_input_forward;
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.grab_strength;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	uint32_t ignored = 0;
	cycles(154);
	difficulty_event(ignored, sound_id, strength_table);
	attacks_started++;
	player->substate = 0u;
	player->state_variant = 0u;
	p_zero = false;
	cycles(68);
}

/* The miss's start: the next substate, its time by the strength, 5 into the super meter, its animation (group
   0x4C, 2). 'frame_word' takes the animation group in its low word (the original's D1). */
uint32_t zangief::spinning_pile_driver_miss_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	my.spinning_pile_driver_timer = zangief_spinning_pile_driver_start_data[my.spinning_pile_driver_strength];
	cycles(72);
	super_meter_add(5u);
	uint32_t anim_index = 2u;
	uint32_t anim_group = 0x4Cu;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* A miss's grab at the air held (the Spinning Pile Driver's, the computer's kick's; the original has it
   twice, each with its timer): on its animation's marked frame the time counted down, at its end the next
   substate and the animation's next frame. 'anim_record' the animation's record (the original's A0). */
void zangief::grab_miss_hold(uint8_t &timer, uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	const uint8_t time = timer;
	timer = time - 1u;
	cycles((time == 1u) ? 26 : 24);
	if (time != 1u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(32);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Flying Power Bomb (its strength, each the same). 'frame_word' jump-table word, then what the grab handler
   leaves (the original's D1). 'loader_facing' loader facing threaded to the grab handler (the original's D2).
   'anim_record' animation record threaded to the grab handler (the original's A0). 'anim_loader' animation loader
   threaded to the grab handler (the original's A4). */
void zangief::flying_power_bomb(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength_x2 = (uint16_t)((special & ~0xFFu) | (uint8_t)(p_player->zangief.flying_power_bomb_strength * 2u));
	set_low_word(frame_word, zangief_flying_power_bomb_table[(int16_t)strength_x2 / 2]);
	cycles(44);
	switch (strength_x2)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		break;
	default:
		invalid_jump(zangief_flying_power_bomb_table_ADDRESS + (int16_t)frame_word);
	}
	flying_power_bomb_by_grab(strength_x2, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* A leap with the caught opponent's start (the Flying Power Bomb's run's catch, the computer's; the step: the
   substate or the state variant): the next step, its animation (group 0x50, 5), its sound (0x157/0x81). 'sound_id'
   takes the leap sound request (the original's D1). 'sound_pan' loader facing for the animation set, then the sound
   pan (the original's D2). 'anim_loader' takes the animation loader set (the original's A4). */
void zangief::caught_leap_start(uint8_t &step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	step += 2u;
	uint32_t anim_index = 5u;
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
	sound_id = 0x1570081u;
	cycles(22);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
}

/* The leap's take-off, on its animation's marked frame: 9 up and 7 ahead, in the air (x 0x360 towards the
   facing, y 0x640). 'frame_word' the frame word, then the take-off's step across (the original's D1). 'anim_record'
   the animation's record (the original's A0). */
void zangief::caught_leap_take_off(uint8_t &step, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		step += 2u;
		player->pos_y += 9u;
		frame_word = 7u;
		cycles((player->facing != FACING_LEFT) ? 66 : 64);
		if (player->facing == FACING_LEFT)
		{
			frame_word = (uint16_t)(0u - frame_word);
			cycles(4);
		}
		player->pos_x += frame_word;
		player->vel_x = 0x360;
		player->vel_y = 0x640;
		player->accel_x = 0xE;
		player->accel_y = 0x3C;
		cycles((player->facing != FACING_LEFT) ? 102 : 100);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The leap rising: down to y speed 0x280, the next step, a heavier fall (0xA0), the animation's next frame.
   'frame_word' the frame word anim::advance hands back (the original's D1). 'anim_record' the animation's record
   (the original's A0). */
void zangief::caught_leap_rise(uint8_t &step, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > 0x280 ? 26 : 24);
	if ((int16_t)player->vel_y > 0x280)
	{
		cycles(16);
		return;
	}
	step += 2u;
	player->accel_y = 0xA0;
	player->anim_frames_left = 1u;
	cycles(58);
	anim::advance(player, frame_word, anim_record);
}

/* The leap at its top: once falling, the next step, the animation's next frame. 'frame_word' the frame word
   anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's A0). */
void zangief::caught_leap_top(uint8_t &step, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(16);
		return;
	}
	step += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_word, anim_record);
}

/* The leap falling: on the floor, the next step. Hands back the ground gap. */
uint32_t zangief::caught_leap_fall(uint8_t &step, uint32_t ground_gap)
{
	cycles(18);
	apply_friction(player);
	uint32_t clamped = 0, scratch = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, clamped, ground_gap, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return ground_gap;
	}
	step += 2u;
	cycles(32);
	return ground_gap;
}

/* The leap's slam (the player's and the computer's, whose facing's test charges other lengths: base_cycles):
   both frozen 0xC frames (the opponent left in p_opponent), the damage (class 2, 0x1180050, sub-byte 0x8C,
   the push 0x60 back by the facing), the camera's shake. 'attacker_facing' takes the slam's attacker facing (the
   original's D1). 'hit_class' takes the hit class in its low byte (the original's D2). 'effect_variant' takes the
   hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x offset, mirrored by facing (the
   original's D4). 'effect_object' object the hit and effect spawn leave (the original's A4). */
uint32_t zangief::caught_leap_slam(int base_cycles, ram_ptr<struct player> player, uint8_t &step, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	step += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t attacker_facing = player->facing;
	set_low_byte(hit_class, 0x8Cu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFA0u);
	player->damage_variance_row = 0u;
	player->damage_variance_row_hurt = 1u;
	cycles((player->facing == FACING_LEFT) ? base_cycles + 2 : base_cycles);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage_bit6(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	return attacker_facing;
}

/* The leap's bounce off the slam: the next step, a hop back (x 0x200 away from the facing, y 0x500), the
   animation's next frame. 'frame_word' the frame word anim::advance hands back (the original's D1). 'anim_record'
   the animation's record (the original's A0). */
void zangief::caught_leap_bounce(uint8_t &step, uint32_t &frame_word, uint32_t &anim_record)
{
	step += 2u;
	player->vel_x = 0x200;
	player->vel_y = 0x500;
	player->accel_x = 0;
	player->accel_y = 0x42;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->anim_frames_left = 1u;
	cycles(34);
	anim::advance(player, frame_word, anim_record);
}

/* The run's start: the next substate, its time, reach and speed by the strength (towards the facing), its
   animation (group 0x50, the strength + 2). 'strength_high' word whose high byte goes with the strength (the
   original's D0). 'frame_word' takes the animation group in its low word (the original's D1). */
uint32_t zangief::flying_power_bomb_run_start(uint16_t strength_high, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint16_t strength = (uint16_t)((strength_high & ~0xFFu) | my.flying_power_bomb_strength);
	my.flying_power_bomb_timer = zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_timer[(int16_t)strength];
	strength = (uint16_t)(strength * 2u);
	my.flying_power_bomb_reach = zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_reach[(int16_t)strength / 2];
	strength = (uint16_t)(strength * 2u);
	player->vel_x = zangief_flying_power_bomb_strength_0_start_c_vel_x[(int16_t)strength / 2];
	player->accel_x = zangief_flying_power_bomb_strength_0_start_c_accel_x[(int16_t)strength / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 178 : 176);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = (uint8_t)(my.flying_power_bomb_strength + 2u);
	uint32_t anim_group = 0x50u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(34);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The run at the opponent: on its animation's marked frames, the floor clamp (off the floor, a jump's end)
   and the throw (the box by the strength): when it connects the catch (my.grab_caught, the leap from its
   start, 0xC into the super meter, its first step at once); else the run slowed to its reach stops (the next
   substate, 5 into the super meter, the stop's animation, group 0x4C, 2). 'frame_word' frame word for the advance
   and throw; takes the speed and group (the original's D1). 'loader_facing' loader facing threaded to the throw,
   animation set and leap (the original's D2). 'anim_record' animation record the advance, throw and leap use (the
   original's A0). 'anim_loader' animation loader threaded to the throw, animation set and leap (the original's A4). */
void zangief::flying_power_bomb_approach(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		cycles(18);
		apply_friction(player);
		bool zero = false;
		cycles(20);
		uint32_t airborne = player_methods(player).pos_y_floor_clamp(zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			uint32_t throw_box = zangief_flying_power_bomb_move_state_99_0_sub_2_b_data[player->zangief.flying_power_bomb_strength];
			cycles(44);
			player_methods(player).throw_attempt_grounded(throw_box, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
			cycles(zero ? 10 : 8);
			if (zero)
			{
				set_low_word(frame_word, (uint16_t)player->vel_x);
				cycles((player->facing != FACING_LEFT) ? 34 : 32);
				if (player->facing == FACING_LEFT)
				{
					set_low_word(frame_word, 0u - frame_word);
					cycles(4);
				}
				cycles((player->zangief.flying_power_bomb_reach <= (uint16_t)frame_word) ? 22 : 20);
				if (player->zangief.flying_power_bomb_reach <= (uint16_t)frame_word)
				{
					cycles(10);
					anim::advance(player, frame_word, anim_record);
				}
				else
				{
					player->substate += 2u;
					cycles(38);
					player_methods(player).super_meter_add(5u);
					set_low_word(frame_word, 0x4Cu);
					uint32_t anim_index = 2u;
					bool negative = false;
					cycles(22);
					set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				}
			}
			else
			{
				player->zangief.grab_caught = 1u;
				player->substate = 0u;
				player->attack_flag = 1u;
				player->throw_immune = 1u;
				cycles(82);
				difficulty_event(airborne, frame_word, anim_record);
				cycles(22);
				player_methods(player).super_meter_add(0xCu);
				cycles(10);
				const uint16_t substate = player->substate;
				set_low_word(frame_word, zangief_flying_power_bomb_move_state_99_0_table[substate / 2u]);
				cycles(40);
				caught_leap(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, player);
			}
		}
		else
		{
			cycles(12);
			player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		}
	}
	p_player = player;
}

/* A run's stop (the Flying Power Bomb's, the computer's; the original has it twice, each with its timer and
   step): slowed to a stop (no turning back), on its animation's marked frame the time counted down, at its
   end the next step and the animation's next frame. 'speed_word' the speed across in its low word (the original's
   D1). 'anim_record' the animation's record (the original's A0). */
void zangief::run_stop(uint8_t &timer, uint8_t &step, uint32_t &speed_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	uint32_t speed = (uint16_t)player->vel_x;
	cycles((player->facing != FACING_LEFT) ? 34 : 32);
	if (player->facing == FACING_LEFT)
	{
		speed = (uint16_t)(0u - speed);
		cycles(4);
	}
	cycles((int16_t)speed >= 0 ? 14 : 12);
	if ((int16_t)speed < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(32);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, speed, anim_record);
		set_low_word(speed_word, speed);
		return;
	}
	const uint8_t time = timer;
	timer = time - 1u;
	cycles((time == 1u) ? 26 : 24);
	if (time != 1u)
	{
		cycles(16);
		set_low_word(speed_word, speed);
		return;
	}
	step += 2u;
	player->anim_frames_left = 1u;
	cycles(32);
	cycles(10);
	anim::advance(player, speed, anim_record);
	set_low_word(speed_word, speed);
}

/* The leap with the opponent caught in the run, by its substate (the table read before). 'frame_word' frame word the
   leap steps work in (the original's D1). 'anim_record' animation record the leap steps use (the original's A0). */
void zangief::caught_leap(uint16_t substate, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	zangief self(p_player);
	uint8_t &step = p_player->substate;

	switch (substate)
	{
	case CAUGHT_START:
		self.caught_leap_start(step, frame_word, sound_pan, third, anim_record, kept_pointer);
		break;
	case CAUGHT_TAKE_OFF:
		self.caught_leap_take_off(step, frame_word, anim_record);
		break;
	case CAUGHT_RISE:
		self.caught_leap_rise(step, frame_word, anim_record);
		break;
	case CAUGHT_TOP:
		self.caught_leap_top(step, frame_word, anim_record);
		break;
	case CAUGHT_FALL:
		frame_word = self.caught_leap_fall(step, frame_word);
		break;
	case CAUGHT_SLAM:
		frame_word = caught_leap_slam(210, p_player, step, sound_pan, third, throw_reach, kept_pointer, anim_record);
		break;
	case CAUGHT_BOUNCE:
		self.caught_leap_bounce(step, frame_word, anim_record);
		landing_clamp_pair_sound(p_player, frame_word, sound_pan, third, anim_record, kept_pointer);
		break;
	case CAUGHT_LAND:
		landing_clamp_pair_sound(p_player, frame_word, sound_pan, third, anim_record, kept_pointer);
		break;
	case CAUGHT_END:
		anim::advance_then_neutral_on_sign(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		break;
	default:
		invalid_jump(zangief_flying_power_bomb_move_state_99_0_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Flying Power Bomb's state: after its miss (my.grab_connected) the run by its substate, or once it
   caught the opponent (my.grab_caught) the leap; after its throw the Atomic Suplex by its substate (from the hold
   on the same steps as the computer's, cpu_flying_power_bomb, which the original has copies of here).
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). 'loader_facing' loader
   facing threaded to the substate handlers (the original's D2). 'anim_record' animation record threaded to the
   substate handlers (the original's A0). 'anim_loader' animation loader threaded to the substate handlers (the
   original's A4). */
void zangief::flying_power_bomb_by_grab(uint16_t strength_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->zangief.grab_connected != 0u) ? 22 : 24);
	if (p_player->zangief.grab_connected != 0u)
	{
		cycles((p_player->zangief.grab_caught != 0u) ? 22 : 24);
		if (p_player->zangief.grab_caught != 0u)
		{
			const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
			set_low_word(frame_word, zangief_flying_power_bomb_move_state_99_0_table[(int16_t)substate / 2]);
			cycles(40);
			caught_leap(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		}
		else
		{
			const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
			set_low_word(frame_word, zangief_flying_power_bomb_by_grab_table[(int16_t)substate / 2]);
			cycles(40);
			switch (substate)
			{
			case RUN_START:
				anim_loader = zangief(p_player).flying_power_bomb_run_start(substate, frame_word, loader_facing, anim_record);
				return;
			case RUN_APPROACH:
				flying_power_bomb_approach(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
				return;
			case RUN_STOP:
				zangief(p_player).run_stop(p_player->zangief.flying_power_bomb_timer, p_player->substate, frame_word, anim_record);
				return;
			case RUN_END:
				anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
				return;
			default:
				invalid_jump(zangief_flying_power_bomb_by_grab_table_ADDRESS + (int16_t)frame_word);
			}
		}
	}
	else
	{
		const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, zangief_flying_power_bomb_by_grab_table_2[(int16_t)substate / 2]);
		cycles(40);
		zangief self(p_player);
		uint8_t &step = p_player->substate;
		switch (substate)
		{
		case FPB_START:
			anim_loader = self.atomic_suplex_start((uint8_t)substate, frame_word, loader_facing, anim_record);
			return;
		case FPB_GRAB:
			self.atomic_suplex_grab(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
			return;
		case FPB_HOLD:
			self.atomic_suplex_hold(step, frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case FPB_TAKE_OFF:
			self.atomic_suplex_take_off(frame_word, anim_record);
			return;
		case FPB_RISE:
			self.atomic_suplex_rise(step, frame_word, anim_record);
			return;
		case FPB_TOP:
			self.atomic_suplex_top(step, frame_word, anim_record);
			return;
		case FPB_FALL:
			self.atomic_suplex_fall(step, frame_word, anim_record);
			return;
		case FPB_SLAM:
			atomic_suplex_slam(p_player, frame_word, loader_facing, third, throw_reach, anim_loader, anim_record);
			return;
		case FPB_SLAM_LAND:
			anim_loader = self.atomic_suplex_slam_land(frame_word, loader_facing, third, anim_record);
			return;
		case FPB_LAND:
			landing_clamp_pair_sound(p_player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
			return;
		case FPB_END:
			anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
			return;
		default:
			invalid_jump(zangief_flying_power_bomb_by_grab_table_2_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* The Flying Power Bomb's start: the next substate, its animation (group 0x50, the index given, reset). The
   original has a copy in old Zangief's code. 'frame_word' takes the animation group in its low word (the original's
   D1). */
uint32_t zangief::atomic_suplex_start(uint8_t anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x50u;
	cycles(34);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Flying Power Bomb's grab, on its animation's marked frame: the next substate, the hit's effect
   (0x1180050, the push 0x64 back by the facing, the sub-byte by the strength), 2 freeze frames. 'hit_class' takes
   the strength's hit class (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the
   original's D3). 'offset_x' takes the hit x offset, mirrored by facing (the original's D4). 'effect_object' object
   the hit effect leaves (the original's A4). */
void zangief::atomic_suplex_grab(uint32_t &frame_slot, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->pending_damage_class = 0xFFu;
	const uint32_t strength = my.flying_power_bomb_strength;
	hit_class = zangief_atomic_suplex_grab_flying_power_bomb_strength_data[strength];
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF9Cu);
	cycles((player->facing == FACING_LEFT) ? 136 : 134);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	frame_slot = hit_apply_effect(0u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, effect_object);
	player->hitfreeze_counter = 2u;
	cycles(32);
}

/* The Atomic Suplex's hold (the player's and the computer's; the step: the substate or the state variant; the
   original has it three times): the animation, the player placed by the opponent's frame; on its frame 2 the
   next step, on the ground, the hold's sound (0x159/0x83). 'frame_word' frame word for the advance and placement;
   takes the landing sound (the original's D1). 'anim_record' animation record the advance and placement use (the
   original's A0). */
void zangief::atomic_suplex_hold(uint8_t &step, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_word, anim_record);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			step += 2u;
			player->pos_y = stage_ground_y;
			frame_word = 0x1590083u;
			cycles(66);
			sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(32);
}

/* The Flying Power Bomb's take-off, on its animation's marked frame: in the air with the speed of its
   strength, towards the facing. 'frame_word' the frame word, then the strength's table offset (the original's D1).
   'anim_record' the animation's record (the original's A0). */
void zangief::atomic_suplex_take_off(uint32_t &frame_word, uint32_t &anim_record)
{

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		frame_word = (frame_word & ~0xFFu) | my.flying_power_bomb_strength;
		frame_word = (uint16_t)(frame_word << 3);
		player->vel_x = zangief_flying_power_bomb_strength_0_takeoff_vel_x[(int16_t)frame_word / 2];
		player->accel_x = zangief_flying_power_bomb_strength_0_takeoff_accel_x[(int16_t)frame_word / 2];
		player->vel_y = zangief_flying_power_bomb_strength_0_takeoff_vel_y[(int16_t)frame_word / 2];
		player->accel_y = zangief_flying_power_bomb_strength_0_takeoff_accel_y[(int16_t)frame_word / 2];
		cycles((player->facing != FACING_LEFT) ? 166 : 164);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Atomic Suplex rising (the step: the substate or the state variant; the original has it twice): down to y speed
   0x4C0, the next step, the animation's next frame and at once the top. */
void zangief::atomic_suplex_rise(uint8_t &step, uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > 0x4C0 ? 26 : 24);
	if ((int16_t)player->vel_y > 0x4C0)
	{
		cycles(16);
		return;
	}
	step += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_slot, anim_record);
	atomic_suplex_top(step, frame_slot, anim_record);
}

/* The Atomic Suplex at its top: down to y speed -0x80, the next step, the animation's next frame and at once the
   fall. 'frame_word' takes the ground gap in its low word (the original's D1). */
void zangief::atomic_suplex_top(uint8_t &step, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > -0x80 ? 26 : 24);
	if ((int16_t)player->vel_y > -0x80)
	{
		cycles(16);
		return;
	}
	step += 2u;
	player->anim_frames_left = 1u;
	uint32_t ignored = 0, ground_gap = 0;
	cycles(50);
	anim::advance(player, ignored, anim_record);
	atomic_suplex_fall(step, ground_gap, anim_record);
	set_low_word(frame_word, ground_gap);
}

/* The Atomic Suplex falling: the animation, on its marked frames the player placed by the opponent's frame; on the
   floor the next step, on the ground. 'p_ground_gap' takes the ground gap in its low word (the original's D1).
   'anim_record' animation record the advance and placement use (the original's A0). */
void zangief::atomic_suplex_fall(uint8_t &step, uint32_t &p_ground_gap, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	uint32_t frame_word = 0;
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_word, anim_record);
		player->anim_frame &= 0xFF00u;
		cycles(16);
	}
	uint32_t clamped = 0, scratch = 0, ground_gap = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, clamped, ground_gap, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		step += 2u;
		player->air_state = 0u;
		cycles(32);
	}
	cycles(16);
	set_low_word(p_ground_gap, ground_gap);
}

/* The Flying Power Bomb's slam: both frozen 0xC frames (the opponent left in p_opponent), the damage (class
   2, 0x1180050, the push 0x28 back by the facing, the sub-byte by the strength; quirk: the damage rows read
   by the strength, then written 0 and 0x11 over them), a hop back (x 0x300 by the facing, y 0x600), the
   camera's shake. 'attacker_facing' takes the slam's attacker facing (the original's D1). 'hit_class' strength
   index, then the hit class byte (the original's D2). 'effect_variant' takes the hit effect variant in its low byte
   (the original's D3). 'offset_x' takes the hit x offset, mirrored by facing (the original's D4). 'effect_object'
   object the hit and effect spawn leave (the original's A4). */
void zangief::atomic_suplex_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	attacker_facing = player->facing;
	hit_class = (uint16_t)(player->zangief.flying_power_bomb_strength * 2u);
	player->damage_variance_row = zangief_flying_power_bomb_move_state_99_0_sub_e_data[hit_class];
	player->damage_variance_row_hurt = zangief_atomic_suplex_slam_damage_variance_row_hurt[hit_class];
	hit_class = hit_class >> 1;
	set_low_byte(hit_class, zangief_atomic_suplex_slam_data_2[hit_class]);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFD8u);
	player->damage_variance_row = 0u;
	player->damage_variance_row_hurt = 0x11u;
	cycles((player->facing == FACING_LEFT) ? 264 : 262);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage_bit6(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x300;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The slam's landing: the next substate, its animation (group 0x50, 1), and the landing's step at once. 'frame_word'
   takes the animation group, then the landing clamp's frame word (the original's D1). */
uint32_t zangief::atomic_suplex_slam_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 1u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	landing_clamp_pair_sound(player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
	return anim_loader;
}

/* The win pose (char_dispatch_g_substate5's row 6), by its state variant: its start, its animation, then in
   the final fight the final win's steps. 'variant_high' word whose high byte goes with the state variant (the
   original's D0). 'frame_word' jump-table word, then what the pose handlers leave (the original's D1). 'anim_loader'
   animation loader threaded to the pose handlers (the original's A4). */
void zangief::win_pose(uint16_t variant_high, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((variant_high & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, zangief_substate5_g_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case WIN_START:
		win_pose_start(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case WIN_ANIMATE:
		win_pose_animate(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case WIN_FINAL:
		win_pose_final(variant, frame_word, anim_record, anim_loader);
		return;
	default:
		invalid_jump(zangief_substate5_g_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A random win pose: pose 0 when the bit of the poses' mask a random number picks is set, else pose 1. */
uint32_t zangief::win_pose_pick(uint32_t poses)
{
	uint32_t rng_taps = 0;
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	uint32_t anim_index = 1u;
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((poses & bit) == 0u ? 32 : 30);
	if ((poses & bit) != 0u)
	{
		anim_index = 0u;
		cycles(4);
	}
	return anim_index;
}

/* Starts the win pose: the next state variant, the win pose begun, the knockdown latch, the pose (group 0x4E):
   a random one by a mask (the linked game's 0x5555, else 0x1044 after the first round won and 0xEFBB after
   the others), or in the linked game pose 1 when forced. 'anim_group' takes the win pose animation group (the
   original's D1). 'pose_mask' pose pick mask, then the loader facing for the animation set (the original's D2). */
void zangief::win_pose_start(uint32_t &anim_group, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	win_pose_begun = 1u;
	player->knockdown_latch = 1u;
	set_low_word(pose_mask, 0x5555u);
	uint32_t anim_index;
	cycles((net_link_active == 0u) ? 78 : 76);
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
		{
			anim_index = 1u;
			cycles(14);
		}
	}
	anim_group = 0x4Eu;
	bool negative = false;
	cycles(14);
	set_animation(player, anim_index, anim_group, pose_mask, anim_record, anim_loader, negative);
}

/* The win pose's animation: in the ladder's final fight after the second round won (option 4 off), a wait of
   0x2D frames (the high byte of speed_select_timer) and on to the final win; on its marked frames the pose's
   voice (0x85, or 0x84 but on frame 0x4A). 'frame_word' frame word for the advance; takes the pose sound request
   (the original's D1). */
void zangief::win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) == 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) != 0u)
	{
		cycles((player->rounds_won != 2u) ? 26 : 24);
		if (player->rounds_won == 2u)
		{
			const uint8_t final_fight = ladder_final_fight;
			cycles((final_fight == 0u) ? 22 : 20);
			if (final_fight != 0u)
			{
				const uint8_t option_4 = rom_option_4;
				cycles((option_4 != 0u) ? 22 : 20);
				if (option_4 == 0u)
				{
					player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x2D00u;
					player->state_variant += 2u;
					cycles(32);
				}
			}
		}
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = 0x850085u;
	cycles((frame == 0x4Au) ? 30 : 28);
	if (frame != 0x4Au)
	{
		frame_word = 0x840084u;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The final win: on the scene's cue 2, once the wait (the high byte of speed_select_timer) is out, its step
   (my.final_win_step): the effect spawned, then the turn to it, then the animation. 'frame_word' takes the step's
   frame word in its low half (the original's D1). 'anim_record' animation record the final steps use (the original's
   A0). 'effect_object' effect object the final steps spawn and turn (the original's A4). */
void zangief::win_pose_final(uint16_t variant, uint32_t &frame_word, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles((scene_cue == 2u) ? 26 : 24);
	if (scene_cue == 2u)
	{
		cycles(((uint8_t)(player->speed_select_timer >> 8u) == 0u) ? 22 : 20);
		if ((uint8_t)(player->speed_select_timer >> 8u) == 0u)
		{
			const uint16_t step = (uint16_t)((variant & ~0xFFu) | my.final_win_step);
			uint32_t table_word = zangief_win_pose_final_table[step / 2u];
			cycles(40);
			switch (step)
			{
			case FINAL_SPAWN:
				win_pose_final_spawn(table_word, anim_record, effect_object);
				break;
			case FINAL_TURN:
				effect_object = win_pose_final_turn(anim_record);
				break;
			case FINAL_ANIMATE:
				{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, table_word, anim_record); }
				break;
			default:
				invalid_jump(zangief_win_pose_final_table_ADDRESS + (int16_t)table_word);
			}
			set_low_word(frame_word, table_word);
			return;
		}
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)(player->speed_select_timer >> 8u) - 1u & 0xFFu) << 8u);
		cycles(32);
	}
	else
		cycles(16);
}

/* The final win's effect: the next step, an effect object (type OBJ_PLAYER_EFFECT_25, variant 0xF, the
   player's own) 0x80 to the side of the screen's middle away from the player, facing it, at y 0xF0. 'placed_x' the
   effect's x in its low word (the original's D1). 'free_top' the free list's stack pointer obj8_alloc leaves (the
   original's A0). */
void zangief::win_pose_final_spawn(uint32_t &placed_x, uint32_t &free_top, ram_ref<struct object> p_object)
{
	uint16_t effect_x = (uint16_t)placed_x;
	ram_ptr<struct object> effect = p_object;

	my.final_win_step += 2u;
	bool none_free = false;
	cycles(34);
	obj8_alloc(free_top, effect.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 0xFu;
		player->owner = address_of(effect);
		effect->facing = FACING_LEFT;
		effect_x = 0x80u;
		const uint16_t screen_x_offset = (uint16_t)(player->pos_x - screen_x);
		cycles((screen_x_offset < 0x90u) ? 126 : 124);
		if (screen_x_offset >= 0x90u)
		{
			effect_x = (uint16_t)(0u - effect_x);
			effect->facing = FACING_RIGHT;
			cycles(20);
		}
		effect_x += player->pos_x;
		effect->pos_x = effect_x;
		effect->pos_y = 0xF0;
		cycles(44);
	}
	cycles(16);
	set_low_word(placed_x, effect_x);
	p_object = effect;
}

/* The final win's turn: once the effect (the player's owner, its byte 0x90) is ready, the next step, facing
   it, and the turn's animation installed. 'anim_record' the turn's animation record (the original's A0). Hands back
   the effect's address (the original's A4). */
uint32_t zangief::win_pose_final_turn(uint32_t &anim_record)
{
	const uint32_t effect_address = (int16_t)mem_read16((int16_t)player->owner + 0x26u);
	const uint8_t ready = mem_read8(effect_address + 0x90u);
	cycles((ready != 0u) ? 46 : 44);
	if (ready != 0u)
	{
		my.final_win_step += 2u;
		player->facing = mem_read8(effect_address + 0x12u) ^ 1u;
		anim_record = zangief_win_pose_final_turn_data_2_ADDRESS;
		cycles(66);
		anim::install_resolved(rom_pointer(anim_record), player);
		return effect_address;
	}
	cycles(16);
	return effect_address;
}

/* The computer's play of Zangief (cpu_ai): in a hit's freeze counts it down (at its end
   my.grab_connected set); else its normal by the action mode, or (cpu_move_mode) its special move by the
   action phase. 'frame_word' jump-table word, then what the mode and phase handlers leave (the original's D1). */
void zangief::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		const uint8_t freeze = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = freeze - 1u;
		cycles((freeze != 1u) ? 26 : 24);
		if (freeze == 1u)
		{
			p_player->zangief.grab_connected = 1u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, zangief_cpu_dispatch_table[(int16_t)mode / 2]);
		cycles(40);
		switch (mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(mode, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch(mode, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
			return;
		case ACTION_JUMP:
			cpu_jump(mode, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
			return;
		default:
			invalid_jump(zangief_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_cpu_dispatch_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case CPU_FINAL_ATOMIC_BUSTER:
		cpu_final_atomic_buster(special, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case CPU_BANISHING_FLAT:
		cpu_banishing_flat(special, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case CPU_QUICK_DOUBLE_LARIAT:
		zangief_cpu_quick_double_lariat(frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case CPU_DOUBLE_LARIAT:
		cpu_double_lariat(frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case CPU_SPINNING_PILE_DRIVER:
		cpu_spinning_pile_driver(special, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case CPU_FLYING_POWER_BOMB:
		cpu_flying_power_bomb(special, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal: the punch's or the kick's. 'frame_word' jump-table word, then what the phase
   handlers leave (the original's D1). */
void zangief::cpu_stand_normal(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_cpu_stand_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_stand_punch(phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_stand_kick(phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch: the light's, the medium's or the heavy's by the action_anim_sel. 'frame_word'
   jump-table word, then what the strength handlers leave (the original's D1). */
void zangief::cpu_stand_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, zangief_cpu_stand_punch_table[(int16_t)button / 2]);
	cycles(40);
	switch (button)
	{
	case STRENGTH_LIGHT:
		cpu_stand_punch_light(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_stand_punch_medium(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_stand_punch_heavy(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch, by its substate: its start, its animation. 'frame_word' jump-table word, then
   what the substate handlers leave (the original's D1). */
void zangief::cpu_stand_punch_light(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_normal_start(0u, 1u, 1u, 0x30u, 0u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A computer's normal's start (the original has it eleven times, with its constants): the next substate, its
   steps (the near one in the low byte of my.hold_timer, the far one in the high byte of my.attack_button),
   the chain allowed (the low byte of my.attack_button), the near range, its sound, its animation
   (cpu_normal_step_anim). 'frame_word' sound request word, then the action step animation's frame word (the
   original's D1). 'third' value threaded to the sound request (the original's D3). */
void zangief::cpu_normal_start(uint8_t near_step, uint8_t far_step, uint8_t chain, uint16_t near_range, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.hold_timer = (my.hold_timer & 0xFF00u) | near_step;
	my.attack_button = (my.attack_button & 0xFFu) | ((uint16_t)far_step << 8u);
	my.attack_button = (my.attack_button & 0xFF00u) | chain;
	my.near_range = near_range;
	cycles(102);
	sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	anim_loader = cpu_normal_step_anim(frame_word, loader_facing, anim_record);
}

/* The computer's standing medium punch, by its substate: its start, its animation; its leap (the throw's,
   from step 4); its slide (from step 6). 'frame_word' jump-table word, then what the substate handlers leave (the
   original's D1); the rest handed to the substate handlers. */
void zangief::cpu_stand_punch_medium(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_stand_punch_medium_start(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_LEAP_TAKE_OFF:
		zangief(p_player).cpu_leap_take_off(frame_word, anim_record);
		return;
	case CPU_LEAP_HIT:
		cpu_leap_hit(p_player, frame_word, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case CPU_LEAP_BOUNCE:
		zangief(p_player).cpu_leap_bounce(frame_word, anim_record);
		return;
	case CPU_LEAP_LAND:
		cpu_leap_land(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_SLIDE_START:
		anim_loader = zangief(p_player).cpu_slide_start(frame_word, loader_facing, anim_record);
		return;
	case CPU_SLIDE_TAKE_OFF:
		zangief(p_player).cpu_slide_take_off(frame_word, anim_record);
		return;
	case CPU_SLIDE_MOVE:
		zangief(p_player).cpu_slide_move(frame_word, anim_record);
		return;
	case CPU_SLIDE_LAND:
		zangief(p_player).cpu_slide_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_SLIDE_RECOVER:
		cpu_slide_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium punch's start: when it tries the throw (throw_try) and it connects, the
   leap at once (step 4, the side from facing_saved in my.banishing_flat_strength, group 0x40, its sound
   0x15A/0x84); else without the attack's set-up the punch (cpu_normal_start), with it the slide (step 6). 'sound_id'
   value for the throw attempt; takes the leap sound request (the original's D1). 'loader_facing' loader facing
   threaded to the throw, animation set and sound (the original's D2). 'anim_record' animation record threaded to the
   throw and animation set (the original's A0). 'anim_loader' animation loader threaded to the throw and animation
   set (the original's A4). */
void zangief::cpu_stand_punch_medium_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 24);
	if (player->throw_try != 0u)
	{
		uint32_t throw_box = 0u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_LEAP_TAKE_OFF;
			my.banishing_flat_strength = player->facing_saved;
			uint32_t anim_index = 4u;
			player->action_step = STEP_LEAP;
			uint32_t anim_group = 0x40u;
			bool negative = false;
			cycles(78);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			sound_id = 0x15A0084u;
			cycles(22);
			sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles((player->ai_attack_setup == 0u) ? 22 : 20);
	if (player->ai_attack_setup == 0u)
	{
		cpu_normal_start(2u, 2u, 0u, 0u, 1u, sound_id, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	player->substate = CPU_SLIDE_START;
	player->action_step = STEP_SLIDE;
	cycles(48);
}

/* A computer's hold's start (the punch throws', the heavy kick's: by my.near_action_step and
   my.far_action_step): the next substate, the opponent's mashing armed and timed, the hold's time. 'frame_word' low
   word: the damage class (the original's D1). Hands back what the mash timer leaves
   in A4. */
uint32_t zangief::cpu_hold_start(uint32_t &frame_word)
{
	player->substate += 2u;
	const int16_t hold = (int16_t)(((uint32_t)my.near_action_step << 8u) | my.far_action_step);
	uint8_t mash_count = zangief_mash_setup_from_table_mash_counter[hold];
	cycles(60);
	mash_arm_opponent(mash_count);
	mash_count = zangief_mash_setup_from_table_far_action_step_mash_counter[hold];
	uint32_t damage_class = zangief_cpu_hold_start_data[hold];
	uint32_t anim_loader = 0;
	cycles(70);
	anim_loader = mash_timer(mash_count, damage_class);
	my.hold_timer = zangief_mash_setup_from_table_hold_timer[(int16_t)((((uint32_t)my.near_action_step << 8u) | my.far_action_step) * 2u) / 2];
	cycles(54);
	set_low_word(frame_word, damage_class);
	return anim_loader;
}

/* A computer's hold's mashing (hold_mash's copy, its entries by the hold: my.near_action_step and
   my.far_action_step; the second hold's effect, the first's no sound). 'frame_word' working word: facing, sound
   request, frame advance (the original's D1). 'loader_facing' loader facing; takes the hold's knockdown data byte
   (the original's D2). 'third' third value; takes the hold's hit data (the original's D3). 'throw_reach' reach
   value; takes the hold's x offset (the original's D4). 'anim_loader' animation loader threaded to the mash and hit
   routines (the original's A4). */
void zangief::cpu_hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t timer = my.hold_timer;
	my.hold_timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		set_low_byte(frame_word, player->facing);
		cycles(30);
		hit_apply_reaction((uint8_t)frame_word);
	}
	else
	{
		bool zero = false;
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, third, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			set_low_byte(frame_word, player->facing);
			cycles(30);
			hit_apply_reaction((uint8_t)frame_word);
		}
		else
		{
			cycles(18);
			mash_tick_self(frame_word, loader_facing, third, anim_record, anim_loader, zero);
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
				return;
			}
			player->anim_frame &= 0xFF00u;
			const uint16_t hold = (((uint32_t)my.near_action_step << 8u) | my.far_action_step);
			set_low_byte(loader_facing, zangief_cpu_hold_mash_data[(int16_t)hold]);
			third = zangief_cpu_hold_mash_data_2[(int16_t)hold];
			set_low_byte(throw_reach, zangief_cpu_hold_mash_data_3[(int16_t)hold]);
			set_low_word(throw_reach, (uint16_t)(int8_t)throw_reach);
			const uint16_t offset_y = (uint16_t)(int8_t)zangief_cpu_hold_mash_data_4[(int16_t)hold];
			const uint32_t sounds = PROGRAM32(zangief_cpu_hold_mash_data_5_ADDRESS + (int16_t)((uint32_t)hold << 2));
			cycles((player->facing == FACING_LEFT) ? 142 : 140);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(throw_reach, 0u - throw_reach);
				cycles(4);
			}
			const uint16_t hold_2 = (((uint32_t)my.near_action_step << 8u) | my.far_action_step);
			cycles((hold_2 != 1u) ? 26 : 24);
			if (hold_2 == 1u)
			{
				cycles(20);
				spawn_throw_mash_effect((uint16_t)address_of(player), anim_record, anim_loader);
			}
			cycles(18);
			frame_word = hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, anim_record, third, anim_loader, zero);
			cycles((!zero) ? 10 : 12);
			if (zero)
			{
				const uint16_t hold_3 = (((uint32_t)my.near_action_step << 8u) | my.far_action_step);
				cycles((hold_3 == 0u) ? 22 : 20);
				if (hold_3 == 0u)
				{
					cycles(10);
					anim::advance(player, frame_word, anim_record);
					return;
				}
				frame_word = 0x15A0084u;
				const uint16_t hold_4 = (((uint32_t)my.near_action_step << 8u) | my.far_action_step);
				cycles((hold_4 == 1u) ? 38 : 36);
				if (hold_4 != 1u)
				{
					frame_word = 0x1570081u;
					cycles(12);
				}
				cycles(18);
				sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
				cycles(10);
				anim::advance(player, frame_word, anim_record);
				return;
			}
		}
	}
	player->substate += 2u;
	my.hold_timer = 0x10u;
	cycles(48);
}

/* A computer's hold's recovery: at the end of its time, the computer picks its next action. 'frame_word' frame word
   threaded to the neutral pick (the original's D1). 'loader_facing' loader facing threaded to the neutral pick (the
   original's D2). */
void zangief::cpu_hold_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t timer = p_player->zangief.hold_timer;
	p_player->zangief.hold_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	zangief_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's leap's take-off (punch_leap_take_off's copy, the side from my.banishing_flat_strength), on
   its animation's marked frame. 'frame_word' the frame word anim::advance hands back (the original's D1).
   'anim_record' the animation's record (the original's A0). */
void zangief::cpu_leap_take_off(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		my.leap_frame_reached = 0u;
		player->vel_x = 0x200;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		cycles((my.banishing_flat_strength != 0u) ? 118 : 116);
		if (my.banishing_flat_strength == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(16);
}

/* The computer's leap in the air (punch_leap_hit's copy, the opponent's freeze through p_opponent and the
   animation's record in A0). 'frame_word' frame word for the advance and floor clamp; takes the attacker facing (the
   original's D1). 'hit_class' takes the hit class in its low byte (the original's D2). 'effect_variant' takes the
   hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x offset, mirrored by facing (the
   original's D4). 'effect_object' object the hit and effect spawn leave (the original's A4). */
void zangief::cpu_leap_hit(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	cycles((player->zangief.leap_frame_reached != 0u) ? 22 : 20);
	if (player->zangief.leap_frame_reached == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, p_opponent.address);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			player->zangief.leap_frame_reached = 1u;
			cycles(16);
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t clamped = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, clamped, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->hitfreeze_counter = 0xCu;
			p_opponent = pointer_to((int16_t)player->opponent);
			p_opponent->hitfreeze_counter = 0xCu;
			cycles((player->zangief.leap_frame_reached != 0u) ? 82 : 80);
			if (player->zangief.leap_frame_reached == 0u)
			{
				uint32_t ignored = 0;
				player->anim_frames_left = 1u;
				cycles(34);
				anim::advance(player, ignored, p_opponent.address);
			}
			player->facing_latch = player->facing;
			frame_word = player->facing;
			set_low_byte(hit_class, 0xBu);
			set_low_byte(effect_variant, 2u);
			set_low_word(offset_x, 0xFFF0u);
			cycles((player->facing == FACING_LEFT) ? 94 : 92);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(26);
			player_methods(player).hit_apply_damage(2u, 0u, 0x1180050u, frame_word, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
			cycles(12);
			camera_shake_spawn_8_frames(p_opponent.address, effect_object);
			return;
		}
	}
	cycles(16);
}

/* The computer's leap's bounce (punch_leap_bounce's copy, the animation's record in A0). 'frame_word' the frame word
   anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's A0). */
void zangief::cpu_leap_bounce(uint32_t &frame_word, uint32_t &anim_record)
{
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_word, anim_record);
	player->vel_x = 0x280;
	player->vel_y = 0x280;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(16);
}

/* The computer's landing from a leap: falling onto the floor, back to neutral (cpu_neutral_jump_clear). The
   original has it twice (cpu_spinning_pile_driver_land's), with the branch the other way round. */
void zangief::cpu_leap_land(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
		cycles(16);
	else
	{
		uint32_t clamped = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, clamped, ground_gap, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
			loader_facing = cpu_neutral_jump_clear(ground_gap, push_scratch, overlap_flag, anim_record, anim_loader, player);
		else
			cycles(16);
	}
	p_player = player;
}

/* The computer's slide's start: the next substate, its animation (group 0x40, at the step), its take-off at
   once. 'frame_word' takes the animation group in its low word (the original's D1). 'anim_record' animation record
   the animation set and take-off use (the original's A0). */
uint32_t zangief::cpu_slide_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cpu_slide_take_off(anim_group, anim_record);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The computer's slide's take-off (punch_slide_take_off's copy, with the shared leap velocity), on its
   animation's marked frame. 'anim_record' the animation's record (the original's A0). */
void zangief::cpu_slide_take_off(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
		cpu_leap_velocity_set(frame_slot, anim_record);
	else
	{
		player->substate += 2u;
		player->anim_frame &= 0xFF00u;
		player->air_state = 1u;
		cycles((player->action_step & 1u) != 0u ? 74 : 72);
		if ((player->action_step & 1u) != 0u)
			cpu_leap_velocity_set(frame_slot, anim_record);
		else
		{
			player->vel_x = 0xA00;
			player->vel_y = 0x480;
			player->accel_x = 0x10;
			player->accel_y = 0x60;
			cycles(74);
			cycles((player->facing != FACING_LEFT) ? 22 : 20);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			cycles(10);
			anim::advance(player, frame_slot, anim_record);
		}
	}
}

/* The computer's slide in the air (punch_slide_move's copy, with the shared drift). 'frame_word' the frame word
   anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's A0). */
void zangief::cpu_slide_move(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		cycles((player->action_step & 1u) != 0u ? 42 : 40);
		if ((player->action_step & 1u) == 0u)
		{
			player->vel_x = 0x200;
			player->accel_x = 8;
			cycles(42);
			cpu_velocity_face_advance(frame_word, anim_record);
			return;
		}
	}
	cpu_slide_velocity_set(frame_word, anim_record);
}

/* The computer's slide's landing (punch_slide_land's copy, with the shared drift): on the floor, the next
   substate, on the ground, the landing's sound and the animation's next frame; still in the air, its drift.
   'frame_word' frame word for the floor clamp, sound and advance (the original's D1). 'anim_record' animation
   record the slide and advance use (the original's A0). */
void zangief::cpu_slide_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	bool zero = false;
	uint32_t ignored = 0, scratch = 0;
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cpu_slide_velocity_set(frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's slide's recovery (punch_slide_recover's but for the computer's neutral pick): at the
   animation's end the computer picks its next action; before it the leap velocity again. 'loader_facing' loader
   facing threaded to the neutral pick (the original's D2). */
void zangief::cpu_slide_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame >= 0)
		player_methods(p_player).cpu_leap_velocity_set(frame_slot, anim_record);
	else
	{
		cycles(10);
		zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The computer's standing heavy punch, by its substate: its start, its animation; its hold (step 5, from
   cpu_hold_start on); its slide (step 7). 'frame_word' jump-table word, then what the substate handlers
   leave (the original's D1). 'loader_facing' loader facing threaded to the substate handlers (the original's D2).
   'anim_record' animation record threaded to the substate handlers (the original's A0). 'anim_loader' animation
   loader threaded to the substate handlers (the original's A4). */
void zangief::cpu_stand_punch_heavy(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_stand_punch_heavy_start(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = zangief(p_player).cpu_hold_start(frame_word);
		return;
	case CPU_HOLD_MASH:
		zangief(p_player).cpu_hold_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_HOLD_RECOVER:
		cpu_hold_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HEAVY_SLIDE_START:
		anim_loader = zangief(p_player).cpu_slide_start(frame_word, loader_facing, anim_record);
		return;
	case CPU_HEAVY_SLIDE_TAKE_OFF:
		zangief(p_player).cpu_slide_take_off(frame_word, anim_record);
		return;
	case CPU_HEAVY_SLIDE_MOVE:
		zangief(p_player).cpu_slide_move(frame_word, anim_record);
		return;
	case CPU_HEAVY_SLIDE_LAND:
		zangief(p_player).cpu_slide_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_HEAVY_SLIDE_RECOVER:
		cpu_slide_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A computer's normal's hold when its throw connected: its substate (CPU_HOLD_START), the hold (near step 0,
   far step far_step), its animation (anim_group, the step). 'frame_word' takes the hold animation group in its low
   word (the original's D1). */
uint32_t zangief::cpu_hold_set(uint8_t far_step, uint8_t step, uint16_t anim_group, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate = CPU_HOLD_START;
	my.near_action_step = 0u;
	my.far_action_step = far_step;
	uint32_t anim_index = step;
	player->action_step = step;
	set_low_word(frame_word, anim_group);
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	return anim_loader;
}

/* The computer's standing heavy punch's start: when it tries the throw (box 3) and it connects, the first
   hold (step 5, group 0x40); else without the attack's set-up the punch, with it the slide (step 7). 'loader_facing'
   loader facing threaded to the throw and setup (the original's D2). 'anim_record' animation record threaded to the
   throw and setup (the original's A0). 'anim_loader' animation loader threaded to the throw and setup (the
   original's A4). */
void zangief::cpu_stand_punch_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 24);
	if (player->throw_try != 0u)
	{
		uint32_t throw_box = 3u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			anim_loader = cpu_hold_set(0u, 5u, 0x40u, sound_id, loader_facing, anim_record);
			return;
		}
	}
	cycles((player->ai_attack_setup == 0u) ? 22 : 20);
	if (player->ai_attack_setup == 0u)
	{
		cpu_normal_start(3u, 3u, 0u, 0u, 2u, sound_id, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	player->substate = CPU_HEAVY_SLIDE_START;
	player->action_step = 7u;
	cycles(48);
}

/* The computer's standing kick: the light's, the medium's or the heavy's by the action_anim_sel. 'frame_word'
   jump-table word, then what the strength handlers leave (the original's D1). */
void zangief::cpu_stand_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, zangief_cpu_stand_kick_table[(int16_t)button / 2]);
	cycles(40);
	switch (button)
	{
	case STRENGTH_LIGHT:
		cpu_stand_kick_light(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_stand_kick_medium(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_stand_kick_heavy(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light kick, by its substate: its start, its animation. 'frame_word' jump-table word, then
   what the substate handlers leave (the original's D1). */
void zangief::cpu_stand_kick_light(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_normal_start(0u, 1u, 0u, 0x20u, 0u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium kick, by its substate: its start, its animation; its kick throw (from step
   9: kick_throw's steps but the slam's). 'frame_word' jump-table word, then what the substate handlers leave (the
   original's D1). 'anim_record' animation record threaded to the substate handlers (the original's A0). */
void zangief::cpu_stand_kick_medium(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_stand_kick_medium_start(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_KICK_THROW_LEAP:
		zangief(p_player).cpu_kick_throw_leap(frame_word, anim_record);
		return;
	case CPU_KICK_THROW_LAND:
		zangief(p_player).cpu_kick_throw_land(frame_word, anim_record);
		return;
	case CPU_KICK_THROW_SLAM:
		frame_word = cpu_kick_throw_slam(p_player, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case CPU_KICK_THROW_WAIT:
		zangief(p_player).cpu_kick_throw_wait(frame_word, anim_record);
		return;
	case CPU_KICK_THROW_END:
		cpu_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium kick's start: without the throw's try, or when the throw (box 4) misses, the
   kick (cpu_normal_start); when it connects the kick throw (step 9, group 0x42, its sound 0x158/0x82). 'sound_id'
   value for the throw attempt; takes the throw sound request (the original's D1). 'loader_facing' loader facing
   threaded to the throw, animation set and sound (the original's D2). 'anim_record' animation record threaded to the
   throw and animation set (the original's A0). 'anim_loader' animation loader threaded to the throw and animation
   set (the original's A4). */
void zangief::cpu_stand_kick_medium_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_box = 4u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_KICK_THROW_LEAP;
			uint32_t anim_index = 9u;
			player->action_step = 9u;
			uint32_t anim_group = 0x42u;
			bool negative = false;
			cycles(62);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			sound_id = 0x1580082u;
			cycles(22);
			sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
			return;
		}
	}
	cpu_normal_start(2u, 3u, 0u, 0x38u, 1u, sound_id, loader_facing, third, anim_record, anim_loader);
}

/* The computer's kick throw's leap (kick_throw_leap's copy, the animation's record in A0), on its
   animation's marked frame. 'frame_word' the frame word anim::advance hands back (the original's D1). 'anim_record'
   the animation's record (the original's A0). */
void zangief::cpu_kick_throw_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->vel_x = 0xA0;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x += 0xCu;
		player->pos_y += 0x27u;
		cycles((player->facing == FACING_LEFT) ? 142 : 140);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->pos_x -= 0x18u;
			cycles(36);
		}
	}
	cycles(16);
}

/* The computer's kick throw in the air (kick_throw_land's copy, the animation's record in A0): falling onto
   the floor, the next substate and the animation's next frame; else the animation on its frame's end. 'frame_word'
   the frame word anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's
   A0). */
void zangief::cpu_kick_throw_land(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The computer's kick throw's slam (kick_throw_slam's copy, the opponent's freeze through p_opponent).
   'attacker_facing' takes the slam's attacker facing (the original's D1). 'hit_class' takes the hit class in its low
   byte (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3).
   'offset_x' takes the hit x offset, mirrored by facing (the original's D4). 'anim_record' animation record, used
   here through its alias (the original's A0). 'effect_object' object the hit and effect spawn leave (the original's
   A4). */
uint32_t zangief::cpu_kick_throw_slam(ram_ptr<struct player> player, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t attacker_facing = player->facing ^ 1u;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0x77u);
	cycles((player->facing == FACING_LEFT) ? 162 : 160);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage(0u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x1400u;
	cycles(28);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	return attacker_facing;
}

/* The computer's kick throw's wait (kick_throw_wait's copy, the animation's record in A0). 'frame_word' the frame
   word anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's A0). */
void zangief::cpu_kick_throw_wait(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((wait - 1u) & 0xFFu) << 8u);
	cycles((wait != 1u) ? 26 : 24);
	if (wait != 1u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's recovery from the kick throw and its specials: the animation to its end, then its pick of the
   next action. The original has it three times. 'loader_facing' cleared to 0 before the neutral pick (the
   original's D2). */
void zangief::cpu_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's standing heavy kick, by its substate: its start, its animation; its hold (from step 6).
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). */
void zangief::cpu_stand_kick_heavy(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_stand_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_stand_kick_heavy_start(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = zangief(p_player).cpu_hold_start(frame_word);
		return;
	case CPU_HOLD_MASH:
		zangief(p_player).cpu_hold_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_HOLD_RECOVER:
		cpu_hold_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_stand_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy kick's start: without the throw's try, or when the throw (box 1) misses, the
   kick (cpu_normal_start); when it connects the second hold (step 6, group 0x42). 'loader_facing' loader facing
   threaded to the throw and setup (the original's D2). 'anim_record' animation record threaded to the throw and
   setup (the original's A0). 'anim_loader' animation loader threaded to the throw and setup (the original's A4). */
void zangief::cpu_stand_kick_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_box = 1u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			anim_loader = cpu_hold_set(1u, 6u, 0x42u, sound_id, loader_facing, anim_record);
			return;
		}
	}
	cpu_normal_start(5u, 4u, 0u, 0x26u, 2u, sound_id, loader_facing, third, anim_record, anim_loader);
}

/* The computer's crouching normal: the punch's or the kick's. 'frame_word' jump-table word, then what the phase
   handlers leave (the original's D1). */
void zangief::cpu_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_cpu_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_crouch_punch(phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_crouch_kick(phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching punch: the light's, the medium's or the heavy's by the action_anim_sel. 'frame_word'
   jump-table word, then what the strength handlers leave (the original's D1). */
void zangief::cpu_crouch_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, zangief_cpu_crouch_punch_table[(int16_t)button / 2]);
	cycles(40);
	switch (button)
	{
	case STRENGTH_LIGHT:
		cpu_crouch_punch_light(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_crouch_punch_medium(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_crouch_punch_heavy(button, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching light punch, by its substate: its start, its animation. 'frame_word' jump-table word,
   then what the substate handlers leave (the original's D1). */
void zangief::cpu_crouch_punch_light(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_crouch_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_normal_start(0u, 0u, 1u, 0u, 0u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching medium punch, by its substate: its start, its animation; its hold (from step 3).
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). */
void zangief::cpu_crouch_punch_medium(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_crouch_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_crouch_punch_start(1u, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = zangief(p_player).cpu_hold_start(frame_word);
		return;
	case CPU_HOLD_MASH:
		zangief(p_player).cpu_hold_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_HOLD_RECOVER:
		cpu_hold_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching medium or heavy punch's start (strength 1 or 2; the original has it twice):
   without the throw's try, or when the throw (box 8) misses, the punch (cpu_normal_start: the strength's step,
   sound and button); when it connects the third hold (step 3, group 0x44). 'loader_facing' loader facing threaded to
   the throw and setup (the original's D2). 'anim_record' animation record threaded to the throw and setup (the
   original's A0). 'anim_loader' animation loader threaded to the throw and setup (the original's A4). */
void zangief::cpu_crouch_punch_start(uint8_t strength, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_box = 8u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			anim_loader = cpu_hold_set(2u, 3u, 0x44u, sound_id, loader_facing, anim_record);
			return;
		}
	}
	cpu_normal_start(strength, strength, 0u, 0u, strength, sound_id, loader_facing, third, anim_record, anim_loader);
}

/* The computer's crouching heavy punch, by its substate: its start, its animation; its hold (from step 3).
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). */
void zangief::cpu_crouch_punch_heavy(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_crouch_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_crouch_punch_start(2u, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_HOLD_START:
		anim_loader = zangief(p_player).cpu_hold_start(frame_word);
		return;
	case CPU_HOLD_MASH:
		zangief(p_player).cpu_hold_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_HOLD_RECOVER:
		cpu_hold_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching kick, by its substate: its start, its animation. 'frame_word' jump-table word, then what
   the substate handlers leave (the original's D1). */
void zangief::cpu_crouch_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_crouch_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		zangief(p_player).cpu_crouch_kick_start(substate, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching kick's start: the next substate, the steps by the strength (action_anim_sel / 2,
   near and far), the chain allowed for the light one only, its sound by the strength, its animation. 'button_high'
   word whose high byte goes with the button selection (the original's D0). 'frame_word' sound request word, then the
   action step animation's frame word (the original's D1). 'third' value threaded to the sound request (the
   original's D3). */
void zangief::cpu_crouch_kick_start(uint16_t button_high, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint16_t strength = (uint16_t)((uint16_t)((button_high & ~0xFFu) | player->action_anim_sel) >> 1);
	my.hold_timer = (my.hold_timer & 0xFF00u) | (strength & 0xFFu);
	my.attack_button = (my.attack_button & 0xFFu) | ((strength & 0xFFu) << 8u);
	my.attack_button = (my.attack_button & 0xFF00u) | 0x1u;
	cycles((uint8_t)strength == 0u ? 90 : 88);
	if ((uint8_t)strength != 0u)
	{
		my.attack_button &= 0xFF00u;
		cycles(16);
	}
	my.near_range = 0u;
	strength = (uint16_t)((uint16_t)((strength & ~0xFFu) | player->action_anim_sel) >> 1);
	cycles(54);
	sound_req_variant((uint8_t)strength, player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	anim_loader = cpu_normal_step_anim(frame_word, loader_facing, anim_record);
}

/* A computer's normal's animation: at its end the computer picks its next action; with the chain allowed
   (the low byte of my.attack_button), on a frame past the first and the projectile gate passed, the stand
   checks: failing, the neutral pose's handler; passing, the normal again (its sound, its animation). 'anim_record'
   animation record the advance, checks and neutral pick use (the original's A0). */
void zangief::cpu_normal_animate(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(((uint8_t)p_player->zangief.attack_button == 0u) ? 22 : 20);
	if ((uint8_t)p_player->zangief.attack_button == 0u)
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
	cycles(20);
	player_methods(p_player).cpu_stand_checks(ignored, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint16_t strength = (uint16_t)(p_player->action_anim_sel >> 1);
	cycles(38);
	sound_req_variant((uint8_t)strength, p_player, frame_slot, loader_facing, push_scratch, anim_loader);
	cycles(10);
	anim_loader = zangief(p_player).cpu_normal_step_anim(frame_slot, loader_facing, anim_record);
}

/* A computer's normal's step (the near one, or the far one from my.near_range on) and its animation (the
   group of the action's mode and phase). 'frame_word' takes the animation group in its low word (the original's D1). */
uint32_t zangief::cpu_normal_step_anim(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->action_step = (uint8_t)my.hold_timer;
	const uint16_t x_gap = player->x_gap;
	const uint16_t near_range = my.near_range;
	cycles((x_gap < near_range) ? 54 : 52);
	if (near_range <= x_gap)
	{
		player->action_step = (uint8_t)(my.attack_button >> 8u);
		cycles(20);
	}
	cycles(10);
	const uint16_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	uint32_t anim_group = player_action_step_anim_data[(uint8_t)(mode_x2 + player->action_phase) / 2u];
	uint32_t anim_index = player->action_step;
	cycles(68);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The computer's jumping normal: the punch's or the kick's (both of them its air throws). 'frame_word' jump-table
   word, then what the phase handlers leave (the original's D1). */
void zangief::cpu_jump(uint16_t mode, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, zangief_cpu_jump_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_punch_air_throw(phase, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick_air_throw(phase, frame_word, sound_pan, third, damage, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's punch's air throw, by its substate. 'frame_word' jump-table word, then what the substate handlers
   leave (the original's D1). 'sound_pan' loader facing and sound pan threaded to the substate handlers (the
   original's D2). 'third' value threaded to the substate handlers (the original's D3). 'damage' damage value
   threaded to the fall and recover steps (the original's D4). 'anim_loader' animation loader threaded to the
   substate handlers (the original's A4). */
void zangief::cpu_punch_air_throw(uint16_t phase, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, zangief_cpu_punch_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		anim_loader = zangief(p_player).cpu_punch_air_throw_start(frame_word, sound_pan, anim_record);
		return;
	case AIR_THROW_FALL:
		zangief(p_player).cpu_air_throw_fall(8u, 0xEu, frame_word, sound_pan, third, damage, anim_record, anim_loader);
		return;
	case AIR_THROW_LAND:
		zangief(p_player).cpu_air_throw_land(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case AIR_THROW_RECOVER:
		sound_pan = cpu_punch_air_throw_recover(frame_word, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_punch_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's punch's air throw's start: the next substate, the special flag, frozen 0xC frames, facing
   as saved, its animation (group 0x48 in D1's low byte, 9). 'frame_word' takes the animation group in its low byte
   (the original's D1). */
uint32_t zangief::cpu_punch_air_throw_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->hitfreeze_counter = 0xCu;
	player->facing = player->facing_saved;
	uint32_t anim_index = 9u;
	set_low_byte(frame_word, 0x48u);
	cycles(90);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	return anim_loader;
}

/* The computer's air throw falling (the punch's: class 8, sub-byte 0xE in the air; the kick's: class 6,
   sub-byte 0xC; the original has it twice): on the animation's marked frame the throw's hit and the next
   substate. Landed before it, on the ground (the defense flag off, the landing's sound) and on the marked
   frame the hit on the ground (the punch's class 4 with the camera's shake, the kick's the same) to the
   recovery. 'frame_word' frame word for the floor clamp and advance; takes the turned facing (the original's D1).
   'hit_class' sound pan for the landing sound; takes the hit class byte (the original's D2). 'anim_record' animation
   record pointer, also handed to the hit (the original's A0). 'kept_pointer' pointer word the sound request and hit
   keep (the original's A4). */
void zangief::cpu_air_throw_fall(uint8_t reaction, uint8_t hit_byte, uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &kept_pointer)
{
	uint32_t facing_latch = frame_word;
	const bool punch = reaction == 8u;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool in_air = (int16_t)player->vel_y >= 0;
	if (!in_air)
	{
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, ignored, facing_latch, zero);
		cycles(zero ? 10 : 8);
		in_air = zero;
	}
	if (!in_air)
	{
		cycles((player->air_state == 0u) ? 22 : 20);
		if (player->air_state != 0u)
		{
			player->air_state = 0u;
			player->ai_defense_flag = 0u;
			cycles(50);
			sound_req_pair(player, facing_latch, hit_class, third, kept_pointer);
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = facing_latch;
		anim::advance(player, frame_word, anim_record);
		return;
	}
	if (in_air)
		player->substate += 2u;
	else
		player->substate = AIR_THROW_RECOVER;
	if (punch)
	{
		/* (the punch's: the latch before the facing's back, the hit on the ground class 4 with the shake) */
		facing_latch = (facing_latch & ~0xFFu) | player->facing;
		player->facing_latch = facing_latch;
		facing_latch = facing_latch ^ 1u;
		if (in_air)
		{
			set_low_byte(hit_class, hit_byte);
			cycles(70);
			frame_word = facing_latch;
			hit_apply(reaction, frame_word, hit_class, damage, anim_record, kept_pointer);
			return;
		}
		set_low_byte(hit_class, 0xCu);
		cycles(78);
		hit_apply(4u, facing_latch, hit_class, damage, anim_record, kept_pointer);
		cycles(12);
		camera_shake_spawn_8_frames(anim_record, kept_pointer);
		frame_word = facing_latch;
		return;
	}
	facing_latch = ((facing_latch & ~0xFFu) | player->facing) ^ 1u;
	set_low_byte(hit_class, hit_byte);
	player->facing_latch = facing_latch;
	cycles(70);
	frame_word = facing_latch;
	hit_apply(reaction, frame_word, hit_class, damage, anim_record, kept_pointer);
}

/* The computer's air throw's landing (landing_clamp_pair_sound_b's copy, the animation's record in A0; the
   original has it twice). 'frame_slot' ground gap, then the sound word, then the frame slot handed back (the
   original's D1). */
void zangief::cpu_air_throw_land(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, ignored, frame_slot, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(34);
			sound_req_pair(player, frame_slot, sound_pan, third, kept_pointer);
		}
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The computer's punch's air throw's recovery: the defense and special flags off, turned round, the attack
   off, back to neutral standing. 'facing_word' word whose low byte becomes the flipped facing, handed on (the
   original's D1). */
uint32_t zangief::cpu_punch_air_throw_recover(uint32_t &facing_word, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t push_amount = 0;
	ram_ptr<struct player> player = p_player;

	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	const uint32_t facing = ((facing_word & ~0xFFu) | player->facing) ^ 1u;
	player->facing = facing;
	player->facing_latch = facing;
	cycles(86);
	player->ai_attack_active = 0u;
	player->ai_projectile_request = 0u;
	cycles(44);
	facing_word = facing;
	p_player = player;
	cpu_neutral_stand(facing_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	return push_amount;
}

/* The computer's kick's air throw, by its substate. 'jump_offset' step's jump-table offset handed on (the original's
   D1). */
void zangief::cpu_kick_air_throw(uint16_t phase, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(jump_offset, zangief_cpu_kick_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		kept_pointer = zangief(p_player).cpu_kick_air_throw_start(jump_offset, sound_pan, third, anim_record);
		return;
	case AIR_THROW_FALL:
		zangief(p_player).cpu_air_throw_fall(6u, 0xCu, jump_offset, sound_pan, third, damage, anim_record, kept_pointer);
		return;
	case AIR_THROW_LAND:
		zangief(p_player).cpu_air_throw_land(jump_offset, sound_pan, third, anim_record, kept_pointer);
		return;
	case AIR_THROW_RECOVER:
		sound_pan = cpu_kick_air_throw_recover(jump_offset, third, damage, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_kick_air_throw_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's kick's air throw's start: the next substate, the special flag, frozen 0xC frames, facing as
   saved, its animation (group 0x48 in D1's low byte, 0xA), its sound (0x157/0x81). 'sound_id' animation group byte,
   then the sound word handed back (the original's D1). 'sound_pan' sound pan word handed to the animation and sound
   request (the original's D2). 'anim_loader' animation loader pointer the sound request keeps (the original's A4). */
uint32_t zangief::cpu_kick_air_throw_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->hitfreeze_counter = 0xCu;
	player->facing = player->facing_saved;
	uint32_t anim_index = 0xAu;
	set_low_byte(sound_id, 0x48u);
	cycles(98);
	set_animation(player, anim_index, sound_id, sound_pan, anim_record, anim_loader, negative);
	cycles(22);
	sound_id = 0x1570081u;
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	return anim_loader;
}

/* The computer's kick's air throw's recovery: the defense and special flags off, the attack off, back to
   neutral standing. */
uint32_t zangief::cpu_kick_air_throw_recover(uint32_t &push_flags, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t push_amount = 0;
	ram_ptr<struct player> player = p_player;

	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(42);
	player->ai_attack_active = 0u;
	player->ai_projectile_request = 0u;
	cycles(44);
	p_player = player;
	cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	return push_amount;
}

/* The computer's Final Atomic Buster, by its substate: from the grab on the player's steps (FAB_...), but its
   start (with the throw's try) and its landing. 'jump_offset' step's jump-table offset handed on (the original's
   D1). 'sound_pan' sound pan word handed to the step (the original's D2). 'third' sound request's third word (the
   original's D3). 'throw_reach' throw's reach word (the original's D4). 'anim_record' animation record pointer (the
   original's A0). 'anim_loader' animation loader pointer (the original's A4). */
void zangief::cpu_final_atomic_buster(uint16_t special, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(jump_offset, zangief_cpu_final_atomic_buster_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FAB_START:
		jump_offset = cpu_final_atomic_buster_start(sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FAB_GRAB:
		final_atomic_buster_grab(p_player, jump_offset, sound_pan, third, throw_reach, anim_loader, anim_record);
		return;
	case FAB_SQUEEZE:
		zangief(p_player).final_atomic_buster_squeeze(2u, jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader);
		return;
	case FAB_HOLD:
		zangief(p_player).final_atomic_buster_hold(jump_offset, anim_record);
		return;
	case FAB_SQUEEZE_AGAIN:
		zangief(p_player).final_atomic_buster_squeeze(6u, jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader);
		return;
	case FAB_HOLD_TURN:
		zangief(p_player).final_atomic_buster_hold_turn(jump_offset, anim_record);
		return;
	case FAB_TAKE_OFF:
		zangief(p_player).final_atomic_buster_take_off(jump_offset, sound_pan, third, anim_record, anim_loader);
		return;
	case FAB_RISE:
		zangief(p_player).throw_leap_rise(jump_offset, sound_pan, third, anim_loader, anim_record);
		return;
	case FAB_FALL:
		zangief(p_player).final_atomic_buster_fall(jump_offset, sound_pan, third, anim_record, anim_loader);
		return;
	case FAB_SLAM:
		jump_offset = final_atomic_buster_slam(p_player, sound_pan, third, throw_reach, anim_loader, anim_record);
		return;
	case FAB_LAND:
		cpu_final_atomic_buster_land_recover(jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_final_atomic_buster_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Final Atomic Buster's start: the throw (box 0xF); missed, the computer picks its next
   action; connected, the next substate, the action lock, immune to throws, the super's effect, its
   animation (group 0x4C, 3) and the grab at once. Returns the animation group word, also the sound word
   (the original's D1). 'sound_pan' sound pan word handed to the throw attempt and sound (the original's D2).
   'anim_record' animation record pointer (the original's A0). 'anim_loader' animation loader pointer (the original's
   A4). */
uint32_t zangief::cpu_final_atomic_buster_start(uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;

	cycles(22);
	uint32_t anim_group = player_methods(player).throw_attempt(0xFu, sound_pan, third, throw_reach, anim_record, anim_loader, zero);
	cycles(zero ? 10 : 12);
	if (zero)
		zangief_cpu_neutral_pick(anim_group, sound_pan, third, throw_reach, anim_record, anim_loader, player);
	else
	{
		player->substate += 2u;
		player->action_lock = 1u;
		player->throw_immune = 1u;
		cycles(68);
		super_effect_start(player, anim_group, sound_pan, third, anim_loader);
		set_low_word(anim_group, 0x4Cu);
		uint32_t anim_index = 3u;
		bool negative = false;
		cycles(34);
		set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
		final_atomic_buster_grab(player, anim_group, sound_pan, third, throw_reach, anim_loader, anim_record);
	}
	p_player = player;
	return anim_group;
}

/* The computer's Final Atomic Buster's landing: the animation; falling onto the floor, back to neutral
   (cpu_neutral_jump_clear). 'frame_slot' frame slot word handed to the advance and floor clamp (the original's D1). */
void zangief::cpu_final_atomic_buster_land_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_slot, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(10);
			p_player = player;
			loader_facing = cpu_neutral_jump_clear(frame_slot, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* The computer's Banishing Flat, by its substate: its start, its animation. 'jump_offset' step's jump-table offset
   handed on (the original's D1). */
void zangief::cpu_banishing_flat(uint16_t special, uint32_t &jump_offset, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(jump_offset, zangief_cpu_banishing_flat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case BF_START:
		anim_loader = zangief(p_player).cpu_banishing_flat_start(jump_offset, loader_facing, anim_record);
		return;
	case BF_RECOVER:
		cpu_banishing_flat_recover(jump_offset, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_banishing_flat_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Banishing Flat's start: the next substate, 6 into the super meter, its animation (group
   0x54, by the strength: action_anim_sel / 2), the nudge forward. 'group_word' word handed back with the animation
   group (the original's D1). */
uint32_t zangief::cpu_banishing_flat_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	cpu_anim_nudge_x(player);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's Banishing Flat's animation, with the nudge forward on each frame; at its end the computer
   picks its next action. 'loader_facing' loader facing word, cleared before the neutral pick (the original's D2). */
void zangief::cpu_banishing_flat_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_slot, anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cpu_anim_nudge_x(p_player);
		return;
	}
	cycles(10);
	loader_facing = 0;
	zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Double Lariat: at its start 6 into the super meter, its slide (0x14000 a frame by
   cpu_move_variant's sign and the facing, in my.cpu_slide_velocity; none without a variant), its time (0x3C
   frames in the high byte of speed_select_timer), its animation (group 0x52, 0) and sound (0x157/0x81). Then
   each frame: its whirl's effect every 0x1C frames (my.banishing_flat_motion_window as its timer), the slide,
   at the end of its time the attack off and back to neutral, its sound every 0x10 frames, the animation. 'sound_id'
   frame slot, then the sound word handed back (the original's D1). 'sound_pan' sound pan word handed to the
   animation and sound request (the original's D2). 'third' sound request's third word (the original's D3).
   'anim_record' animation record pointer (the original's A0). 'anim_loader' animation loader pointer (the original's
   A4). */
void zangief::cpu_double_lariat(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool negative = false;

	cycles((player->substate != 0u) ? 22 : 20);
	if (player->substate != 0u)
	{
		cycles((player->zangief.banishing_flat_motion_window != 0u) ? 22 : 20);
		if (player->zangief.banishing_flat_motion_window == 0u)
		{
			player->zangief.banishing_flat_motion_window = 0x1Cu;
			cycles(36);
			hit_spark_spawn_variant_2(player, anim_record, anim_loader);
		}
		player->zangief.banishing_flat_motion_window--;
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + player->zangief.cpu_slide_velocity;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
		cycles((time == 1u) ? 82 : 84);
		if (time == 1u)
		{
			player->ai_attack_active = 0u;
			player->ai_projectile_request = 0u;
			cycles(44);
			p_player = player;
			cpu_neutral_stand(sound_id, sound_pan, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
		const uint8_t sixteenth = frame_number & 0xFu;
		cycles((sixteenth != 0u) ? 30 : 28);
		if (sixteenth == 0u)
		{
			cycles(26);
			sound_req_variant(2u, player, sound_id, sound_pan, third, anim_loader);
		}
		cycles(10);
		anim::advance(player, sound_id, anim_record);
		p_player = player;
		return;
	}
	player->substate += 2u;
	cycles(38);
	player_methods(player).super_meter_add(6u);
	player->zangief.banishing_flat_motion_window = 0x1Cu;
	player->zangief.cpu_slide_velocity = 0u;
	cycles((player->cpu_move_variant == 0u) ? 62 : 60);
	if (player->cpu_move_variant != 0u)
	{
		player->zangief.cpu_slide_velocity = 0x14000u;
		cycles((int8_t)player->cpu_move_variant >= 0 ? 46 : 44);
		if ((int8_t)player->cpu_move_variant < 0)
		{
			player->zangief.cpu_slide_velocity = 0u - player->zangief.cpu_slide_velocity;
			cycles(24);
		}
		cycles((player->facing != FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			player->zangief.cpu_slide_velocity = 0u - player->zangief.cpu_slide_velocity;
			cycles(24);
		}
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3C00u;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x52u;
	cycles(46);
	set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
	sound_id = 0x1570081u;
	cycles(22);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	p_player = player;
}

/* The computer's Spinning Pile Driver: after its miss (my.cpu_kick_active) the grab at the air by its
   substate; else by its substate its start (the throw's try) and the leap with the opponent on the player's
   steps (SPD_...), but its landing. 'jump_offset' step's jump-table offset handed on (the original's D1).
   'anim_record' animation record pointer (the original's A0). */
void zangief::cpu_spinning_pile_driver(uint16_t special, uint32_t &jump_offset, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->zangief.cpu_kick_active != 0u) ? 22 : 24);
	if (p_player->zangief.cpu_kick_active != 0u)
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
		set_low_word(jump_offset, zangief_cpu_spinning_pile_driver_table[(int16_t)substate / 2]);
		cycles(40);
		cpu_spinning_pile_driver_miss(substate, jump_offset, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(jump_offset, zangief_cpu_spinning_pile_driver_table_2[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPD_START:
		cpu_spinning_pile_driver_start(substate, jump_offset, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case SPD_TAKE_OFF:
		zangief(p_player).spd_take_off(true, substate, jump_offset, anim_record);
		return;
	case SPD_RISE:
		zangief(p_player).throw_leap_rise(jump_offset, loader_facing, push_scratch, anim_loader, anim_record);
		return;
	case SPD_FALL:
		zangief(p_player).spd_fall(jump_offset, loader_facing, push_scratch, anim_loader, anim_record);
		return;
	case SPD_SLAM:
		spd_slam(true, p_player, jump_offset, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record);
		return;
	case SPD_BOUNCE:
		zangief(p_player).spd_bounce(jump_offset, anim_record);
		return;
	case SPD_LAND:
		cpu_spinning_pile_driver_land(jump_offset, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_spinning_pile_driver_table_2_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Spinning Pile Driver's miss, by its substate (the table read before): its start, the grab
   at the air held, its end. 'jump_offset' step's jump-table offset handed on (the original's D1). 'anim_record'
   animation record pointer (the original's A0). */
void zangief::cpu_spinning_pile_driver_miss(uint16_t substate, uint32_t &jump_offset, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	switch (substate)
	{
	case MISS_START:
		anim_loader = zangief(p_player).cpu_spinning_pile_driver_miss_start(jump_offset, loader_facing, anim_record);
		return;
	case MISS_HOLD:
		zangief(p_player).grab_miss_hold(p_player->zangief.cpu_kick_timer, jump_offset, anim_record);
		return;
	case MISS_END:
		cpu_spinning_pile_driver_miss_end(jump_offset, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_spinning_pile_driver_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Spinning Pile Driver's start: its strength (action_anim_sel / 2), the throw (the box by the
   strength): connected, the next substate, immune to throws, 0x14 into the super meter, its animation (group
   0x4C, 0) and sound (0x158/0x82); missed, without a variant the computer picks its next action, with one
   the miss (my.cpu_kick_active) from its start at once. 'step' substate whose high byte seeds the strength index
   (the original's D0). 'sound_id' sound word handed back, or the step's jump-table offset (the original's D1).
   'sound_pan' sound pan word handed to the animation and sound request (the original's D2). 'anim_record' animation
   record pointer (the original's A0). 'anim_loader' animation loader pointer (the original's A4). */
void zangief::cpu_spinning_pile_driver_start(uint16_t step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;

	player->zangief.cpu_kick_active = 0u;
	uint16_t strength = (uint16_t)((step & ~0xFFu) | player->action_anim_sel);
	strength = (uint16_t)((strength & ~0xFFu) | ((uint8_t)strength >> 1));
	player->zangief.spinning_pile_driver_strength = (uint8_t)strength;
	uint32_t throw_box = zangief_cpu_spinning_pile_driver_start_data[(int16_t)strength];
	cycles(80);
	player_methods(player).throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->substate += 2u;
		player->throw_immune = 1u;
		cycles(54);
		player_methods(player).super_meter_add(0x14u);
		uint32_t anim_index = 0u;
		uint32_t anim_group = 0x4Cu;
		cycles(30);
		set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
		sound_id = 0x1580082u;
		cycles(22);
		sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
		p_player = player;
		return;
	}
	cycles((player->cpu_move_variant == 0u) ? 22 : 24);
	if (player->cpu_move_variant == 0u)
	{
		p_player = player;
		zangief_cpu_neutral_pick(sound_id, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	player->zangief.cpu_kick_active = 1u;
	cycles(26);
	const uint16_t substate = player->substate;
	set_low_word(sound_id, zangief_cpu_spinning_pile_driver_table[substate / 2u]);
	cycles(40);
	p_player = player;
	cpu_spinning_pile_driver_miss(substate, sound_id, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's Spinning Pile Driver's landing: falling onto the floor, back to neutral
   (cpu_neutral_jump_clear; quirk: the fall's last charge made after it too). */
void zangief::cpu_spinning_pile_driver_land(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(18);
			loader_facing = cpu_neutral_jump_clear(ground_gap, push_scratch, overlap_flag, anim_record, anim_loader, player);
		}
	}
	cycles(16);
	p_player = player;
}

/* The computer's miss's start: the next substate, 5 into the super meter, its time by the strength, its
   animation (group 0x4C, 2). 'group_word' word handed back with the animation group (the original's D1). */
uint32_t zangief::cpu_spinning_pile_driver_miss_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	my.cpu_kick_timer = zangief_cpu_spinning_pile_driver_miss_start_data[player->action_anim_sel >> 1];
	uint32_t anim_index = 2u;
	uint32_t anim_group = 0x4Cu;
	cycles(64);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's miss's end: at the animation's end the miss over, and the computer picks its next action.
   'loader_facing' loader facing word, cleared before the neutral pick (the original's D2). */
void zangief::cpu_spinning_pile_driver_miss_end(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->zangief.cpu_kick_active = 0u;
	cycles(26);
	loader_facing = 0;
	zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Flying Power Bomb, by its substate: its start (the throw), then after the throw the Atomic Suplex by
   its state variant (the player's steps from the hold on), after its miss the run, or the leap with the
   opponent caught in it. 'jump_offset' step's jump-table offset handed on (the original's D1). 'sound_pan' sound pan
   word handed to the step (the original's D2). 'anim_record' animation record pointer (the original's A0).
   'anim_loader' animation loader pointer (the original's A4). */
void zangief::cpu_flying_power_bomb(uint16_t special, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(jump_offset, zangief_cpu_flying_power_bomb_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_FPB_START:
		cpu_flying_power_bomb_start(jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_ATOMIC_SUPLEX:
		cpu_atomic_suplex(substate, jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_FPB_RUN:
		cpu_flying_power_bomb_run(substate, jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_FPB_CAUGHT:
		cpu_flying_power_bomb_caught(substate, jump_offset, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_flying_power_bomb_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Flying Power Bomb's start: the next substate and the throw (box 2): connected the Atomic Suplex,
   missed the run, each at once (the table index from the box's register as the throw left it). */
void zangief::cpu_flying_power_bomb_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	bool zero = false;

	p_player->substate += 2u;
	uint32_t throw_box = 2u;
	cycles(38);
	player_methods(p_player).throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cpu_atomic_suplex((uint16_t)throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_player);
		return;
	}
	p_player->substate += 2u;
	cycles(26);
	cpu_flying_power_bomb_run((uint16_t)throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_player);
}

/* The computer's Atomic Suplex, by its state variant: from the hold on the player's steps (with
   the state variant), but its start, its grab, its slam and its end. 'jump_offset' step's jump-table offset handed
   on (the original's D1). 'sound_pan' sound pan word handed to the step (the original's D2). 'anim_record' animation
   record pointer (the original's A0). 'anim_loader' animation loader pointer (the original's A4). */
void zangief::cpu_atomic_suplex(uint16_t substate, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(jump_offset, zangief_cpu_atomic_suplex_table[(int16_t)variant / 2]);
	cycles(40);
	zangief self(p_player);
	uint8_t &step = p_player->state_variant;
	switch (variant)
	{
	case FPB_START:
		anim_loader = self.cpu_atomic_suplex_start(jump_offset, sound_pan, anim_record);
		return;
	case FPB_GRAB:
		self.cpu_atomic_suplex_grab(jump_offset, sound_pan, third, overlap_flag, anim_record, anim_loader);
		return;
	case FPB_HOLD:
		self.atomic_suplex_hold(step, jump_offset, sound_pan, third, anim_record, anim_loader);
		return;
	case FPB_TAKE_OFF:
		self.cpu_atomic_suplex_take_off(jump_offset, anim_record);
		return;
	case FPB_RISE:
		self.atomic_suplex_rise(step, jump_offset, anim_record);
		return;
	case FPB_TOP:
		self.atomic_suplex_top(step, jump_offset, anim_record);
		return;
	case FPB_FALL:
		self.atomic_suplex_fall(step, jump_offset, anim_record);
		return;
	case FPB_SLAM:
		cpu_atomic_suplex_slam(p_player, jump_offset, sound_pan, third, overlap_flag, anim_loader, anim_record);
		return;
	case FPB_SLAM_LAND:
		anim_loader = self.cpu_atomic_suplex_slam_land(jump_offset, sound_pan, third, anim_record);
		return;
	case FPB_LAND:
		self.landing_step(step, jump_offset, sound_pan, third, anim_record, anim_loader);
		return;
	case FPB_END:
		cpu_recover(jump_offset, sound_pan, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_atomic_suplex_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's Atomic Suplex's start: the Spinning Pile Driver's miss (my.cpu_kick_active) off, the next state variant,
   immune to throws, 0x18 into the super meter, its animation (group 0x50, 0x18 the index in the meter's register,
   reset). 'group_word' word handed back with the animation group (the original's D1). */
uint32_t zangief::cpu_atomic_suplex_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	my.cpu_kick_active = 0u;
	player->state_variant += 2u;
	player->throw_immune = 1u;
	const uint8_t meter_and_index = 0x18u;
	cycles(70);
	super_meter_add(meter_and_index);
	uint32_t anim_group = 0x50u;
	cycles(18);
	anim_loader = set_animation_reset(meter_and_index, player, anim_group, loader_facing, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's Atomic Suplex's grab (atomic_suplex_grab's copy, the sub-byte by action_anim_sel / 2, the state
   variant). 'hit_class' hit class word handed to the hit effect (the original's D2). 'effect_variant' effect variant
   byte handed to the hit effect (the original's D3). 'offset_x' signed x offset word handed to the hit effect (the
   original's D4). 'effect_object' effect object pointer handed to the hit effect (the original's A4). */
void zangief::cpu_atomic_suplex_grab(uint32_t &frame_slot, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->anim_frame &= 0xFF00u;
	player->pending_damage_class = 0xFFu;
	const uint32_t strength = (uint32_t)player->action_anim_sel >> 1;
	hit_class = zangief_cpu_phase_6_sub_2_state_variant_2_data[strength];
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF9Cu);
	cycles((player->facing == FACING_LEFT) ? 144 : 142);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	frame_slot = hit_apply_effect(0u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, effect_object);
	player->hitfreeze_counter = 2u;
	cycles(32);
}

/* The computer's Atomic Suplex's take-off (atomic_suplex_take_off's copy, the speed by action_anim_sel, the state
   variant). 'frame_word' the frame word, then the speed's table offset (the original's D1). 'anim_record' the
   animation's record (the original's A0). */
void zangief::cpu_atomic_suplex_take_off(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->state_variant += 2u;
		player->air_state = 1u;
		set_low_byte(frame_word, player->action_anim_sel);
		frame_word = (uint16_t)(frame_word << 2);
		player->vel_x = zangief_cpu_phase_6_leap_vel_x[(int16_t)frame_word / 2];
		player->accel_x = zangief_cpu_phase_6_leap_accel_x[(int16_t)frame_word / 2];
		player->vel_y = zangief_cpu_phase_6_leap_vel_y[(int16_t)frame_word / 2];
		player->accel_y = zangief_cpu_phase_6_leap_accel_y[(int16_t)frame_word / 2];
		cycles((player->facing != FACING_LEFT) ? 164 : 162);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The computer's Atomic Suplex's slam (atomic_suplex_slam's copy, the damage rows and the sub-byte by
   action_anim_sel, the state variant; the same quirk with the rows). 'attacker_facing' thrower's facing handed to
   the hit (the original's D1). 'hit_class' hit class word handed to the hit (the original's D2). 'effect_variant'
   effect variant byte handed to the hit (the original's D3). 'offset_x' signed x offset word handed to the hit (the
   original's D4). 'effect_object' effect object pointer handed to
   the hit and shake (the original's A4). */
void zangief::cpu_atomic_suplex_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->state_variant += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	attacker_facing = player->facing;
	hit_class = player->action_anim_sel;
	player->damage_variance_row = zangief_cpu_phase_6_sub_2_state_variant_e_data[hit_class];
	player->damage_variance_row_hurt = zangief_cpu_phase_6_slam_damage_variance_row_hurt[hit_class];
	hit_class = hit_class >> 1;
	hit_class = zangief_cpu_atomic_suplex_slam_data_2[hit_class];
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFD8u);
	player->damage_variance_row = 0u;
	player->damage_variance_row_hurt = 0x11u;
	cycles((player->facing == FACING_LEFT) ? 260 : 258);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage_bit6(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x300;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The computer's slam's landing: the next state variant, its animation (group 0x50, 1), the landing's step at
   once. 'anim_group' animation group word, then the frame slot (the original's D1). */
uint32_t zangief::cpu_atomic_suplex_slam_land(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	set_low_word(anim_group, 0x50u);
	uint32_t anim_index = 1u;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	landing_step(player->state_variant, anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* A landing (the computer's, with the state variant as its step; the original has it twice): the animation
   before its marked frame; falling onto the floor, the next step, the animation's next frame, the landing's
   sound. 'frame_slot' frame slot word, also the ground gap and sound word (the original's D1). */
void zangief::landing_step(uint8_t &step, uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_slot, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			step += 2u;
			player->anim_frames_left = 1u;
			cycles(50);
			anim::advance(player, frame_slot, anim_record);
			cycles(10);
			sound_req_pair(player, frame_slot, sound_pan, third, kept_pointer);
			return;
		}
	}
	cycles(16);
}

/* The computer's run, by its state variant: its start, the run at the opponent, its stop (run_stop), its end.
   'jump_offset' step's jump-table offset handed on (the original's D1). 'third' sound request's third word (the
   original's D3). 'throw_reach' throw's reach word (the original's D4). */
void zangief::cpu_flying_power_bomb_run(uint16_t substate, uint32_t &jump_offset, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(jump_offset, zangief_cpu_flying_power_bomb_run_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case RUN_START:
		anim_loader = zangief(p_player).cpu_flying_power_bomb_run_start(variant, jump_offset, loader_facing, anim_record);
		return;
	case RUN_APPROACH:
		cpu_flying_power_bomb_approach(jump_offset, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case RUN_STOP:
		zangief(p_player).run_stop(p_player->zangief.cpu_fab_timer, p_player->state_variant, jump_offset, anim_record);
		return;
	case RUN_END:
		cpu_recover(jump_offset, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_flying_power_bomb_run_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's run's start (flying_power_bomb_run_start's copy, by action_anim_sel / 2: its time
   my.cpu_fab_timer, its reach my.cpu_fab_reach, its speed; the state variant). 'group_word' word handed back with
   the animation group (the original's D1). */
uint32_t zangief::cpu_flying_power_bomb_run_start(uint16_t variant, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	uint16_t strength = (uint16_t)((uint16_t)((variant & ~0xFFu) | player->action_anim_sel) >> 1);
	my.cpu_fab_timer = zangief_cpu_phase_6_sub_4_state_variant_0_data[strength];
	strength = (uint16_t)(strength * 2u);
	my.cpu_fab_reach = zangief_cpu_phase_6_sub_4_anim_start_cpu_fab_reach[(int16_t)strength / 2];
	strength = (uint16_t)(strength * 2u);
	player->vel_x = zangief_cpu_phase_6_sub_4_anim_start_vel_x[(int16_t)strength / 2];
	player->accel_x = zangief_cpu_phase_6_sub_4_anim_start_accel_x[(int16_t)strength / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 186 : 184);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = (strength & ~0xFFu) | player->action_anim_sel;
	anim_index = (anim_index >> 1) + 2u;
	uint32_t anim_group = 0x50u;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's run at the opponent (flying_power_bomb_approach's copy, no floor clamp): on its animation's
   marked frames the throw (the box by action_anim_sel): connected, the catch (the leap from its start, the
   substate CPU_FPB_CAUGHT, 0xC into the super meter, its first step at once, the table index from the meter's
   register); missed, the run slowed to its reach stops. 'work' frame slot, run speed, then the animation group word
   (the original's D1). 'sound_pan' sound pan word handed to the throw attempt and animation (the original's D2).
   'anim_record' animation record pointer (the original's A0). 'anim_loader' animation loader pointer (the original's
   A4). */
void zangief::cpu_flying_power_bomb_approach(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	uint32_t throw_box = apply_friction(player);
	throw_box = zangief_cpu_phase_6_sub_4_state_variant_2_data[(uint16_t)(throw_box | player->action_anim_sel) >> 1];
	cycles(52);
	player_methods(player).throw_attempt_grounded(throw_box, work, sound_pan, third, throw_reach, anim_record, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		set_low_word(work, player->vel_x);
		cycles((player->facing != FACING_LEFT) ? 34 : 32);
		if (player->facing == FACING_LEFT)
		{
			set_low_word(work, 0u - work);
			cycles(4);
		}
		cycles((player->zangief.cpu_fab_reach <= (uint16_t)work) ? 22 : 20);
		if (player->zangief.cpu_fab_reach <= (uint16_t)work)
		{
			cycles(10);
			anim::advance(player, work, anim_record);
			p_player = player;
			return;
		}
		player->state_variant += 2u;
		cycles(38);
		player_methods(player).super_meter_add(5u);
		set_low_word(work, 0x4Cu);
		uint32_t anim_index = 2u;
		cycles(22);
		set_animation(player, anim_index, work, sound_pan, anim_record, anim_loader, negative);
		p_player = player;
		return;
	}
	player->substate = CPU_FPB_CAUGHT;
	player->throw_immune = 1u;
	const uint16_t meter = 0xCu;
	cycles(54);
	player_methods(player).super_meter_add((uint8_t)meter);
	player->state_variant = 0u;
	player->attack_flag = 1u;
	cycles(42);
	p_player = player;
	cpu_flying_power_bomb_caught(meter, work, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's leap with the opponent caught in the run, by its state variant: the player's steps (with
   the state variant), but its slam's charge, its landing's and its end. 'phase' word whose high byte joins the leap
   step (the original's D0). 'jump_offset' step's jump-table offset handed on (the original's D1). 'anim_record'
   animation record pointer (the original's A0). */
void zangief::cpu_flying_power_bomb_caught(uint16_t phase, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((phase & ~0xFFu) | p_player->state_variant);
	set_low_word(jump_offset, zangief_cpu_flying_power_bomb_caught_table[(int16_t)variant / 2]);
	cycles(40);
	zangief self(p_player);
	uint8_t &step = p_player->state_variant;
	switch (variant)
	{
	case CAUGHT_START:
		self.caught_leap_start(step, jump_offset, sound_pan, third, anim_record, kept_pointer);
		return;
	case CAUGHT_TAKE_OFF:
		self.caught_leap_take_off(step, jump_offset, anim_record);
		return;
	case CAUGHT_RISE:
		self.caught_leap_rise(step, jump_offset, anim_record);
		return;
	case CAUGHT_TOP:
		self.caught_leap_top(step, jump_offset, anim_record);
		return;
	case CAUGHT_FALL:
		jump_offset = self.caught_leap_fall(step, jump_offset);
		return;
	case CAUGHT_SLAM:
		jump_offset = caught_leap_slam(184, p_player, step, sound_pan, third, overlap_flag, kept_pointer, anim_record);
		return;
	case CAUGHT_BOUNCE:
		self.caught_leap_bounce(step, jump_offset, anim_record);
		self.landing_step(step, jump_offset, sound_pan, third, anim_record, kept_pointer);
		return;
	case CAUGHT_LAND:
		self.landing_step(step, jump_offset, sound_pan, third, anim_record, kept_pointer);
		return;
	case CAUGHT_END:
		cpu_flying_power_bomb_caught_end(jump_offset, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(zangief_cpu_flying_power_bomb_caught_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The computer's leap's end: the animation; at its end the computer picks its next action. The original has
   it as a copy of DeeJay's. 'loader_facing' loader facing word handed to the neutral pick (the original's D2). */
void zangief::cpu_flying_power_bomb_caught_end(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_slot, anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	cycles(10);
	zangief_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

