/**
 *    Name:        characters/cammy.cpp
 *    Description: Cammy's own code: her attack starts, her special moves' motions, strengths and commits
 *                 (Cannon Spike, Spiral Arrow, Spinning Knuckle, Hooligan Combination and the Spin Drive
 *                 Smasher), her normals and throws, her special moves' states, her win pose, and the
 *                 computer's play of them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset and the sound
   request's id (the original's D1). */
void cammy::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, cammy_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(cammy_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), its
   step from the animation select (a light one also marks the light attack and its button for the chain), the
   near and far choices cleared, the move's sound requested, counted in attacks_started. p_zero set where there
   was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound request's id (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void cammy::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t action_step = 0;

	cycles(18);
	attack_edge_decode(action_step, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	player->action_mode = ACTION_CROUCH;
	my.light_attack = 0u;
	set_low_byte(action_step, player->action_anim_sel);
	cycles((uint8_t)action_step != STRENGTH_LIGHT ? 58 : 56);
	if ((uint8_t)action_step == STRENGTH_LIGHT)
	{
		my.light_attack = 1u;
		my.attack_button_high = 0u;
		my.attack_button_low = 0x10u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 54 : 52);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button_high = 1u;
			my.attack_button_low = 0u;
			cycles(16);
		}
	}
	/* (the low word halved: the high byte attack_edge_decode left in D0 shifts into the step's bit 7, as
	   the original has it) */
	action_step = (uint16_t)action_step >> 1;
	player->action_step = action_step;
	my.last_action_step = player->action_step;
	my.near_action_step = action_step;
	my.near_start_mode = 0u;
	my.far_action_step = action_step;
	my.far_start_mode = 0u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	cycles(130);
	sound_req_variant((uint8_t)action_step, player, picked_strength, sound_pan, third, kept_pointer);
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, clears the air throw's flag, a jumping normal (action
   mode ACTION_JUMP), the punch's or the kick's by the action phase, counted in attacks_started; an air throw
   (plain_jump_attack set) makes the state PLAYER_NORMAL_ATTACK. p_zero set where there was no edge, else clear;
   p_negative set for the air throw, else clear. 'frame_word' the attack's picked strength, then the jump
   table's offset and the frame word the jumping normal leaves (the original's D1). */
void cammy::input_edge_k(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, frame_word, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		p_negative = false;
		return;
	}
	my.plain_jump_attack = 0u;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(frame_word, cammy_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_normal_pick(cammy_jump_normal_pick_table, cammy_jump_normal_pick_table_ADDRESS, 0x4Au, 2u, curr_input, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_normal_pick(cammy_attack_check_k_kick_table, cammy_attack_check_k_kick_table_ADDRESS, 0x4Cu, 1u, curr_input, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		break;
	default:
		invalid_jump(cammy_input_edge_k_table_ADDRESS + (int16_t)frame_word);
	}
	attacks_started++;
	cycles((my.plain_jump_attack != 0u) ? 38 : 36);
	if (my.plain_jump_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		cycles(40);
		p_negative = true;
		return;
	}
	cycles(28);
	p_negative = false;
}

/* The special moves' motion fields: the Cannon Spike's (forward, down, down-forward and a kick), the
   Spiral Arrow's (down, down-forward, forward and a kick), the Spinning Knuckle's (back, down-back, forward
   and a punch), the Hooligan Combination's and the Spin Drive Smasher's (its windows 8 frames longer). */
cammy::motion cammy::cannon_spike_input(void)
{
	return { my.cannon_spike_motion_step, my.cannon_spike_motion_window, cammy_move_windows, 0u };
}

cammy::motion cammy::spiral_arrow_input(void)
{
	return { my.spiral_arrow_motion_step, my.spiral_arrow_motion_window, cammy_spiral_arrow_motion_spiral_arrow_motion_window, 0u };
}

cammy::motion cammy::spinning_knuckle_input(void)
{
	return { my.spinning_knuckle_motion_step, my.spinning_knuckle_motion_window, cammy_motion_a2_windows, 0u };
}

cammy::motion cammy::hooligan_combination_input(void)
{
	return { my.hooligan_combination_motion_step, my.hooligan_combination_motion_window, cammy_move_a9_windows, 0u };
}

cammy::motion cammy::spin_drive_smasher_input(void)
{
	return { my.spin_drive_smasher_motion_step, my.spin_drive_smasher_motion_window, cammy_motion_a6_windows, 8u };
}

/* The three special moves' fields and constants for their strength picks and commits: the Cannon Spike's
   (by the kicks, 6 to the super meter), the Spiral Arrow's (by the kicks, the reversal latch read again)
   and the Spinning Knuckle's (by the punches, 4 to the super meter). */
cammy::special_move cammy::cannon_spike_move(void)
{
	return { CANNON_SPIKE, my.cannon_spike_motion_step, my.cannon_spike_motion_window, my.cannon_spike_strength_pending,
		my.cannon_spike_strength, cammy_cannon_spike_strength_pick_data, 0x100u, false, 6u };
}

cammy::special_move cammy::spiral_arrow_move(void)
{
	return { SPIRAL_ARROW, my.spiral_arrow_motion_step, my.spiral_arrow_motion_window, my.spiral_arrow_strength_pending,
		my.spiral_arrow_strength, cammy_strength_pick_data, 0x100u, true, 7u };
}

cammy::special_move cammy::spinning_knuckle_move(void)
{
	return { SPINNING_KNUCKLE, my.spinning_knuckle_motion_step, my.spinning_knuckle_motion_window,
		my.spinning_knuckle_strength_pending, my.spinning_knuckle_strength, cammy_spinning_knuckle_strength_pick_data,
		0x10u, false, 4u };
}

/* Clears the reversal latch and steps each special move's motion by the input: the Spin Drive Smasher's,
   the Hooligan Combination's, the Cannon Spike's, the Spiral Arrow's and the Spinning Knuckle's (by its
   step, 0x092096). Hands back D1. 'motion_word' the motion's work word (jump table's offset, rng taps, tested
   buttons), handed back (the original's D1). */
uint32_t cammy::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = spin_drive_smasher_motion(motion_word);
	cycles(18);
	motion_word = hooligan_combination_motion(motion_word);
	cycles(18);
	motion_word = cannon_spike_motion(motion_word);
	cycles(18);
	motion_word = spiral_arrow_motion(motion_word);
	cycles(10);

	const motion m = spinning_knuckle_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, cammy_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(BACK, m, motion_word);    /* (rng's taps left in D1, as the original has it for this motion) */
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN_BACK, m, 24, false, motion_word);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, PUNCHES, m, m.window, 24, motion_word, pressed))
			return motion_word;
		return strength_pick(spinning_knuckle_move(), (uint8_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(PUNCHES, m.step, m.window, 24, 8, motion_word, pressed))
			return motion_word;
		return strength_pick(spinning_knuckle_move(), (uint8_t)pressed);
	default:
		invalid_jump(cammy_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (char_dispatch_e_reversal_entry): with the reversal flag set and the button held
   (action_hold for the Spin Drive Smasher, action_hold_plain for the others), commits the reversal's special
   move (by its id, 0x091AC8) with the reversal's strength. D0 and p_zero hand back the commit's (0 and set
   without one). 'committed' the special id, then the commit's word with its low byte 1 (the original's D0).
   'scratch' the hold test's word, then the difficulty update's scratch word (the original's D1). */
uint32_t cammy::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t reversal_id = player->reversal_id;
	cycles((reversal_id != SPIN_DRIVE_SMASHER) ? 26 : 24);
	cycles(18);
	if (reversal_id != SPIN_DRIVE_SMASHER)
		scratch = action_hold_plain(p_zero);
	else
		scratch = action_hold(player, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	if (reversal_id == SPIN_DRIVE_SMASHER)
		cycles(10);
	my.special_id = player->reversal_id;
	uint32_t committed = my.special_id;
	scratch = cammy_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case HOOLIGAN_COMBINATION:
		my.hooligan_combination_strength_pending = player->reversal_strength;
		cycles(20);
		hooligan_combination_commit(committed, scratch, strength_table, p_zero);
		return committed;
	case SPIN_DRIVE_SMASHER:
		/* (the Spin Drive Smasher has no strength of its own: the reversal's goes to the Cannon Spike's, as
		   the original has it) */
		my.cannon_spike_strength = player->reversal_strength;
		cycles(20);
		spin_drive_smasher_commit(committed, scratch, strength_table, p_zero);
		return committed;
	case CANNON_SPIKE:
		committed = reversal_commit(cannon_spike_move(), scratch, strength_table, p_zero);
		return committed;
	case SPIRAL_ARROW:
		committed = reversal_commit(spiral_arrow_move(), scratch, strength_table, p_zero);
		return committed;
	case SPINNING_KNUCKLE:
		committed = reversal_commit(spinning_knuckle_move(), scratch, strength_table, p_zero);
		return committed;
	default:
		invalid_jump(cammy_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
	return committed;
}

/* Counts down a motion's window (the test's charge with frames left is open_cycles): at its end the motion
   starts over and true is handed back. */
bool cammy::motion_window_out(uint8_t &step, uint8_t &window, uint32_t open_cycles)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : open_cycles);
	if (left != 1u)
		return false;
	step = 0u;
	cycles(32);
	return true;
}

/* Whether the stick (curr_input_facing & 0xF) is at direction; when not, charges the miss. */
bool cammy::stick_at(uint16_t direction)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick == direction)
		return true;
	cycles(16);
	return false;
}

/* Moves a motion on to its next step and opens a window for it at random (one of 0x20), longer by the
   motion's extra frames. 'rng_taps' the taps word rng leaves (the original's D1). */
void cammy::motion_advance(const motion &m, uint32_t &rng_taps)
{
	bool zero = false;

	m.step += 2u;
	cycles(26);
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	m.window = m.windows[random & 0x1Fu];
	if (m.longer == 0u)
	{
		cycles(46);
		return;
	}
	m.window += m.longer;
	cycles(62);
}

/* A motion's first step: with the stick at direction, moves on. 'rng_taps' the taps word rng leaves (the original's
   D1). */
void cammy::motion_start(uint16_t direction, const motion &m, uint32_t &rng_taps)
{
	if (!stick_at(direction))
		return;
	motion_advance(m, rng_taps);
}

/* A motion's step by the stick alone: within the window (else the motion starts over), with the stick at
   direction moves on (branch: the Hooligan Combination's and the Spin Drive Smasher's charge 10 more). 'rng_taps'
   the taps word rng leaves (the original's D1). */
void cammy::motion_direction(uint16_t direction, const motion &m, uint32_t open_cycles, bool branch, uint32_t &rng_taps)
{
	if (motion_window_out(m.step, m.window, open_cycles))
		return;
	if (!stick_at(direction))
		return;
	if (branch)
		cycles(10);
	motion_advance(m, rng_taps);
}

/* A motion's last direction: within the window, with the stick at direction, one of buttons pressed or
   released hands back true (p_pressed its bits); without one the motion moves on to the button alone with
   button_window 0xC frames. 'mask_word' the buttons' mask, left in its low word (the original's D1). */
bool cammy::motion_last(uint16_t direction, uint16_t buttons, const motion &m, uint8_t &button_window, uint32_t open_cycles, uint32_t &mask_word, uint32_t &p_pressed)
{
	if (motion_window_out(m.step, m.window, open_cycles))
		return false;
	if (!stick_at(direction))
		return false;
	bool zero = false;
	set_low_word(mask_word, buttons);
	cycles(26);
	input_edge((uint16_t)mask_word, p_pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released((uint16_t)mask_word, p_pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			m.step += 2u;
			button_window = 0xCu;
			cycles(48);
			return false;
		}
	}
	return true;
}

/* A motion's button alone: within the window (else the motion starts over), one of buttons pressed or
   released hands back true (p_pressed its bits; the release test's charge without one is
   released_cycles). 'mask_word' the buttons' mask, left in its low word (the original's D1). */
bool cammy::motion_button(uint16_t buttons, uint8_t &step, uint8_t &window, uint32_t open_cycles, uint32_t released_cycles, uint32_t &mask_word, uint32_t &p_pressed)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	bool zero = false;
	set_low_word(mask_word, buttons);
	cycles(26);
	input_edge((uint16_t)mask_word, p_pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released((uint16_t)mask_word, p_pressed, zero);
		cycles(zero ? 10 : released_cycles);
		if (zero)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* Steps the Hooligan Combination's motion by its step (0x091AE0): back, down, down-forward, up-forward and
   a punch, or then a punch. Hands back D1. 'motion_word' the motion's work word (jump table's offset, tested
   buttons), handed back (the original's D1). */
uint32_t cammy::hooligan_combination_motion(uint32_t motion_word)
{
	const motion m = hooligan_combination_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, cammy_hooligan_combination_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case HOOLIGAN_MOTION_BACK:
		hooligan_combination_motion_back(m);
		return motion_word;
	case HOOLIGAN_MOTION_DOWN:
		motion_direction(DOWN, m, 28, true, ignored);
		return motion_word;
	case HOOLIGAN_MOTION_DOWN_FORWARD:
		motion_direction(DOWN_FORWARD, m, 28, true, ignored);
		return motion_word;
	case HOOLIGAN_MOTION_UP_FORWARD:
		if (!motion_last(UP_FORWARD, PUNCHES, m, my.hooligan_combination_button_window, 28, motion_word, pressed))
			return motion_word;
		return hooligan_combination_strength_pick((uint8_t)pressed);
	case HOOLIGAN_MOTION_PUNCH:
		if (!motion_button(PUNCHES, m.step, my.hooligan_combination_button_window, 28, 8, motion_word, pressed))
			return motion_word;
		return hooligan_combination_strength_pick((uint8_t)pressed);
	default:
		invalid_jump(cammy_hooligan_combination_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Hooligan Combination's first step: with the stick back (with or without up or down), moves on. */
void cammy::hooligan_combination_motion_back(const motion &m)
{
	uint32_t ignored = 0;

	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		cycles(16);
		return;
	}
	motion_advance(m, ignored);
}

/* Picks the Hooligan Combination's strength (0, 2 or 4) by the light and medium punch bits of pressed; with
   the button window not below the strength's least (0x091BC4) keeps it as pending and records it as the
   reversal's unless one is latched; with the button still held commits the move, else with the reversal
   flag set latches the reversal. Hands back D1. */
uint32_t cammy::hooligan_combination_strength_pick(uint8_t pressed)
{
	uint32_t strength_word = 0u;    /* the strength, then what action_hold_plain leaves */
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength_word = 2u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength_word = 4u;
			cycles(4);
		}
	}
	const uint8_t least = (uint8_t)cammy_hooligan_combination_strength_pick_data[strength_word / 2u];
	cycles((my.hooligan_combination_button_window < least) ? 36 : 34);
	if (my.hooligan_combination_button_window < least)
	{
		cycles(16);
		return strength_word;
	}
	my.hooligan_combination_strength_pending = strength_word;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = HOOLIGAN_COMBINATION;
		player->reversal_strength = strength_word;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t ignored = 0, ignored_2 = 0;
		hooligan_combination_commit(ignored, strength_word, ignored_2, released);
		return strength_word;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return strength_word;
}

/* Commits the Hooligan Combination: the special move state, its motion over, the substate and variant
   cleared, its id and its pending strength, the attack flag set and counted, the difficulty event. D0's
   low byte 1, p_zero clear. 'committed' the difficulty event's word with its low byte 1: committed (the original's
   D0). 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
void cammy::hooligan_combination_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hooligan_combination_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_id = HOOLIGAN_COMBINATION;
	my.hooligan_combination_strength = my.hooligan_combination_strength_pending;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(150);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* With the super gauge's gate open, steps the Spin Drive Smasher's motion by its step (0x091C4C): down,
   down-forward, forward, down, down-forward and a kick, or then a kick. Hands back D1. 'motion_word' the motion's
   work word (jump table's offset, tested buttons), handed back (the original's D1). */
