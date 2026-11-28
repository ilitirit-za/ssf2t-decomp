/**
 *    Name:        characters/deejay.cpp
 *    Description: Dee Jay's own code, the class deejay on the player record: his special moves' commands (the
 *                 Double Rolling Sobat, the Machine Gun Upper, the Air Slasher, the Jackknife Maximum and the
 *                 Sobat Carnival, his super) and their reversals, his normals and throws, his special moves, and
 *                 the computer's play of them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"
/* The I bank's attack start (thrown_ko's row 15): on an attack button's edge (attack_edge_decode), action mode
   ACTION_STAND and, by the action phase (0x09731C), stand_punch_pick or stand_kick_pick (both handed the
   stick as read, curr_input); the attack counted in attacks_started. p_zero set where there was no edge, else
   clear. 'picked_strength' the attack's picked strength, then the dispatch entry handed on (the original's D1). */
void deejay::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, deejay_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(deejay_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, action mode ACTION_CROUCH and, by the action phase
   (0x0974DA), crouch_punch_pick or crouch_kick_pick; the attack counted in attacks_started. p_zero set where
   there was no edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry handed on
   (the original's D1). 'sound_pan' the sound request's pan word (the original's D2). 'third' the sound request's
   third word (the original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void deejay::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, deejay_input_edge_j_table[action_phase / 2u]);
	cycles(64);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(deejay_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, action mode ACTION_JUMP, by the action phase (0x0975F0)
   jump_punch_pick or jump_kick_pick, then the animation (normal_animation_start); the attack counted in
   attacks_started. p_zero set where there was no edge, else clear; p_negative cleared. 'picked_strength' the
   attack's picked strength, then the dispatch entry handed on (the original's D1). 'third' the sound request's
   third word (the original's D3). */
void deejay::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, deejay_input_edge_k_table[action_phase / 2u]);
	cycles(64);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(anim_loader, picked_strength, loader_facing, third);
		break;
	case ATTACK_KICK:
		jump_kick_pick(anim_loader, picked_strength, loader_facing, third);
		break;
	default:
		invalid_jump(deejay_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(18);
	anim_loader = normal_animation_start(picked_strength, loader_facing, anim_record);
	attacks_started++;
	cycles(36);
	p_negative = false;
}

/* Dee Jay's special moves' commands, run every frame (thrown_ko's row 15), the reversal latch cleared first:
   the Sobat Carnival's, the Jackknife Maximum's, the Double Rolling Sobat's and the Machine Gun Upper's, then
   the Air Slasher's (charge back, then forward and a punch) by its step (0x097192). 'motion_word' the jump table
   entry, handed back (the original's D1). */
uint32_t deejay::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = sobat_carnival_motion(motion_word);
	cycles(18);
	motion_word = jackknife_maximum_motion(motion_word);
	cycles(18);
	motion_word = double_rolling_sobat_motion(motion_word);
	cycles(18);
	motion_word = machine_gun_upper_motion(motion_word);
	cycles(10);
	const uint8_t step = my.air_slasher_motion_step;
	set_low_word(motion_word, deejay_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window, deejay_charge_b_start_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window, deejay_charge_b_release_charge_window, motion_word);
		return motion_word;
	case MOTION_DIRECTION:
		if (motion_direction(true, PUNCHES, my.air_slasher_motion_step, my.charge_window, motion_word, pressed))
			return air_slasher_strength_pick((uint8_t)pressed);
		return motion_word;
	case MOTION_BUTTON:
		if (motion_button(PUNCHES, my.air_slasher_motion_step, my.charge_window, motion_word, pressed))
			return air_slasher_strength_pick((uint8_t)pressed);
		return motion_word;
	default:
		invalid_jump(deejay_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (player_states' row 15): with the reversal flag up and the button let go (action_hold for
   the Sobat Carnival, action_hold_plain for the others), starts the special the reversal id names (0x096BCA);
   p_zero set and 'committed' 0 when there is none. 'committed' 1 when the move was committed, else 0 (the
   original's D0). 'scratch' the hold test's result, the table entry, then the difficulty update's scratch (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
void deejay::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	cycles((reversal_id != SOBAT_CARNIVAL) ? 26 : 24);
	cycles(18);
	bool released = p_zero;
	if (reversal_id != SOBAT_CARNIVAL)
		scratch = action_hold_plain(released);
	else
		scratch = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	if (reversal_id == SOBAT_CARNIVAL)
		cycles(10);
	my.special_id = player->reversal_id;
	scratch = deejay_reversal_entry_e_table[my.special_id / 2u];
	cycles(64);
	switch (my.special_id)
	{
	case SOBAT_CARNIVAL:
		committed = sobat_carnival_commit(scratch, strength_table, p_zero);
		return;
	case DOUBLE_ROLLING_SOBAT:
		committed = reversal_commit(my.double_rolling_sobat_strength, my.double_rolling_sobat_motion_step, 8u, scratch, strength_table, p_zero);
		return;
	case JACKKNIFE_MAXIMUM:
		committed = reversal_commit(my.jackknife_maximum_strength, my.jackknife_maximum_motion_step, 9u, scratch, strength_table, p_zero);
		return;
	case MACHINE_GUN_UPPER:
		committed = reversal_commit(my.machine_gun_upper_strength, my.machine_gun_upper_motion_step, 7u, scratch, strength_table, p_zero);
		return;
	case AIR_SLASHER:
		committed = reversal_commit(my.air_slasher_strength, my.air_slasher_motion_step, 4u, scratch, strength_table, p_zero);
		return;
	default:
		invalid_jump(deejay_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* The Sobat Carnival's command (charge back, then forward, back, and forward with a kick), while reaction_gate
   lets it (not for the old characters, nor in some linked games), by its step (0x096BEA). 'motion_word' the jump
   table entry, handed back (the original's D1). */
uint32_t deejay::sobat_carnival_motion(uint32_t motion_word)
{
	cycles(18);
	const bool allowed = reaction_gate();
	cycles((!allowed) ? 10 : 12);
	if (!allowed)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.sobat_carnival_motion_step;
	set_low_word(motion_word, deejay_sobat_carnival_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CARNIVAL_ARM:
		my.sobat_carnival_motion_step += 2u;
		my.sobat_carnival_motion_window = deejay_charge_data;
		cycles(64);
		return motion_word;
	case CARNIVAL_CHARGE:
		carnival_charge();
		return motion_word;
	case CARNIVAL_RELEASE:
		carnival_release();
		return motion_word;
	case CARNIVAL_FORWARD:
		carnival_direction(FORWARD);
		return motion_word;
	case CARNIVAL_BACK:
		carnival_direction(BACK);
		return motion_word;
	case CARNIVAL_FORWARD_KICK:
		return carnival_forward_kick(motion_word);
	case CARNIVAL_KICK:
		return carnival_kick(motion_word);
	default:
		invalid_jump(deejay_sobat_carnival_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* CARNIVAL_CHARGE: while back is held counts the charge down and steps on at its end; letting go starts the
   count again (0x0981FD). */
void deejay::carnival_charge(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		my.sobat_carnival_motion_window = deejay_charge_data;
		cycles(48);
		return;
	}
	const uint8_t left = my.sobat_carnival_motion_window;
	my.sobat_carnival_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.sobat_carnival_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* CARNIVAL_RELEASE: once back is let go, steps on with a random window (deejay_charge_windows). */
void deejay::carnival_release(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	my.sobat_carnival_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.sobat_carnival_motion_window = deejay_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* CARNIVAL_FORWARD and CARNIVAL_BACK: within the window (out of it, back to the start), the direction (FORWARD or
   BACK) steps on with a new random window. */
void deejay::carnival_direction(uint16_t direction)
{
	const uint8_t left = my.sobat_carnival_motion_window;
	my.sobat_carnival_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.sobat_carnival_motion_step = CARNIVAL_ARM;
		cycles(32);
		return;
	}
	const uint16_t held = player->curr_input_facing & direction;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	my.sobat_carnival_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.sobat_carnival_motion_window = deejay_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* CARNIVAL_FORWARD_KICK: within the window (out of it, back to the start), forward steps on with a window of
   0xE, and a kick pressed or released with it already makes the super (sobat_carnival_strength_pick).
   'motion_word' the jump table entry, then the kicks' mask, handed back (the original's D1). */
uint32_t deejay::carnival_forward_kick(uint32_t motion_word)
{
	const uint8_t left = my.sobat_carnival_motion_window;
	my.sobat_carnival_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.sobat_carnival_motion_step = CARNIVAL_ARM;
		cycles(32);
		return motion_word;
	}
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 28);
	if (forward == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.sobat_carnival_motion_step += 2u;
	my.sobat_carnival_motion_window = 0xEu;
	set_low_word(motion_word, KICKS);
	cycles(58);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(KICKS, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released(KICKS, pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sobat_carnival_strength_pick((uint16_t)pressed);
}

/* CARNIVAL_KICK: within the window (out of it, back to the start), a kick pressed or released makes the super
   (sobat_carnival_strength_pick). 'motion_word' the jump table entry, then the kicks' mask, handed back (the
   original's D1). */
uint32_t deejay::carnival_kick(uint32_t motion_word)
{
	const uint8_t left = my.sobat_carnival_motion_window;
	my.sobat_carnival_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.sobat_carnival_motion_step = CARNIVAL_ARM;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(KICKS, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released(KICKS, pressed, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sobat_carnival_strength_pick((uint16_t)pressed);
}

/* The Sobat Carnival's command made: names it the reversal (unless the latch is set), and starts it at once
   if the button is let go (action_hold), or else latches the reversal while its flag is up. The kick's
   strength (LIGHT_KICK, MEDIUM_KICK) is tested and kept nowhere: the original's. Hands back action_hold's
   result, or what the commit's difficulty update left in it (the original's D1). */
uint32_t deejay::sobat_carnival_strength_pick(uint16_t pressed)
{
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
			cycles(4);
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SOBAT_CARNIVAL;
		cycles(16);
	}
	cycles(18);
	bool released = false;
	uint32_t scratch = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		uint32_t strength_table = 0;
		cycles(10);
		sobat_carnival_commit(scratch, strength_table, released);
		return scratch;
	}
	reversal_latch();
	return scratch;
}

/* Starts the Sobat Carnival (by its command or by the reversal entry, whose case for it this is): the special
   state with its command's step back at the start, the attack flag, the attack count and the difficulty
   event; hands back 1 (committed, the original's D0) and clears p_zero for the reversal entry's caller.
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
uint32_t deejay::sobat_carnival_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.special_id = SOBAT_CARNIVAL;
	player->state = PLAYER_SPECIAL_MOVE;
	my.sobat_carnival_motion_step = CARNIVAL_ARM;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(130);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* Without the reversal latch, sets it while the reversal flag is up: the reversal entry then starts the special
   the command named once its button is let go. */
void deejay::reversal_latch(void)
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
	cycles(16);
}

/* The Double Rolling Sobat's command (charge back, then forward and a kick) by its step (0x096D44). 'motion_word'
   the jump table entry, handed back (the original's D1). */
uint32_t deejay::double_rolling_sobat_motion(uint32_t motion_word)
{
	const uint8_t step = my.double_rolling_sobat_motion_step;
	set_low_word(motion_word, deejay_double_rolling_sobat_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0, ignored = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, deejay_double_rolling_sobat_motion_0_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, deejay_move_windows, ignored);
		return motion_word;
	case MOTION_DIRECTION:
		if (motion_direction(true, KICKS, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, motion_word, pressed))
			return double_rolling_sobat_strength_pick((uint16_t)pressed);
		return motion_word;
	case MOTION_BUTTON:
		if (motion_button(KICKS, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, motion_word, pressed))
			return double_rolling_sobat_strength_pick((uint16_t)pressed);
		return motion_word;
	default:
		invalid_jump(deejay_double_rolling_sobat_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Jackknife Maximum's command (charge down, then up and a kick) by its step (0x096EB2). The charge reads the
   stick as read (curr_input). 'motion_word' the jump table entry, handed back (the original's D1). */
uint32_t deejay::jackknife_maximum_motion(uint32_t motion_word)
{
	const uint8_t step = my.jackknife_maximum_motion_step;
	set_low_word(motion_word, deejay_jackknife_maximum_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0, ignored = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input & DOWN, my.jackknife_maximum_motion_step, my.jackknife_maximum_motion_window, deejay_move_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input & DOWN, my.jackknife_maximum_motion_step, my.jackknife_maximum_motion_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input & DOWN, my.jackknife_maximum_motion_step, my.jackknife_maximum_motion_window, deejay_move_ab_windows, ignored);
		return motion_word;
	case MOTION_DIRECTION:
		if (motion_direction(false, KICKS, my.jackknife_maximum_motion_step, my.jackknife_maximum_motion_window, motion_word, pressed))
			return jackknife_maximum_strength_pick((uint16_t)pressed);
		return motion_word;
	case MOTION_BUTTON:
		if (motion_button(KICKS, my.jackknife_maximum_motion_step, my.jackknife_maximum_motion_window, motion_word, pressed))
			return jackknife_maximum_strength_pick((uint16_t)pressed);
		return motion_word;
	default:
		invalid_jump(deejay_jackknife_maximum_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Machine Gun Upper's command (charge down, then up and a punch) by its step (0x097022), as the Jackknife
   Maximum's. 'motion_word' the jump table entry, handed back (the original's D1). */
uint32_t deejay::machine_gun_upper_motion(uint32_t motion_word)
{
	const uint8_t step = my.machine_gun_upper_motion_step;
	set_low_word(motion_word, deejay_machine_gun_upper_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0, ignored = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, deejay_move_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window, ignored);
		return motion_word;
	case MOTION_DIRECTION:
		if (motion_direction(false, PUNCHES, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, motion_word, pressed))
			return machine_gun_upper_strength_pick((uint8_t)pressed);
		return motion_word;
	case MOTION_BUTTON:
		if (motion_button(PUNCHES, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, motion_word, pressed))
			return machine_gun_upper_strength_pick((uint8_t)pressed);
		return motion_word;
	default:
		invalid_jump(deejay_machine_gun_upper_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_WAIT of a charge command (the four specials' copies at their own addresses): with the charge's
   direction held (held, nonzero) steps on and starts the charge's count at length. */
void deejay::motion_wait(uint16_t held, uint8_t &step, uint8_t &window, uint8_t length)
{
	cycles((held == 0u) ? 30 : 28);
	if (held != 0u)
	{
		step += 2u;
		window = length;
		cycles(48);
	}
	cycles(16);
}

/* MOTION_CHARGE: while the direction is held counts the charge down and steps on at its end; letting go goes
   back to MOTION_WAIT. */
void deejay::motion_charge(uint16_t held, uint8_t &step, uint8_t &window)
{
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		step = MOTION_WAIT;
		cycles(32);
		return;
	}
	const uint8_t left = window;
	window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* MOTION_RELEASE: once the direction is let go, steps on with a window from windows, picked by rng. 'rng_taps'
   the random number's taps as rng leaves them (the original's D1: the Air Slasher's caller keeps it, the others
   drop it). */
void deejay::motion_release(uint16_t held, uint8_t &step, uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	cycles((held != 0u) ? 30 : 28);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	step += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* MOTION_DIRECTION: within the window (out of it, back to MOTION_WAIT), the command's last direction (forward
   alone for the back charges, forward_alone; up for the down charges) steps on with a window of 0xC and looks
   for the buttons pressed or else released; true with them in p_pressed (the strength pick's). 'mask_word' the
   buttons' mask, left in its low word past the direction (the original's D1). */
bool deejay::motion_direction(bool forward_alone, uint16_t buttons, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_pressed)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		step = MOTION_WAIT;
		cycles(32);
		return false;
	}
	bool reached = false;
	if (forward_alone)
	{
		reached = (player->curr_input_facing & 0xFu) == FORWARD;
		cycles((!reached) ? 38 : 36);
	}
	else
	{
		reached = (player->curr_input_facing & UP) != 0u;
		cycles((!reached) ? 30 : 28);
	}
	if (!reached)
	{
		cycles(16);
		return false;
	}
	step += 2u;
	window = 0xCu;
	set_low_word(mask_word, buttons);
	cycles(58);
	bool none = false;
	input_edge(buttons, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released(buttons, p_pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* MOTION_BUTTON: within the window (out of it, back to MOTION_WAIT), the buttons pressed or else released;
   true with them in p_pressed. 'mask_word' the buttons' mask, left in its low word (the original's D1). */
bool deejay::motion_button(uint16_t buttons, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_pressed)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 28);
	if (left == 1u)
	{
		step = MOTION_WAIT;
		cycles(32);
		return false;
	}
	set_low_word(mask_word, buttons);
	cycles(26);
	bool none = false;
	input_edge(buttons, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released(buttons, p_pressed, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* A completed command's strength by its button in pressed: light, medium, else heavy (the four strength picks'
   copies). */
uint32_t deejay::strength_from_buttons(uint16_t pressed, uint16_t light, uint16_t medium)
{
	cycles((pressed & light) != 0u ? 24 : 22);
	if ((pressed & light) != 0u)
		return STRENGTH_LIGHT;
	cycles((pressed & medium) != 0u ? 28 : 26);
	if ((pressed & medium) != 0u)
		return STRENGTH_MEDIUM;
	cycles(8);
	return STRENGTH_HEAVY;
}

/* A completed command's reversal and its button (the four strength picks' copies): notes the strength in
   'pending', names the move as the reversal (reversal_id 'id', unless the reversal latch is set), and hands
   back whether action_hold_plain releases the current action: the move goes ahead then. 'hold_word'
   action_hold_plain's answer (the original's D1). */
bool deejay::reversal_publish_held(uint8_t &pending, uint8_t id, uint32_t strength, uint32_t &hold_word)
{
	pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = id;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	hold_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	return released;
}

/* The Double Rolling Sobat's command made: the strength by the kick, if the window left is long enough for it
   (deejay_double_rolling_sobat_strength_pick_data); names the reversal (unless latched) and starts the move at
   once if the button is let go (action_hold_plain), or else latches the reversal while its flag is up. Its D1
   handed back: the strength, then action_hold_plain's or the difficulty update's scratch word. */
uint32_t deejay::double_rolling_sobat_strength_pick(uint16_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)deejay_double_rolling_sobat_strength_pick_data[strength / 2u];
	cycles((my.double_rolling_sobat_motion_window < needed) ? 36 : 38);
	if (my.double_rolling_sobat_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	uint32_t result = 0;
	if (reversal_publish_held(my.double_rolling_sobat_strength_pending, DOUBLE_ROLLING_SOBAT, strength, result))
	{
		uint32_t ignored = 0, ignored_2 = 0;
		bool zero = false;
		my.special_id = DOUBLE_ROLLING_SOBAT;
		my.double_rolling_sobat_strength = my.double_rolling_sobat_strength_pending;
		cycles(46);
		special_commit(my.double_rolling_sobat_motion_step, 8u, ignored, result, ignored_2, zero);
		return result;
	}
	/* (this one sets the latch without testing it first, unlike the other specials) */
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return result;
}

/* The Jackknife Maximum's command made: as the Double Rolling Sobat's (deejay_jackknife_maximum_strength_pick_data),
   the latch tested before it is set. */
uint32_t deejay::jackknife_maximum_strength_pick(uint16_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)deejay_jackknife_maximum_strength_pick_data[strength / 2u];
	cycles((my.jackknife_maximum_motion_window < needed) ? 36 : 38);
	if (my.jackknife_maximum_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	uint32_t result = 0;
	if (reversal_publish_held(my.jackknife_maximum_strength_pending, JACKKNIFE_MAXIMUM, strength, result))
	{
		uint32_t ignored = 0, ignored_2 = 0;
		bool zero = false;
		my.special_id = JACKKNIFE_MAXIMUM;
		my.jackknife_maximum_strength = my.jackknife_maximum_strength_pending;
		cycles(46);
		special_commit(my.jackknife_maximum_motion_step, 9u, ignored, result, ignored_2, zero);
		return result;
	}
	reversal_latch();
	return result;
}

/* The Machine Gun Upper's command made: as the Jackknife Maximum's, by the punch and
   deejay_machine_gun_upper_strength_pick_data. */
uint32_t deejay::machine_gun_upper_strength_pick(uint8_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)deejay_machine_gun_upper_strength_pick_data[strength / 2u];
	cycles((my.machine_gun_upper_motion_window < needed) ? 36 : 38);
	if (my.machine_gun_upper_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	uint32_t result = 0;
	if (reversal_publish_held(my.machine_gun_upper_strength_pending, MACHINE_GUN_UPPER, strength, result))
	{
		uint32_t ignored = 0, ignored_2 = 0;
		bool zero = false;
		my.special_id = MACHINE_GUN_UPPER;
		my.machine_gun_upper_strength = my.machine_gun_upper_strength_pending;
		cycles(46);
		special_commit(my.machine_gun_upper_motion_step, 7u, ignored, result, ignored_2, zero);
		return result;
	}
	reversal_latch();
	return result;
}

/* The Air Slasher's command made: as the Machine Gun Upper's (deejay_air_slasher_strength_pick_data), and only
   while no Air Slasher of his is out (owned_object_ptr). */
uint32_t deejay::air_slasher_strength_pick(uint8_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)deejay_air_slasher_strength_pick_data[strength / 2u];
	cycles((my.charge_window < needed) ? 36 : 38);
	if (my.charge_window < needed)
	{
		cycles(16);
		return strength;
	}
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		cycles(16);
		return strength;
	}
	uint32_t result = 0;
	if (reversal_publish_held(my.air_slasher_strength_pending, AIR_SLASHER, strength, result))
	{
		uint32_t ignored = 0, ignored_2 = 0;
		bool zero = false;
		my.special_id = AIR_SLASHER;
		my.air_slasher_strength = my.air_slasher_strength_pending;
		cycles(46);
		special_commit(my.air_slasher_motion_step, 4u, ignored, result, ignored_2, zero);
		return result;
	}
	reversal_latch();
	return result;
}

/* A special by the reversal entry (its cases for the four specials): its strength from the reversal's, then
   special_commit. 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). Hands back 1: the move committed (the original's D0). */
uint32_t deejay::reversal_commit(uint8_t &strength, uint8_t &motion_step, uint8_t meter_amount, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;
	strength = player->reversal_strength;
	cycles(20);
	special_commit(motion_step, meter_amount, committed, scratch, strength_table, p_zero);
	return committed;
}

/* Starts a special (the four specials' copies at their own addresses): the special state with its command's
   step back at the start, the attack flag, the attack count, the difficulty event and the super meter's
   amount; p_zero clear for the reversal entry's caller. 'committed' 1: the move committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
void deejay::special_commit(uint8_t &motion_step, uint8_t meter_amount, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	motion_step = MOTION_WAIT;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(meter_amount);
	committed = 1u;
	cycles(24);
	p_zero = false;
}

/* A standing punch by its strength (0x09732C): the light one near or far, the medium and heavy ones or the
   punch throw. 'sound_id' the jump table entry, then the sound id (the original's D1). */
void deejay::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_punch_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		normal_or_throw(STRENGTH_MEDIUM, curr_input, MEDIUM_PUNCH, 0x42u, 8u, 0u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		normal_or_throw(STRENGTH_HEAVY, curr_input, HEAVY_PUNCH, 0x42u, 0x28u, 0u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(deejay_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light punch: the far one (action step 1), or within 0x2A of the opponent the near one (0), with
   its chain bytes (the near one's step 1 within 0x2A, the button LIGHT_PUNCH, animation group 0x42) and its
   sound. 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request pan word (the
   original's D2). 'third' the sound request third word (the original's D3). 'kept_pointer' the pointer the sound
   request keeps (the original's A4). */
void deejay::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	player->action_step = 1u;
	my.near_action_step = 1u;
	my.near_range_high = 0u;
	my.near_range_low = 0x2Au;
	cycles((player->x_gap >= 0x2Au) ? 90 : 88);
	if (player->x_gap < 0x2Au)
	{
		player->action_step = 0u;
		my.light_attack = 1u;
		cycles(32);
	}
	my.attack_button_high = 0u;
	my.attack_button_low = LIGHT_PUNCH;
	my.normal_anim_group = 0x42u;
	cycles(46);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing kick by its strength (0x0973FC): the light one near or far, the medium and heavy ones or the kick
   throw. 'sound_id' the jump table entry, then the sound id (the original's D1). */
void deejay::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_kick_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		normal_or_throw(STRENGTH_MEDIUM, curr_input, MEDIUM_KICK, 0x44u, 0x10u, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		normal_or_throw(STRENGTH_HEAVY, curr_input, HEAVY_KICK, 0x44u, 8u, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(deejay_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light kick: as the light punch, within 0x18, the button LIGHT_KICK and animation group 0x44 (its
   writes in their own order). 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request
   pan word (the original's D2). 'third' the sound request third word (the original's D3). 'kept_pointer' the pointer
   the sound request keeps (the original's A4). */
void deejay::stand_kick_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 1u;
	my.light_attack = 1u;
	my.near_action_step = 1u;
	my.near_range_high = 0u;
	my.near_range_low = 0x18u;
	cycles((player->x_gap >= 0x18u) ? 90 : 88);
	if (player->x_gap < 0x18u)
	{
		my.light_attack = 1u;
		player->action_step = 0u;
		cycles(32);
	}
	my.attack_button_high = LIGHT_KICK >> 8;
	my.attack_button_low = (uint8_t)LIGHT_KICK;
	my.normal_anim_group = 0x44u;
	cycles(46);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium or heavy punch or kick (the original's four copies): its chain bytes (attack_button,
   anim_group); with no direction held (curr_input's low bits) or the throw not taken (throw_attempt_grounded,
   throw kind 0 for the punches, 1 for the kicks), the far normal (action step strength + 1) or within
   near_range of the opponent the near one (strength), with its sound (variant strength / 2); the throw taken,
   action step NORMAL_THROW. D4's low word only, as the original keeps it. */
void deejay::normal_or_throw(uint8_t strength, uint8_t curr_input, uint16_t attack_button, uint8_t anim_group, uint16_t near_range, uint32_t throw_kind, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const auto normal = [&] {
		player->action_step = strength + 1u;
		cycles((player->x_gap >= near_range) ? 42 : 40);
		if (player->x_gap < near_range)
		{
			player->action_step = strength;
			cycles(16);
		}
		cycles(14);
		sound_req_variant(strength >> 1, player, sound_id, sound_pan, third, kept_pointer);
	};

	my.light_attack = 0u;
	my.attack_button_high = attack_button >> 8;
	my.attack_button_low = (uint8_t)attack_button;
	my.normal_anim_group = anim_group;
	cycles(((curr_input & 3u) == 0u) ? 66 : 64);
	if ((curr_input & 3u) == 0u)
	{
		normal();
		return;
	}
	uint32_t kind = throw_kind;
	bool not_taken = false;
	cycles(22);
	throw_attempt_grounded(kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, not_taken);
	cycles(not_taken ? 10 : 8);
	if (not_taken)
	{
		normal();
		return;
	}
	player->action_step = NORMAL_THROW;
	cycles(32);
}

/* A crouching punch by its strength (0x0974EA). 'sound_id' the jump table entry, then the sound id (the original's
   D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the
   original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void deejay::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_light(LIGHT_PUNCH, 0x46u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_punch(1u, MEDIUM_PUNCH, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_punch(2u, HEAVY_PUNCH, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(deejay_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A crouching kick by its strength (0x097564). 'sound_id' the jump table entry, then the sound id (the original's
   D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the
   original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void deejay::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_light(LIGHT_KICK, 0x48u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_kick(1u, MEDIUM_KICK, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_kick(2u, HEAVY_KICK, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(deejay_crouch_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching light punch or kick (the original's two copies): action step 0, its chain bytes (no near
   range, attack_button, anim_group) and its sound. 'sound_id' the sound request word (the original's D1).
   'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the original's
   D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void deejay::crouch_light(uint16_t attack_button, uint8_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.near_range_high = 0u;
	my.near_range_low = 0u;
	my.attack_button_high = attack_button >> 8;
	my.attack_button_low = (uint8_t)attack_button;
	my.normal_anim_group = anim_group;
	player->action_step = 0u;
	my.near_action_step = 0u;
	cycles(110);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The crouching medium or heavy punch (the original's two copies): its chain bytes (attack_button, animation
   group 0x46), its action step and its sound (variant step). 'sound_id' the sound request word (the original's D1).
   'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the original's
   D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void deejay::crouch_punch(uint8_t step, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = attack_button >> 8;
	my.attack_button_low = (uint8_t)attack_button;
	my.near_range_high = 0u;
	my.near_range_low = 0u;
	my.normal_anim_group = 0x46u;
	player->action_step = step;
	cycles(94);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The crouching medium or heavy kick (the original's two copies): as the punch's, animation group 0x48 (its
   writes in their own order). 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request
   pan word (the original's D2). 'third' the sound request third word (the original's D3). 'kept_pointer' the pointer
   the sound request keeps (the original's A4). */
void deejay::crouch_kick(uint8_t step, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.near_range_high = 0u;
	my.near_range_low = 0u;
	my.attack_button_high = attack_button >> 8;
	my.attack_button_low = (uint8_t)attack_button;
	my.normal_anim_group = 0x48u;
	player->action_step = step;
	cycles(94);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping punch by its strength (0x097604), light attack cleared. 'anim_loader' the caller's A4, handed on to
   the sound request. 'sound_id' the jump table entry, then the sound id (the original's D1). 'loader_facing' the
   sound request pan word (the original's D2). 'third' the sound request third word (the original's D3). */
void deejay::jump_punch_pick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_jump_punch_pick_table[strength / 2u]);
	cycles(56);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_normal(0x4Au, 0u, anim_loader, sound_id, loader_facing, third);
		return;
	case STRENGTH_MEDIUM:
		jump_normal(0x4Au, 1u, anim_loader, sound_id, loader_facing, third);
		return;
	case STRENGTH_HEAVY:
		jump_normal(0x4Au, 2u, anim_loader, sound_id, loader_facing, third);
		return;
	default:
		invalid_jump(deejay_jump_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A jumping kick by its strength (0x09761A), light attack cleared. 'anim_loader' the caller's A4, handed on to
   the sound request. 'sound_id' the jump table entry, then the sound id (the original's D1). 'loader_facing' the
   sound request pan word (the original's D2). 'third' the sound request third word (the original's D3). */
void deejay::jump_kick_pick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, deejay_jump_kick_pick_table[strength / 2u]);
	cycles(56);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_light_kick(anim_loader, sound_id, loader_facing, third);
		return;
	case STRENGTH_MEDIUM:
		jump_normal(0x4Cu, 1u, anim_loader, sound_id, loader_facing, third);
		return;
	case STRENGTH_HEAVY:
		jump_normal(0x4Cu, 2u, anim_loader, sound_id, loader_facing, third);
		return;
	default:
		invalid_jump(deejay_jump_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A jumping normal (the original's five copies): its animation group and action step (3 on when jumping
   across, attack_step_skip_moving) and its sound (variant step). 'anim_loader' the animation loader address, handed
   on (the original's A4). 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request pan
   word (the original's D2). 'third' the sound request third word (the original's D3). */
void deejay::jump_normal(uint8_t anim_group, uint8_t step, uint32_t anim_loader, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	my.normal_anim_group = anim_group;
	player->action_step = step;
	cycles(50);
	attack_step_skip_moving();
	cycles(14);
	sound_req_variant(step, player, sound_id, sound_pan, third, anim_loader);
}

/* The jumping light kick: as a jumping normal (group 0x4C, step 0), and with down held while jumping across,
   action step 6. 'anim_loader' the animation loader address, handed on (the original's A4). 'sound_id' the sound
   request word (the original's D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound
   request third word (the original's D3). */
void deejay::jump_light_kick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	my.normal_anim_group = 0x4Cu;
	player->action_step = 0u;
	cycles(50);
	attack_step_skip_moving();
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles((player->vel_x == 0u) ? 22 : 20);
		if (player->vel_x != 0u)
		{
			player->action_step = 6u;
			cycles(16);
		}
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, anim_loader);
}

/* Moves the action step on by 3 (the moving jump's normals) when the player is moving across. */
void deejay::attack_step_skip_moving(void)
{
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step += 3u;
		cycles(16);
	}
	cycles(16);
}

/* The normal attack's state (player_states' row 15): outside the hit freeze, by the action mode (0x0976D8).
   'mode_word' the word whose high byte the mode index keeps (the original's D0). 'group_word' the jump table entry,
   then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the
   original's D4). */
void deejay::normal_state(uint16_t mode_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t mode = (uint16_t)((mode_word & ~0xFFu) | p_player->action_mode);
	set_low_word(group_word, deejay_normal_state_table[(int16_t)mode / 2]);
	cycles(40);
	switch (mode)
	{
	case ACTION_STAND:
		normal_stand(mode, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(mode, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_state_table_ADDRESS + (int16_t)group_word);
	}
}

/* A standing normal by the action phase (0x0976E8). 'group_word' the jump table entry, then the animation group in
   its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's D4). */
void deejay::normal_stand(uint16_t mode, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(group_word, deejay_normal_stand_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(phase, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(phase, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_stand_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching normal by the action phase (0x0976F8). 'group_word' the jump table entry, then the animation group in
   its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's D4). */
void deejay::normal_crouch(uint16_t mode, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(group_word, deejay_normal_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(phase, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(phase, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_crouch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A standing punch by its action step (0x09770A): the six normals, or the punch throw. 'group_word' the jump table
   entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on
   (the original's D4). */
void deejay::normal_stand_punch(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, deejay_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * NORMAL_THROW:
		punch_throw(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_stand_punch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A standing kick by its action step (0x097726): the six normals, or the kick throw. 'group_word' the jump table
   entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on
   (the original's D4). */
void deejay::normal_stand_kick(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, deejay_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * NORMAL_THROW:
		kick_throw(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_stand_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching punch by its action step (0x097742): the three normals. 'group_word' the jump table entry, then the
   animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's
   D4). */
void deejay::normal_crouch_punch(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, deejay_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_crouch_punch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching kick by its action step (0x097756): the light and medium normals, or the slide. 'group_word' the jump
   table entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word
   handed on (the original's D4). */
void deejay::normal_crouch_kick(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, deejay_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 2 * SLIDE:
		slide_kick(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
		normal_plain(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_crouch_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* The slide (the crouching heavy kick) by its substate (0x097768). 'group_word' the jump table entry, then the frame
   or sound word (the original's D1). 'frames_left' the sound request third word, handed on (the original's D3).
   'throw_reach' the throw reach word handed on (the original's D4). */
void deejay::slide_kick(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, deejay_slide_kick_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t ignored = 0;
	switch (substate)
	{
	case SLIDE_START:
		deejay(p_player).slide_start(p_player->substate, group_word, loader_facing, frames_left, ignored, anim_loader);
		return;
	case SLIDE_STOP:
		loader_facing = deejay(p_player).slide_kick_stop(group_word, anim_loader);
		return;
	case SLIDE_END:
		slide_kick_end(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_slide_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* Starts the slide (the human's and the computer's copies; step the substate, or the state variant for the
   computer's): steps on, slides at 0x700 slowing by 0x80 the way he faces, starts the animation (group 0x48 by
   the action step) and requests its sound (0x1A30195) on the side he faces from. A0 set_animation's (the
   human's caller drops it). 'sound_id' the sound request word (the original's D1). 'third' the sound request third
   word (the original's D3). */
void deejay::slide_start(uint8_t &step, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	step += 2u;
	player->vel_x = 0x700;
	player->accel_x = 0x80;
	cycles((player->facing != FACING_LEFT) ? 70 : 68);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x48u;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	const uint8_t side = player->facing ^ 1u;
	sound_id = 0x1A30195u;
	set_low_word(third, 0xA0u);
	cycles(50);
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
}

/* SLIDE_STOP: friction until he stops (then steps on, one frame left), animating on the animation's unmarked
   frames; off the ground, the plain jump's fall (jump_plain_clear_entry). 'frame_slot' the frame word the animation
   advance leaves (the original's D1). Returns the facing word (the original's D2), cleared, then as the friction and
   the fall leave it. */
uint32_t deejay::slide_kick_stop(uint32_t &frame_slot, uint32_t &anim_loader)
{
	uint32_t loader_facing = 0;
	bool grounded = false;
	uint32_t anim_record = 0;
	cycles(18);
	apply_friction_x_stop(frame_slot, loader_facing, grounded);
	cycles(20);
	pos_y_floor_clamp(grounded);
	cycles(grounded ? 10 : 8);
	if (grounded)
	{
		cycles((player->vel_x == 0u) ? 22 : 20);
		if (player->vel_x == 0u)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_slot, anim_record);
		}
		else
		{
			cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
			if ((uint8_t)player->anim_frame != 0u)
				cycles(16);
			else
			{
				cycles(10);
				anim::advance(player, frame_slot, anim_record);
			}
		}
	}
	else
	{
		cycles(12);
		jump_plain_clear_entry(frame_slot, loader_facing, anim_record, anim_loader);
	}
	return loader_facing;
}

/* SLIDE_END: a copy of slide_move_end (at its own addresses, one of its charges 12 cycles there in place of
   10): animates, and at the animation's end goes back to the crouch, the computer's (its attack and projectile
   requests cleared) or the human's. 'frame_word' the jump table entry, then the frame word the animation advance
   leaves (the original's D1). 'frames_left' the sound request third word, handed on (the original's D3).
   'throw_reach' the throw reach word handed on (the original's D4). */
void deejay::slide_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(12);
	cycles((p_player->human_controlled == 0u) ? 22 : 20);
	if (p_player->human_controlled == 0u)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(12);
	loader_facing = human_neutral_crouch(frame_word, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* A plain normal by its substate (0x0977FC): its start, then its animation. 'group_word' the jump table entry, then
   the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the
   original's D4). */
void deejay::normal_plain(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, deejay_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = deejay(p_player).normal_start(substate, group_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_normal_plain_table_ADDRESS + (int16_t)group_word);
	}
}

/* NORMAL_START: a copy of action_phase_animation_start (at its own addresses, with its own table): steps on and
   starts the animation of the group the table holds for the action mode doubled plus the action phase, by the
   action step. 'group_word' the animation group, left in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). 'substate_word' the word whose high byte the table index keeps
   (the original's D0). */
uint32_t deejay::normal_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t index = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = deejay_normal_action_phase_animation_start_anim_group[(int16_t)index / 2];
	uint32_t anim_index = player->action_step;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* NORMAL_ANIMATE (a copy of old_fei::normal_plain_animate, at its own addresses): at the animation's
   end back to neutral; on its marked frames a light normal chains: its button (attack_button) pressed again, while
   player_stand_checks lets it, starts it again, counted, with the opponent's byte 0x4A cleared and its sound, its
   action step near_action_step beyond near_range; with no chain, the light kick's button takes the punch buttons off
   the input and the player goes to his neutral pose's handler (neutral_handlers). 'frame_word' the jump table entry,
   then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation
   loader may leave (the original's D2). 'throw_reach' the throw reach word handed on (the original's D4).
   'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles((player->deejay.light_attack == 0u) ? 22 : 20);
	if (player->deejay.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	const uint16_t button = ((uint32_t)player->deejay.attack_button_high << 8u) | player->deejay.attack_button_low;
	const uint16_t pressed = ~player->prev_input & player->curr_input & button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool standing = player_methods(player).player_stand_checks();
	cycles(standing ? 10 : 8);
	if (standing)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		const uint16_t range = ((uint32_t)player->deejay.near_range_high << 8u) | player->deejay.near_range_low;
		cycles((player->x_gap < range) ? 34 : 32);
		if (player->x_gap >= range)
		{
			player->action_step = player->deejay.near_action_step;
			cycles(20);
		}
		anim_loader = deejay(player).normal_animation_start(frame_word, loader_facing, ignored);
		return;
	}
	const uint16_t attack_button = ((uint32_t)player->deejay.attack_button_high << 8u) | player->deejay.attack_button_low;
	cycles((attack_button != LIGHT_KICK) ? 26 : 24);
	if (attack_button == LIGHT_KICK)
	{
		player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(30);
	}
	cycles(12);
	set_low_word(frame_word, neutral_handlers[player->neutral_pose / 2u]);
	cycles(44);
	switch (player->neutral_pose)
	{
	case 0:
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 4:
		state_decide_chain(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		return;
	case 8:
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 10:
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		return;
	default:
		/* (and pose 14's handler, 0x079886, which the original's table holds but this never reaches) */
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the normal's animation: the group normal_anim_group by the action step (a copy of
   fei::normal_anim_group_start, at its own addresses). 'group_word' the jump table entry, then the
   animation group in its low word (the original's D1). */
uint32_t deejay::normal_animation_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	uint32_t anim_group = my.normal_anim_group;
	uint32_t anim_index = player->action_step;
	cycles(34);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The punch throw by its substate (0x0978AE). 'group_word' the jump table entry, then the animation group in its low
   word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'frames_left' the sound request third word, handed on (the original's D3). 'throw_reach' the throw reach word
   handed on (the original's D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::punch_throw(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, deejay_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t ignored = 0;
	switch (substate)
	{
	case PUNCH_THROW_START:
		deejay(p_player).punch_throw_start(group_word, loader_facing, anim_loader);
		return;
	case PUNCH_THROW_HIT:
		deejay(p_player).punch_throw_hit(group_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		return;
	case PUNCH_THROW_RECOVER:
		punch_throw_recover(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_punch_throw_table_ADDRESS + (int16_t)group_word);
	}
}

/* PUNCH_THROW_START: steps on, turns round (facing and its latch) unless back is held, and starts the throw's
   animation (group 0x42 by the action step). 'group_word' the animation group, left in its low word (the original's
   D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void deejay::punch_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 46 : 44);
	if (back == 0u)
	{
		player->facing_latch ^= 1u;
		player->facing ^= 1u;
		cycles(40);
	}
	uint32_t anim_index = player->action_step;
	group_word = 0x42u;
	cycles(26);
	set_animation(player, anim_index, group_word, loader_facing, ignored, anim_loader, negative);
}

/* PUNCH_THROW_HIT (and the computer's punch throws'): on the animation's marked frame steps on, requests the
   throw's sound (0x1B301B2) and hits the opponent (reaction 0, D2 0xB) from his side; otherwise animates. A0
   the animation record (the human's caller drops it). 'work' the frame word, the sound id, then the hit side (the
   original's D1). 'sound_pan' the sound pan, then the hit class (0xB) (the original's D2). 'anim_record' the
   animation record address (the original's A0). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void deejay::punch_throw_hit(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	work = 0x1B301B2u;
	cycles(46);
	sound_req_player_saved(player, work, sound_pan, third, anim_loader);
	set_low_byte(work, player->facing);
	sound_pan = 0xBu;
	cycles(38);
	work ^= 1u;
	hit_apply(0u, work, sound_pan, damage, anim_record, anim_loader);
}

/* PUNCH_THROW_RECOVER: animates, and at the animation's end turns back round and goes back to neutral. 'frame_word'
   the jump table entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). */
void deejay::punch_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int8_t)(p_player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(p_player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	p_player->facing ^= 1u;
	cycles(30);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The kick throw by its substate (0x097920). 'group_word' the jump table entry, then the animation group in its low
   word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'frames_left' the sound request third word, handed on (the original's D3). 'throw_reach' the throw reach word
   handed on (the original's D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::kick_throw(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, deejay_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t ignored = 0;
	switch (substate)
	{
	case KICK_THROW_START:
		deejay(p_player).kick_throw_start(group_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_HOLD:
		deejay(p_player).kick_throw_hold(group_word, loader_facing, frames_left, ignored, anim_loader);
		return;
	case KICK_THROW_HIT:
		deejay(p_player).kick_throw_hit(group_word, loader_facing, throw_reach, ignored, anim_loader);
		return;
	case KICK_THROW_RECOVER:
		kick_throw_recover(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_kick_throw_table_ADDRESS + (int16_t)group_word);
	}
}

/* KICK_THROW_START: steps on, turns round unless back is held, starts the throw's animation (group 0x44 by the
   action step) and holds the opponent at once. 'group_word' the animation group (0x44), handed on (the original's
   D1). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::kick_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 46 : 44);
	if (back == 0u)
	{
		player->facing_latch ^= 1u;
		player->facing ^= 1u;
		cycles(40);
	}
	uint32_t anim_index = player->action_step;
	group_word = 0x44u;
	cycles(34);
	set_animation(player, anim_index, group_word, loader_facing, ignored, anim_loader, negative);
	kick_throw_hold(group_word, loader_facing, third, ignored_2, anim_loader);
}

/* KICK_THROW_HOLD (and the computer's kick throws'): animates; at the animation's end steps on, puts him on the
   ground and requests the throw's sound (0x1B301B2); otherwise holds him at the held pose's offset from the
   opponent (the table at deejay_kick_throw_hold_data_2, by the opponent's character), mirrored when he faces
   right. A0 the animation record, then the opponent (the human's caller drops it). 'work' the frame word, the sound
   id, then the held offset (the original's D1). 'position' the sound pan, then the held position coordinate (the
   original's D2). 'anim_record' the animation record address (the original's A0). */
void deejay::kick_throw_hold(uint32_t &work, uint32_t &position, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->pos_y = stage_ground_y;
		cycles(58);
		work = 0x1B301B2u;
		sound_req_player_saved(player, work, position, third, kept_pointer);
		return;
	}
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	anim_record = address_of(opponent);
	const uint32_t offsets_by_character = deejay_kick_throw_hold_data_2;
	const uint32_t offsets = offsets_by_character + (int16_t)mem_read16(offsets_by_character + (int16_t)((int8_t)opponent->character * 2u));
	const uint16_t pose = (uint16_t)((uint32_t)ANIM_RECORD(player->anim_ptr)->held_pose << 3);
	set_low_word(work, mem_read16(offsets + pose));
	cycles((player->facing == FACING_LEFT) ? 166 : 164);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(work, 0u - work);
		cycles(4);
	}
	set_low_word(position, opponent->pos_x);
	set_low_word(position, position - work);
	player->pos_x = position;
	set_low_word(work, mem_read16(offsets + 2u + pose));
	set_low_word(position, opponent->pos_y);
	set_low_word(position, position - work);
	player->pos_y = position;
	cycles(86);
}

/* KICK_THROW_HIT (and the computer's kick throws'): on the animation's marked frame steps on and hits the
   opponent (reaction 0, D2 0xB) from his side; otherwise animates. A0 the animation record (the human's caller
   drops it). 'work' the frame word, then the hit side (the original's D1). 'hit_class' the hit class (0xB) (the
   original's D2). 'anim_record' the animation record address (the original's A0). */
void deejay::kick_throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(work, player->facing);
	work ^= 1u;
	cycles(54);
	hit_class = 0xBu;
	hit_apply(0u, work, hit_class, damage, anim_record, effect_object);
}

/* KICK_THROW_RECOVER: animates, and at the animation's end requests the pair's sound and goes back to neutral.
   'frame_word' the jump table entry, then the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'frames_left' the sound
   request third word, handed on (the original's D3). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void deejay::kick_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int8_t)(p_player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(p_player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(18);
	sound_req_pair(p_player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The special move's state (player_states' row 15, player_arm_special's): the special by its id (0x0979F6).
   'frame_word' the jump table entry, then the frame word the animation advance leaves (the original's D1). 'third'
   the sound request third word (the original's D3). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void deejay::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->deejay.special_id);
	set_low_word(frame_word, deejay_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case SOBAT_CARNIVAL:
		sobat_carnival(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case JACKKNIFE_MAXIMUM:
		jackknife_maximum(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DOUBLE_ROLLING_SOBAT:
		double_rolling_sobat(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case MACHINE_GUN_UPPER:
		machine_gun_upper(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case AIR_SLASHER:
		air_slasher(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* In the hit freeze, counts it down and the move waits (true); false outside it. */
bool deejay::hitfreeze_wait(void)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		return true;
	}
	return false;
}

/* The Sobat Carnival (and the computer's, cpu_sobat_carnival, the same table at its own address): outside the
   hit freeze, by its substate (0x097A18): the super's start and freeze, then four rolling kicks, each a hop
   and its landing, and the recovery. 'frame_word' the jump table entry, then the frame word the animation advance
   leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). */
void deejay::sobat_carnival(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_sobat_carnival_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SUPER_START:
		deejay(p_player).sobat_carnival_start(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_FREEZE:
		deejay(p_player).sobat_carnival_unfreeze();
		return;
	case SUPER_LAND_1:
	case SUPER_LAND_2:
	case SUPER_LAND_3:
		landing_clamp_land(p_player, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_HOP_2:
		deejay(p_player).sobat_carnival_hop(0x500u, 0x400u, 0x12u, frame_word, anim_record);
		return;
	case SUPER_HOP_3:
		deejay(p_player).sobat_carnival_third_hop(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_HOP_4:
		deejay(p_player).sobat_carnival_hop(0x400u, 0x300u, 0x10u, frame_word, anim_record);
		return;
	case SUPER_LAND_4:
		deejay(p_player).sobat_carnival_last_land(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_RECOVER:
		anim::advance_then_neutral_on_sign(frame_word, loader_facing, third, throw_reach, anim_record, kept_pointer, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(deejay_sobat_carnival_table_ADDRESS + (int16_t)frame_word);
	}
}

/* SUPER_START (the human's and the computer's copies): steps on, sets the hit freezes (6 his, 8 the
   opponent's), jumps at 0x500 across and 0x400 up the way he faces, starts animation 0 of group 0x56, locks the
   action and starts the super's effect. 'sound_id' the sound request word (the original's D1). 'kept_pointer' the
   pointer the sound request keeps (the original's A4). */
void deejay::sobat_carnival_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	player->vel_x = 0x500;
	player->vel_y = 0x400;
	player->accel_x = 0x12;
	player->accel_y = 0xA0;
	cycles((player->facing != FACING_LEFT) ? 134 : 132);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = 0u;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, ignored, negative);
	player->action_lock = 1u;
	cycles(28);
	super_effect_start(player, sound_id, loader_facing, third, kept_pointer);
}

/* SUPER_FREEZE (the human's and the computer's copies of honda::oni_muso_release_lock, at their own addresses):
   once the super's freeze lets go (hold_gate), steps on, unlocks the action and starts the sprite trails. */
void deejay::sobat_carnival_unfreeze(void)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		player->sprite_trails = 1u;
		cycles(48);
	}
	cycles(16);
}

/* SUPER_HOP_2 and SUPER_HOP_4 (the human's and the computer's copies): animates, and on the animation's marked
   frame steps on and hops (vel_x across the way he faces, slowing by accel_x; vel_y up, falling by 0xA0).
   'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record
   the advance goes on to (the original's A0). */
void deejay::sobat_carnival_hop(uint16_t vel_x, uint16_t vel_y, uint16_t accel_x, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->vel_x = vel_x;
		player->vel_y = vel_y;
		player->accel_x = accel_x;
		player->accel_y = 0xA0;
		cycles((player->facing != FACING_LEFT) ? 118 : 116);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* SUPER_HOP_3 (the human's and the computer's copies): animates, and on the animation's marked frame steps on,
   hops at 0x600 across and 0x300 up and requests its sound (0x1BD01BC); otherwise animates once more. 'work' the
   frame word, then the sound id (the original's D1). */
void deejay::sobat_carnival_third_hop(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	player->vel_x = 0x600;
	player->vel_y = 0x300;
	player->accel_x = 0x10;
	player->accel_y = 0xA0;
	cycles((player->facing != FACING_LEFT) ? 118 : 116);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	work = 0x1BD01BCu;
	cycles(22);
	sound_req_player_saved(player, work, sound_pan, third, kept_pointer);
}

/* SUPER_LAND_4 (the human's and the computer's copies): friction; falling onto the floor, steps on, requests the
   landing's sound (0x1BF01BE), leaves the air with one frame left and animates; animates until the animation's
   end otherwise. 'work' the floor gap, the sound id and the frame word in turn (the original's D1). */
void deejay::sobat_carnival_last_land(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool above = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			work = 0x1BF01BEu;
			cycles(46);
			sound_req_player_saved(player, work, sound_pan, third, kept_pointer);
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(32);
			cycles(10);
			anim::advance(player, work, anim_record);
			return;
		}
	}
	cycles((int8_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int8_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	cycles(16);
}

/* The Jackknife Maximum: outside the hit freeze, by its substate (0x097C44). 'frame_word' the jump table entry, then
   the frame word the animation advance leaves (the original's D1). 'third' the sound request third word (the
   original's D3). 'throw_reach' the throw reach word handed on (the original's D4). */
void deejay::jackknife_maximum(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_jackknife_maximum_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case JACKKNIFE_START:
		anim_loader = deejay(p_player).jackknife_maximum_start(frame_word, loader_facing, anim_record);
		return;
	case JACKKNIFE_TAKEOFF:
		deejay(p_player).jackknife_maximum_takeoff(false, substate, frame_word, anim_record);
		return;
	case JACKKNIFE_LAND:
		deejay(p_player).jackknife_maximum_land(frame_word, anim_record);
		return;
	case JACKKNIFE_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(deejay_jackknife_maximum_table_ADDRESS + (int16_t)frame_word);
	}
}

/* JACKKNIFE_START: steps on, not yet falling, his hit freeze 0xA, and starts the animation of group 0x54 by the
   strength. 'group_word' the jump table entry, then the animation group in its low word
   (the original's D1). */
uint32_t deejay::jackknife_maximum_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	my.jackknife_maximum_falling = 0u;
	player->hitfreeze_self = 0xAu;
	uint32_t anim_index = my.jackknife_maximum_strength >> 1;
	uint32_t anim_group = 0x54u;
	cycles(86);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* JACKKNIFE_TAKEOFF (the human's and the computer's copies, cpu: the strength the action_anim_sel and the
   computer's tables): on the animation's unmarked frame steps on and takes off with the strength's velocities
   and accelerations (the way he faces across), then animates. 'frame_word' the frame word the animation's advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'substate_word' the word whose high byte the table index keeps (the original's D0). */
void deejay::jackknife_maximum_takeoff(bool cpu, uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint8_t strength = cpu ? player->action_anim_sel : my.jackknife_maximum_strength;
		const uint16_t offset = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | strength) << 2);
		const int index = (int16_t)offset / 2;
		player->vel_x = (cpu ? deejay_cpu_phase_6_takeoff_vel_x : deejay_jackknife_maximum_takeoff_vel_x)[index];
		player->accel_x = (cpu ? deejay_cpu_phase_6_takeoff_accel_x : deejay_jackknife_maximum_takeoff_accel_x)[index];
		player->vel_y = (cpu ? deejay_cpu_phase_6_takeoff_vel_y : deejay_jackknife_maximum_takeoff_vel_y)[index];
		player->accel_y = (cpu ? deejay_cpu_phase_6_takeoff_accel_y : deejay_jackknife_maximum_takeoff_accel_y)[index];
		cycles((player->facing != FACING_LEFT) ? 164 : 162);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* JACKKNIFE_LAND (the human's and the computer's copies): friction; falling onto the floor, steps on and leaves
   the air with one frame left; on the animation's marked frames, falls faster (accel_y 0x60) once; animates.
   'frame_word' the frame word the animation's advance leaves, or the floor gap (the original's D1). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void deejay::jackknife_maximum_land(uint32_t &frame_word, uint32_t &anim_record)
{
	bool above = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(58);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((my.jackknife_maximum_falling != 0u) ? 22 : 20);
	if (my.jackknife_maximum_falling == 0u)
	{
		player->accel_y = 0x60;
		my.jackknife_maximum_falling = 1u;
		cycles(32);
	}
	cycles(16);
}

/* The Double Rolling Sobat (and the computer's, cpu_rolling_sobat, with its own table): outside the hit freeze,
   by its substate (0x097D22): the first rolling kick and its landing, the second (not for the light one) and its
   landing, the light one's end, and the recovery. 'frame_word' the jump table entry, then the frame word the
   animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::double_rolling_sobat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_double_rolling_sobat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ROLLING_START:
		anim_loader = deejay(p_player).double_rolling_sobat_start(substate, frame_word, loader_facing, third, anim_record);
		return;
	case ROLLING_LAND:
		landing_clamp_land(p_player, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_SECOND:
		deejay(p_player).double_rolling_sobat_second(false, substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_SECOND_LAND:
		deejay(p_player).double_rolling_sobat_second_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_LANDED:
		deejay(p_player).double_rolling_sobat_landed(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		anim::advance_then_neutral_on_sign(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(deejay_double_rolling_sobat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* ROLLING_START: steps on, jumps with the strength's velocities and accelerations (the way he faces across) and
   starts the animation of group 0x50 by the strength; but for the light one, requests its sound (0x1BD01BC).
   'substate_word' the word whose high byte the table index keeps (the original's D0). 'work' the animation group,
   then the sound id (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_loader' the animation loader address, handed on (the original's A4). */
uint32_t deejay::double_rolling_sobat_start(uint16_t substate_word, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	const uint16_t offset = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | my.double_rolling_sobat_strength) << 2);
	player->vel_x = deejay_double_rolling_sobat_start_vel_x[(int16_t)offset / 2];
	player->accel_x = deejay_double_rolling_sobat_start_accel_x[(int16_t)offset / 2];
	player->vel_y = deejay_double_rolling_sobat_start_vel_y[(int16_t)offset / 2];
	player->accel_y = deejay_double_rolling_sobat_start_accel_y[(int16_t)offset / 2];
	cycles((player->facing != FACING_LEFT) ? 148 : 146);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	uint32_t anim_index = my.double_rolling_sobat_strength >> 1;
	set_low_word(work, 0x50u);
	cycles(62);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
	cycles((my.double_rolling_sobat_strength == STRENGTH_LIGHT) ? 22 : 20);
	if (my.double_rolling_sobat_strength == STRENGTH_LIGHT)
	{
		cycles(16);
		return anim_loader;
	}
	work = 0x1BD01BCu;
	cycles(22);
	sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	return anim_loader;
}

/* ROLLING_SECOND (the human's and the computer's copies, cpu: the strength the action_anim_sel and the
   computer's table): but for the light one, animates and on the animation's marked frame steps on and jumps
   again with the strength's velocities (A0 the table's address); the light one lands (ROLLING_LANDED, with
   the landing's sound 0x1BF01BE). 'substate_word' the word whose high byte the table index keeps (the original's
   D0). 'work' the frame word, then the sound id (the original's D1). 'anim_record' the animation record address (the
   original's A0). */
void deejay::double_rolling_sobat_second(bool cpu, uint16_t substate_word, uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const auto strength = [&]() -> uint8_t { return cpu ? player->action_anim_sel : my.double_rolling_sobat_strength; };

	cycles((strength() != STRENGTH_LIGHT) ? 22 : 24);
	if (strength() != STRENGTH_LIGHT)
	{
		cycles(18);
		anim::advance(player, work, anim_record);
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->substate += 2u;
			player->air_state = 1u;
			const uint32_t offset = (uint32_t)(int16_t)(uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | strength()) << 2);
			if (cpu)
			{
				anim_record = deejay_cpu_kick_sub_4_data_ADDRESS;
				player->vel_x = TABLE16(deejay_cpu_kick_sub_4_data, offset);
				player->accel_x = TABLE16(deejay_cpu_double_rolling_sobat_kick_accel_x, offset);
				player->vel_y = TABLE16(deejay_cpu_double_rolling_sobat_kick_vel_y, offset);
				player->accel_y = TABLE16(deejay_cpu_double_rolling_sobat_kick_accel_y, offset);
			}
			else
			{
				anim_record = deejay_double_rolling_sobat_sub_4_data_ADDRESS;
				player->vel_x = TABLE16(deejay_double_rolling_sobat_sub_4_data, offset);
				player->accel_x = TABLE16(deejay_double_rolling_sobat_kick_accel_x, offset);
				player->vel_y = TABLE16(deejay_double_rolling_sobat_kick_vel_y, offset);
				player->accel_y = TABLE16(deejay_double_rolling_sobat_kick_accel_y, offset);
			}
			cycles((player->facing != FACING_LEFT) ? 172 : 170);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
		}
		cycles(16);
		return;
	}
	player->substate = ROLLING_LANDED;
	work = 0x1BF01BEu;
	cycles(46);
	sound_req_player_saved(player, work, sound_pan, third, kept_pointer);
	cycles(10);
	if (cpu)
		cpu_rolling_sobat_landed(work, sound_pan, anim_record, kept_pointer);
	else
		double_rolling_sobat_landed(work, sound_pan, anim_record, kept_pointer);
}

/* ROLLING_SECOND_LAND (the human's and the computer's copies): friction; falling onto the floor, goes to the
   recovery (ROLLING_RECOVER), requests the landing's sound (0x1BF01BE), leaves the air with one frame left and
   animates; animates until the animation's end otherwise. 'work' the floor gap, the sound id and the frame word in
   turn (the original's D1). */
void deejay::double_rolling_sobat_second_land(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool above = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate = ROLLING_RECOVER;
			work = 0x1BF01BEu;
			cycles(46);
			sound_req_player_saved(player, work, sound_pan, third, kept_pointer);
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(32);
			cycles(10);
			anim::advance(player, work, anim_record);
			return;
		}
	}
	cycles((int8_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int8_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	cycles(16);
}

/* ROLLING_LANDED: animates, and at the animation's end steps on to the recovery's animation (group 0x50,
   3 standing or 4 with down held). 'work' the frame word, then the animation group (the original's D1).
   'anim_record' the animation record address (the original's A0). */
void deejay::double_rolling_sobat_landed(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	work = 0x50u;
	uint32_t anim_index = 3u;
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 62 : 64);
	if (down != 0u)
	{
		anim_index = 4u;
		cycles(8);
	}
	cycles(10);
	bool negative = false;
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* The Machine Gun Upper: unless he was hit (his life not its backup) or he hit, no hit freeze; then by its
   substate (0x097ED8). 'work' the life, then the jump table entry handed on (the original's D1). 'throw_reach' the
   throw reach word handed on (the original's D4). */
void deejay::machine_gun_upper(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	set_low_word(work, p_player->life);
	cycles((uint16_t)work != p_player->life_backup ? 34 : 32);
	if ((uint16_t)work == p_player->life_backup)
	{
		cycles((p_player->hit_landed != 0u) ? 22 : 20);
		if (p_player->hit_landed == 0u)
		{
			p_player->hitfreeze_counter = 0u;
			cycles(16);
		}
	}
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(work, deejay_machine_gun_upper_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case UPPER_START:
		anim_loader = deejay(p_player).machine_gun_upper_start(substate, work, loader_facing, anim_record);
		return;
	case UPPER_PUNCHING:
		deejay(p_player).machine_gun_upper_punching(work, loader_facing, third, anim_record, anim_loader);
		return;
	case UPPER_RECOVER:
		anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(deejay_machine_gun_upper_table_ADDRESS + (int16_t)work);
	}
}

/* UPPER_START: steps on, no presses nor stage yet; the strength's presses per stage (the table at 0x097F30, four
   bytes a strength) with the first stage's, the press window's length and the loops of each stage (the
   tables by the strength), and the animation of group 0x4E by the strength. 'substate_word'
   the word whose high byte the table index keeps (the original's D0). 'group_word' the jump table entry, then the
   animation group in its low word (the original's D1). */
uint32_t deejay::machine_gun_upper_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	my.machine_gun_upper_presses = 0u;
	my.machine_gun_upper_stage = 0u;
	my.machine_gun_upper_stage_done = 0u;
	const uint16_t strength_x2 = (uint16_t)(((substate_word & ~0xFFu) | my.machine_gun_upper_strength) * 2u);
	const uint32_t press_table = 0x97F30u + (int16_t)strength_x2;
	my.machine_gun_upper_press_table = press_table;
	my.machine_gun_upper_presses_needed = DATA8(press_table);
	const uint16_t index = (uint16_t)((strength_x2 & ~0xFFu) | ((uint8_t)strength_x2 >> 2));
	my.machine_gun_upper_press_window_length = deejay_machine_gun_upper_start_machine_gun_upper_press_window_length[(int16_t)index];
	my.machine_gun_upper_loops_left = deejay_machine_gun_upper_start_machine_gun_upper_loops_left[(int16_t)index];
	my.machine_gun_upper_loops = my.machine_gun_upper_loops_left;
	my.machine_gun_upper_press_window = my.machine_gun_upper_press_window_length;
	uint32_t anim_index = my.machine_gun_upper_strength >> 1;
	uint32_t anim_group = 0x4Eu;
	cycles(256);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* UPPER_PUNCHING: at the round's end (its timer out or a winner), the finishing upper; off the ground the plain
   jump's fall. Otherwise each punch pressed within the press window counts (the stage done at its presses, the
   window started again); at each animation loop's end its sound (0x1B901B8), and at the stage's last loop the
   next stage (the third the finishing upper), or with the stage not done the finishing upper once the window
   is out (one more loop while it is not). 'work' the frame word, the sound id and the animation group in turn (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record'
   the animation record address (the original's A0). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void deejay::machine_gun_upper_punching(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer_out = round_timer_expired;
	cycles((timer_out != 0u) ? 22 : 24);
	if (timer_out != 0u)
	{
		machine_gun_upper_finish(false, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
	{
		machine_gun_upper_finish(false, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(20);
	bool grounded = false;
	pos_y_floor_clamp(grounded);
	cycles(grounded ? 10 : 8);
	if (!grounded)
	{
		cycles(12);
		jump_plain_clear_entry(work, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles((my.machine_gun_upper_stage_done != 0u) ? 22 : 20);
	if (my.machine_gun_upper_stage_done == 0u)
	{
		cycles((my.machine_gun_upper_press_window == 0u) ? 22 : 20);
		if (my.machine_gun_upper_press_window != 0u)
		{
			my.machine_gun_upper_press_window--;
			const uint16_t pressed = ~player->prev_input & player->curr_input & PUNCHES;
			cycles((pressed == 0u) ? 62 : 60);
			if (pressed != 0u)
			{
				my.machine_gun_upper_presses++;
				cycles((my.machine_gun_upper_presses != my.machine_gun_upper_presses_needed) ? 50 : 48);
				if (my.machine_gun_upper_presses == my.machine_gun_upper_presses_needed)
				{
					my.machine_gun_upper_stage_done = 1u;
					cycles(16);
				}
				my.machine_gun_upper_press_window = my.machine_gun_upper_press_window_length;
				cycles(20);
			}
		}
	}
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	work = 0x1B901B8u;
	cycles(30);
	sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	const uint8_t loops_left = my.machine_gun_upper_loops_left;
	my.machine_gun_upper_loops_left = loops_left - 1u;
	cycles((loops_left != 1u) ? 26 : 28);
	if (loops_left != 1u)
	{
		cycles(16);
		return;
	}
	cycles((my.machine_gun_upper_stage_done != 0u) ? 22 : 20);
	if (my.machine_gun_upper_stage_done == 0u)
	{
		cycles((my.machine_gun_upper_press_window == 0u) ? 22 : 20);
		if (my.machine_gun_upper_press_window == 0u)
		{
			machine_gun_upper_finish(false, work, loader_facing, third, anim_record, anim_loader);
			return;
		}
		my.machine_gun_upper_loops_left++;
		cycles(26);
		cycles(16);
		return;
	}
	my.machine_gun_upper_stage++;
	cycles((my.machine_gun_upper_stage == 3u) ? 42 : 40);
	if (my.machine_gun_upper_stage == 3u)
	{
		machine_gun_upper_finish(false, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	my.machine_gun_upper_presses_needed = mem_read8(my.machine_gun_upper_press_table + my.machine_gun_upper_stage);
	my.machine_gun_upper_presses = 0u;
	my.machine_gun_upper_press_window = my.machine_gun_upper_press_window_length;
	my.machine_gun_upper_stage_done = 0u;
	my.machine_gun_upper_loops_left = my.machine_gun_upper_loops;
	set_low_word(work, 0x4Eu);
	uint32_t anim_index = (uint8_t)(((uint32_t)my.machine_gun_upper_stage << 3) + my.machine_gun_upper_strength) >> 1;
	bool negative = false;
	cycles(184);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* The Machine Gun Upper's finishing upper (the human's four copies and the computer's, cpu: the computer's
   table): steps on, starts animation 0xC of group 0x4E at the frame the table gives for the frame he is at,
   installs that frame's record and requests its sound (0x1BB01BA). 'sound_id' the sound request word (the original's D1).
   'record_offset' the frame record offset, then the sound pan (the original's D2). 'frame_record' the address of the
   frame record installed (the original's A0). 'anim_loader' the animation loader address, handed on (the original's
   A4). */
void deejay::machine_gun_upper_finish(bool cpu, uint32_t &sound_id, uint32_t &record_offset, uint32_t &third, uint32_t &frame_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t *frame_offsets = cpu ? deejay_cpu_phase_4_sub_2_data : deejay_machine_gun_upper_sub_2_data;
	set_low_word(record_offset, frame_offsets[(uint8_t)player->anim_frame / 2u]);
	uint32_t anim_index = 0xCu;
	uint32_t anim_group = 0x4Eu;
	cycles(76);
	set_animation(player, anim_index, anim_group, record_offset, ignored, anim_loader, negative);
	frame_record = player->anim_ptr + (int16_t)record_offset;
	cycles(46);
	anim::install_resolved(rom_pointer(frame_record), player);
	sound_id = 0x1BB01BAu;
	cycles(22);
	sound_req_player_saved(player, sound_id, record_offset, third, anim_loader);
}

/* The Air Slasher: outside the hit freeze, by its substate (0x098062). 'frame_word' the jump table entry, then the
   frame word the animation advance leaves (the original's D1). 'anim_loader' the animation loader address, handed on
   (the original's A4). */
void deejay::air_slasher(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_air_slasher_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLASHER_START:
		deejay(p_player).air_slasher_start((uint8_t)substate, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SLASHER_THROW:
		deejay(p_player).air_slasher_throw(false, frame_word, anim_record, anim_loader);
		return;
	case SLASHER_RECOVER:
		air_slasher_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_air_slasher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* SLASHER_START: steps on, starts the animation of group 0x52 (anim_index, the substate's 0) from its start,
   then the shout and the throw. 'sound_id' the sound request word (the original's D1). 'third' the sound request
   third word (the original's D3). */
void deejay::air_slasher_start(uint8_t anim_index, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	cycles(42);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	sound_id = air_slasher_shout(false, loader_facing, third, anim_record, anim_loader);
}

/* The Air Slasher's shout (its sound, 0x1C101C0 or in other regions 0x1C301C2, on the side he faces) and then
   its throw, as the human's and the computer's starts both end; the frame word the throw leaves handed back (the
   original's D1). 'sound_pan' the sound pan (the original's D2). 'third' the sound request third word (the
   original's D3). 'anim_record' the animation record address (the original's A0). 'anim_loader' the animation loader address, handed on (the original's A4). */
uint32_t deejay::air_slasher_shout(bool cpu, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t sound_id = 0x1C101C0u;
	const uint16_t other_region = region;
	cycles((other_region == 0u) ? 34 : 32);
	if (other_region != 0u)
	{
		sound_id = 0x1C301C2u;
		cycles(12);
	}
	set_low_word(third, 0xC0u);
	cycles(26);
	sound_req_by_facing(player, sound_id, sound_pan, third, anim_loader);
	air_slasher_throw(cpu, sound_id, anim_record, anim_loader);
	return sound_id;
}

/* SLASHER_THROW (the human's and the computer's copies, cpu: the variant the action_anim_sel): animates, and on
   the animation's marked frame steps on and throws the Air Slasher (projectile 0x07, at him, his facing, the
   strength its variant, owned by him), then sets the recovery's time (special_param_pick) and animates. 'frame_slot'
   the frame word the animation advance leaves (the original's D1). 'anim_record' the animation record address (the
   original's A0). 'p_object' the projectile (the original's A4). */
void deejay::air_slasher_throw(bool cpu, uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t list_top = 0;

	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
		cycles(16);
	else
	{
		player->substate += 2u;
		cycles(34);
		obj4_alloc(list_top, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = PROJ_AIR_SLASHER_07;
			object->pos_x = player->pos_x;
			object->pos_y = player->pos_y;
			object->facing = player->facing;
			object->variant = cpu ? player->action_anim_sel : my.air_slasher_strength;
			object->owner = address_of(player);
			player->owned_object_ptr = address_of(object);
			cycles(136);
		}
		cycles(20);
		anim_record = special_param_pick();
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
	}
	p_object = object;
}

/* SLASHER_RECOVER (a copy of chun::kikoken_recover, at its own addresses): counts the recovery's time (the high
   byte of speed_select_timer) down, animating, and at its end goes back to neutral. 'frame_word' the jump table
   entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). */
void deejay::air_slasher_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((left - 1u) & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Air Slasher's recovery time by its strength (special_param_index; the computer's in the byte
   machine_gun_upper_loops names) from the table at 0x0981C6, into the high byte of speed_select_timer; the
   table's address handed back (A0). */
uint32_t deejay::special_param_pick(void)
{
	uint16_t strength = my.special_param_index;
	cycles((player->human_controlled != 0u) ? 38 : 36);
	if (player->human_controlled == 0u)
	{
		strength = my.machine_gun_upper_loops;
		cycles(12);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((deejay_special_param_pick_data[strength >> 1] & 0xFFu) << 8u);
	cycles(54);
	return deejay_special_param_pick_data_ADDRESS;
}

/* The computer's attack (cpu_ai's row 15, 0x0B6E36): a normal by the action mode outside the hit freeze, or
   with cpu_move_mode set, a special by the action phase (0x0B7272). 'frame_word' the jump table entry, then the
   frame word the animation advance leaves (the original's D1). 'third' the sound request third word (the original's
   D3). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		if (deejay(p_player).cpu_hitfreeze_wait())
			return;
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, deejay_cpu_table[(int16_t)mode / 2]);
		cycles(40);
		switch (mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(deejay_cpu_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t phase = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, deejay_cpu_dispatch_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case CPU_SOBAT_CARNIVAL:
		cpu_sobat_carnival(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_JACKKNIFE_MAXIMUM:
		cpu_jackknife_maximum(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_AIR_SLASHER:
	case CPU_AIR_SLASHER_2:
		cpu_air_slasher(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_ROLLING_SOBAT:
		cpu_rolling_sobat(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_MACHINE_GUN_UPPER:
		deejay_cpu_machine_gun_upper(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's moves in the hit freeze (true): counts it down, and until its last frame sets the byte
   sobat_carnival_motion_window names to 1; false outside it. */
bool deejay::cpu_hitfreeze_wait(void)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter == 0u)
		return false;
	const uint8_t left = player->hitfreeze_counter;
	player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		my.sobat_carnival_motion_window = 1u;
		cycles(16);
	}
	cycles(16);
	return true;
}

/* The computer's standing normal by the action phase (0x0B6E46). 'frame_word' the jump table entry, then the frame
   word the animation advance leaves (the original's D1). */
void deejay::cpu_stand_normal(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, deejay_cpu_stand_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (0x0B6E56). 'frame_word' the jump table entry, then the frame word
   the animation advance leaves (the original's D1). */
void deejay::cpu_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, deejay_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_punch_light(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_heavy(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch by its substate (0x0B6E68). 'frame_word' the jump table entry, then the frame
   word the animation advance leaves (the original's D1). */
void deejay::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = deejay(p_player).cpu_light_start(false, frame_word, loader_facing, push_scratch, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch's or kick's start: steps on, the far one (action step 1) or within range of
   the opponent (0x2A; the kick's 0x18) the near one (0), its animation (group 0x42; the kick's 0x44) and its sound
   (variant 0). 'group_word' the animation group, then the sound id (the original's D1). 'third' the sound request
   third word (the original's D3). */
uint32_t deejay::cpu_light_start(bool kick, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	const uint16_t range = kick ? 0x18u : 0x2Au;

	player->substate += 2u;
	player->action_step = 1u;
	cycles((player->x_gap >= range) ? 58 : 56);
	if (player->x_gap < range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	set_low_word(group_word, kick ? 0x44u : 0x42u);
	uint32_t anim_index = player->action_step;
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(kick ? 18 : 14);
	sound_req_variant(0u, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's standing medium punch by its substate (0x0B6EA2): the normal, or the punch throw. 'frame_word' the
   jump table entry, then the frame word the animation advance leaves (the original's D1). 'overlap_flag' the overlap
   flag handed on (the original's D4). */
void deejay::cpu_punch_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		deejay(p_player).cpu_normal_or_throw(STRENGTH_MEDIUM, 0x1Du, 0x42u, 0u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		player_methods(p_player).deejay_cpu_punch_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_PUNCH_THROW_HIT:
		deejay(p_player).punch_throw_hit(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_PUNCH_THROW_RECOVER:
		cpu_punch_throw_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy punch by its substate (0x0B6F00): the normal, or the punch throw. 'frame_word' the
   jump table entry, then the frame word the animation advance leaves (the original's D1). 'overlap_flag' the overlap
   flag handed on (the original's D4). */
void deejay::cpu_punch_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		deejay(p_player).cpu_normal_or_throw(STRENGTH_HEAVY, 0x35u, 0x42u, 0u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		player_methods(p_player).deejay_cpu_punch_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_PUNCH_THROW_HIT:
		deejay(p_player).punch_throw_hit(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_PUNCH_THROW_RECOVER:
		cpu_punch_throw_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy punch or kick's start (the original's four copies): without a throw
   try (throw_try) or with the throw not taken (throw_attempt_grounded, throw kind 0 for the punches, 1 for the
   kicks), steps on to the far normal (action step strength + 1) or within near_range of the opponent the near
   one (strength), with its animation (anim_group) and its sound (variant strength / 2); the throw taken, the
   throw's start (CPU_THROW_START, action step NORMAL_THROW, the punches' deejay_cpu_punch_throw_turn or the kicks'
   deejay_cpu_kick_throw_turn). D4's low word only, as the original keeps it. 'group_word' the animation group, then the
   sound id (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'anim_record' the animation record address (the original's A0). 'anim_loader' the animation loader address, handed
   on (the original's A4). */
void deejay::cpu_normal_or_throw(uint8_t strength, uint16_t near_range, uint16_t anim_group, uint32_t throw_kind, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto normal = [&] {
		bool negative = false;
		player->substate += 2u;
		player->action_step = strength + 1u;
		cycles((player->x_gap >= near_range) ? 58 : 56);
		if (player->x_gap < near_range)
		{
			player->action_step = strength;
			cycles(16);
		}
		set_low_word(group_word, anim_group);
		uint32_t anim_index = player->action_step;
		cycles(38);
		set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(strength >> 1, player, group_word, loader_facing, third, anim_loader);
	};

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		normal();
		return;
	}
	uint32_t kind = throw_kind;
	bool not_taken = false;
	cycles(22);
	throw_attempt_grounded(kind, group_word, loader_facing, third, throw_reach, anim_record, anim_loader, not_taken);
	cycles(not_taken ? 10 : 8);
	if (!not_taken)
	{
		player->substate = CPU_THROW_START;
		player->action_step = NORMAL_THROW;
		cycles(42);
		if (throw_kind == 0u)
			deejay_cpu_punch_throw_turn(group_word, loader_facing, anim_record, anim_loader);
		else
			deejay_cpu_kick_throw_turn(group_word, loader_facing, anim_record, anim_loader);
		return;
	}
	normal();
}

/* The computer's punch throw's recovery: animates, and at the animation's end turns back round and picks the
   computer's next move (deejay_cpu_neutral_pick). 'loader_facing' the facing byte the animation loader may leave
   (the original's D2). */
void deejay::cpu_punch_throw_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)(p_player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(p_player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->facing ^= 1u;
	cycles(30);
	loader_facing = 0u;
	deejay_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's standing kick by its strength (0x0B6FAC). 'frame_word' the jump table entry, then the frame word
   the animation advance leaves (the original's D1). */
void deejay::cpu_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, deejay_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_kick_light(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light kick by its substate (0x0B6FBE). 'frame_word' the jump table entry, then the frame
   word the animation advance leaves (the original's D1). */
void deejay::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = deejay(p_player).cpu_light_start(true, frame_word, loader_facing, push_scratch, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium kick by its substate (0x0B6FFA): the normal, or the kick throw. 'frame_word' the
   jump table entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'overlap_flag' the overlap flag handed on (the original's
   D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		deejay(p_player).cpu_normal_or_throw(STRENGTH_MEDIUM, 0x10u, 0x44u, 1u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		player_methods(p_player).deejay_cpu_kick_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HOLD:
		deejay(p_player).kick_throw_hold(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HIT:
		deejay(p_player).kick_throw_hit(frame_word, loader_facing, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_RECOVER:
		cpu_kick_throw_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy kick by its substate (0x0B705A): the normal, or the kick throw. 'frame_word' the
   jump table entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'overlap_flag' the overlap flag handed on (the original's
   D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		deejay(p_player).cpu_normal_or_throw(STRENGTH_HEAVY, 8u, 0x44u, 1u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		player_methods(p_player).deejay_cpu_kick_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HOLD:
		deejay(p_player).kick_throw_hold(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HIT:
		deejay(p_player).kick_throw_hit(frame_word, loader_facing, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_RECOVER:
		cpu_kick_throw_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's kick throw's recovery: animates, and at the animation's end requests the pair's sound and picks
   the computer's next move. 'frame_word' the jump table entry, then the frame word the animation advance leaves (the
   original's D1). */
void deejay::cpu_kick_throw_recover(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((int8_t)(p_player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(p_player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(18);
	sound_req_pair(p_player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	deejay_cpu_neutral_pick(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
}

/* The computer's crouching normal by its substate (0x0B7172): its start, its animation, or the slide. 'frame_word'
   the jump table entry, then the frame word the animation advance leaves (the original's D1). */
void deejay::cpu_crouch_normal(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_crouch_normal_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		deejay(p_player).cpu_crouch_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_CROUCH_SLIDE:
		cpu_slide_kick(substate, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching normal's start: steps on, the action step the strength's (half the
   action_anim_sel) with its sound; the punches' animation (group 0x46) or the kicks' (0x48) by the step, and
   animates; the heavy kick steps on again, to the slide (CPU_CROUCH_SLIDE). 'group_word' the sound id,
   then the animation group (the original's D1). 'third' the sound request third word (the original's D3).
   'anim_record' the animation record address (the original's A0). */
void deejay::cpu_crouch_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	const uint8_t step = player->action_anim_sel >> 1;
	set_low_byte(group_word, step);
	player->action_step = step;
	cycles(74);
	sound_req_variant(step, player, group_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x46u;
	const auto animate = [&] {
		uint32_t anim_index = player->action_step;
		cycles(30);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		cycles(10);
		group_word = anim_group;
		anim::advance(player, group_word, anim_record);
	};
	cycles((player->action_phase == ATTACK_PUNCH) ? 26 : 24);
	if (player->action_phase == ATTACK_PUNCH)
	{
		animate();
		return;
	}
	anim_group = 0x48u;
	cycles((player->action_step != SLIDE) ? 30 : 28);
	if (player->action_step != SLIDE)
	{
		animate();
		return;
	}
	player->substate += 2u;
	cycles(32);
	group_word = anim_group;
}

/* The computer's slide by its state variant (0x0B71BE). 'frame_word' the jump table entry, then the frame word the
   animation advance leaves (the original's D1). */
void deejay::cpu_slide_kick(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, deejay_cpu_slide_kick_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case SLIDE_START:
		deejay(p_player).slide_start(p_player->state_variant, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case SLIDE_STOP:
		loader_facing = deejay(p_player).cpu_slide_kick_stop(frame_word, anim_record);
		return;
	case SLIDE_END:
		cpu_slide_kick_end(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_slide_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's SLIDE_STOP: friction until he stops (then steps on, one frame left), animating on the
   animation's unmarked frames. 'frame_slot' the frame word the animation advance leaves (the original's D1).
   Returns the facing word apply_friction_x_stop leaves, cleared before it (the original's D2). */
uint32_t deejay::cpu_slide_kick_stop(uint32_t &frame_slot, uint32_t &anim_record)
{
	uint32_t loader_facing = 0u;
	bool zero = false;

	cycles(18);
	apply_friction_x_stop(frame_slot, loader_facing, zero);
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x == 0u)
	{
		player->state_variant += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_slot, anim_record);
		return loader_facing;
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return loader_facing;
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	return loader_facing;
}

/* The computer's SLIDE_END (a copy of dictator::cpu_nightmare_recover, at its own addresses): animates, and at the
   animation's end clears the computer's attack and projectile requests and goes back to its crouch (D2 and A4
   cleared). 'frame_word' the jump table entry, then the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record' the animation
   record address (the original's A0). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_slide_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	loader_facing = 0u;
	anim_loader = 0u;
	cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's normal animating (CPU_NORMAL_ANIMATE, 0x0B7236): at the animation's end picks the next move;
   on its marked frames, unless ai_projectile_gate holds it, the substate back to the start and, where
   cpu_stand_checks lets it, the normal again by the action mode (deejay_cpu_table), else the neutral pose's
   handler; otherwise animates. 'frame_word' the jump table entry, then the frame word the animation advance leaves
   (the original's D1). 'anim_record' the animation record address (the original's A0). */
void deejay::cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		deejay_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_word, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->substate = CPU_NORMAL_START;
	cycles(36);
	player_methods(p_player).cpu_stand_checks(ignored, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	const uint16_t mode = p_player->action_mode;
	set_low_word(frame_word, deejay_cpu_table[mode / 2u]);
	cycles(40);
	switch (mode)
	{
	case ACTION_STAND:
		cpu_stand_normal(mode, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		cpu_crouch_normal(mode, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Sobat Carnival: outside the hit freeze, by its substate (0x0B7296), as the human's
   (sobat_carnival) but for its recovery. 'frame_word' the jump table entry, then the frame word the animation
   advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). */
void deejay::cpu_sobat_carnival(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_rolling_sobat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SUPER_START:
		deejay(p_player).sobat_carnival_start(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_FREEZE:
		deejay(p_player).sobat_carnival_unfreeze();
		return;
	case SUPER_LAND_1:
	case SUPER_LAND_2:
	case SUPER_LAND_3:
		landing_clamp_land(p_player, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_HOP_2:
		deejay(p_player).sobat_carnival_hop(0x500u, 0x400u, 0x12u, frame_word, anim_record);
		return;
	case SUPER_HOP_3:
		deejay(p_player).sobat_carnival_third_hop(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_HOP_4:
		deejay(p_player).sobat_carnival_hop(0x400u, 0x300u, 0x10u, frame_word, anim_record);
		return;
	case SUPER_LAND_4:
		deejay(p_player).sobat_carnival_last_land(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SUPER_RECOVER:
		cpu_animate_then_pick(frame_word, loader_facing, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_rolling_sobat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's recovery from the Sobat Carnival and the Double Rolling Sobat (two copies): animates, and at
   the animation's end picks the computer's next move. 'loader_facing' the facing byte the animation loader may leave
   (the original's D2). */
void deejay::cpu_animate_then_pick(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	deejay_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Jackknife Maximum: outside the hit freeze, by its substate (0x0B74C2). 'frame_word' the jump table
   entry, then the frame word the animation advance leaves (the original's D1). */
void deejay::cpu_jackknife_maximum(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_jackknife_maximum_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case JACKKNIFE_START:
		anim_loader = deejay(p_player).cpu_jackknife_start(frame_word, loader_facing, anim_record);
		return;
	case JACKKNIFE_TAKEOFF:
		deejay(p_player).jackknife_maximum_takeoff(true, substate, frame_word, anim_record);
		return;
	case JACKKNIFE_LAND:
		deejay(p_player).jackknife_maximum_land(frame_word, anim_record);
		return;
	case JACKKNIFE_RECOVER:
		cpu_advance_or_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_jackknife_maximum_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's JACKKNIFE_START: steps on, its meter's 9, not yet falling, his hit freeze 0xA, and the
   animation of group 0x54 by the strength (half the action_anim_sel). 'group_word' the jump
   table entry, then the animation group in its low word (the original's D1). */
uint32_t deejay::cpu_jackknife_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(9u);
	my.jackknife_maximum_falling = 0u;
	player->hitfreeze_self = 0xAu;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x54u;
	cycles(70);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's Air Slasher: outside the hit freeze, by its substate (0x0B75AE). 'frame_word' the jump table entry,
   then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void deejay::cpu_air_slasher(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).cpu_hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_air_slasher_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLASHER_START:
		deejay(p_player).cpu_air_slasher_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case SLASHER_THROW:
		deejay(p_player).air_slasher_throw(true, frame_word, anim_record, anim_loader);
		return;
	case SLASHER_RECOVER:
		cpu_air_slasher_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_air_slasher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's SLASHER_START: steps on, its meter's 4, the animation of group 0x52 from its start (its index
   the meter's 4, still in D0: the original's), then the shout and the throw. 'sound_id' the sound request word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the
   sound request third word (the original's D3). */
void deejay::cpu_air_slasher_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t meter_amount = 4u;
	cycles(38);
	super_meter_add(meter_amount);
	uint32_t anim_group = 0x52u;
	cycles(26);
	anim_loader = set_animation_reset(meter_amount, player, anim_group, loader_facing, anim_record);
	sound_id = air_slasher_shout(true, loader_facing, third, anim_record, anim_loader);
}

/* The computer's SLASHER_RECOVER: as the human's (air_slasher_recover), then picks the computer's next move.
   'loader_facing' the facing byte the animation loader may leave (the original's D2). */
void deejay::cpu_air_slasher_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((left - 1u) & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	deejay_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Double Rolling Sobat: outside the hit freeze, by its substate (0x0B765A), as the human's
   (double_rolling_sobat) but for its start, its end and its recovery. 'frame_word' the jump table entry, then the
   frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader
   may leave (the original's D2). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_rolling_sobat(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (deejay(p_player).cpu_hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_sobat_carnival_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ROLLING_START:
		anim_loader = deejay(p_player).cpu_rolling_sobat_start(frame_word, loader_facing, third, anim_record);
		return;
	case ROLLING_LAND:
		landing_clamp_land(p_player, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_SECOND:
		deejay(p_player).double_rolling_sobat_second(true, substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_SECOND_LAND:
		deejay(p_player).double_rolling_sobat_second_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_LANDED:
		deejay(p_player).cpu_rolling_sobat_landed(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		cpu_animate_then_pick(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(deejay_cpu_sobat_carnival_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's ROLLING_START: steps on, its meter's 8, jumps with the strength's velocities and accelerations
   (the action_anim_sel's, the way he faces across) and starts the animation of group 0x50; but for the light
   one, requests its sound (0x1BD01BC). 'work' the animation group, then the sound id (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader address, handed on (the original's A4). */
uint32_t deejay::cpu_rolling_sobat_start(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(8u);
	const uint16_t offset = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = deejay_cpu_rolling_sobat_start_data[offset / 2u];
	player->accel_x = deejay_cpu_kick_start_accel_x[offset / 2u];
	player->vel_y = deejay_cpu_kick_start_vel_y[offset / 2u];
	player->accel_y = deejay_cpu_kick_start_accel_y[offset / 2u];
	cycles((player->facing != FACING_LEFT) ? 132 : 130);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(work, 0x50u);
	cycles(62);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
	cycles((player->action_anim_sel == STRENGTH_LIGHT) ? 22 : 20);
	if (player->action_anim_sel == STRENGTH_LIGHT)
	{
		cycles(16);
		return anim_loader;
	}
	work = 0x1BD01BCu;
	cycles(22);
	sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's ROLLING_LANDED: animates, and at the animation's end steps on to the recovery's animation
   (group 0x50, 3). 'work' the frame word, then the animation group (the original's D1). 'anim_record' the animation
   record address (the original's A0). */
void deejay::cpu_rolling_sobat_landed(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	work = 0x50u;
	uint32_t anim_index = 3u;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's UPPER_START (the Machine Gun Upper's): steps on, its meter's 7, four loops to each stage (counted
   in special_id), the first stage, and the animation of group 0x4E by the strength (half the action_anim_sel).
   'group_word' the jump table entry, then the animation group in its low word (the original's D1). Returns the
   animation loader address (the original's A4). */
uint32_t deejay::cpu_machine_gun_upper_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	my.special_id = 4u;
	my.cpu_machine_gun_upper_stage = 0u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x4Eu;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(70);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's UPPER_PUNCHING (the Machine Gun Upper's): at the round's end (its timer out or a winner) the
   finishing upper; off the ground the computer's jump fall. Otherwise animates; at each loop's end its sound
   (0x1B901B8), and after four loops the next stage up to the computer's move variant, then the finishing upper.
   'work' the frame word, the sound id and the animation group in turn (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). 'anim_record' the animation record address (the
   original's A0). 'anim_loader' the animation loader address, handed on (the original's A4). */
void deejay::cpu_machine_gun_upper_punching(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer_out = round_timer_expired;
	cycles((timer_out != 0u) ? 22 : 24);
	if (timer_out != 0u)
	{
		machine_gun_upper_finish(true, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
	{
		machine_gun_upper_finish(true, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(20);
	bool grounded = false;
	pos_y_floor_clamp(grounded);
	cycles(grounded ? 10 : 8);
	if (!grounded)
	{
		cycles(12);
		anim_loader = cpu_neutral_jump_fall(work, loader_facing, anim_record);
		return;
	}
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles((int8_t)(player->anim_frame >> 8u) >= 0 ? 22 : 24);
	if ((int8_t)(player->anim_frame >> 8u) >= 0)
	{
		cycles(16);
		return;
	}
	work = 0x1B901B8u;
	cycles(30);
	sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	const uint8_t loops_left = my.special_id;
	my.special_id = loops_left - 1u;
	cycles((loops_left != 1u) ? 26 : 24);
	if (loops_left != 1u)
	{
		cycles(16);
		return;
	}
	my.special_id = 4u;
	cycles((player->cpu_move_variant == my.cpu_machine_gun_upper_stage) ? 50 : 48);
	if (player->cpu_move_variant == my.cpu_machine_gun_upper_stage)
	{
		machine_gun_upper_finish(true, work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	my.cpu_machine_gun_upper_stage++;
	set_low_word(work, 0x4Eu);
	uint32_t anim_index = (uint8_t)(((uint32_t)my.cpu_machine_gun_upper_stage << 3) + player->action_anim_sel) >> 1;
	bool negative = false;
	cycles(78);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's UPPER_RECOVER and JACKKNIFE_RECOVER (the Machine Gun Upper's and the Jackknife Maximum's recovery,
   one copy in the original for the two): before the animation's end animates; at its end picks the computer's next
   move (D2 cleared). 'frame_slot' the frame word the animation advance leaves (the original's D1). 'loader_facing'
   the facing byte the animation loader may leave (the original's D2). */
void deejay::cpu_advance_or_pick(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	deejay_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}
