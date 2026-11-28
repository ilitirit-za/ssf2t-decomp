/**
 *    Name:        characters/old/old_deejay.cpp
 *    Description: the earlier version's Dee Jay (old Dee Jay, the class old_deejay on the player record): his
 *                 special moves' charge commands (the Double Rolling Sobat, the Machine Gun Upper and the Air
 *                 Slasher) and their reversals, his normals and throws, and his special moves. The same moves
 *                 as characters/deejay.cpp with older numbers, and without the Jackknife Maximum and the super.
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The Air Slasher's recovery time by its strength (special_param_index; the computer's in the byte
   machine_gun_upper_loops names) from the table at 0x0983AE, into the high byte of speed_select_timer; the
   table's address handed back (A0). */
uint32_t old_deejay::special_param_pick(void)
{
	uint16_t strength = my.special_param_index;
	cycles((player->human_controlled != 0u) ? 38 : 36);
	if (player->human_controlled == 0u)
	{
		strength = my.machine_gun_upper_loops;
		cycles(12);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((old_deejay_special_param_pick_data[strength >> 1] & 0xFFu) << 8u);
	cycles(54);
	return old_deejay_special_param_pick_data_ADDRESS;
}

/* The I bank's attack start (thrown_ko's row 15): on an attack button's edge (attack_edge_decode), action mode
   ACTION_STAND and, by the action phase, stand_punch_pick or stand_kick_pick (both handed the stick as read,
   curr_input); the attack counted in attacks_started. p_zero set where there was no edge, else clear.
   'picked_strength' the attack's picked strength, then the dispatch entry handed on (the original's D1). */
void old_deejay::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_deejay_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(old_deejay_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, action mode ACTION_CROUCH and, by the action phase,
   crouch_punch_pick or crouch_kick_pick; the attack counted in attacks_started. p_zero set where there was no
   edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry handed on (the
   original's D1). 'sound_pan' the sound request's pan word (the original's D2). 'third' the sound request's third
   word (the original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void old_deejay::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_deejay_input_edge_j_table[action_phase / 2u]);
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
		invalid_jump(old_deejay_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, action mode ACTION_JUMP, by the action phase
   jump_punch_pick or jump_kick_pick, then the animation (normal_animation_start); the attack counted in
   attacks_started. p_zero set where there was no edge, else clear; p_negative cleared. 'picked_strength' the
   attack's picked strength, then the dispatch entry handed on (the original's D1). 'third' the sound request's
   third word (the original's D3). */
void old_deejay::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	set_low_word(picked_strength, old_deejay_input_edge_k_table[action_phase / 2u]);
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
		invalid_jump(old_deejay_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(18);
	anim_loader = normal_animation_start(picked_strength, loader_facing, anim_record);
	attacks_started++;
	cycles(36);
	p_negative = false;
}

/* Old Dee Jay's special moves' commands, run every frame (thrown_ko's row 15), the reversal latch cleared
   first: the Double Rolling Sobat's and the Machine Gun Upper's, then the Air Slasher's (charge back, then
   forward and a punch) by its step (0x0A721A). 'motion_word' the jump table entry, handed back (the original's
   D1). */
uint32_t old_deejay::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = double_rolling_sobat_motion(motion_word);
	cycles(18);
	motion_word = machine_gun_upper_motion(motion_word);
	cycles(10);
	const uint8_t step = my.air_slasher_motion_step;
	set_low_word(motion_word, old_deejay_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window, old_deejay_charge_b_start_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input_facing & BACK, my.air_slasher_motion_step, my.charge_window, old_deejay_charge_windows, motion_word);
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
		invalid_jump(old_deejay_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (player_states' row 15): with the reversal flag up and the button let go
   (action_hold_plain), starts the special the reversal id names (0x0A6F3A); p_zero set and 0 handed back when
   there is none. Hands back 'committed': the special's id, then what the commit leaves, its low byte 1 (the
   original's D0). 'scratch' the hold test's result, the table entry, then the difficulty update's scratch (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
uint32_t old_deejay::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	cycles(18);
	bool released = p_zero;
	scratch = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	my.special_id = player->reversal_id;
	uint32_t committed = my.special_id;
	scratch = old_deejay_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case DOUBLE_ROLLING_SOBAT:
		reversal_commit(my.double_rolling_sobat_strength, my.double_rolling_sobat_motion_step, committed, scratch, strength_table, p_zero);
		return committed;
	case MACHINE_GUN_UPPER:
		reversal_commit(my.machine_gun_upper_strength, my.machine_gun_upper_motion_step, committed, scratch, strength_table, p_zero);
		return committed;
	case AIR_SLASHER:
		reversal_commit(my.air_slasher_strength, my.air_slasher_motion_step, committed, scratch, strength_table, p_zero);
		return committed;
	default:
		invalid_jump(old_deejay_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* The Double Rolling Sobat's command (charge back, then forward and a kick) by its step (0x0A6F4E). 'motion_word'
   the jump table entry, handed back (the original's D1). */
uint32_t old_deejay::double_rolling_sobat_motion(uint32_t motion_word)
{
	const uint8_t step = my.double_rolling_sobat_motion_step;
	set_low_word(motion_word, old_deejay_double_rolling_sobat_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0, ignored = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, old_deejay_reversal_latch_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input_facing & BACK, my.double_rolling_sobat_motion_step, my.double_rolling_sobat_motion_window, old_deejay_move_windows, ignored);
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
		invalid_jump(old_deejay_double_rolling_sobat_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Machine Gun Upper's command (charge down, then up and a punch) by its step (0x0A70B0). The charge reads
   the stick as read (curr_input). 'motion_word' the jump table entry, handed back (the original's D1). */
uint32_t old_deejay::machine_gun_upper_motion(uint32_t motion_word)
{
	const uint8_t step = my.machine_gun_upper_motion_step;
	set_low_word(motion_word, old_deejay_machine_gun_upper_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0, ignored = 0;
	switch (step)
	{
	case MOTION_WAIT:
		motion_wait(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, old_deejay_motion_wait_data);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(player->curr_input & DOWN, my.machine_gun_upper_motion_step, my.machine_gun_upper_motion_window, old_deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window, ignored);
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
		invalid_jump(old_deejay_machine_gun_upper_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_WAIT of a charge command (the three specials' copies at their own addresses): with the charge's
   direction held (held, nonzero) steps on and starts the charge's count at length. */
void old_deejay::motion_wait(uint16_t held, uint8_t &step, uint8_t &window, uint8_t length)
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
void old_deejay::motion_charge(uint16_t held, uint8_t &step, uint8_t &window)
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
void old_deejay::motion_release(uint16_t held, uint8_t &step, uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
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
   alone for the back charges, forward_alone; up for the down charge) steps on with a window of 0xC and looks for
   the buttons pressed or else released; true with them in p_pressed (the strength pick's). 'mask_word' the
   buttons' mask, left in its low word past the direction (the original's D1). */
bool old_deejay::motion_direction(bool forward_alone, uint16_t buttons, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_pressed)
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
bool old_deejay::motion_button(uint16_t buttons, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_pressed)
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

/* A completed command's strength by its button in pressed: light, medium, else heavy (the three strength picks'
   copies). */
uint32_t old_deejay::strength_from_buttons(uint16_t pressed, uint16_t light, uint16_t medium)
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

/* A completed command's reversal and its button (the Machine Gun Upper's and the Air Slasher's copies): notes
   the strength in 'pending', names the move as the reversal (reversal_id 'id', unless the reversal latch is set),
   and hands back whether action_hold_plain releases the current action: the move goes ahead then. 'hold_word'
   action_hold_plain's answer (the original's D1). */
bool old_deejay::reversal_publish_held(uint8_t &pending, uint8_t id, uint32_t strength, uint32_t &hold_word)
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

/* Without the reversal latch, sets it while the reversal flag is up: the reversal entry then starts the special
   the command named once its button is let go. */
void old_deejay::reversal_latch(void)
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

/* The Double Rolling Sobat's command made: the strength by the kick, if the window left is long enough for it
   (old_deejay_double_rolling_sobat_strength_pick_data); names the reversal and starts the move at once if the
   button is let go (action_hold_plain), or else latches the reversal while its flag is up. Its D1 handed back:
   the strength, then action_hold_plain's or the difficulty update's scratch word. */
uint32_t old_deejay::double_rolling_sobat_strength_pick(uint16_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)old_deejay_double_rolling_sobat_strength_pick_data[strength / 2u];
	cycles((my.double_rolling_sobat_motion_window < needed) ? 36 : 38);
	if (my.double_rolling_sobat_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	/* (this one names the reversal without testing the latch, unlike the other specials) */
	my.double_rolling_sobat_strength_pending = strength;
	player->reversal_id = DOUBLE_ROLLING_SOBAT;
	player->reversal_strength = strength;
	cycles(58);
	bool released = false;
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t ignored = 0, ignored_2 = 0;
		my.special_id = DOUBLE_ROLLING_SOBAT;
		my.double_rolling_sobat_strength = my.double_rolling_sobat_strength_pending;
		cycles(46);
		special_commit(my.double_rolling_sobat_motion_step, ignored, result, ignored_2, released);
		return result;
	}
	/* (and sets the latch without testing it first) */
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return result;
}

/* The Machine Gun Upper's command made: as the Double Rolling Sobat's, by the punch and
   old_deejay_machine_gun_upper_strength_pick_data, the latch tested before the reversal is named or latched. */
uint32_t old_deejay::machine_gun_upper_strength_pick(uint8_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_deejay_machine_gun_upper_strength_pick_data[strength / 2u];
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
		special_commit(my.machine_gun_upper_motion_step, ignored, result, ignored_2, zero);
		return result;
	}
	reversal_latch();
	return result;
}

/* The Air Slasher's command made: as the Machine Gun Upper's (old_deejay_air_slasher_strength_pick_data), and
   only while no Air Slasher of his is out (owned_object_ptr). */
uint32_t old_deejay::air_slasher_strength_pick(uint8_t pressed)
{
	const uint32_t strength = strength_from_buttons(pressed, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_deejay_air_slasher_strength_pick_data[strength / 2u];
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
		special_commit(my.air_slasher_motion_step, ignored, result, ignored_2, zero);
		return result;
	}
	reversal_latch();
	return result;
}

/* A special by the reversal entry (its cases for the three specials): its strength from the reversal's, then
   special_commit. 'committed' the special's id, then what the commit leaves (the original's D0). 'scratch' the
   difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address
   (the original's A0). */
void old_deejay::reversal_commit(uint8_t &strength, uint8_t &motion_step, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	strength = player->reversal_strength;
	cycles(20);
	special_commit(motion_step, committed, scratch, strength_table, p_zero);
}

/* Starts a special (the three specials' copies at their own addresses): the special state with its command's
   step back at the start, the attack flag, the attack count and the difficulty event; p_zero clear for the
   reversal entry's caller. 'committed' handed to the difficulty event, then its low byte 1: the move committed
   (the original's D0). 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). */
void old_deejay::special_commit(uint8_t &motion_step, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	motion_step = MOTION_WAIT;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* A standing punch by its strength (0x0A73A2): the light one near or far, the medium and heavy ones or the
   punch throw. 'sound_id' the jump table entry, then the sound id (the original's D1). */
void old_deejay::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_stand_punch_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light punch: the far one (action step 1), or within 0x2A of the opponent the near one (0), with
   its chain bytes (the near one's step 1 within 0x2A, the button LIGHT_PUNCH, animation group 0x42) and its
   sound. 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request pan word (the
   original's D2). 'third' the sound request third word (the original's D3). 'kept_pointer' the pointer the sound
   request keeps (the original's A4). */
void old_deejay::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* A standing kick by its strength (0x0A73B8): the light one near or far, the medium and heavy ones or the kick
   throw. 'sound_id' the jump table entry, then the sound id (the original's D1). */
void old_deejay::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_stand_kick_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light kick: as the light punch, within 0x18, the button LIGHT_KICK and animation group 0x44 (its
   writes in their own order). 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request
   pan word (the original's D2). 'third' the sound request third word (the original's D3). 'kept_pointer' the pointer
   the sound request keeps (the original's A4). */
void old_deejay::stand_kick_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   action step NORMAL_THROW. */
void old_deejay::normal_or_throw(uint8_t strength, uint8_t curr_input, uint16_t attack_button, uint8_t anim_group, uint16_t near_range, uint32_t throw_kind, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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

/* A crouching punch by its strength (0x0A756C). 'sound_id' the jump table entry, then the sound id (the original's
   D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the
   original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void old_deejay::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_crouch_punch_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A crouching kick by its strength (0x0A75E6). 'sound_id' the jump table entry, then the sound id (the original's
   D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the
   original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void old_deejay::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_crouch_kick_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_crouch_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching light punch or kick (the original's two copies): action step 0, its chain bytes (no near
   range, attack_button, anim_group) and its sound. 'sound_id' the sound request word (the original's D1).
   'sound_pan' the sound request pan word (the original's D2). 'third' the sound request third word (the original's
   D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void old_deejay::crouch_light(uint16_t attack_button, uint8_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
void old_deejay::crouch_punch(uint8_t step, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
void old_deejay::crouch_kick(uint8_t step, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* A jumping punch by its strength (0x0A7686), light attack cleared. 'anim_loader' the caller's A4, handed on to
   the sound request. 'sound_id' the jump table entry, then the sound id (the original's D1). 'loader_facing' the
   sound request pan word (the original's D2). 'third' the sound request third word (the original's D3). */
void old_deejay::jump_punch_pick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_jump_punch_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_jump_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A jumping kick by its strength (0x0A769C), light attack cleared. 'anim_loader' the caller's A4, handed on to
   the sound request. 'sound_id' the jump table entry, then the sound id (the original's D1). 'loader_facing' the
   sound request pan word (the original's D2). 'third' the sound request third word (the original's D3). */
void old_deejay::jump_kick_pick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_deejay_jump_kick_pick_table[strength / 2u]);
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
		invalid_jump(old_deejay_jump_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A jumping normal (the original's five copies): its animation group and action step (3 on when jumping
   across, step_bump_if_moving) and its sound (variant step). 'anim_loader' the animation loader address,
   handed on (the original's A4). 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound
   request pan word (the original's D2). 'third' the sound request third word (the original's D3). */
void old_deejay::jump_normal(uint8_t anim_group, uint8_t step, uint32_t anim_loader, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	my.normal_anim_group = anim_group;
	player->action_step = step;
	cycles(50);
	step_bump_if_moving(player);    /* (the original has its own copy) */
	cycles(14);
	sound_req_variant(step, player, sound_id, sound_pan, third, anim_loader);
}

/* The jumping light kick: as a jumping normal (group 0x4C, step 0), and with down held while jumping across,
   action step 6. 'anim_loader' the animation loader address, handed on (the original's A4). 'sound_id' the sound
   request word (the original's D1). 'sound_pan' the sound request pan word (the original's D2). 'third' the sound
   request third word (the original's D3). */
void old_deejay::jump_light_kick(uint32_t anim_loader, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	my.normal_anim_group = 0x4Cu;
	player->action_step = 0u;
	cycles(50);
	step_bump_if_moving(player);    /* (the original has its own copy) */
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

/* The normal attack's state (player_states' row 15): outside the hit freeze, by the action mode (0x0A775A).
   'mode_word' the word whose high byte the mode index keeps (the original's D0). 'group_word' the jump table entry,
   then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the
   original's D4). */
void old_deejay::normal_state(uint16_t mode_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t mode = (uint16_t)((mode_word & ~0xFFu) | p_player->action_mode);
	set_low_word(group_word, old_deejay_normal_state_table[(int16_t)mode / 2]);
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
		invalid_jump(old_deejay_normal_state_table_ADDRESS + (int16_t)group_word);
	}
}

/* In the hit freeze, counts it down and the move waits (true); false outside it (the original's three copies:
   the normals' and two specials'). */
bool old_deejay::hitfreeze_wait(void)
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

/* A standing normal by the action phase (0x0A776A). 'group_word' the jump table entry, then the animation group in
   its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's D4). */
void old_deejay::normal_stand(uint16_t mode, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(group_word, old_deejay_normal_stand_table[(int16_t)phase / 2]);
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
		invalid_jump(old_deejay_normal_stand_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching normal by the action phase (0x0A777A). 'group_word' the jump table entry, then the animation group in
   its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's D4). */
void old_deejay::normal_crouch(uint16_t mode, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(group_word, old_deejay_normal_crouch_table[(int16_t)phase / 2]);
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
		invalid_jump(old_deejay_normal_crouch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A standing punch by its action step (0x0A778C): the six normals, or the punch throw. 'group_word' the jump table
   entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on
   (the original's D4). */
void old_deejay::normal_stand_punch(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, old_deejay_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(old_deejay_normal_stand_punch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A standing kick by its action step (0x0A77A8): the six normals, or the kick throw. 'group_word' the jump table
   entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on
   (the original's D4). */
void old_deejay::normal_stand_kick(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, old_deejay_normal_stand_kick_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(old_deejay_normal_stand_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching punch by its action step (0x0A77C4): the three normals. 'group_word' the jump table entry, then the
   animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the original's
   D4). */
void old_deejay::normal_crouch_punch(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, old_deejay_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_normal_crouch_punch_table_ADDRESS + (int16_t)group_word);
	}
}

/* A crouching kick by its action step (0x0A77D8): the light and medium normals, or the slide. 'group_word' the jump
   table entry, then the animation group in its low word (the original's D1). 'throw_reach' the throw reach word
   handed on (the original's D4). */
void old_deejay::normal_crouch_kick(uint16_t phase, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(group_word, old_deejay_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(old_deejay_normal_crouch_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* The slide (the crouching heavy kick) by its substate (0x0A77EA). 'group_word' the jump table entry, then the frame
   or sound word (the original's D1). 'frames_left' the sound request third word, handed on (the original's D3).
   'throw_reach' the throw reach word handed on (the original's D4). */
void old_deejay::slide_kick(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, old_deejay_slide_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		old_deejay(p_player).slide_start(group_word, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_STOP:
		loader_facing = old_deejay(p_player).slide_kick_stop(group_word, anim_loader);
		return;
	case SLIDE_END:
		slide_kick_end(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_slide_kick_table_ADDRESS + (int16_t)group_word);
	}
}

/* SLIDE_START: steps on, slides at 0x700 slowing by 0x80 the way he faces, starts the animation (group 0x48 by the
   action step) and requests its sound (0x1A30195) on the side he faces from. 'sound_id' the sound request word (the
   original's D1). 'third' the sound request third word (the original's D3). */
void old_deejay::slide_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->substate += 2u;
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
	uint32_t ignored = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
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
uint32_t old_deejay::slide_kick_stop(uint32_t &frame_slot, uint32_t &anim_loader)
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

/* SLIDE_END: a copy of slide_move_end (at its own addresses): animates, and at the animation's end goes back to
   the crouch, the computer's (its attack and projectile requests cleared) or the human's. 'frame_word' the jump
   table entry, then the frame word the animation advance leaves (the original's D1). 'frames_left' the sound request
   third word, handed on (the original's D3). 'throw_reach' the throw reach word handed on (the original's D4). */
void old_deejay::slide_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* A plain normal by its substate (0x0A77FE): its start, then its animation. 'group_word' the jump table entry, then
   the animation group in its low word (the original's D1). 'throw_reach' the throw reach word handed on (the
   original's D4). */
void old_deejay::normal_plain(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, old_deejay_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_deejay(p_player).normal_start(substate, group_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_normal_plain_table_ADDRESS + (int16_t)group_word);
	}
}

/* NORMAL_START: a copy of action_phase_animation_start (at its own addresses, with its own table): steps on and
   starts the animation of the group the table holds for the action mode doubled plus the action phase, by the
   action step. 'group_word' the animation group, left in its low word (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). 'substate_word' the word whose high byte the
   table index keeps (the original's D0). Returns the animation loader's address (the original's A4). */
uint32_t old_deejay::normal_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t index = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = old_deejay_normal_action_phase_animation_start_anim_group[(int16_t)index / 2];
	uint32_t anim_index = player->action_step;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* NORMAL_ANIMATE (a copy of old_fei::normal_plain_animate, at its own addresses): at the animation's end back to
   neutral; on its marked frames a light normal chains: its button (attack_button) pressed again, while
   player_stand_checks lets it, starts it again, counted, with the opponent's byte 0x4A cleared and its sound, its
   action step near_action_step beyond near_range; with no chain, the light kick's button takes the punch buttons off
   the input and the player goes to his neutral pose's handler (neutral_handlers). 'frame_word' the jump table entry,
   then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation
   loader may leave (the original's D2). 'throw_reach' the throw reach word handed on (the original's D4).
   'anim_loader' the animation loader address, handed on (the original's A4). */
void old_deejay::normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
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
	cycles((player->old_deejay.light_attack == 0u) ? 22 : 20);
	if (player->old_deejay.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t button = ((uint32_t)player->old_deejay.attack_button_high << 8u) | player->old_deejay.attack_button_low;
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
	const bool standing = player_methods(player).player_stand_checks();
	cycles(standing ? 10 : 8);
	if (standing)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		const uint16_t range = ((uint32_t)player->old_deejay.near_range_high << 8u) | player->old_deejay.near_range_low;
		cycles((player->x_gap < range) ? 34 : 32);
		if (player->x_gap >= range)
		{
			player->action_step = player->old_deejay.near_action_step;
			cycles(20);
		}
		anim_loader = old_deejay(player).normal_animation_start(frame_word, loader_facing, ignored);
		p_player = player;
		return;
	}
	const uint16_t attack_button = ((uint32_t)player->old_deejay.attack_button_high << 8u) | player->old_deejay.attack_button_low;
	cycles((attack_button != LIGHT_KICK) ? 26 : 24);
	if (attack_button == LIGHT_KICK)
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

/* Starts the normal's animation: the group normal_anim_group by the action step (a copy of
   fei::normal_anim_group_start, at its own addresses). 'group_word' the jump table entry, then the animation group
   in its low word (the original's D1). Returns the animation loader's address (the original's A4). */
uint32_t old_deejay::normal_animation_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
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

/* The punch throw by its substate (0x0A7930). 'group_word' the jump table entry, then the animation group in its low
   word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'frames_left' the sound request third word, handed on (the original's D3). 'throw_reach' the throw reach word
   handed on (the original's D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void old_deejay::punch_throw(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, old_deejay_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case PUNCH_THROW_START:
		old_deejay(p_player).punch_throw_start(group_word, loader_facing, anim_loader);
		return;
	case PUNCH_THROW_HIT:
		old_deejay(p_player).punch_throw_hit(group_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case PUNCH_THROW_RECOVER:
		punch_throw_recover(group_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_punch_throw_table_ADDRESS + (int16_t)group_word);
	}
}

/* PUNCH_THROW_START: steps on, turns round (facing and its latch) unless back is held, and starts the throw's
   animation (group 0x42 by the action step). 'group_word' the animation group, left in its low word (the original's
   D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void old_deejay::punch_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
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

/* PUNCH_THROW_HIT: on the animation's marked frame steps on, requests the throw's sound (0x1B301B2) and hits the
   opponent (reaction 0, D2 0xB) from his side; otherwise animates. 'work' the frame word, the sound id, then the hit
   side (the original's D1). 'sound_pan' the sound pan, then the hit class (0xB) (the original's D2). 'anim_loader'
   the animation loader address, handed on (the original's A4). */
void old_deejay::punch_throw_hit(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		return;
	}
	player->substate += 2u;
	work = 0x1B301B2u;
	cycles(46);
	sound_req_player_saved(player, work, sound_pan, third, anim_loader);
	set_low_byte(work, player->facing);
	work ^= 1u;
	sound_pan = 0xBu;
	cycles(38);
	hit_apply(0u, work, sound_pan, damage, ignored, anim_loader);
}

/* PUNCH_THROW_RECOVER: animates, and at the animation's end turns back round and goes back to neutral. 'frame_word'
   the jump table entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the
   facing word, cleared for the return to neutral (the original's D2). */
void old_deejay::punch_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The kick throw by its substate (0x0A79A2). 'group_word' the jump table entry, then the animation group in its low
   word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'third' the sound request third word, handed on (the original's D3). 'throw_reach' the throw reach word handed on
   (the original's D4). 'anim_loader' the animation loader address, handed on (the original's A4). */
void old_deejay::kick_throw(uint16_t step_x2, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(group_word, old_deejay_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		old_deejay(p_player).kick_throw_start(group_word, loader_facing, third, anim_loader);
		return;
	case KICK_THROW_HOLD:
		old_deejay(p_player).kick_throw_hold(group_word, loader_facing, third, anim_loader);
		return;
	case KICK_THROW_HIT:
		old_deejay(p_player).kick_throw_hit(group_word, loader_facing, throw_reach, anim_loader);
		return;
	case KICK_THROW_RECOVER:
		kick_throw_recover(group_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_kick_throw_table_ADDRESS + (int16_t)group_word);
	}
}

/* KICK_THROW_START: steps on, turns round unless back is held, starts the throw's animation (group 0x44 by the
   action step) and holds the opponent at once. 'group_word' the animation group (0x44), handed on (the original's
   D1). 'anim_loader' the animation loader address, handed on (the original's A4). */
void old_deejay::kick_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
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
	group_word = 0x44u;
	cycles(34);
	set_animation(player, anim_index, group_word, loader_facing, ignored, anim_loader, negative);
	kick_throw_hold(group_word, loader_facing, third, anim_loader);
}

/* KICK_THROW_HOLD: animates; at the animation's end steps on, puts him on the ground and requests the throw's sound
   (0x1B301B2); otherwise holds him at the held pose's offset from the opponent (the new Dee Jay's table at
   deejay_kick_throw_hold_data_2, by the opponent's character), mirrored when he faces right. 'work' the frame
   word, the sound id, then the held offset (the original's D1). 'position' the sound pan, then the held position
   coordinate (the original's D2). */
void old_deejay::kick_throw_hold(uint32_t &work, uint32_t &position, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, work, ignored);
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

/* KICK_THROW_HIT: on the animation's marked frame steps on and hits the opponent (reaction 0, D2 0xB) from his side;
   otherwise animates. 'work' the frame word, then the hit side (the original's D1). 'hit_class' the hit class (0xB)
   (the original's D2). */
void old_deejay::kick_throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		return;
	}
	player->substate += 2u;
	set_low_byte(work, player->facing);
	work ^= 1u;
	cycles(54);
	hit_class = 0xBu;
	hit_apply(0u, work, hit_class, damage, ignored, effect_object);
}

/* KICK_THROW_RECOVER: animates, and at the animation's end requests the pair's sound and goes back to neutral.
   'frame_word' the jump table entry, then the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'frames_left' the sound
   request third word, handed on (the original's D3). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void old_deejay::kick_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The special move's state (player_states' row 32, player_arm_special's): the special by its id (0x0A7A78).
   'frame_word' the jump table entry, then the frame word the animation advance leaves (the original's D1). 'third'
   the sound request third word (the original's D3). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void old_deejay::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_deejay.special_id);
	set_low_word(frame_word, old_deejay_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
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
		invalid_jump(old_deejay_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Double Rolling Sobat: outside the hit freeze, by its substate (0x0A7A96). 'frame_word' the jump table entry,
   then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void old_deejay::double_rolling_sobat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_deejay_double_rolling_sobat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ROLLING_START:
		anim_loader = old_deejay(p_player).double_rolling_sobat_start(substate, frame_word, loader_facing, third, anim_record);
		return;
	case ROLLING_LAND:
		landing_clamp_land(p_player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case ROLLING_SECOND:
		old_deejay(p_player).double_rolling_sobat_second(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_SECOND_LAND:
		old_deejay(p_player).double_rolling_sobat_second_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_LANDED:
		old_deejay(p_player).double_rolling_sobat_landed(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		anim::advance_then_neutral_on_sign(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_deejay_double_rolling_sobat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* ROLLING_START: steps on, jumps with the strength's velocities and accelerations (the way he faces across) and
   starts the animation of group 0x50 by the strength; but for the light one, requests its sound (0x1BD01BC).
   'substate_word' the word whose high byte the table index keeps (the original's D0). 'work' the animation group,
   then the sound id (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). Returns the animation loader address (the original's A4). */
uint32_t old_deejay::double_rolling_sobat_start(uint16_t substate_word, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	const uint16_t offset = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | my.double_rolling_sobat_strength) << 2);
	player->vel_x = old_deejay_double_rolling_sobat_start_vel_x[(int16_t)offset / 2];
	player->accel_x = old_deejay_double_rolling_sobat_start_accel_x[(int16_t)offset / 2];
	player->vel_y = old_deejay_double_rolling_sobat_start_vel_y[(int16_t)offset / 2];
	player->accel_y = old_deejay_double_rolling_sobat_start_accel_y[(int16_t)offset / 2];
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

/* ROLLING_SECOND: but for the light one, animates and on the animation's marked frame steps on and jumps again with
   the strength's velocities (A0 the table's address); the light one lands (ROLLING_LANDED, with the landing's sound
   0x1BF01BE). 'substate_word' the word whose high byte the table index keeps (the original's D0). 'work' the frame
   word, then the sound id (the original's D1). 'anim_record' the animation record address, then the velocity
   table's (the original's A0). */
void old_deejay::double_rolling_sobat_second(uint16_t substate_word, uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles((my.double_rolling_sobat_strength != STRENGTH_LIGHT) ? 22 : 24);
	if (my.double_rolling_sobat_strength != STRENGTH_LIGHT)
	{
		cycles(18);
		anim::advance(player, work, anim_record);
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->substate += 2u;
			player->air_state = 1u;
			const uint32_t offset = (uint32_t)(int16_t)(uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | my.double_rolling_sobat_strength) << 2);
			anim_record = old_deejay_double_rolling_sobat_sub_4_data_ADDRESS;
			player->vel_x = TABLE16(old_deejay_double_rolling_sobat_sub_4_data, offset);
			player->accel_x = TABLE16(old_deejay_double_rolling_sobat_kick_accel_x, offset);
			player->vel_y = TABLE16(old_deejay_double_rolling_sobat_kick_vel_y, offset);
			player->accel_y = TABLE16(old_deejay_double_rolling_sobat_kick_accel_y, offset);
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
	double_rolling_sobat_landed(work, sound_pan, anim_record, kept_pointer);
}

/* ROLLING_SECOND_LAND (a copy of deejay::double_rolling_sobat_second_land, at its own addresses): friction; falling
   onto the floor, goes to the recovery (ROLLING_RECOVER), requests the landing's sound (0x1BF01BE), leaves the air
   with one frame left and animates; animates until the animation's end otherwise. 'work' the floor gap, the sound id
   and the frame word in turn (the original's D1). */
void old_deejay::double_rolling_sobat_second_land(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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
void old_deejay::double_rolling_sobat_landed(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
   substate (0x0A7C4C). 'work' the life, then the jump table entry handed on (the original's D1). 'throw_reach' the
   throw reach word handed on (the original's D4). */
void old_deejay::machine_gun_upper(uint16_t special, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	set_low_word(work, old_deejay_machine_gun_upper_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case UPPER_START:
		anim_loader = old_deejay(p_player).machine_gun_upper_start(substate, work, loader_facing, anim_record);
		return;
	case UPPER_PUNCHING:
		old_deejay(p_player).machine_gun_upper_punching(work, loader_facing, third, anim_record, anim_loader);
		return;
	case UPPER_RECOVER:
		{ uint32_t spare_record = 0; anim::advance_or_neutral(work, loader_facing, third, throw_reach, anim_loader, anim_record, p_player); }    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_deejay_machine_gun_upper_table_ADDRESS + (int16_t)work);
	}
}

/* UPPER_START: steps on, no presses nor stage yet; the strength's presses per stage (the table at 0x0A7CA4, four
   bytes a strength) with the first stage's, the press window's length and the loops of each stage (the tables by
   the strength), and the animation of group 0x4E by the strength. 'substate_word' the word whose high byte the
   table index keeps (the original's D0). 'group_word' the jump table entry, then the animation group in its low word
   (the original's D1). Returns the animation loader address (the original's A4). */
uint32_t old_deejay::machine_gun_upper_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	my.machine_gun_upper_presses = 0u;
	my.machine_gun_upper_stage = 0u;
	my.machine_gun_upper_stage_done = 0u;
	const uint16_t strength_x2 = (uint16_t)(((substate_word & ~0xFFu) | my.machine_gun_upper_strength) * 2u);
	const uint32_t press_table = 0xA7CA4u + (int16_t)strength_x2;
	my.machine_gun_upper_press_table = press_table;
	my.machine_gun_upper_presses_needed = DATA8(press_table);
	const uint16_t index = (uint16_t)((strength_x2 & ~0xFFu) | ((uint8_t)strength_x2 >> 2));
	my.machine_gun_upper_press_window_length = old_deejay_machine_gun_upper_start_machine_gun_upper_press_window_length[(int16_t)index];
	my.machine_gun_upper_loops_left = old_deejay_machine_gun_upper_start_machine_gun_upper_loops_left[(int16_t)index];
	my.machine_gun_upper_loops = my.machine_gun_upper_loops_left;
	my.machine_gun_upper_press_window = my.machine_gun_upper_press_window_length;
	uint32_t anim_index = my.machine_gun_upper_strength >> 1;
	uint32_t anim_group = 0x4Eu;
	cycles(256);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* UPPER_PUNCHING: at the round's end (its timer out, stopped, or a winner), the finishing upper; off the ground the
   plain jump's fall. Otherwise each punch pressed within the press window counts (the stage done at its presses,
   the window started again); at each animation loop's end its sound (0x1B901B8), and at the stage's last loop the
   next stage (the third the finishing upper), or with the stage not done the finishing upper once the window is
   out (one more loop while it is not). 'work' the frame word, the sound id and the animation group in turn (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record'
   the animation record address (the original's A0). 'anim_loader' the animation loader address, handed on (the
   original's A4). */
void old_deejay::machine_gun_upper_punching(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t round_over = round_timer_expired | round_stop;
	cycles((round_over != 0u) ? 34 : 36);
	if (round_over != 0u)
	{
		machine_gun_upper_finish(work, loader_facing, third, anim_record, anim_loader);
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
	{
		machine_gun_upper_finish(work, loader_facing, third, anim_record, anim_loader);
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
			machine_gun_upper_finish(work, loader_facing, third, anim_record, anim_loader);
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
		machine_gun_upper_finish(work, loader_facing, third, anim_record, anim_loader);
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

/* The Machine Gun Upper's finishing upper (the original's four copies): steps on, starts animation 0xC of group
   0x4E at the frame the table at old_deejay_machine_gun_upper_sub_2_data gives for the frame he is at, installs
   that frame's record and requests its sound (0x1BB01BA). 'sound_id' the sound request word (the original's D1).
   'record_offset' the frame record offset, then the sound pan (the original's D2). 'frame_record' the address of the
   frame record installed (the original's A0). 'anim_loader' the animation loader address, handed on (the original's
   A4). */
void old_deejay::machine_gun_upper_finish(uint32_t &sound_id, uint32_t &record_offset, uint32_t &third, uint32_t &frame_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	set_low_word(record_offset, old_deejay_machine_gun_upper_sub_2_data[(uint8_t)player->anim_frame / 2u]);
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

/* The Air Slasher: outside the hit freeze, by its substate (0x0A7DDA). 'frame_word' the jump table entry, then the
   frame word the animation advance leaves (the original's D1). 'anim_loader' the animation loader address, handed on
   (the original's A4). */
void old_deejay::air_slasher(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_deejay(p_player).hitfreeze_wait())
		return;
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_deejay_air_slasher_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLASHER_START:
		old_deejay(p_player).air_slasher_start((uint8_t)substate, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SLASHER_THROW:
		old_deejay(p_player).air_slasher_throw(frame_word, anim_record, anim_loader);
		return;
	case SLASHER_RECOVER:
		air_slasher_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_deejay_air_slasher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* SLASHER_START: steps on, starts the animation of group 0x52 (anim_index, the substate's 0) from its start, the
   shout (0x1C101C0, or in other regions 0x1C301C2) on the side he faces, and the throw at once. 'sound_id' the
   shout's sound request word, then the frame word the throw leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave, then the sound pan (the original's D2). 'third' the sound request third word
   (the original's D3). 'anim_loader' the animation loader address, then the projectile (the original's A4). */
void old_deejay::air_slasher_start(uint8_t anim_index, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	cycles(42);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	sound_id = 0x1C101C0u;
	const uint16_t other_region = region;
	cycles((other_region == 0u) ? 34 : 32);
	if (other_region != 0u)
	{
		sound_id = 0x1C301C2u;
		cycles(12);
	}
	set_low_word(third, 0xC0u);
	cycles(26);
	sound_req_by_facing(player, sound_id, loader_facing, third, anim_loader);
	air_slasher_throw(sound_id, anim_record, anim_loader);
}

/* SLASHER_THROW: animates, and on the animation's marked frame steps on and throws the Air Slasher (an object of
   PROJ_AIR_SLASHER_07 at him, his facing, the strength its variant, owned by him), then sets the recovery's time
   (special_param_pick) and animates. 'frame_slot' the frame word the animation advance leaves (the original's D1).
   'anim_record' the animation record address (the original's A0). 'p_object' the projectile (the original's A4). */
void old_deejay::air_slasher_throw(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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
			object->variant = my.air_slasher_strength;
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
   entry, then the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing word,
   cleared for the return to neutral (the original's D2). */
void old_deejay::air_slasher_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