uint32_t cammy::spin_drive_smasher_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 8);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const motion m = spin_drive_smasher_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, cammy_spin_drive_smasher_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case SUPER_MOTION_DOWN:
		motion_start(DOWN, m, ignored);
		return motion_word;
	case SUPER_MOTION_DOWN_FORWARD:
		motion_direction(DOWN_FORWARD, m, 24, true, ignored);
		return motion_word;
	case SUPER_MOTION_FORWARD:
		motion_direction(FORWARD, m, 24, true, ignored);
		return motion_word;
	case SUPER_MOTION_DOWN_AGAIN:
		motion_direction(DOWN, m, 24, true, ignored);
		return motion_word;
	case SUPER_MOTION_KICK:
		if (!motion_last(DOWN_FORWARD, KICKS, m, m.window, 24, motion_word, pressed))
			return motion_word;
		return spin_drive_smasher_strength_pick((uint16_t)pressed);
	case SUPER_MOTION_KICK_ALONE:
		if (!motion_button(KICKS, m.step, m.window, 28, 12, motion_word, pressed))
			return motion_word;
		return spin_drive_smasher_strength_pick((uint16_t)pressed);
	default:
		invalid_jump(cammy_spin_drive_smasher_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the Spin Drive Smasher's strength (0, 2 or 4) by the light and medium kick bits of pressed and
   records it as the reversal's unless one is latched; with the button still held commits the move, else
   with the reversal flag set latches the reversal. Hands back D1. */
uint32_t cammy::spin_drive_smasher_strength_pick(uint16_t pressed)
{
	uint8_t strength = 0u;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength = 2u;
		cycles((pressed & MEDIUM_KICK) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength = 4u;
			cycles(8);
		}
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SPIN_DRIVE_SMASHER;
		player->reversal_strength = strength;
		cycles(28);
	}

	bool released = false;
	cycles(18);
	uint32_t result = action_hold(player, released);    /* what action_hold leaves, then the commit's scratch */
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = SPIN_DRIVE_SMASHER;
		cycles(26);
		uint32_t ignored = 0, ignored_2 = 0;
		spin_drive_smasher_commit(ignored, result, ignored_2, released);
		return result;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 24);
	if (player->reversal_commit_latch == 0u)
	{
		cycles((player->reversal_flag == 0u) ? 22 : 24);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return result;
}

/* Commits the Spin Drive Smasher: the special move state, its motion over, the substate and variant
   cleared, no hit landed yet, the attack flag set and counted, the difficulty event. D0's low byte 1,
   p_zero clear. 'committed' the difficulty event's word with its low byte 1: committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
void cammy::spin_drive_smasher_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.spin_drive_smasher_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_hit_landed = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(130);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* Steps the Cannon Spike's motion by its step (0x091DC8). Hands back D1. 'motion_word' the motion's work
   word (jump table's offset, tested buttons), handed back (the original's D1). */
uint32_t cammy::cannon_spike_motion(uint32_t motion_word)
{
	const motion m = cannon_spike_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, cammy_cannon_spike_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(FORWARD, m, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN, m, 24, false, ignored);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(DOWN_FORWARD, KICKS, m, m.window, 24, motion_word, pressed))
			return motion_word;
		return strength_pick(cannon_spike_move(), (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, m.step, m.window, 24, 8, motion_word, pressed))
			return motion_word;
		return strength_pick(cannon_spike_move(), (uint16_t)pressed);
	default:
		invalid_jump(cammy_cannon_spike_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks a special move's strength (0, 2 or 4) by its light and medium button bits in pressed (the Cannon
   Spike's, the Spiral Arrow's and the Spinning Knuckle's code); with the motion's window not below the
   strength's least keeps it as pending and records it as the reversal's unless one is latched; with the
   button still held commits the move with it, else (the latch read again first for the Spiral Arrow) with
   the reversal flag set latches the reversal. Hands back D1. */
uint32_t cammy::strength_pick(const special_move &move, uint16_t pressed)
{
	uint32_t strength_word = 0u;    /* the strength, then what action_hold_plain leaves */
	const uint16_t medium_button = (uint16_t)(move.light_button << 1);
	cycles((pressed & move.light_button) != 0u ? 24 : 22);
	if ((pressed & move.light_button) == 0u)
	{
		strength_word = 2u;
		cycles((pressed & medium_button) != 0u ? 28 : 26);
		if ((pressed & medium_button) == 0u)
		{
			strength_word = 4u;
			cycles(8);
		}
	}
	const uint8_t least = (uint8_t)move.least_windows[strength_word / 2u];
	cycles((move.window < least) ? 36 : 38);
	if (move.window < least)
	{
		cycles(16);
		return strength_word;
	}
	move.pending = strength_word;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = move.id;
		player->reversal_strength = strength_word;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = move.id;
		move.strength = move.pending;
		cycles(46);
		uint32_t ignored = 0;
		special_commit(move, strength_word, ignored, released);
		return strength_word;
	}
	if (move.latch_recheck)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
		{
			cycles(16);
			return strength_word;
		}
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return strength_word;
}

/* A reversal's commit of one of the three: the reversal's strength as the move's, then its commit. Hands back
   the commit's D0 (1). 'scratch' the difficulty update's scratch word (the original's D1). */
uint32_t cammy::reversal_commit(const special_move &move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	move.strength = player->reversal_strength;
	cycles(20);
	return special_commit(move, scratch, strength_table, p_zero);
}

/* Commits one of the three: the special move state, its motion over, the substate and variant cleared, no
   hit landed yet (not the Spiral Arrow), the attack flag set and counted, the difficulty event and the
   move's meter added to the super meter (the Spiral Arrow's: 7 and its strength). Hands back D0, 1; p_zero
   clear. 'scratch' the difficulty update's scratch word, its low word handed back (the original's D1). */
uint32_t cammy::special_commit(const special_move &move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t update_scratch = scratch;
	uint32_t ignored = 0;
	const bool spiral_arrow = (move.id == SPIRAL_ARROW);

	player->state = PLAYER_SPECIAL_MOVE;
	move.step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	if (!spiral_arrow)
		my.special_hit_landed = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(spiral_arrow ? 114 : 130);
	difficulty_event(ignored, update_scratch, strength_table);
	if (spiral_arrow)
	{
		const uint8_t meter_amount = (uint8_t)(move.meter + move.strength);
		cycles(34);
		super_meter_add(meter_amount);
	}
	else
	{
		cycles(22);
		super_meter_add(move.meter);
	}
	cycles(24);
	set_low_word(scratch, update_scratch);
	p_zero = false;
	return 1u;
}

/* Steps the Spiral Arrow's motion by its step (0x091F2C). Hands back D1. 'motion_word' the motion's work
   word (jump table's offset, tested buttons), handed back (the original's D1). */
uint32_t cammy::spiral_arrow_motion(uint32_t motion_word)
{
	const motion m = spiral_arrow_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, cammy_spiral_arrow_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(DOWN, m, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN_FORWARD, m, 24, false, ignored);    /* (honda_oicho_throw_motion_dir6's code) */
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, KICKS, m, m.window, 24, motion_word, pressed))
			return motion_word;
		return strength_pick(spiral_arrow_move(), (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, m.step, m.window, 24, 8, motion_word, pressed))
			return motion_word;
		return strength_pick(spiral_arrow_move(), (uint16_t)pressed);
	default:
		invalid_jump(cammy_spiral_arrow_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The standing punch by its strength (0x09221A): the light one, or the medium and heavy one or a throw. 'sound_id'
   the sound request's id pair (the original's D1). */
void cammy::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, cammy_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light(0u, 0x10u, 1u, 0x14u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_normal_or_throw(3u, 0x40u, 1u, 0u, FACING_LEFT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(5u, 4u, 2u, 0u, FACING_LEFT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(cammy_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing kick by its strength (0x09230A): the light one, or the medium and heavy one or a throw. 'sound_id'
   the sound request's id pair (the original's D1). */
void cammy::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, cammy_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light(1u, 0u, 0xFFu, 8u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_normal_or_throw(3u, 0x18u, 1u, 4u, FACING_RIGHT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(5u, 0x18u, 2u, 4u, FACING_RIGHT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(cammy_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing light normal (the punch's and the kick's code): marks the light attack with its button for
   the chain (button_high, button_low), its near and far choices (the far one's start mode and range), the
   step 1, or 0 within range of the opponent, and requests sound variant 0. 'sound_id' the sound request's id pair
   (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the sound request's kept value (the original's A4). */
void cammy::stand_light(uint8_t button_high, uint8_t button_low, uint8_t far_start_mode, uint8_t far_range, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.attack_button_high = button_high;
	my.attack_button_low = button_low;
	my.near_action_step = 0u;
	my.near_start_mode = 1u;
	my.far_action_step = 1u;
	my.far_start_mode = far_start_mode;
	my.far_range_high = 0u;
	my.far_range_low = far_range;
	player->action_step = 1u;
	cycles((player->x_gap >= far_range) ? 154 : 152);
	if (player->x_gap < far_range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	my.last_action_step = player->action_step;
	cycles(34);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium or heavy normal (the punch's and the kick's code): with the stick back or forward
   tries the throw of kind throw_kind, and when it is made faces facing_forward (the other way without
   forward) with the throw's step 6; else the normal (stand_near_far). The stick is read as it is (curr_input),
   not by facing. */
void cammy::stand_normal_or_throw(uint8_t far_step, uint16_t range, uint8_t sound_variant, uint32_t throw_kind, uint8_t facing_forward, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	const uint16_t back_or_forward = curr_input & 3u;
	cycles((back_or_forward == 0u) ? 34 : 32);
	if (back_or_forward == 0u)
	{
		stand_near_far(far_step, range, sound_variant, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	bool zero = false;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		stand_near_far(far_step, range, sound_variant, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->facing = facing_forward;
	cycles(((uint8_t)player->curr_input & 2u) != 0u ? 48 : 46);
	if (((uint8_t)player->curr_input & 2u) == 0u)
	{
		player->facing = facing_forward ^ 1u;
		cycles(16);
	}
	player->action_step = 6u;
	cycles(32);
}

/* A standing normal's step: far_step, or the one before it within range of the opponent, with its sound
   variant. 'sound_id' the sound request's id pair (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound request's
   kept value (the original's A4). */
void cammy::stand_near_far(uint8_t far_step, uint16_t range, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	cycles((player->x_gap >= range) ? 42 : 40);
	if (player->x_gap < range)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping normal by its strength (table; the punch's and the kick's code): the light one, or the medium
   and heavy one or an air throw of kind throw_kind; then its animation (group anim_group). 'frame_word' the frame
   word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void cammy::jump_normal_pick(const uint16_t *table, uint32_t table_address, uint32_t anim_group, uint32_t throw_kind, uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t group_word = frame_word;
	uint32_t offset_copy = hit_offset_x;
	const uint32_t kept_loader = anim_loader;

	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(group_word, table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(kept_loader, player, group_word, loader_facing, sound_third);
		break;
	case STRENGTH_MEDIUM:
		jump_normal_or_throw(action_step_1_or_4, throw_kind, curr_input, anim_record, kept_loader, group_word, loader_facing, sound_third, offset_copy);
		break;
	case STRENGTH_HEAVY:
		jump_normal_or_throw(action_step_2_or_5, throw_kind, curr_input, anim_record, kept_loader, group_word, loader_facing, sound_third, offset_copy);
		break;
	default:
		invalid_jump(table_address + (int16_t)group_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, anim_group);
	cycles(30);
	bool negative = false;
	uint32_t new_loader = 0;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, new_loader, negative);
	frame_word = group_word;
	set_low_word(hit_offset_x, offset_copy);
	anim_loader = new_loader;
}

/* A jumping medium or heavy normal (the punch's and the kick's code): near the ground or without a
   direction the normal (normal: the shared action_step_1_or_4 or action_step_2_or_5); else tries the air
   throw of kind throw_kind, and when it is made marks it with the throw's step 6. 'anim_record' the animation record
   handed to the air throw (the original's A0). 'kept_loader' the animation loader entry handed to the normal and the
   throw (the original's A4). 'sound_id' the sound request's id pair (the original's D1). 'loader_facing' the sound
   request's pan, or the facing the throw leaves (the original's D2). 'sound_third' the sound request's third
   longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the throw (the original's D4). */
void cammy::jump_normal_or_throw(jump_normal_step normal, uint32_t throw_kind, uint8_t curr_input, uint32_t anim_record, uint32_t kept_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x)
{
	cycles(18);
	const bool near_ground = player_ground_proximity_test_30(player);
	cycles(near_ground ? 10 : 8);
	if (near_ground)
	{
		normal(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	const uint16_t direction = curr_input & 7u;
	cycles((direction == 0u) ? 18 : 16);
	if (direction == 0u)
	{
		normal(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	bool zero = false, negative = false;
	cycles(22);
	sound_id = throw_attempt_air_ok(throw_kind, loader_facing, sound_third, hit_offset_x, anim_record, kept_loader, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		normal(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	my.plain_jump_attack = 1u;
	player->action_step = 6u;
	cycles(48);
}

/* The normal's state (player_states' entry): during the hit freeze counts it down; else runs the normal by its
   action mode (0x092620): standing (normal_stand), crouching (normal_crouch) or in the air (her air throws,
   air_throw). 'state_index' the dispatch word whose high byte the index keeps (the original's D0). 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void cammy::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, cammy_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		air_throw(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing normal by its action phase (0x092632): the punches here (normal_stand_punch), the kicks by the
   shared cammy_normal_step (which comes back for her kick throw, kick_throw). 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw
   reach word handed down (the original's D4). */
void cammy::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, cammy_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cammy_normal_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its action step (0x092644): steps 0 to 5 the plain normals, 6 the throw. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void cammy::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, cammy_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_THROW:
		punch_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching normal by its action step (her table has no phase level): its three (steps 0 to 2) are plain.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'throw_reach' the throw reach word handed down (the original's D4). */
void cammy::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, cammy_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(cammy_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The air throw by its action phase (0x09268E): the punch's or the kick's. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader may leave (the original's D2). 'frames_left' the frames-left word handed down (the original's D3).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::air_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, cammy_air_throw_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		air_punch_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		air_kick_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (0x09269E): its animation's start, then its run. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach word
   handed down (the original's D4). */
void cammy::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = cammy(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: steps the substate and starts the animation group the table at 0x0926C4 holds for the
   action mode doubled plus the action phase (kept as the normal's group for a chain), at the action step
   (ken_action_phase_animation_start_b's code, which the original has again here). 'state_index' the register
   whose high byte the table index keeps (the original's D0). 'group_out' the animation group started, in its low
   word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   Returns the animation loader's address (the original's A4). */
uint32_t cammy::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = cammy_normal_action_step_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral; at a frame whose low byte is set, a light one
   whose button (attack_button_high and _low) is newly pressed starts again where player_stand_checks lets it
   (counted, the opponent's byte 0x4A cleared, its sound, the near or far step by the distance with its start
   mode: none when the step changed, frame 7 when negative, one frame on when set), or else she goes to her
   neutral pose's handler (for a light kick, the punches taken out of the input); else it animates. 'frame_word'
   the frame word the animation advance leaves (the original's D1). 'mode_byte' the start mode byte for a
   chained normal, the throw reach word on the way (the original's D4). */
void cammy::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &mode_byte, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, mode_byte, ignored, anim_loader, p_player);
		return;
	}
	const auto animate = [&] {
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
	};
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		animate();
		return;
	}
	cycles((player->cammy.light_attack == 0u) ? 22 : 24);
	if (player->cammy.light_attack == 0u)
	{
		animate();
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->cammy.attack_button_high << 8u) | player->cammy.attack_button_low);
	cycles((pressed == 0u) ? 50 : 52);
	if (pressed == 0u)
	{
		animate();
		return;
	}
	cycles(20);
	const bool allowed = player_methods(player).player_stand_checks();
	cycles(allowed ? 10 : 8);
	if (allowed)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		player->action_step = player->cammy.near_action_step;
		set_low_byte(mode_byte, player->cammy.near_start_mode);
		const uint16_t far_range = (((uint32_t)player->cammy.far_range_high << 8u) | player->cammy.far_range_low);
		cycles((player->x_gap < far_range) ? 66 : 64);
		if (far_range <= player->x_gap)
		{
			player->action_step = player->cammy.far_action_step;
			set_low_byte(mode_byte, player->cammy.far_start_mode);
			cycles(32);
		}
		const uint8_t last_action_step = player->cammy.last_action_step;
		player->cammy.last_action_step = player->action_step;
		cycles((last_action_step == player->cammy.last_action_step) ? 54 : 52);
		if (last_action_step != player->cammy.last_action_step)
		{
			mode_byte &= ~0xFFu;
			cycles(4);
		}
		set_low_word(frame_word, player->cammy.normal_anim_group);
		uint32_t anim_index = player->action_step;
		cycles((int8_t)mode_byte >= 0 ? 38 : 36);
		if ((int8_t)mode_byte < 0)
		{
			mode_byte &= ~0xFFu;
			anim_index = 7u;
			cycles(12);
		}
		bool negative = false;
		cycles(18);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		cycles((uint8_t)mode_byte != 0u ? 14 : 12);
		if ((uint8_t)mode_byte == 0u)
		{
			cycles(16);
			return;
		}
		player->anim_frames_left = 1u;
		cycles(16);
		animate();
		return;
	}
	const uint16_t button = (((uint32_t)player->cammy.attack_button_high << 8u) | player->cammy.attack_button_low);
	cycles((button != LIGHT_KICK) ? 26 : 24);
	if (button == LIGHT_KICK)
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
		human_neutral_stand(frame_word, loader_facing, frames_left, mode_byte, ignored, anim_loader, p_player);
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 4:
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, mode_byte, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, mode_byte, ignored, anim_loader);
		p_player = player;
		return;
	case 8:
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, mode_byte, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw by its substate (0x0928E2): its animation (the shared group 0x42 start), the hold, the
   slam, then animated back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'frames_left' the frames-left word handed down (the original's D3). 'anim_loader' the animation
   loader entry set_animation leaves (the original's A4). */
void cammy::punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		stand_animation_42_set(p_player, frame_word, loader_facing, anim_loader);    /* (the original has its own copy) */
		return;
	case THROW_HOLD:
	{
		uint32_t ignored = 0;
		cammy(p_player).punch_throw_hold(frame_word, loader_facing, frames_left, ignored, anim_loader);
		return;
	}
	case THROW_SLAM:
		cammy(p_player).punch_throw_slam(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw's hold (the player's and the computer's, which the original has twice): animates and
   moves her by the frame's high byte (the shared cpu_anim_nudge_x_hi, which the original has again
   in the player's copy); with the frame's low byte clear, keeps her by the opponent's
   frame; else moves on, the low byte cleared, on the ground, with the throw's voice. 'frame_word' the frame
   word the animation advance leaves, then the voice's sound id (the original's D1). 'anim_record' the animation
   record, then the opponent (the original's A0). */
void cammy::punch_throw_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	cpu_anim_nudge_x_hi(player);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		cammy_player_place_from_opponent_frame(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->pos_y = stage_ground_y;
	frame_word = 0x17E00A8u;
	cycles(74);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* The punch throw's slam: animates (nudged by the frame) to the frame whose low byte is set; there, on,
   the hit freeze 0xC for both, and the opponent hit (reaction 2, D2 0xB, damage 8, pushed 0x32 toward
   the side she faces) with the dust. 'attacker_facing' the side the opponent is hit from, the frame word the
   animation advance leaves on the way (the original's D1). 'hit_class' the hit's class byte (the original's D2).
   'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the push's x offset (the
   original's D4). 'effect_object' the hit effect object the hit leaves (the original's A4). */
void cammy::punch_throw_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, attacker_facing, ignored);
		cycles(10);
		cpu_anim_nudge_x_hi(player);    /* (the original has its own copy) */
		return;
	}
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);
	attacker_facing = player->facing;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	const uint32_t sounds = 0x1180050u;
	set_low_word(offset_x, 0xFFCEu);
	cycles((player->facing == FACING_LEFT) ? 142 : 140);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	hit_apply_damage(2u, 8u, sounds, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(ignored, effect_object);
}

/* The kick throw by its substate (0x0929AC; reached from the shared cammy_normal_step): its
   animation (the shared group 0x44 start), the leap and the landing (shared), the slam, the fall, then
   animated back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the
   way (the original's D1). 'frames_left' the frames-left word handed down (the original's D3). */
void cammy::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		stand_animation_44_set(p_player, frame_word, loader_facing, anim_loader);    /* (the original has its own copy) */
		return;
	case KICK_THROW_LEAP:
		player_methods(p_player).cammy_kick_throw_leap(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_LAND:
		frame_word = player_methods(p_player).cammy_kick_throw_land(frame_word);
		return;
	case KICK_THROW_SLAM:
		frame_word = cammy(p_player).kick_throw_slam(loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case KICK_THROW_FALL:
		cammy(p_player).kick_throw_fall(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's slam: on, the hit freeze 0xC for both, the opponent hit (reaction 2, D2 0xB, damage 0xB,
   pushed 0x16 away from the side she faces) with the dust, and her bounce off him (0x130 back, 0x800 up).
   'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the
   original's D3). 'offset_x' the push's x offset (the original's D4). 'effect_object' the hit effect object the
   hit leaves (the original's A4). Returns the side the opponent is hit from (the original's D1). */
uint32_t cammy::kick_throw_slam(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);
	uint32_t attacker_facing = player->facing ^ 1u;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	const uint32_t sounds = 0x1180050u;
	set_low_word(offset_x, 0x16u);
	cycles((player->facing == FACING_LEFT) ? 150 : 148);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	hit_apply_damage(2u, 0xBu, sounds, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	cycles(20);
	camera_shake_spawn_8_frames(ignored, effect_object);
	player->vel_x = 0x130;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0xB0;
	cycles((player->facing != FACING_LEFT) ? 86 : 84);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
	return attacker_facing;
}

/* The kick throw's fall: one frame on at the frame whose low byte is clear; with friction, falling to the
   floor, on with one frame on, the landing's sound and animated. 'frame_word' the frame word the animation advance
   leaves (the original's D1). */
void cammy::kick_throw_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->anim_frames_left = 1u;
		cycles(34);
		anim::advance(player, frame_word, ignored);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		bool aloft = false;
		uint32_t clamped = 0, scratch = 0;
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 12);
		if (!aloft)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(50);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			cycles(10);
			anim::advance(player, frame_word, ignored);
			return;
		}
	}
	cycles(16);
}

/* The air punch throw by its substate (0x092AF4): its start, the hit, the landing (the shared
   landing_clamp_pair_sound_b, which the original has again here), then back to neutral. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader may leave
   (the original's D2). 'frames_left' the frames-left word handed down (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void cammy::air_punch_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = cammy(p_player).air_punch_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_HIT:
	{
		uint32_t ignored = 0;
		cammy(p_player).air_punch_throw_hit(false, frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		return;
	}
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_END:
	{
		uint32_t ignored = 0;
		cycles(12);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	default:
		invalid_jump(cammy_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air punch throw's start: on, facing left with the stick's bit 1 (curr_input & 2) set, else right, the hit
   freeze 8 and the throw's voice. Returns the sound request's id pair (the original's D1). */
uint32_t cammy::air_punch_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->facing = FACING_LEFT;
	cycles(((uint8_t)player->curr_input & 2u) != 0u ? 64 : 62);
	if (((uint8_t)player->curr_input & 2u) == 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	player->hitfreeze_counter = 8u;
	uint32_t sound_id = 0x17E00A8u;
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* The air punch throw's hit (the player's and the computer's, which the original has twice): with
   friction; rising, or falling short of the floor, the hit at the frame whose low byte is set (on,
   reaction 8, D2 0xE, from the side she faces); landed, the landing's sound (the computer's defense flag
   cleared) and at that frame the hit of the landing (substate AIR_THROW_END, reaction 0xC, D2 0xC; the
   computer's 0xE); else animates. 'frame_word' the frame word the animation advance leaves, then the hit's facing
   latch or the landing's sound id (the original's D1). 'hit_class' the hit's class byte, the sound request's pan
   on the way (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0).
   'effect_object' the hit effect object the hit leaves (the original's A4). */
void cammy::air_punch_throw_hit(bool cpu, uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	const auto hit = [&](bool landed) {
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		if (landed)
			player->substate = AIR_THROW_END;
		else
			player->substate += 2u;
		set_low_byte(frame_word, player->facing);
		set_low_byte(hit_class, (landed && !cpu) ? 0xCu : 0xEu);
		player->facing_latch = frame_word;
		cycles(62);
		hit_apply(landed ? 0xCu : 8u, frame_word, hit_class, damage, anim_record, effect_object);
	};
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		hit(false);
		return;
	}
	cycles(18);
	bool aloft = false;
	uint32_t clamped = 0, scratch = 0;
	floor_clamp(player, clamped, frame_word, aloft);
	cycles(aloft ? 10 : 8);
	if (aloft)
	{
		hit(false);
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		player->air_state = 0u;
		if (cpu)
			player->ai_defense_flag = 0u;
		cycles(cpu ? 50 : 34);
		sound_req_pair(player, frame_word, hit_class, third, effect_object);
	}
	hit(true);
}

/* The air kick throw by its substate (0x092BB0): its start, the slam, the landing, then animated back to
   neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'frames_left' the frames-left word handed down (the
   original's D3). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::air_kick_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = cammy(p_player).air_kick_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_HIT:
		cammy(p_player).air_kick_throw_slam(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
	{
		uint32_t ignored = 0;
		cammy(p_player).air_kick_throw_land(frame_word, loader_facing, frames_left, ignored, anim_loader);
		return;
	}
	case AIR_THROW_END:
		air_kick_throw_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air kick throw's start: on, facing right with the stick's bit 1 (curr_input & 2) set, else left, stopped
   with a light fall (0x40), the hit freeze 8 for both and the throw's voice. Returns the sound request's id pair
   (the original's D1). */
uint32_t cammy::air_kick_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->facing = FACING_RIGHT;
	cycles(((uint8_t)player->curr_input & 2u) != 0u ? 64 : 62);
	if (((uint8_t)player->curr_input & 2u) == 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x40;
	player->hitfreeze_counter = 8u;
	mem_write8((int16_t)player->opponent + 0x47u, 8u);
	uint32_t sound_id = 0x17F00A9u;
	cycles(130);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* The air kick throw's slam: animates at the frame whose low byte is clear; with friction, on the floor at
   the frame whose low byte is set, on: the attack over, the frame's low byte cleared, in the air bounced
   off (0x200 back, 0x800 up), the hit freeze 0x10 and 0xC, the opponent hit (reaction 2, D2 0xC, damage
   0xB, pushed 0x16 away from the side she faces) with the dust. 'attacker_facing' the side the opponent is hit from,
   the frame word the animation advance leaves on the way (the original's D1). 'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's
   variant byte (the original's D3). 'offset_x' the push's x offset (the original's D4). 'effect_object' the hit
   effect object the hit leaves (the original's A4). */
void cammy::air_kick_throw_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, attacker_facing, ignored);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	bool aloft = false;
	uint32_t clamped = 0, scratch = 0;
	floor_clamp(player, clamped, attacker_facing, aloft);
	cycles(aloft ? 10 : 8);
	if (!aloft)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->attack_flag = 0u;
			player->substate += 2u;
			player->anim_frame &= 0xFF00u;
			player->air_state = 1u;
			player->vel_x = 0x200;
			player->vel_y = 0x800;
			player->accel_x = 0;
			player->accel_y = 0x60;
			cycles((player->facing != FACING_LEFT) ? 150 : 148);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				cycles(16);
			}
			player->hitfreeze_counter = 0x10u;
			mem_write8((int16_t)player->opponent + 0x47u, 0xCu);
			attacker_facing = player->facing ^ 1u;
			set_low_byte(hit_class, 0xCu);
			set_low_byte(effect_variant, 2u);
			const uint32_t sounds = 0x1180050u;
			set_low_word(offset_x, 0x16u);
			cycles((player->facing == FACING_LEFT) ? 134 : 132);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(18);
			hit_apply_damage(2u, 0xBu, sounds, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
			cycles(12);
			camera_shake_spawn_8_frames(ignored, effect_object);
			return;
		}
	}
	cycles(16);
}

/* The air kick throw's landing (the player's and the computer's, which the original has twice): animates
   at the frame whose low byte is clear; with friction, not rising, landed on the floor, on, out of the
   air, with the landing's sound. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::air_kick_throw_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > 0 ? 22 : 20);
	if ((int16_t)player->vel_y <= 0)
	{
		cycles(18);
		bool aloft = false;
		uint32_t clamped = 0, scratch = 0;
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(42);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			return;
		}
	}
	cycles(16);
}

/* The air kick throw's recovery: animates; at the animation's end (its high byte negative), back to
   neutral. 'frame_word' the frame word the animation advance leaves (the original's D1). */
void cammy::air_kick_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(p_player, frame_word, ignored);
	const uint8_t anim_end = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)anim_end >= 0 ? 22 : 20);
	if ((int8_t)anim_end >= 0)
	{
		cycles(16);
		return;
	}
	cycles(12);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The special move state (player_arm_special's row 12 of char_dispatch_f_reversal_state): outside the hit
   freeze, runs the special move by its id (0x092CEC); in it, counts the freeze down, what is left kept as
   special_hit_landed until its last frame. 'frame_word' the frame word the animation advance leaves (the original's
   D1). 'third' the sound request's third longword (the original's D3). */
void cammy::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		const uint8_t left = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			p_player->cammy.special_hit_landed = p_player->hitfreeze_counter;
			cycles(20);
		}
		cycles(16);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->cammy.special_id);
	set_low_word(frame_word, cammy_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case HOOLIGAN_COMBINATION:
		hooligan_combination(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPIN_DRIVE_SMASHER:
		spin_drive_smasher(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPIRAL_ARROW:
		spiral_arrow(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CANNON_SPIKE:
		cannon_spike(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPINNING_KNUCKLE:
		spinning_knuckle(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The fields the player's and the computer's copies of a special move's code differ by: the strength
   (the computer's is its action_anim_sel), the flag of a hit landed, the wait for the next dust and the
   re-hit timer. */
uint8_t cammy::move_strength(bool cpu, uint8_t strength)
{
	return cpu ? player->action_anim_sel : strength;
}

uint8_t &cammy::hit_landed(bool cpu)
{
	return cpu ? my.object_launch_timer : my.special_hit_landed;
}

uint8_t &cammy::launch_timer(bool cpu)
{
	return cpu ? my.attack_button_high : my.object_launch_timer;
}

uint8_t &cammy::rehit_timer(bool cpu)
{
	return cpu ? my.cpu_rehit_timer : my.rehit_timer;
}

/* The Hooligan Combination by its substate (0x092D02): its start, the takeoff, the rise and the flight,
   then the grab, the air grab, the slide or the drop. 'frame_word' the frame word the animation advance leaves (the
   original's D1). */
void cammy::hooligan_combination(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_hooligan_combination_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOOLIGAN_START:
		anim_loader = cammy(p_player).hooligan_combination_start(false, frame_word, loader_facing, anim_record);
		return;
	case HOOLIGAN_TAKEOFF:
		cammy(p_player).hooligan_combination_takeoff(false, frame_word, anim_record);
		return;
	case HOOLIGAN_RISE:
		cammy(p_player).hooligan_combination_rise(frame_word, anim_record);
		return;
	case HOOLIGAN_FLIGHT:
		cammy(p_player).hooligan_combination_flight(false, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case HOOLIGAN_GRAB:
		hooligan_combination_grab(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HOOLIGAN_AIR_GRAB:
		hooligan_combination_air_grab(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HOOLIGAN_SLIDE:
		hooligan_combination_slide_phase(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HOOLIGAN_DROP:
		hooligan_combination_drop(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_hooligan_combination_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hooligan Combination's start (the player's and the computer's, which the original has twice): on,
   the least height for its grabs 0x10 (the computer's in far_range), the height its grab needs by the
   opponent's byte 0x391 (the table at 0x092D3E; the computer's at 0x0B439A), its animation (group 0x58).
   'group_word' the animation group, left in its low word (the original's D1). */
uint32_t cammy::hooligan_combination_start(bool cpu, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	if (cpu)
	{
		my.far_range_high = 0u;
		my.far_range_low = 0x10u;
	}
	else
		my.hooligan_combination_min_height = 0x10u;
	const uint16_t opponent_byte = mem_read8((int16_t)player->opponent + 0x391u);
	const uint16_t grab_height = (cpu ? cammy_cpu_phase_8_start_data : cammy_hooligan_combination_start_data)[(uint8_t)(opponent_byte * 2u) / 2u];
	if (cpu)
		my.cpu_hooligan_grab_height = grab_height;
	else
		my.hooligan_combination_grab_height = grab_height;
	uint32_t anim_group = 0x58u, anim_index = 0u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(120);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Hooligan Combination's takeoff (the player's and the computer's): animates; at the animation's
   step, on, in the air with its speeds by the strength (the tables at 0x092DA2; the computer's at
   0x0B43FE), mirrored facing left. 'frame_word' the frame word the animation's advance leaves (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::hooligan_combination_takeoff(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)move_strength(cpu, my.hooligan_combination_strength) << 2);
		if (cpu)
		{
			player->vel_x = cammy_cpu_phase_8_sub_2_data[strength_x4 / 2u];
			player->accel_x = cammy_cpu_phase_8_takeoff_accel_x[strength_x4 / 2u];
			player->vel_y = cammy_cpu_phase_8_takeoff_vel_y[strength_x4 / 2u];
			player->accel_y = cammy_cpu_phase_8_takeoff_accel_y[strength_x4 / 2u];
		}
		else
		{
			player->vel_x = cammy_hooligan_combination_sub_2_data[strength_x4 / 2u];
			player->accel_x = cammy_hooligan_combination_takeoff_accel_x[strength_x4 / 2u];
			player->vel_y = cammy_hooligan_combination_takeoff_vel_y[strength_x4 / 2u];
			player->accel_y = cammy_hooligan_combination_takeoff_accel_y[strength_x4 / 2u];
		}
		cycles((player->facing != FACING_LEFT) ? 168 : 166);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Hooligan Combination's rise (the player's and the computer's, the same code at two addresses):
   animates; at a frame whose low byte is set, on, 0x28 higher; with friction. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void cammy::hooligan_combination_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->pos_y += 0x28u;
		cycles(36);
	}
	cycles(10);
	apply_friction(player);
}

/* The Hooligan Combination's flight (the player's and the computer's): with friction; landed, the slide
   (9 to the super meter, animation 3); still high enough or rising, animates. Low enough, with a kick
   newly pressed and the stick back or forward (the computer always), tries the throw of kind 3: made, out
   of the air, throw-immune, 0xD to the super meter, the grab (animation 1) or, with the opponent in the
   air or standing taller than her height above him, the air grab (animation 2). The player's without the
   stick or the throw drops (4 to the super meter, animation 4); the computer animates. 'frame_word' the frame word
   the animation advance leaves (the original's D1). 'loader_facing' the facing the animation loader leaves, or her
   height above the opponent (the original's D2). 'frames_left' the frames-left word handed down (the original's D3).
   'throw_reach' the throw reach word handed down (the original's D4). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void cammy::hooligan_combination_flight(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t reach_copy = throw_reach;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	const auto animate = [&] {
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		set_low_word(throw_reach, reach_copy);
	};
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
			player->substate = HOOLIGAN_SLIDE;
			player->air_state = 0u;
			cycles(54);
			super_meter_add(9u);
			set_low_word(frame_word, 0x58u);
			uint32_t anim_index = 3u;
			cycles(26);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			set_low_word(throw_reach, reach_copy);
			return;
		}
	}
	cycles(18);
	zero = outside_grab_window(cpu);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		animate();
		return;
	}
	bool drop = false;
	if (!cpu)
	{
		cycles(18);
		zero = kick_press_check(frame_word);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			animate();
			return;
		}
		const uint16_t back_or_forward = player->curr_input & 3u;
		cycles((back_or_forward == 0u) ? 30 : 28);
		drop = (back_or_forward == 0u);
	}
	if (!drop)
	{
		uint32_t throw_kind = 3u;
		cycles(26);
		frame_word = throw_attempt_air_ok(throw_kind, loader_facing, frames_left, reach_copy, anim_record, anim_loader, zero, negative);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->throw_immune = 1u;
			player->air_state = 0u;
			cycles(54);
			super_meter_add(0xDu);
			cycles(10);
			const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
			set_low_word(loader_facing, player->pos_y);
			set_low_word(loader_facing, loader_facing - opponent->pos_y);    /* her height above him */
			set_low_word(frame_word, 0x58u);
			player->substate = HOOLIGAN_GRAB;
			uint32_t anim_index = 1u;
			cycles((opponent->air_state != 0u) ? 90 : 88);
			if (opponent->air_state != 0u)
			{
				player->substate = HOOLIGAN_AIR_GRAB;
				anim_index = 2u;
				cycles(24);
			}
			else
			{
				cycles((ANIM_RECORD(opponent->anim_ptr)->stance != 0u) ? 38 : 36);
				if (ANIM_RECORD(opponent->anim_ptr)->stance == 0u)
				{
					const uint16_t grab_height = cpu ? my.cpu_hooligan_grab_height : my.hooligan_combination_grab_height;
					cycles((grab_height <= (uint16_t)loader_facing) ? 22 : 20);
					if ((uint16_t)loader_facing < grab_height)
					{
						player->substate = HOOLIGAN_AIR_GRAB;
						anim_index = 2u;
						cycles(24);
					}
				}
			}
			cycles(10);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			set_low_word(throw_reach, reach_copy);
			return;
		}
		if (cpu)
		{
			animate();
			return;
		}
	}
	player->substate = HOOLIGAN_DROP;
	cycles(38);
	super_meter_add(4u);
	set_low_word(frame_word, 0x58u);
	uint32_t anim_index = 4u;
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	set_low_word(throw_reach, reach_copy);
}

/* Whether no kick is newly pressed (the original's zero flag). 'kick_mask' the kicks' mask, left in its low word
   (the original's D1). */
bool cammy::kick_press_check(uint32_t &kick_mask)
{
	uint32_t ignored = 0;
	bool none_pressed = false;

	cycles(26);
	input_edge(KICKS, ignored, none_pressed);
	cycles(none_pressed ? 10 : 8);
	cycles(20);
	set_low_word(kick_mask, KICKS);
	return none_pressed;
}

/* Whether the Hooligan Combination cannot grab now: true while she is rising, or falling with pos_y less 0x28
   (unsigned) under the least grab height (the computer's in far_range). */
bool cammy::outside_grab_window(bool cpu)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	cycles((int16_t)player->vel_y >= 0 ? 42 : 40);
	if ((int16_t)player->vel_y < 0)
	{
		const uint16_t min_height = cpu ? (uint16_t)(((uint32_t)my.far_range_high << 8u) | my.far_range_low) : my.hooligan_combination_min_height;
		cycles((height < min_height) ? 22 : 20);
		if (min_height <= height)
		{
			cycles(20);
			return false;
		}
	}
	cycles(20);
	return true;
}

/* The Hooligan Combination's grab by its state variant (0x092E6C): the hold, the fall, the slam, the bounce,
   then animated back to neutral (anim::advance_or_neutral, which the original has again here). 'frame_word' the frame word the
   animation advance leaves (the original's D1). 'throw_reach' the throw reach word handed down (the original's D4).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::hooligan_combination_grab(uint16_t substate, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_hooligan_combination_grab_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case GRAB_HOLD:
		cammy(p_player).throw_leap(false, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case GRAB_FALL:
		cammy(p_player).throw_fall(false, frame_word, anim_record);
		return;
	case GRAB_SLAM:
		frame_word = throw_slam(false, p_player, sound_pan, third, throw_reach, kept_pointer, anim_record);
		return;
	case GRAB_BOUNCE:
		cammy(p_player).hooligan_combination_grab_bounce(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case GRAB_RECOVER:
		anim::advance_or_neutral(frame_word, sound_pan, third, throw_reach, kept_pointer, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_hooligan_combination_grab_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A throw's hold and leap (the Hooligan Combination's grab's, by the state variant, the player's and the
   computer's; and the computer's kick throw's, by the substate: the original has it three times): animates;
   with the frame's low byte clear, keeps her by the opponent's frame; else on, leaping (0x100 back, 0x400
   up), with the leap's voice. 'frame_word' the frame word the animation
   advance leaves, then the voice's sound id (the original's D1). 'anim_record' the animation record, then the
   opponent (the original's A0). */
void cammy::throw_leap(bool kick_throw, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		cammy_player_place_from_opponent_frame(player, frame_word, anim_record);
		return;
	}
	if (kick_throw)
		player->substate += 2u;
	else
		player->state_variant += 2u;
	player->vel_x = 0x100;
	player->vel_y = 0x400;
	player->accel_x = 0;
	player->accel_y = 0x70;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	frame_word = 0x17F00A9u;
	cycles(22);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* A throw's fall (the Hooligan Combination's grab's, by the state variant, the player's and the
   computer's; and the computer's kick throw's, by the substate: the original has it three times): animates
   but on the frame 2; with friction, landed on the floor, on with one frame on, animated. 'frame_word' the frame
   word the animation's advance leaves, or the floor gap (the original's D1). 'anim_record' the animation record the
   advance goes on to (the original's A0). */
void cammy::throw_fall(bool kick_throw, uint32_t &frame_word, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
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
			if (kick_throw)
				player->substate += 2u;
			else
				player->state_variant += 2u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* A throw's slam (the Hooligan Combination's grab's, by the state variant, the player's and the
   computer's; and the computer's kick throw's, by the substate: the original has it three times): on, the
   hit freeze 0xC for both, the opponent hit (reaction 2, D2 0x8B, the kick throw's 0xB, damage 0xB, pushed
   0x16 away from the side she faces) with the dust, and her bounce off him (0x130 back, 0x800 up).
   Returns the side the opponent is hit from (the original's D1). 'hit_class' the hit's class byte (the original's
   D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the push's x offset (the
   original's D4). 'effect_object' the hit effect object the hit leaves (the original's A4). 'p_opponent' left at the
   opponent (the original's A0). */
uint32_t cammy::throw_slam(bool kick_throw, ram_ptr<struct player> thrower, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	if (kick_throw)
		thrower->substate += 2u;
	else
		thrower->state_variant += 2u;
	thrower->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	uint32_t attacker_facing = thrower->facing ^ 1u;
	set_low_byte(hit_class, kick_throw ? 0xBu : 0x8Bu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0x16u);
	cycles((thrower->facing == FACING_LEFT) ? 150 : 148);
	if (thrower->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	player_methods(thrower).hit_apply_damage(2u, 0xBu, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	cycles(20);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	thrower->vel_x = 0x130;
	thrower->vel_y = 0x800;
	thrower->accel_x = 0;
	thrower->accel_y = 0xB0;
	cycles((thrower->facing != FACING_LEFT) ? 86 : 84);
	if (thrower->facing == FACING_LEFT)
	{
		thrower->vel_x = 0u - thrower->vel_x;
		thrower->accel_x = 0u - thrower->accel_x;
		cycles(32);
	}
	cycles(16);
	return attacker_facing;
}

/* The grab's bounce (the player's and the computer's, the same code at two addresses): one frame on at the
   frame whose low byte is clear; with friction, falling to the floor, on with one frame on, the landing's
   sound and animated. 'frame_word' the frame word the animation advance leaves (the original's D1). */
void cammy::hooligan_combination_grab_bounce(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->anim_frames_left = 1u;
		cycles(34);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			player->state_variant += 2u;
			player->anim_frames_left = 1u;
			cycles(50);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The Hooligan Combination's air grab by its state variant (0x092FA2): the leap, the landing, the slam,
   then the recovery. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing'
   the facing byte the animation loader may leave (the original's D2). 'frames_left' the frames-left word handed down
   (the original's D3). 'throw_reach' the throw reach word handed down (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void cammy::hooligan_combination_air_grab(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_hooligan_combination_air_grab_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case AIR_GRAB_LEAP:
		frame_word = cammy(p_player).hooligan_combination_flip_leap(anim_record);
		return;
	case AIR_GRAB_LAND:
		cammy(p_player).hooligan_combination_flip_land(frame_word, anim_record);
		return;
	case AIR_GRAB_SLAM:
		frame_word = hooligan_combination_air_slam(p_player, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
		return;
	case AIR_GRAB_RECOVER:
		hooligan_combination_flip_recover(false, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_hooligan_combination_air_grab_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air grab's leap (the player's and the computer's, which the original has twice): animates; at the
   animation's step, on, in the air (0x400 forward, 0x480 up), mirrored facing left; keeps her by the
   opponent's frame. 'new_y' the height the placement by the opponent's frame leaves (the original's
   D1). 'opponent_ptr' the opponent the placement leaves (the original's A0). */
uint32_t cammy::hooligan_combination_flip_leap(uint32_t &opponent_ptr)
{
	uint32_t new_y = 0, ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(player, ignored, ignored_2);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->state_variant += 2u;
		player->air_state = 1u;
		player->vel_x = 0x400;
		player->vel_y = 0x480;
		player->accel_x = 8;
		player->accel_y = 0x38;
		cycles((player->facing != FACING_LEFT) ? 118 : 116);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	cammy_player_place_from_opponent_frame(player, new_y, opponent_ptr);
	return new_y;
}

/* The air grab's landing (the player's and the computer's, which the original has twice): falling to the
   floor, on, out of the air, one frame on, on the ground and animated; else animates at the frame whose
   low byte is clear, or keeps her by the opponent's frame; with friction. 'frame_word' the frame word the animation advance leaves (the original's D1). 'anim_record' the
   animation record, or the opponent (the original's A0). */
void cammy::hooligan_combination_flip_land(uint32_t &frame_word, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->state_variant += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			player->pos_y = stage_ground_y;
			cycles(78);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		cycles(18);
		cammy_player_place_from_opponent_frame(player, frame_word, anim_record);
		cycles(10);
	}
	cycles(10);
	apply_friction(player);
}

/* The air grab's slam (the player's and the computer's, the same code at two addresses): on, the hit
   freeze 0x10 for both, the opponent hit (reaction 4, D2 0x8B, damage 4, pushed 0x38 toward the side she
   faces) with the dust, and her bounce (0x200 forward, 0x500 up). Returns the side the opponent is hit from (the
   original's D1). 'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant
   byte (the original's D3). 'offset_x' the push's x offset (the original's D4). 'effect_object' the hit effect object
   the hit leaves (the original's A4). 'p_opponent' left at the opponent (the original's A0). */
uint32_t cammy::hooligan_combination_air_slam(ram_ptr<struct player> thrower, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	thrower->state_variant += 2u;
	thrower->hitfreeze_counter = 0x10u;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0x10u;
	uint32_t attacker_facing = thrower->facing;
	set_low_byte(hit_class, 0x8Bu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0x38u);
	cycles((thrower->facing != FACING_LEFT) ? 142 : 140);
	if (thrower->facing == FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	player_methods(thrower).hit_apply_damage(4u, 4u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	cycles(20);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	thrower->vel_x = 0x200;
	thrower->vel_y = 0x500;
	thrower->accel_x = 0;
	thrower->accel_y = 0x3C;
	cycles((thrower->facing == FACING_LEFT) ? 86 : 84);
	if (thrower->facing != FACING_LEFT)
	{
		thrower->vel_x = 0u - thrower->vel_x;
		thrower->accel_x = 0u - thrower->accel_x;
		cycles(32);
	}
	cycles(16);
	return attacker_facing;
}

/* The air grab's recovery (the player's and the computer's): one frame on at a frame whose low byte is
   set; with friction, landed on the floor, back to neutral (the computer's cpu_neutral_jump_plain); else
   animates. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'frames_left' the frames-left word handed down (the
   original's D3). 'throw_reach' the throw reach word handed down (the original's D4). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void cammy::hooligan_combination_flip_recover(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->anim_frames_left = 1u;
		cycles(34);
		anim::advance(player, frame_word, anim_record);
	}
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
			loader_facing = 0u;
			p_player = player;
			if (cpu)
				cpu_neutral_jump_plain(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			else
				player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The Hooligan Combination's slide by its state variant (0x0930C0): its start, the slide, then animated
   back to neutral. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). */
void cammy::hooligan_combination_slide_phase(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_hooligan_combination_slide_phase_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case SLIDE_START:
		frame_word = cammy(p_player).hooligan_combination_slide_start(false, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_RUN:
		loader_facing = cammy(p_player).hooligan_combination_slide(frame_word, anim_record);
		return;
	case SLIDE_END:
		hooligan_combination_slide_end(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_hooligan_combination_slide_phase_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start (the player's and the computer's): on, the slide's sound from the side she faces away
   from, slowing by the strength (the table at 0x093100; the computer's at 0x0B4722), mirrored facing
   left. 'sound_id' the sound request's id pair (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound request's
   kept value (the original's A4). */
uint32_t cammy::hooligan_combination_slide_start(bool cpu, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->state_variant += 2u;
	const uint8_t side = player->facing ^ 1u;
	uint32_t sound_id = 0x1A30195u;
	set_low_word(third, 0xA0u);
	cycles(74);
	sound_req_side(side, player, sound_id, sound_pan, third, kept_pointer);
	if (cpu)
		player->accel_x = cammy_cpu_phase_8_sub_c_state_variant_0_data[player->action_anim_sel / 2u];
	else
		player->accel_x = cammy_hooligan_combination_sub_c_state_variant_0_data[my.hooligan_combination_strength / 2u];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 92 : 90);
	if (player->facing == FACING_LEFT)
	{
		player->accel_x = 0u - player->accel_x;
		cycles(16);
	}
	cycles(16);
	return sound_id;
}

/* The slide (the player's and the computer's, the same code at two addresses): slows to a stop; stopped,
   on with one frame on, animated; else animates at the frame whose low byte is clear. 'frame_word' the frame word
   the animation advance leaves (the original's D1). 'kept_sign' the sign word the stop test keeps (the original's
   D2). */
uint32_t cammy::hooligan_combination_slide(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t kept_sign = 0;
	bool zero = false;

	cycles(18);
	apply_friction_x_stop(frame_word, kept_sign, zero);
	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
			cycles(16);
		else
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
		}
	}
	else
	{
		player->state_variant += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_word, anim_record);
	}
	return kept_sign;
}

/* The slide's end: animates; at the animation's end (its frame negative), back to neutral.
   anim::advance_or_neutral's code at its own address, with a charge of 12 where that has 10. 'frame_word' the frame
   word the animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). */
void cammy::hooligan_combination_slide_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(12);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Hooligan Combination's drop by its state variant (0x093146): the fall to the floor, then animated
   back to neutral (the shared advance_or_return_neutral_copy). 'frame_word' the frame word the animation
   advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). */
void cammy::hooligan_combination_drop(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_hooligan_combination_drop_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case DROP_FALL:
		cammy(p_player).hooligan_combination_drop_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DROP_END:
		advance_or_return_neutral_copy(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_hooligan_combination_drop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The drop's fall: with friction; on the floor, on, out of the air, the landing's sound and animation 5 of
   group 0x58; else animates. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record' the animation
   record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void cammy::hooligan_combination_drop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	set_low_word(frame_word, 0x58u);
	uint32_t anim_index = 5u;
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Spin Drive Smasher by its substate (0x0931EA): the super's start and its release, the dive and its
   landing, the slide, the spike, its hold and its rise, the landing (the shared
   cammy_landing_clamp_air_state_advance_pair_sound) and the end
   (anim::high_byte_advance_or_neutral, which the original has again here). 'frame_word' the frame word the animation advance leaves (the original's
   D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void cammy::spin_drive_smasher(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_spin_drive_smasher_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SUPER_START:
		cammy(p_player).spin_drive_smasher_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_RELEASE:
		cammy(p_player).spin_drive_smasher_release(frame_word, loader_facing, third, anim_loader);
		return;
	case SUPER_DIVE:
		cammy(p_player).spin_drive_smasher_dive(false, frame_word, anim_record);
		return;
	case SUPER_DIVE_LAND:
		cammy(p_player).spin_drive_smasher_dive_land(false, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_SLIDE:
		cammy(p_player).spin_drive_smasher_slide(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SUPER_SPIKE:
		cammy(p_player).spin_drive_smasher_spike(false, frame_word, anim_record);
		return;
	case SUPER_SPIKE_HOLD:
		cammy(p_player).spin_drive_smasher_spike_hold(frame_word, anim_record);
		return;
	case SUPER_SPIKE_RISE:
		cammy(p_player).spike_rise(false, true, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SUPER_LAND:
		player_methods(p_player).cammy_landing_clamp_air_state_advance_pair_sound(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_END:
		anim::high_byte_advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_spin_drive_smasher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spin Drive Smasher's start (the player's and the computer's, the same code at two addresses): on,
   the super's freezes (6 for her, 8 for the opponent), its animation (group 0x56), her actions locked, the
   super's effect. 'sound_id' the sound request's id pair (the original's D1). 'kept_pointer' the sound request's
   kept value (the original's A4). */
void cammy::spin_drive_smasher_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	uint32_t anim_group = 0x56u, anim_index = 0u;
	cycles(82);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, ignored, negative);
	player->action_lock = 1u;
	cycles(28);
	super_effect_start(player, sound_id, loader_facing, third, kept_pointer);
}

/* The super's release (the player's and the computer's, the same code at two addresses): with the hold
   gate open, on, her actions free, with sprite trails and the super's voice (by the region) from the side
   she faces away from. 'sound_id' the sound request's id pair (the original's D1). 'sound_pan' the sound request's
   pan (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound
   request's kept value (the original's A4). */
void cammy::spin_drive_smasher_release(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		player->sprite_trails = 1u;
		sound_id = 0xC600C5u;
		cycles((region == 0u) ? 82 : 80);
		if (region != 0u)
		{
			sound_id = 0xC800C7u;
			cycles(12);
		}
		const uint8_t side = player->facing ^ 1u;
		set_low_word(third, 0xB0u);
		cycles(38);
		sound_req_side(side, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	cycles(16);
}

/* The super's dive (the player's and the computer's): at the animation's step, on, the re-hit timer 0xC,
   in the air (0x480 forward, 0x200 up), mirrored facing left; animates. 'frame_word' the frame word the animation's
   advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::spin_drive_smasher_dive(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		rehit_timer(cpu) = 0xCu;
		player->air_state = 1u;
		player->vel_x = 0x480;
		player->vel_y = 0x200;
		player->accel_x = -0x20;
		player->accel_y = 0x30;
		cycles((player->facing != FACING_LEFT) ? 134 : 132);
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

/* Every 12 frames of the re-hit timer (the player's and the computer's) toggles the opponent's last hit
   id, so the dive hits again. */
void cammy::rehit_toggle(bool cpu)
{
	const uint8_t left = rehit_timer(cpu);
	rehit_timer(cpu) = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		rehit_timer(cpu) = 0xCu;
		const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
		opponent->hit_id_last ^= 1u;
		cycles(48);
	}
	cycles(16);
}

/* The dive's landing (the player's and the computer's): with friction, re-hitting while in the air;
   landed, on, the dust's wait cleared, sliding (0x300 forward, slowing 0x78), its animation (1 of group
   0x56) and the slide's sound from the side she faces away from. 'frame_word' the frame word the animation advance
   leaves (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry
   set_animation leaves (the original's A4). */
void cammy::spin_drive_smasher_dive_land(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			launch_timer(cpu) = 0u;
			player->vel_x = 0x300;
			player->vel_y = 0;
			player->accel_x = 0x78;
			player->accel_y = 0;
			cycles((player->facing != FACING_LEFT) ? 118 : 116);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			uint32_t anim_group = 0x56u, anim_index = 1u;
			anim_loader = 0;
			cycles(30);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			const uint8_t side = player->facing ^ 1u;
			frame_word = 0x1A30195u;
			set_low_word(third, 0xA0u);
			cycles(50);
			sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(18);
	rehit_toggle(cpu);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The super's slide: with friction, out of the air at a frame whose low byte is set; stopped (the speed
   past zero), on, no hit landed yet, the spike's speed (0x800) and animation (2 of group 0x56); else at a
   frame with a stance, the dust at its wait (projectile_random); animates. 'frame_word' the frame word the animation
   advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader entry, or the dust object launched (the original's A4). */
void cammy::spin_drive_smasher_slide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t frame_copy = frame_word;
	uint32_t facing_copy = loader_facing;
	bool negative = false;

	const auto spike = [&] {
		player->substate += 2u;
		my.special_hit_landed = 0u;
		player->vel_x = 0x800;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		frame_copy = 0x56u;
		uint32_t anim_index = 2u;
		cycles(122);
		set_animation(player, anim_index, frame_copy, facing_copy, anim_record, anim_loader, negative);
		set_low_word(frame_word, frame_copy);
		set_low_word(loader_facing, facing_copy);
	};
	cycles(18);
	apply_friction(player);
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->air_state = 0u;
			cycles(16);
		}
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
		{
			spike();
			return;
		}
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x >= 0)
		{
			cycles(10);
			spike();
			return;
		}
	}
	anim_record = player->anim_ptr;
	cycles((ANIM_RECORD(anim_record)->stance == 0u) ? 38 : 40);
	if (ANIM_RECORD(anim_record)->stance == 0u)
	{
		cycles(10);
		anim::advance(player, frame_copy, anim_record);
		set_low_word(frame_word, frame_copy);
		set_low_word(loader_facing, facing_copy);
		return;
	}
	cycles((my.object_launch_timer != 0u) ? 22 : 20);
	if (my.object_launch_timer == 0u)
	{
		cycles(18);
		frame_copy = projectile_random(facing_copy, anim_record, anim_loader);
	}
	my.object_launch_timer--;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_copy, anim_record);
	set_low_word(frame_word, frame_copy);
	set_low_word(loader_facing, facing_copy);
}

/* The super's spike (the player's and the computer's): at the animation's step, on, no hit landed yet, in
   the air for 5 frames (the speed select timer's high byte), mirrored facing left; animates. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to
   (the original's A0). */
void cammy::spin_drive_smasher_spike(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		hit_landed(cpu) = 0u;
		player->air_state = 1u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x500u;
		cycles((player->facing != FACING_LEFT) ? 86 : 84);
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

/* The spike's hold (the player's and the computer's, the same code at two addresses): animates at the
   frame whose low byte is clear; with friction, counts the speed select timer's high byte down; at its
   end, on, rising (0x800 up, 0x30 forward). 'frame_word' the frame word the animation's advance leaves (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::spin_drive_smasher_spike_hold(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	const uint8_t left = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		player->substate += 2u;
		player->vel_y = 0x800;
		player->accel_x = 0x30;
		player->accel_y = 0x60;
		cycles((player->facing != FACING_LEFT) ? 86 : 84);
		if (player->facing == FACING_LEFT)
		{
			player->accel_x = 0u - player->accel_x;
			cycles(16);
		}
	}
	cycles(16);
}

/* A spike's rise (the Cannon Spike's and the Spin Drive Smasher's, the player's and the computer's):
   animates at the frame whose low byte is clear; with a hit landed, the jump off (jump_start); else stops
   going back, and at the top, on, the frame's low byte cleared, drifting forward (the super's 0x80, else
   by the strength: the table at 0x093798, the computer's at 0x0B509E), with friction. */
void cammy::spike_rise(bool cpu, bool super, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles((hit_landed(cpu) != 0u) ? 22 : 24);
	if (hit_landed(cpu) != 0u)
		anim_loader = jump_start(cpu, frame_slot, loader_facing, anim_record);
	else
	{
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			cycles((int16_t)player->vel_x < 0 ? 22 : 20);
			if ((int16_t)player->vel_x >= 0)
			{
				player->vel_x = 0;
				player->accel_x = 0;
				cycles(32);
			}
		}
		else
		{
			cycles((int16_t)player->vel_x < 0 ? 22 : 20);
			if ((int16_t)player->vel_x < 0)
			{
				player->vel_x = 0;
				player->accel_x = 0;
				cycles(32);
			}
			else
				cycles(10);
		}
		cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
		if ((int16_t)player->vel_y < 0)
		{
			player->substate += 2u;
			player->anim_frame &= 0xFF00u;
			if (super)
				player->vel_x = 0x80;
			else if (cpu)
				player->vel_x = cammy_cpu_kick_sub_6_data[player->action_anim_sel / 2u];
			else
				player->vel_x = cammy_cannon_spike_sub_6_data[my.cannon_spike_strength / 2u];
			player->accel_x = 0;
			if (super)
				cycles((player->facing != FACING_LEFT) ? 86 : 84);
			else
				cycles((player->facing != FACING_LEFT) ? 108 : 106);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				cycles(16);
			}
		}
		cycles(10);
		apply_friction(player);
	}
}

/* The Spiral Arrow by its substate (0x093484): its start, the takeoff, the landing, the slide, then
   animated back to neutral (anim::advance_or_neutral, which the original has again
   here). 'frame_word' the frame word the animation advance leaves (the original's D1). 'frames_left' the frames-left
   word handed down (the original's D3). 'throw_reach' the throw reach word handed down (the original's D4). */
void cammy::spiral_arrow(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_spiral_arrow_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ARROW_START:
		cammy(p_player).spiral_arrow_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ARROW_TAKEOFF:
		cammy(p_player).spiral_arrow_takeoff(substate, frame_word, anim_record);
		return;
	case ARROW_FLY:
		cammy(p_player).spiral_arrow_land(false, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ARROW_SLIDE:
		cammy(p_player).spiral_arrow_slide(false, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ARROW_END:
		anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_spiral_arrow_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spiral Arrow's start: on, its animation (group 0x50) by the strength and its voice (by the region)
   from the side she faces away from. 'sound_id' the sound request's id pair (the original's D1). 'third' the sound
   request's third longword (the original's D3). */
void cammy::spiral_arrow_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x50u;
	uint32_t anim_index = my.spiral_arrow_strength >> 1;
	cycles(62);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x17B00A5u;
	cycles((region == 0u) ? 34 : 32);
	if (region != 0u)
	{
		sound_id = 0x17A00A4u;
		cycles(12);
	}
	const uint8_t side = player->facing ^ 1u;
	set_low_word(third, 0xB0u);
	cycles(38);
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
}

/* The Spiral Arrow's takeoff: at the animation's step, on, in the air with its speeds by the strength (the
   tables at 0x093502), mirrored facing left; animates. 'frame_word' the frame word the animation's advance leaves
   (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'substate_word' the substate word whose high byte the strength index keeps (the original's D0). */
void cammy::spiral_arrow_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | my.spiral_arrow_strength) << 2);
		player->vel_x = cammy_spiral_arrow_takeoff_vel_x[(int16_t)strength_x4 / 2];
		player->accel_x = cammy_spiral_arrow_takeoff_accel_x[(int16_t)strength_x4 / 2];
		player->vel_y = cammy_spiral_arrow_takeoff_vel_y[(int16_t)strength_x4 / 2];
		player->accel_y = cammy_spiral_arrow_takeoff_accel_y[(int16_t)strength_x4 / 2];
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

/* The Spiral Arrow's landing (the player's and the computer's): with friction; landed on the floor, on,
   the dust's wait cleared, sliding by the strength (the tables at 0x093580; the computer's at 0x0B4B7C),
   mirrored facing left, its animation (3 of group 0x50) and the slide's sound from the side she faces
   away from; else animates. 'frame_word' the frame word the animation advance leaves (the original's D1). 'third'
   the sound request's third longword (the original's D3). 'anim_record' the animation record the advance goes on to
   (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::spiral_arrow_land(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 24);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			launch_timer(cpu) = 0u;
			const uint8_t strength = move_strength(cpu, my.spiral_arrow_strength);
			if (cpu)
			{
				player->vel_x = cammy_cpu_punch_sub_4_data[strength];
				player->accel_x = cammy_cpu_punch_land_accel_x[strength];
			}
			else
			{
				player->vel_x = cammy_spiral_arrow_sub_4_data[strength];
				player->accel_x = cammy_spiral_arrow_land_accel_x[strength];
			}
			player->vel_y = 0;
			player->accel_y = 0;
			cycles((player->facing != FACING_LEFT) ? 146 : 144);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			uint32_t anim_group = 0x50u, anim_index = 3u;
			anim_loader = 0;
			cycles(30);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			const uint8_t side = player->facing ^ 1u;
			frame_word = 0x1A30195u;
			set_low_word(third, 0xA0u);
			cycles(50);
			sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Spiral Arrow's slide (the player's and the computer's): with friction, out of the air at a frame
   whose low byte is set; stopped (the speed past zero), on, still, its last animation by the strength
   (4 on, group 0x50); else at a frame with a stance, the dust at its wait (projectile_random; the
   computer's cammy_cpu_slide_dust); animates. 'frame_word' the frame word the animation advance leaves (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record'
   the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry, or the
   dust object launched (the original's A4). */
void cammy::spiral_arrow_slide(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t frame_copy = frame_word;
	uint32_t facing_copy = loader_facing;
	bool negative = false;

	const auto stop = [&] {
		player->substate += 2u;
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		frame_copy = 0x50u;
		uint32_t anim_index = (uint8_t)((move_strength(cpu, my.spiral_arrow_strength) >> 1) + 4u);
		cycles(126);
		set_animation(player, anim_index, frame_copy, facing_copy, anim_record, anim_loader, negative);
		set_low_word(frame_word, frame_copy);
		set_low_word(loader_facing, facing_copy);
	};
	cycles(18);
	apply_friction(player);
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->air_state = 0u;
			cycles(16);
		}
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
		{
			stop();
			return;
		}
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x >= 0)
		{
			cycles(10);
			stop();
			return;
		}
	}
	anim_record = player->anim_ptr;
	cycles((ANIM_RECORD(anim_record)->stance == 0u) ? 38 : 36);
	if (ANIM_RECORD(anim_record)->stance == 0u)
	{
		cycles(10);
		anim::advance(player, frame_copy, anim_record);
		set_low_word(frame_word, frame_copy);
		set_low_word(loader_facing, facing_copy);
		return;
	}
	cycles((launch_timer(cpu) != 0u) ? 22 : 20);
	if (launch_timer(cpu) == 0u)
	{
		cycles(18);
		if (cpu)
			frame_copy = cammy_cpu_slide_dust(facing_copy, anim_record, anim_loader);
		else
			frame_copy = projectile_random(facing_copy, anim_record, anim_loader);
	}
	launch_timer(cpu)--;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_copy, anim_record);
	set_low_word(frame_word, frame_copy);
	set_low_word(loader_facing, facing_copy);
}

/* Launches the slide's dust: a projectile object (projectile_launch) of a kind at random (the table at
   0x093620), and the wait for the next at random (0x093618). 'rng_taps' the word the second rng leaves (the
   original's D1). 'dust_kind' the dust's kind, in its low word (the original's D2). */
uint32_t cammy::projectile_random(uint32_t &dust_kind, uint32_t &new_free_sp, uint32_t &p_object)
{
	uint32_t rng_taps = 0, ignored = 0;
	bool zero = false;

	cycles(18);
	const uint32_t kind_random = rng(ignored, zero);
	const uint16_t kind = cammy_projectile_random_data_2[(kind_random & 0xEu) / 2u];
	cycles(42);
	{ uint32_t scratch = 0; projectile_launch((uint8_t)kind, player, new_free_sp, p_object); }
	cycles(18);
	const uint32_t wait_random = rng(rng_taps, zero);
	my.object_launch_timer = cammy_projectile_random_data[wait_random & 7u];
	cycles(46);
	set_low_word(dust_kind, kind);
	return rng_taps;
}

/* The Cannon Spike by its substate (0x09364A): its start, the takeoff, the hold, the rise, the landing
   (the shared cammy_landing_clamp_air_state_advance_pair_sound, which the original has again here) and
   the end (anim::high_byte_advance_or_neutral, which the original has again here). 'frame_word' the frame word the animation advance
   leaves (the original's D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void cammy::cannon_spike(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cannon_spike_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPIKE_START:
		cammy(p_player).cannon_spike_start(false, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SPIKE_TAKEOFF:
		cammy(p_player).cannon_spike_takeoff(false, substate, frame_word, anim_record);
		return;
	case SPIKE_HOLD:
		cammy(p_player).cannon_spike_hold(false, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_RISE:
		cammy(p_player).spike_rise(false, false, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_LAND:
		player_methods(p_player).cammy_landing_clamp_air_state_advance_pair_sound(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SPIKE_END:
		anim::high_byte_advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_cannon_spike_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Cannon Spike's start (the player's and the computer's): on (the computer's: 7 to the super meter),
   no hit landed yet, its animation (group 0x4E) by the strength and its voice (by the region). 'sound_id' the sound
   request's id pair (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cannon_spike_start(bool cpu, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	if (cpu)
	{
		cycles(38);
		super_meter_add(7u);
	}
	hit_landed(cpu) = 0u;
	uint32_t anim_index = move_strength(cpu, my.cannon_spike_strength) >> 1;
	uint32_t anim_group = 0x4Eu;
	cycles(cpu ? 62 : 78);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x17D00A7u;
	cycles((region == 0u) ? 34 : 32);
	if (region != 0u)
	{
		sound_id = 0x17C00A6u;
		cycles(12);
	}
	cycles(10);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The Cannon Spike's takeoff (the player's and the computer's): at the animation's step, on, in the air
   with its speeds and its hold's length (the speed select timer's high byte) by the strength (the tables
   at 0x0936CA; the computer's at 0x0B4FD0), mirrored facing left; animates. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'substate_word' the substate word whose high byte the strength index keeps (the original's D0). */
void cammy::cannon_spike_takeoff(bool cpu, uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | move_strength(cpu, my.cannon_spike_strength)) << 2);
		if (cpu)
		{
			player->vel_x = cammy_cpu_kick_takeoff_vel_x[(int16_t)strength_x4 / 2];
			player->accel_x = cammy_cpu_kick_takeoff_accel_x[(int16_t)strength_x4 / 2];
			player->vel_y = cammy_cpu_kick_takeoff_vel_y[(int16_t)strength_x4 / 2];
			player->accel_y = cammy_cpu_kick_takeoff_accel_y[(int16_t)strength_x4 / 2];
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((cammy_cpu_kick_sub_2_data[strength_x4 >> 3] & 0xFFu) << 8u);
		}
		else
		{
			player->vel_x = cammy_cannon_spike_takeoff_vel_x[(int16_t)strength_x4 / 2];
			player->accel_x = cammy_cannon_spike_takeoff_accel_x[(int16_t)strength_x4 / 2];
			player->vel_y = cammy_cannon_spike_takeoff_vel_y[(int16_t)strength_x4 / 2];
			player->accel_y = cammy_cannon_spike_takeoff_accel_y[(int16_t)strength_x4 / 2];
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((cammy_cannon_spike_sub_2_data[strength_x4 >> 3] & 0xFFu) << 8u);
		}
		cycles((player->facing != FACING_LEFT) ? 198 : 196);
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

/* The Cannon Spike's hold (the player's and the computer's): animates at the frame whose low byte is
   clear; with a hit landed, the jump off (jump_start); else with friction counts the speed select timer's
   high byte down, and at its end, on, rising by the strength (the tables at 0x09372C; the computer's at
   0x0B5032), mirrored facing left. */
void cammy::cannon_spike_hold(bool cpu, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles((hit_landed(cpu) != 0u) ? 22 : 24);
	if (hit_landed(cpu) != 0u)
		anim_loader = jump_start(cpu, frame_slot, loader_facing, anim_record);
	else
	{
		cycles(18);
		apply_friction(player);
		const uint8_t left = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
		cycles((left != 1u) ? 26 : 24);
		if (left == 1u)
		{
			player->substate += 2u;
			const uint8_t strength = move_strength(cpu, my.cannon_spike_strength);
			player->accel_x = (cpu ? cammy_cpu_kick_sub_4_data : cammy_cannon_spike_sub_4_data)[strength / 2u];
			player->vel_y = (cpu ? cammy_cpu_cannon_spike_flight_vel_y : cammy_cannon_spike_flight_vel_y)[strength];
			player->accel_y = (cpu ? cammy_cpu_cannon_spike_flight_accel_y : cammy_cannon_spike_flight_accel_y)[strength];
			cycles((player->facing != FACING_LEFT) ? 124 : 122);
			if (player->facing == FACING_LEFT)
			{
				player->accel_x = 0u - player->accel_x;
				cycles(16);
			}
		}
		cycles(16);
	}
}

/* A spike's jump off the opponent after a hit (the player's and the computer's): substate SPIKE_LAND (the
   Spin Drive Smasher's SUPER_LAND), back up and away (0xC0, 0xA00 up), the fraction of the position
   cleared, the jump's animation (3 on by the strength, group 0x4E). 'group_word' the animation group, left in its
   low word (the original's D1). */
uint32_t cammy::jump_start(bool cpu, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate = SPIKE_LAND;
	bool super = false;
	if (cpu)
	{
		cycles((player->action_phase == CPU_CANNON_SPIKE) ? 42 : 40);
		super = (player->action_phase != CPU_CANNON_SPIKE);
	}
	else
	{
		cycles((my.special_id == CANNON_SPIKE) ? 38 : 36);
		super = (my.special_id != CANNON_SPIKE);
	}
	if (super)
	{
		player->substate = SUPER_LAND;
		cycles(16);
	}
	player->vel_x = 0xC0;
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0x80;
	player->pos_x_frac = 0u;
	player->pos_y_frac = 0u;
	cycles((player->facing == FACING_LEFT) ? 118 : 116);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = (uint8_t)((move_strength(cpu, my.cannon_spike_strength) >> 1) + 3u);
	uint32_t anim_group = 0x4Eu;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Spinning Knuckle by its substate (0x093838): its start, the takeoff, the landing and the
   recovery. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'frames_left' the frames-left word handed down (the
   original's D3). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::spinning_knuckle(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_spinning_knuckle_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KNUCKLE_START:
		anim_loader = cammy(p_player).spinning_knuckle_start(false, frame_word, loader_facing, anim_record);
		return;
	case KNUCKLE_TAKEOFF:
		cammy(p_player).spinning_knuckle_takeoff(false, substate, frame_word, anim_record);
		return;
	case KNUCKLE_LAND:
		cammy(p_player).spinning_knuckle_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KNUCKLE_END:
		spinning_knuckle_recover(false, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_spinning_knuckle_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spinning Knuckle's start (the player's and the computer's): on (the computer's: 5 to the super
   meter), its animation (group 0x54) by the strength. 'group_word' the animation group, left in its low word (the
   original's D1). */
uint32_t cammy::spinning_knuckle_start(bool cpu, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	if (cpu)
	{
		cycles(38);
		super_meter_add(5u);
	}
	uint32_t anim_index = move_strength(cpu, my.spinning_knuckle_strength) >> 1;
	uint32_t anim_group = 0x54u;
	cycles(cpu ? 38 : 54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Spinning Knuckle's takeoff (the player's and the computer's): at the animation's step, on, in the air
   with its speeds by the strength (the tables at 0x093892; the computer's at 0x0B4CA6), mirrored facing
   left; animates. 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'substate_word' the substate word whose high byte the
   strength index keeps (the original's D0). */
void cammy::spinning_knuckle_takeoff(bool cpu, uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | move_strength(cpu, my.spinning_knuckle_strength)) << 2);
		player->air_state = 1u;
		if (cpu)
		{
			player->vel_x = cammy_cpu_phase_4_takeoff_vel_x[(int16_t)strength_x4 / 2];
			player->accel_x = cammy_cpu_phase_4_takeoff_accel_x[(int16_t)strength_x4 / 2];
			player->vel_y = cammy_cpu_phase_4_takeoff_vel_y[(int16_t)strength_x4 / 2];
			player->accel_y = cammy_cpu_phase_4_takeoff_accel_y[(int16_t)strength_x4 / 2];
		}
		else
		{
			player->vel_x = cammy_spinning_knuckle_takeoff_vel_x[(int16_t)strength_x4 / 2];
			player->accel_x = cammy_spinning_knuckle_takeoff_accel_x[(int16_t)strength_x4 / 2];
			player->vel_y = cammy_spinning_knuckle_takeoff_vel_y[(int16_t)strength_x4 / 2];
			player->accel_y = cammy_spinning_knuckle_takeoff_accel_y[(int16_t)strength_x4 / 2];
		}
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

/* The Spinning Knuckle's landing (the player's and the computer's, the same code at two addresses): with
   friction, animates at the frame whose low byte is clear; landed on the floor, on, the landing's sound,
   still, 0x18 on toward the side she faces, one frame on, animated, and the knuckle's voice. 'frame_word' the frame
   word the animation advance leaves, then the voice's sound id (the original's D1). */
void cammy::spinning_knuckle_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(34);
			sound_req_pair(player, ignored_2, sound_pan, third, kept_pointer);
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			player->pos_x += 0x18u;
			cycles((player->facing != FACING_LEFT) ? 106 : 104);
			if (player->facing == FACING_LEFT)
			{
				player->pos_x -= 0x30u;
				cycles(20);
			}
			player->anim_frames_left = 1u;
			cycles(34);
			anim::advance(player, ignored_2, anim_record);
			frame_word = 0x17E00A8u;
			cycles(22);
			sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
			return;
		}
	}
	cycles(16);
}

/* The Spinning Knuckle's recovery (the player's and the computer's): at the animation's end (its frame
   negative), back to neutral (the computer's cammy_cpu_neutral_pick); at a frame not zero, out of the air
   with the frame cleared; animates. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). */
void cammy::spinning_knuckle_recover(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	const bool zero = (anim_frame == 0u);
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		if (cpu)
			cammy_cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		else
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		p_player->air_state = 0u;
		p_player->anim_frame = 0u;
		cycles(32);
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* Her win pose's start (cammy_win_pose's state variant 0; winner is her record): on,
   the pose begun, the knockdown latched. Having won the match (2 rounds) against the computer's Akuma (the
   Akuma flag kept in her opponent_akuma) or M. Bison in the ladder's final fight, on again to the final
   pose; else facing as latched, one of her two poses at random (1 where bit (random & 0xF) of the pattern
   is set: 0x1044 with one round won, 0xEFBB else; 0x5555 in the linked game, where linked_pose_forced takes
   pose 1), with its animation (group 0x40). 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'p_opponent' the opponent's record (after 2 rounds won), then the animation record set_animation leaves
   (the original's A0). */
void cammy::win_pose_start(ram_ptr<struct player> winner, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader, ram_ref<struct player> p_opponent)
{
	uint32_t pose_pattern = loader_facing;    /* (the pattern in its low word) */
	bool negative = false;

	const auto set_pose = [&](uint32_t win_pose) {
		winner->cammy.win_pose = win_pose;
		group_word = 0x40u;
		cycles(26);
		set_animation(winner, win_pose, group_word, pose_pattern, p_opponent.address, anim_loader, negative);
		set_low_word(loader_facing, pose_pattern);
	};
	const auto pose_at_random = [&] {
		bool zero = false;
		uint32_t ignored = 0;
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		const uint32_t mask = shl32(1u, (int)(random & 0xFu));
		uint32_t win_pose = 0u;
		cycles((pose_pattern & mask) == 0u ? 32 : 30);
		if ((pose_pattern & mask) != 0u)
		{
			win_pose = 1u;
			cycles(4);
		}
		set_pose(win_pose);
	};
	winner->state_variant += 2u;
	win_pose_begun = 1u;
	winner->knockdown_latch = 1u;
	cycles((winner->rounds_won != 2u) ? 74 : 72);
	if (winner->rounds_won == 2u)
	{
		p_opponent = pointer_to((int16_t)winner->opponent);
		cycles((p_opponent->human_controlled != 0u) ? 34 : 32);
		if (p_opponent->human_controlled == 0u)
		{
			winner->cammy.opponent_akuma = p_opponent->char_akuma;
			cycles((p_opponent->char_akuma != 0u) ? 42 : 40);
			bool boss = p_opponent->char_akuma != 0u;
			if (!boss)
			{
				cycles((p_opponent->character != CHAR_DICTATOR) ? 26 : 24);
				boss = p_opponent->character == CHAR_DICTATOR;
			}
			if (boss)
			{
				cycles((ladder_final_fight == 0u) ? 22 : 20);
				if (ladder_final_fight != 0u)
				{
					winner->state_variant += 2u;
					cycles(32);
					return;
				}
			}
		}
	}
	winner->facing = winner->facing_latch;
	set_low_word(pose_pattern, 0x1044u);
	cycles((winner->rounds_won == 1u) ? 58 : 56);
	if (winner->rounds_won != 1u)
	{
		set_low_word(pose_pattern, 0xEFBBu);
		cycles(8);
	}
	cycles((net_link_active == 0u) ? 22 : 20);
	if (net_link_active == 0u)
	{
		pose_at_random();
		return;
	}
	cycles((linked_pose_forced != 0u) ? 22 : 20);
	if (linked_pose_forced != 0u)
	{
		cycles(4);
		set_pose(1u);
		return;
	}
	set_low_word(pose_pattern, 0x5555u);
	cycles(12);
	pose_at_random();
}

/* Her win pose animated (state variant 2), by the pose (0x0939C4): the first's shared
   cammy_win_pose_advance, the second's cammy_win_pose_advance_nudge.
   'frame_word' the frame word the animation advance leaves (the original's D1). */
void cammy::win_pose_animate(uint16_t variant, uint32_t &frame_word, uint32_t &anim_record)
{
	const uint16_t win_pose = (uint16_t)(((variant & ~0xFFu) | my.win_pose) & 0x7FFFu);
	uint32_t step_word = winlose_character_pose_d_state_variant_2_table[win_pose];
	cycles(44);
	switch (win_pose)
	{
	case 0:
		cammy_win_pose_advance(player, step_word, anim_record);
		break;
	case 1:
		cammy_win_pose_advance_nudge(step_word, anim_record);
		break;
	default:
		invalid_jump(winlose_character_pose_d_state_variant_2_table_ADDRESS + (int16_t)step_word);
	}
	set_low_word(frame_word, step_word);
}

/* Her final pose after the ladder's final fight (state variant 4), by its step (0x093A02): its start, the
   walk to the opponent, then animated. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves (the original's A4). */
void cammy::win_pose_final(uint16_t variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t step = (uint16_t)((variant & ~0xFFu) | my.final_pose_step);
	uint32_t step_word = winlose_character_pose_d_state_variant_4_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FINAL_POSE_START:
		win_pose_walk_start(step_word, loader_facing, anim_record, anim_loader);
		break;
	case FINAL_POSE_WALK:
		win_pose_walk(step_word, loader_facing, anim_record, anim_loader);
		break;
	case FINAL_POSE_ANIMATE:
		{ uint32_t spare_record = 0; anim::advance_keep_frame_word(player, step_word, anim_record); }    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(winlose_character_pose_d_state_variant_4_table_ADDRESS + (int16_t)step_word);
	}
	set_low_word(frame_word, step_word);
}

/* The final pose's walk start: at the scene's cue 2, on, walking right (0x190) toward her target (the
   opponent, or the Akuma scene's object when he was Akuma), or left when it is not to her right, with her
   animation 0. 'group_word' the
   animation group, left in its low word (the original's D1). */
void cammy::win_pose_walk_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
		target = pointer_to((int16_t)target->cammy.opponent_scene_object);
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
	group_word &= ~0xFFu;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* The final pose's walk: with friction toward her target (the opponent, or the Akuma scene's object);
   within 0x30 of it, on, an effect object (OBJ_PLAYER_EFFECT_25, variant 0x13; its spawn parameter 1 unless
   the target's byte 2 is 4) owned by the target, the target's byte 2 set to 6 when the opponent was Akuma
   and its byte 1 cleared, with her animation (group 0x52); else (or with no object free) animates.
   'p_object' the effect, then the animation loader entry set_animation leaves (the original's A4). 'anim_word' the frame word the advance leaves, or the animation
   group 0x52 (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). 'anim_record' the animation record the advance goes on to (or the free list's pointer) (the original's A0). */
void cammy::win_pose_walk(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles(18);
	apply_friction(player);
	ram_ptr<struct player> target = pointer_to((int16_t)player->opponent);
	cycles((my.opponent_akuma == 0u) ? 34 : 32);
	if (my.opponent_akuma != 0u)
	{
		target = pointer_to((int16_t)target->cammy.opponent_scene_object);
		cycles(12);
	}
	const uint16_t offset = (uint16_t)(player->pos_x - mem_read16(address_of(target) + 6u) + 0x30u);
	cycles((offset > 0x60u) ? 50 : 52);
	if (offset > 0x60u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
	}
	else
	{
		my.final_pose_step += 2u;
		cycles(34);
		bool none_free = false;
		obj8_alloc(anim_record, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
		{
			cycles(10);
			anim::advance(player, anim_word, anim_record);
		}
		else
		{
			object->active = 1u;
			object->obj_type = OBJ_PLAYER_EFFECT_25;
			object->variant = 0x13u;
			object->pos_x = player->pos_x;
			object->pos_y = player->pos_y;
			object->facing = player->facing;
			object->owner = address_of(target);
			object->spawn_param = 0u;
			const uint8_t target_byte_2 = mem_read8(address_of(target) + 2u);
			cycles((target_byte_2 == 4u) ? 162 : 160);
			if (target_byte_2 != 4u)
			{
				object->spawn_param = 1u;
				cycles(16);
			}
			cycles((my.opponent_akuma == 0u) ? 22 : 20);
			if (my.opponent_akuma != 0u)
			{
				mem_write8(address_of(target) + 2u, 6u);
				cycles(16);
			}
			mem_write8(address_of(target) + 1u, 0u);
			uint32_t anim_index = 0u;
			set_low_byte(anim_word, 0x52u);
			bool negative = false;
			cycles(38);
			set_animation(player, anim_index, anim_word, loader_facing, anim_record, object.address, negative);
		}
	}
	p_object = object;
}

/* The computer's attack state: outside the hit freeze, runs its normal or special move (cpu_dispatch); in
   it, counts the freeze down, marking a hit landed (its object_launch_timer) until its last frame. 'frame_word' the
   frame word the animation advance leaves (the original's D1). 'frames_left' the frames-left word handed down (the
   original's D3). */
void cammy::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter == 0u)
	{
		cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t left = player->hitfreeze_counter;
	player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		player->cammy.object_launch_timer = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The computer's attack: without cpu_move_mode, a normal by its action mode (0x0B3D44); with it, a special
   move by its action phase (0x0B434A; the Spinning Knuckle's is cpu_characters' cammy_cpu_spinning_knuckle).
   'frame_word' the frame word the animation advance leaves (the original's D1). 'third' the sound request's third
   longword (the original's D3). */
void cammy::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, cammy_cpu_dispatch_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(action_mode, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(action_mode, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_JUMP:
			cpu_jump(action_mode, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(cammy_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, cammy_cpu_dispatch_table_2[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case CPU_HOOLIGAN_COMBINATION:
		cpu_hooligan_combination(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_SPIN_DRIVE_SMASHER:
		cpu_spin_drive_smasher(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_SPIRAL_ARROW:
		cpu_spiral_arrow(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_SPINNING_KNUCKLE:
		cammy_cpu_spinning_knuckle(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_CANNON_SPIKE:
		cpu_cannon_spike(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal by its action phase (0x0B3D56): a punch or a kick. 'frame_word' the frame word the
   animation advance leaves (the original's D1). */
void cammy::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, cammy_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (0x0B3D66): the light one, or the medium and heavy one
   with the throw. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation loader entry
   set_animation leaves (the original's A4). */
void cammy::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, cammy_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_light_normal(false, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium_or_heavy(false, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_medium_or_heavy(true, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch or kick by its substate (0x0B3D78; the kick's 0x0B3F9A): its start,
   then animated (cpu_normal_animate), and started again. 'frame_word' the frame word the animation advance leaves
   (the original's D1). */
void cammy::cpu_light_normal(bool kick, uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, (kick ? cammy_cpu_stand_kick_light_table : cammy_cpu_light_normal_table)[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cammy(p_player).cpu_light_normal_start(kick, frame_word, loader_facing, frames_left, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_AGAIN:
		if (kick)
			anim_loader = cammy(p_player).cpu_light_kick_again(frame_word, loader_facing, frames_left, anim_record);
		else
			anim_loader = cammy(p_player).cpu_light_punch_again(frame_word, loader_facing, frames_left, anim_record);
		return;
	default:
		invalid_jump((kick ? cammy_cpu_stand_kick_light_table_ADDRESS : cammy_cpu_light_normal_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* The computer's light punch's or kick's start: on, chaining, the step 1, or 0 within range of the
   opponent (0x14; the kick's 8, kept as its last step), with its animation (group 0x42; the kick's 0x44)
   and sound variant 0. 'group_word' the animation group, left in its low word (the original's D1). 'third' the sound
   request's third longword (the original's D3). */
uint32_t cammy::cpu_light_normal_start(bool kick, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	const uint16_t range = kick ? 8u : 0x14u;

	player->substate += 2u;
	my.attack_button_low = 1u;
	my.normal_anim_group = (my.normal_anim_group & 0xFF00u) | 0x1u;
	player->action_step = 1u;
	cycles((player->x_gap >= range) ? 90 : 88);
	if (player->x_gap < range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	if (kick)
		my.normal_anim_group = (my.normal_anim_group & 0xFFu) | ((player->action_step & 0xFFu) << 8u);
	set_low_word(group_word, kick ? 0x44u : 0x42u);
	uint32_t anim_index = player->action_step;
	cycles(kick ? 58 : 38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(kick ? 18 : 14);
	sound_req_variant(0u, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's light punch started again: animated again (CPU_NORMAL_ANIMATE), the step 1, or 0 within
   0x14 of the opponent, its animation one frame on and sound variant 0. 'group_word' the animation group, left in
   its low word (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
uint32_t cammy::cpu_light_punch_again(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate = CPU_NORMAL_ANIMATE;
	player->action_step = 1u;
	cycles((player->x_gap >= 0x14u) ? 58 : 56);
	if (player->x_gap < 0x14u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	set_low_word(group_word, 0x42u);
	uint32_t anim_index = player->action_step;
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	player->anim_frames_left = 1u;
	cycles(34);
	anim::advance(player, group_word, anim_record);
	cycles(14);
	sound_req_variant(0u, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's light kick started again: animated again (CPU_NORMAL_ANIMATE), chaining; at 8 or more from
   the opponent the step 1 (7 when it was the last step already); within 8 the step 0, one frame on when it
   was the last step already; with its animation (group 0x44) and sound variant 0. 'group_word' the animation group,
   left in its low word (the original's D1). 'third' the sound request's third longword (the original's D3).
   'anim_record' the animation record the advance goes on to (the original's A0). */
uint32_t cammy::cpu_light_kick_again(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate = CPU_NORMAL_ANIMATE;
	my.attack_button_low = 1u;
	cycles((player->x_gap >= 8u) ? 58 : 56);
	if (player->x_gap >= 8u)
	{
		player->action_step = 1u;
		const uint8_t last_step = (uint8_t)(my.normal_anim_group >> 8u);
		my.normal_anim_group = (my.normal_anim_group & 0xFFu) | ((player->action_step & 0xFFu) << 8u);
		const uint8_t step = (uint8_t)(my.normal_anim_group >> 8u);
		cycles((last_step != step) ? 70 : 68);
		if (last_step == step)
		{
			player->action_step = 7u;
			cycles(16);
		}
		set_low_word(group_word, 0x44u);
		uint32_t anim_index = player->action_step;
		cycles(38);
		set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
		cycles(18);
		sound_req_variant(0u, player, group_word, loader_facing, third, anim_loader);
		return anim_loader;
	}
	player->action_step = 0u;
	set_low_word(group_word, 0x44u);
	uint32_t anim_index = player->action_step;
	cycles(54);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	const uint8_t last_step = (uint8_t)(my.normal_anim_group >> 8u);
	my.normal_anim_group = (my.normal_anim_group & 0xFFu) | ((player->action_step & 0xFFu) << 8u);
	const uint8_t step = (uint8_t)(my.normal_anim_group >> 8u);
	cycles((last_step != step) ? 54 : 52);
	if (last_step == step)
	{
		player->anim_frames_left = 1u;
		cycles(34);
		anim::advance(player, group_word, anim_record);
	}
	cycles(18);
	sound_req_variant(0u, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's medium or heavy punch by its substate (0x0B3DF6; the heavy's 0x0B3E5E): its start (or the
   throw's), animated (cpu_normal_animate); the throw: its animation (cpu_characters' cammy_cpu_punch_throw_turn), the
   hold, the slam, then animated to the computer's next pick. 'frame_word' the frame word the animation advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::cpu_punch_medium_or_heavy(bool heavy, uint16_t strength, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, (heavy ? cammy_cpu_stand_punch_heavy_table : cammy_cpu_stand_punch_medium_table)[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		if (heavy)
			cammy(p_player).cpu_medium_or_heavy_start(5u, 0x20u, 2u, false, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer);
		else
			cammy(p_player).cpu_medium_or_heavy_start(3u, 0x14u, 1u, false, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case CPU_THROW_START:
		kept_pointer = player_methods(p_player).cammy_cpu_punch_throw_turn(frame_word, sound_pan, anim_record);
		return;
	case CPU_THROW_HOLD:
		cammy(p_player).punch_throw_hold(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case CPU_THROW_SLAM:
		cpu_punch_throw_slam(p_player, frame_word, sound_pan, third, throw_reach, kept_pointer, anim_record);
		return;
	case CPU_THROW_RECOVER:
		anim::advance_or_cpu_pick(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump((heavy ? cammy_cpu_stand_punch_heavy_table_ADDRESS : cammy_cpu_stand_punch_medium_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy normal's start (the punches' and the kicks', which the original
   has four times): with a throw to try, the throw of the punch (kind 0) or of the kick (kind 4), and when
   made its substate (CPU_THROW_START) with the throw's step 6 and animation (the punch's
   cammy_cpu_punch_throw_turn, the kick's cammy_cpu_kick_throw_turn); else, on, chaining, far_step or the one before it
   within range of the opponent, with its animation (group 0x42; the kick's 0x44) and sound variant. 'group_word' the
   animation group, left in its low word (the original's D1). 'loader_facing' the facing byte the animation loader
   may leave (the original's D2). 'throw_reach' the throw reach word handed down (the original's D4). 'anim_record'
   the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry
   set_animation leaves (the original's A4). */
void cammy::cpu_medium_or_heavy_start(uint8_t far_step, uint16_t range, uint8_t sound_variant, bool kick, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t reach_copy = throw_reach;

	const auto normal = [&] {
		player->substate += 2u;
		my.attack_button_low = 0u;
		my.normal_anim_group &= 0xFF00u;
		player->action_step = far_step;
		cycles((player->x_gap >= range) ? 90 : 88);
		if (player->x_gap < range)
		{
			player->action_step = far_step - 1u;
			cycles(16);
		}
		set_low_word(group_word, kick ? 0x44u : 0x42u);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
		set_low_word(throw_reach, reach_copy);
	};
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		normal();
		return;
	}
	uint32_t throw_kind = kick ? 4u : 0u;
	bool none = false;
	cycles(22);
	throw_attempt_grounded(throw_kind, group_word, loader_facing, third, reach_copy, anim_record, anim_loader, none);
	cycles(none ? 10 : 8);
	if (!none)
	{
		player->substate = CPU_THROW_START;
		player->action_step = 6u;
		cycles(42);
		if (kick)
			anim_loader = cammy_cpu_kick_throw_turn(group_word, loader_facing, anim_record);
		else
			anim_loader = cammy_cpu_punch_throw_turn(group_word, loader_facing, anim_record);
		set_low_word(throw_reach, reach_copy);
		return;
	}
	normal();
}

/* The computer's punch throw's slam: animates (moved by the frame's high byte) to the frame whose low byte
   is set; there, on, the hit freeze 0xC for both, and the opponent hit (reaction 2, D2 0xB, damage 8,
   pushed 0x32 toward the side she faces) with the dust. p_player the animation record, then the
   opponent. 'attacker_facing' the side the opponent is hit from (the original's D1). 'hit_class' the hit's class
   byte (the original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the
   push's x offset (the original's D4). 'anim_record' the animation record, left as it is (the original's A0).
   'effect_object' the hit effect object the hit leaves (the original's A4). */
void cammy::cpu_punch_throw_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, attacker_facing, p_player.address);
		cycles(10);
		cpu_anim_nudge_x_hi(player);
		return;
	}
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_player = pointer_to((int16_t)player->opponent);
	p_player->hitfreeze_counter = 0xCu;
	attacker_facing = player->facing;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	const uint32_t sounds = 0x1180050u;
	set_low_word(offset_x, 0xFFCEu);
	cycles((player->facing == FACING_LEFT) ? 142 : 140);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	player_methods(player).hit_apply_damage(2u, 8u, sounds, attacker_facing, hit_class, effect_variant, offset_x, p_player.address, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(p_player.address, effect_object);
}

/* The computer's standing kick by its strength (0x0B3F88): the light one, or the medium and heavy one with
   the throw. 'frame_word' the frame word the animation advance leaves (the original's D1). 'third' the sound
   request's third longword (the original's D3). */
void cammy::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, cammy_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_light_normal(true, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium_or_heavy(false, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_medium_or_heavy(true, strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's medium or heavy kick by its substate (0x0B4062; the heavy's 0x0B40CE): its start (or the
   throw's), animated (cpu_normal_animate); the throw: its animation (cpu_characters' cammy_cpu_kick_throw_turn), the
   leap, the fall and the slam (the Hooligan Combination's grab's code), the bounce, then animated to the
   computer's next pick. 'frame_word' the frame word the animation advance leaves (the original's D1). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void cammy::cpu_kick_medium_or_heavy(bool heavy, uint16_t strength, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, (heavy ? cammy_cpu_punch_medium_or_heavy_table : cammy_cpu_kick_medium_or_heavy_table)[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		cammy(p_player).cpu_medium_or_heavy_start(heavy ? 5u : 3u, 0x18u, heavy ? 2u : 1u, true, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case CPU_KICK_THROW_START:
		kept_pointer = player_methods(p_player).cammy_cpu_kick_throw_turn(frame_word, sound_pan, anim_record);
		return;
	case CPU_KICK_THROW_LEAP:
		cammy(p_player).throw_leap(true, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case CPU_KICK_THROW_FALL:
		cammy(p_player).throw_fall(true, frame_word, anim_record);
		return;
	case CPU_KICK_THROW_SLAM:
		frame_word = throw_slam(true, p_player, sound_pan, third, throw_reach, kept_pointer, anim_record);
		return;
	case CPU_KICK_THROW_BOUNCE:
		cammy(p_player).cpu_kick_throw_bounce(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case CPU_KICK_THROW_RECOVER:
		anim::advance_or_cpu_pick(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump((heavy ? cammy_cpu_punch_medium_or_heavy_table_ADDRESS : cammy_cpu_kick_medium_or_heavy_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* The computer's crouching normal by its substate (0x0B413A): its start, then animated
   (cpu_normal_animate). 'frame_word' the frame word the animation advance leaves (the original's D1). */
void cammy::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_crouch_normal_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		cammy(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching normal's start: on (a light one chaining), the step from the animation select,
   with its sound and animation (group 0x46; a kick's 0x48). 'step_word' the strength, then the step, then the
   animation group (the original's D1). 'third' the sound request's third longword (the original's D3). */
void cammy::cpu_crouch_start(uint32_t &step_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t strength = player->action_anim_sel;
	set_low_byte(step_word, strength);
	cycles((strength != STRENGTH_LIGHT) ? 38 : 36);
	if (strength == STRENGTH_LIGHT)
	{
		my.attack_button_low = 0u;
		my.normal_anim_group = (my.normal_anim_group & 0xFF00u) | 0x1u;
		cycles(32);
	}
	set_low_byte(step_word, (uint8_t)step_word >> 1);
	player->action_step = step_word;
	const uint8_t sound_variant = (uint8_t)step_word;
	cycles(46);
	sound_req_variant(sound_variant, player, step_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x46u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 26 : 24);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x48u;
		cycles(4);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(22);
	step_word = anim_group;
	set_animation(player, anim_index, step_word, loader_facing, anim_record, anim_loader, negative);
}

/* A computer's normal's animation: at its end the computer's next pick (cammy_cpu_neutral_pick); at a
   frame whose low byte is set, with the projectile request matching the chain bits (normal_anim_group's
   low byte) and ai_projectile_gate letting it, the normal again (substate 0 for a medium or heavy one,
   CPU_NORMAL_AGAIN for a light one), and with cpu_stand_checks the computer's attack (cpu_dispatch), else
   its neutral pose's (cpu_neutral_pose_dispatch); else animates. 'frame_word' the frame word the animation advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cammy_cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const auto animate = [&] {
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
	};
	const uint8_t requested = p_player->ai_projectile_request & (uint8_t)p_player->cammy.normal_anim_group;
	cycles((requested == 0u) ? 34 : 32);
	if (requested == 0u)
	{
		animate();
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		animate();
		return;
	}
	bool zero = false;
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_word, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		animate();
		return;
	}
	cycles((p_player->cammy.attack_button_low == 0u) ? 22 : 20);
	if (p_player->cammy.attack_button_low == 0u)
	{
		p_player->substate = CPU_NORMAL_START;
		cycles(16);
	}
	else
	{
		p_player->substate += 2u;
		cycles(26);
	}
	uint32_t dispatch_word = 0;
	cycles(20);
	player_methods(p_player).cpu_stand_checks(dispatch_word, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	cpu_dispatch((uint16_t)dispatch_word, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's kick throw's bounce: one frame on at the frame whose low byte is clear; with friction,
   falling to the floor, on, the landing's sound, one frame on and animated. 'frame_word' the frame word the
   animation advance leaves (the original's D1). */
void cammy::cpu_kick_throw_bounce(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->anim_frames_left = 1u;
		cycles(34);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool above = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, above);
		cycles(above ? 10 : 12);
		if (!above)
		{
			player->substate += 2u;
			cycles(34);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			player->anim_frames_left = 1u;
			cycles(26);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The computer's Hooligan Combination by its substate (0x0B4360): the player's code, without the drop. 'frame_word'
   the frame word the animation advance leaves (the original's D1). 'throw_reach' the throw reach word handed down
   (the original's D4). */
void cammy::cpu_hooligan_combination(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_hooligan_combination_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOOLIGAN_START:
		anim_loader = cammy(p_player).hooligan_combination_start(true, frame_word, loader_facing, anim_record);
		return;
	case HOOLIGAN_TAKEOFF:
		cammy(p_player).hooligan_combination_takeoff(true, frame_word, anim_record);
		return;
	case HOOLIGAN_RISE:
		cammy(p_player).hooligan_combination_rise(frame_word, anim_record);
		return;
	case HOOLIGAN_FLIGHT:
		cammy(p_player).hooligan_combination_flight(true, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case HOOLIGAN_GRAB:
		cpu_hooligan_combination_grab(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HOOLIGAN_AIR_GRAB:
		cpu_hooligan_combination_air_grab(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HOOLIGAN_SLIDE:
		cpu_hooligan_combination_slide(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_hooligan_combination_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's grab by its state variant (0x0B448E): the player's, then animated to the computer's next
   pick (anim::advance_or_cpu_pick, which the original has again here). 'frame_word' the frame word the animation
   advance leaves (the original's D1). 'throw_reach' the throw reach word handed down (the original's D4).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void cammy::cpu_hooligan_combination_grab(uint16_t substate, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_cpu_hooligan_combination_grab_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case GRAB_HOLD:
		cammy(p_player).throw_leap(false, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case GRAB_FALL:
		cammy(p_player).throw_fall(false, frame_word, anim_record);
		return;
	case GRAB_SLAM:
		frame_word = throw_slam(false, p_player, sound_pan, third, throw_reach, kept_pointer, anim_record);
		return;
	case GRAB_BOUNCE:
		cammy(p_player).hooligan_combination_grab_bounce(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case GRAB_RECOVER:
		anim::advance_or_cpu_pick(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_hooligan_combination_grab_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air grab by its state variant (0x0B45C4): the player's code, its recovery to the
   computer's neutral. 'frame_word' the frame word the animation advance leaves (the original's D1). 'loader_facing'
   the facing byte the animation loader may leave (the original's D2). 'third' the sound request's third longword
   (the original's D3). 'throw_reach' the throw reach word handed down (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void cammy::cpu_hooligan_combination_air_grab(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_cpu_hooligan_combination_air_grab_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case AIR_GRAB_LEAP:
		frame_word = cammy(p_player).hooligan_combination_flip_leap(anim_record);
		return;
	case AIR_GRAB_LAND:
		cammy(p_player).hooligan_combination_flip_land(frame_word, anim_record);
		return;
	case AIR_GRAB_SLAM:
		frame_word = hooligan_combination_air_slam(p_player, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case AIR_GRAB_RECOVER:
		hooligan_combination_flip_recover(true, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_hooligan_combination_air_grab_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's slide by its state variant (0x0B46E2): the player's, then animated to the computer's next
   pick (anim::advance_or_cpu_pick, which the original has again here). 'frame_word' the frame word the animation
   advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw reach word handed
   down (the original's D4). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_hooligan_combination_slide(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, cammy_cpu_hooligan_combination_slide_dispatch_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case SLIDE_START:
		frame_word = cammy(p_player).hooligan_combination_slide_start(true, loader_facing, third, anim_loader);
		return;
	case SLIDE_RUN:
		loader_facing = cammy(p_player).hooligan_combination_slide(frame_word, anim_record);
		return;
	case SLIDE_END:
		anim::advance_or_cpu_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_hooligan_combination_slide_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Spin Drive Smasher by its substate (0x0B47C6): the player's code, with its own slide and
   its end at the computer's next pick. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'third' the sound request's third longword (the original's D3). */
void cammy::cpu_spin_drive_smasher(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_spin_drive_smasher_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SUPER_START:
		cammy(p_player).spin_drive_smasher_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_RELEASE:
		cammy(p_player).spin_drive_smasher_release(frame_word, loader_facing, third, anim_loader);
		return;
	case SUPER_DIVE:
		cammy(p_player).spin_drive_smasher_dive(true, frame_word, anim_record);
		return;
	case SUPER_DIVE_LAND:
		cammy(p_player).spin_drive_smasher_dive_land(true, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_SLIDE:
		cammy(p_player).cpu_spin_drive_smasher_slide(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUPER_SPIKE:
		cammy(p_player).spin_drive_smasher_spike(true, frame_word, anim_record);
		return;
	case SUPER_SPIKE_HOLD:
		cammy(p_player).spin_drive_smasher_spike_hold(frame_word, anim_record);
		return;
	case SUPER_SPIKE_RISE:
		cammy(p_player).spike_rise(true, true, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SUPER_LAND:
		player_methods(p_player).cammy_landing_clamp_air_state_advance_pair_sound(frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case SUPER_END:
		anim::advance_or_cpu_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_cpu_spin_drive_smasher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's super slide: with friction, out of the air at a frame whose low byte is set; stopped (the
   speed past zero), on, no hit landed yet, the spike's speed (0x800), animation (2 of group 0x56) and voice
   (0xC600C5 in either region); else at a frame with a stance, the dust at its wait
   (cammy_cpu_slide_dust); animates. 'frame_word' the frame word the animation advance leaves, or the voice's
   sound id (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves (the original's A4). */
void cammy::cpu_spin_drive_smasher_slide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	const auto spike = [&] {
		player->substate += 2u;
		my.object_launch_timer = 0u;
		player->vel_x = 0x800;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		uint32_t anim_group = 0x56u, anim_index = 2u;
		cycles(130);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		frame_word = 0xC600C5u;
		cycles((region == 0u) ? 34 : 32);
		if (region != 0u)
		{
			frame_word = 0xC600C5u;    /* (the same voice for the other region, as the original has it) */
			cycles(12);
		}
		cycles(10);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	};
	cycles(18);
	apply_friction(player);
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->air_state = 0u;
			cycles(16);
		}
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
		{
			spike();
			return;
		}
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x >= 0)
		{
			cycles(10);
			spike();
			return;
		}
	}
	anim_record = player->anim_ptr;
	cycles((ANIM_RECORD(anim_record)->stance == 0u) ? 38 : 40);
	if (ANIM_RECORD(anim_record)->stance == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((my.attack_button_high != 0u) ? 22 : 20);
	if (my.attack_button_high == 0u)
	{
		cycles(18);
		frame_word = cammy_cpu_slide_dust(loader_facing, anim_record, anim_loader);
	}
	my.attack_button_high--;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's Spiral Arrow by its substate (0x0B4A76): its own start and takeoff, the player's landing
   and slide, then animated to the computer's next pick (anim::advance_or_cpu_pick, which the original has
   again here). 'frame_word' the frame word the animation advance leaves (the original's D1). 'third' the sound
   request's third longword (the original's D3). 'throw_reach' the throw reach word handed down (the original's D4).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_spiral_arrow(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_spiral_arrow_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ARROW_START:
		cammy(p_player).cpu_spiral_arrow_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ARROW_TAKEOFF:
		cammy(p_player).cpu_spiral_arrow_takeoff(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ARROW_FLY:
		cammy(p_player).spiral_arrow_land(true, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ARROW_SLIDE:
		cammy(p_player).spiral_arrow_slide(true, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ARROW_END:
		anim::advance_or_cpu_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_cpu_spiral_arrow_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Spiral Arrow's start: on, 7 and its strength to the super meter, its animation (group
   0x50) by the strength and its voice (by the region) by its facing. 'sound_id' the sound request's id pair (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void cammy::cpu_spiral_arrow_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	const uint8_t meter_amount = (uint8_t)(7u + player->action_anim_sel);
	cycles(50);
	super_meter_add(meter_amount);
	uint32_t anim_index = player->action_anim_sel >> 1, anim_group = 0x50u;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x17B00A5u;
	cycles((region == 0u) ? 34 : 32);
	if (region != 0u)
	{
		sound_id = 0x17A00A4u;
		cycles(12);
	}
	set_low_word(third, 0xB0u);
	cycles(18);
	sound_req_by_facing(player, sound_id, loader_facing, third, anim_loader);
}

/* The computer's Spiral Arrow's takeoff: animates; at the animation's step, on, in the air with its speeds
   by the strength (the tables at 0x0B4AFE), mirrored facing left, with sound variant 2. 'substate_word' the substate
   word whose high byte the strength index keeps (the original's D0). 'frame_word' the frame word the animation
   advance leaves, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound request's
   kept value (the original's A4). */
void cammy::cpu_spiral_arrow_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | player->action_anim_sel) << 2);
	player->vel_x = cammy_cpu_punch_takeoff_vel_x[(int16_t)strength_x4 / 2];
	player->accel_x = cammy_cpu_punch_takeoff_accel_x[(int16_t)strength_x4 / 2];
	player->vel_y = cammy_cpu_punch_takeoff_vel_y[(int16_t)strength_x4 / 2];
	player->accel_y = cammy_cpu_punch_takeoff_accel_y[(int16_t)strength_x4 / 2];
	cycles((player->facing != FACING_LEFT) ? 164 : 162);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(18);
	sound_req_variant(2u, player, frame_word, sound_pan, third, kept_pointer);
}

/* The computer's Spinning Knuckle (reached from cpu_characters' cammy_cpu_spinning_knuckle): the player's start,
   takeoff, landing and recovery. 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t cammy::cpu_spinning_knuckle_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	return spinning_knuckle_start(true, group_word, loader_facing, anim_record);
}

void cammy::cpu_spinning_knuckle_takeoff(uint16_t substate, uint32_t &frame_word, uint32_t &anim_record)
{
	spinning_knuckle_takeoff(true, substate, frame_word, anim_record);
}

void cammy::cpu_spinning_knuckle_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	spinning_knuckle_land(frame_word, sound_pan, third, anim_record, kept_pointer);
}

void cammy::cpu_spinning_knuckle_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	spinning_knuckle_recover(true, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's air throw by its action phase (0x0B4D3C): the punch's or the kick's. 'frame_word' the frame word
   the animation advance leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the animation
   loader entry set_animation leaves (the original's A4). */
void cammy::cpu_jump(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, cammy_cpu_jump_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_air_punch_throw(action_phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_air_kick_throw(action_phase, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air punch throw by its substate (0x0B4D4C): its start, the hit (the player's code), the
   landing, then back to the computer's neutral. 'frame_word' the frame word the animation advance leaves (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'throw_reach' the throw reach word handed down (the original's
   D4). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_air_punch_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		cammy(p_player).cpu_air_punch_throw_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_HIT:
		cammy(p_player).air_punch_throw_hit(true, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case AIR_THROW_LAND:
		cammy(p_player).cpu_air_punch_throw_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_END:
		p_player->ai_defense_flag = 0u;
		p_player->cpu_special_active = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air punch throw's start: on, its special active, the hit freeze 8, facing as saved but
   turned, its animation (6 of group 0x4A) and the throw's voice. 'sound_id' the sound request's id pair (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader'
   the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_air_punch_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->hitfreeze_counter = 8u;
	player->facing = player->facing_saved;
	player->facing ^= 1u;
	uint32_t anim_index = 6u, anim_group = 0x4Au;
	cycles(122);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x17E00A8u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The computer's air punch throw's landing: with friction; landed on the floor, on with the landing's
   sound; animates. The shared landing_clamp_pair_sound_b's code, but with the animation record handed
   back. 'frame_word' the frame word the animation advance leaves (the original's D1). */
void cammy::cpu_air_punch_throw_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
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
			player->substate += 2u;
			cycles(34);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's air kick throw by its substate (0x0B4E1C): its start, the slam, the landing (the player's
   code), then animated to the computer's next pick. 'frame_word' the frame word the animation advance leaves (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_air_kick_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		cammy(p_player).cpu_air_kick_throw_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_HIT:
		cpu_air_kick_throw_slam(p_player, frame_word, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case AIR_THROW_LAND:
		cammy(p_player).air_kick_throw_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_END:
		cpu_air_kick_throw_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air kick throw's start: on, its special active, facing as saved, stopped with a light
   fall (0x40), the hit freeze 8 for both, its animation (6 of group 0x4C) and the throw's voice. 'sound_id' the
   sound request's id pair (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void cammy::cpu_air_kick_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->facing = player->facing_saved;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x40;
	player->hitfreeze_counter = 8u;
	mem_write8((int16_t)player->opponent + 0x47u, 8u);
	uint32_t anim_index = 6u, anim_group = 0x4Cu;
	cycles(194);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x17F00A9u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The computer's air kick throw's slam: animates at the frame whose low byte is clear; with friction, on
   the floor at the frame whose low byte is set, on: the attack over, the frame's low byte cleared, in the
   air bounced off (0x200 back, 0x800 up), the hit freeze 0x10 and 0xC, the opponent hit (reaction 2, D2
   0xB, damage 0xB, pushed 0x16 away from the side she faces) with the dust. p_player the animation record,
   then the opponent. 'attacker_facing' the side the opponent is hit from (the original's D1). 'hit_class' the hit's
   class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the
   push's x offset (the original's D4). 'anim_record' the animation record, left as it is (the original's A0).
   'effect_object' the hit effect object the hit leaves (the original's A4). */
void cammy::cpu_air_kick_throw_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, attacker_facing, p_player.address);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, attacker_facing, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->attack_flag = 0u;
			player->substate += 2u;
			player->anim_frame &= 0xFF00u;
			player->air_state = 1u;
			player->vel_x = 0x200;
			player->vel_y = 0x800;
			player->accel_x = 0;
			player->accel_y = 0x60;
			cycles((player->facing != FACING_LEFT) ? 150 : 148);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				cycles(16);
			}
			player->hitfreeze_counter = 0x10u;
			p_player = pointer_to((int16_t)player->opponent);
			p_player->hitfreeze_counter = 0xCu;
			attacker_facing = player->facing ^ 1u;
			set_low_byte(hit_class, 0xBu);
			set_low_byte(effect_variant, 2u);
			const uint32_t sounds = 0xAA004Fu;
			set_low_word(offset_x, 0x16u);
			cycles((player->facing == FACING_LEFT) ? 134 : 132);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(18);
			player_methods(player).hit_apply_damage(2u, 0xBu, sounds, attacker_facing, hit_class, effect_variant, offset_x, p_player.address, effect_object);
			cycles(12);
			camera_shake_spawn_8_frames(p_player.address, effect_object);
			return;
		}
	}
	cycles(16);
}

/* The computer's air kick throw's recovery: animates; at the animation's end (its high byte negative), its
   special and defense flags cleared, the computer's next pick (cammy_cpu_neutral_pick). 'frame_word' the frame word
   the animation advance leaves (the original's D1). */
void cammy::cpu_air_kick_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t anim_end = (uint8_t)(player->anim_frame >> 8u);
	cycles((int8_t)anim_end >= 0 ? 22 : 20);
	if ((int8_t)anim_end >= 0)
	{
		cycles(16);
		return;
	}
	player->cpu_special_active = 0u;
	player->ai_defense_flag = 0u;
	cycles(42);
	p_player = player;
	cammy_cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's Cannon Spike by its substate (0x0B4F4A): the player's code, its landing without the
   animation's step (the shared landing_clamp_air_state_pair_sound, which the original has again here) and
   its end at the computer's next pick. 'frame_word' the frame word the animation advance leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound request's
   third longword (the original's D3). */
void cammy::cpu_cannon_spike(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_cannon_spike_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPIKE_START:
		cammy(p_player).cannon_spike_start(true, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SPIKE_TAKEOFF:
		cammy(p_player).cannon_spike_takeoff(true, substate, frame_word, anim_record);
		return;
	case SPIKE_HOLD:
		cammy(p_player).cannon_spike_hold(true, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_RISE:
		cammy(p_player).spike_rise(true, false, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case SPIKE_END:
		anim::advance_or_cpu_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(cammy_cpu_cannon_spike_table_ADDRESS + (int16_t)frame_word);
	}
}
