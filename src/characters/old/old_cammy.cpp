/**
 *    Name:        characters/old/old_cammy.cpp
 *    Description: Cammy as the earlier version (the old roster) has her: her attack starts, the Cannon Spike's,
 *                 Spiral Arrow's and Spinning Knuckle's motions, strengths, reversals and states, her normals'
 *                 steps and throws
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase (table 0x0A4044), counted in attacks_started. p_zero set where
   there was no edge, else clear. 'picked_strength' the attack's picked strength, then the jump table's offset and
   the sound request's id (the original's D1). As cammy::input_edge_i. */
void old_cammy::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_cammy_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(old_cammy_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), its
   step from the animation select (a light one also marks the light attack and its button for the chain), the
   near and far choices cleared, the move's sound requested, counted in attacks_started. p_zero set where there
   was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound request's id (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). As
   cammy::input_edge_j. */
void old_cammy::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
   mode ACTION_JUMP), the punch's or the kick's by the action phase (table 0x0A42BE), counted in
   attacks_started; an air throw (plain_jump_attack set) makes the state PLAYER_NORMAL_ATTACK. p_zero set where
   there was no edge, else clear; p_negative set for the air throw, else clear. 'frame_word' the attack's picked
   strength, then the jump table's offset and the frame word the jumping normal leaves (the original's D1).
   'sound_third' the sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset
   handed to the air throw (the original's D4). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). As cammy::input_edge_k. */
void old_cammy::input_edge_k(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	set_low_word(frame_word, old_cammy_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_normal_pick(old_cammy_jump_normal_pick_table, old_cammy_jump_normal_pick_table_ADDRESS, 0x4Au, 2u, curr_input, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_normal_pick(old_cammy_attack_check_k_kick_table, old_cammy_attack_check_k_kick_table_ADDRESS, 0x4Cu, 1u, curr_input, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_cammy_input_edge_k_table_ADDRESS + (int16_t)frame_word);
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
   Spiral Arrow's (down, down-forward, forward and a kick) and the Spinning Knuckle's (back, down-back, forward
   and a punch). As cammy's. */
old_cammy::motion old_cammy::cannon_spike_input(void)
{
	return { my.cannon_spike_motion_step, my.cannon_spike_motion_window, old_cammy_move_windows };
}

old_cammy::motion old_cammy::spiral_arrow_input(void)
{
	return { my.spiral_arrow_motion_step, my.spiral_arrow_motion_window, old_cammy_spiral_arrow_motion_spiral_arrow_motion_window };
}

old_cammy::motion old_cammy::spinning_knuckle_input(void)
{
	return { my.spinning_knuckle_motion_step, my.spinning_knuckle_motion_window, old_cammy_motion_a2_windows };
}

/* The three special moves' fields and constants for their strength picks and commits: the Cannon Spike's
   (by the kicks), the Spiral Arrow's (by the kicks, the reversal latch read again) and the Spinning
   Knuckle's (by the punches). As cammy's. */
old_cammy::special_move old_cammy::cannon_spike_move(void)
{
	return { CANNON_SPIKE, my.cannon_spike_motion_step, my.cannon_spike_motion_window, my.cannon_spike_strength_pending,
		my.cannon_spike_strength, old_cammy_cannon_spike_strength_pick_data, LIGHT_KICK, false };
}

old_cammy::special_move old_cammy::spiral_arrow_move(void)
{
	return { SPIRAL_ARROW, my.spiral_arrow_motion_step, my.spiral_arrow_motion_window, my.spiral_arrow_strength_pending,
		my.spiral_arrow_strength, old_cammy_strength_pick_data, LIGHT_KICK, true };
}

old_cammy::special_move old_cammy::spinning_knuckle_move(void)
{
	return { SPINNING_KNUCKLE, my.spinning_knuckle_motion_step, my.spinning_knuckle_motion_window,
		my.spinning_knuckle_strength_pending, my.spinning_knuckle_strength, old_cammy_spinning_knuckle_strength_pick_data,
		LIGHT_PUNCH, false };
}

/* Clears the reversal latch and steps each special move's motion by the input: the Cannon Spike's, the
   Spiral Arrow's and the Spinning Knuckle's (by its step, table 0x0A3ED6). Hands back D1. 'motion_word' the
   motion's work word (jump table's offset, rng taps, tested buttons), handed back (the original's D1). As
   cammy::motion_driver. */
uint32_t old_cammy::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = cannon_spike_motion(motion_word);
	cycles(18);
	motion_word = spiral_arrow_motion(motion_word);
	cycles(10);

	const motion m = spinning_knuckle_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, old_cammy_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(BACK, m, motion_word);    /* (rng's taps left in D1, as the original has it for this motion) */
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN_BACK, m, motion_word);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, PUNCHES, m, motion_word, pressed))
			return motion_word;
		return strength_pick(spinning_knuckle_move(), (uint8_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(PUNCHES, m, motion_word, pressed))
			return motion_word;
		return strength_pick(spinning_knuckle_move(), (uint8_t)pressed);
	default:
		invalid_jump(old_cammy_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (char_dispatch_e_reversal_entry): with the reversal flag set and the button held,
   commits the reversal's special move (by its id, table 0x0A3C04) with the reversal's strength. D0 and
   p_zero hand back the commit's (0 and set without one). 'scratch' the hold test's word, then the difficulty
   update's scratch word (the original's D1). 'strength_table' an address the difficulty event leaves (the
   original's A0). As cammy::reversal_entry_e. */
uint32_t old_cammy::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	uint32_t committed = my.special_id;    /* the special id, then the commit's word with its low byte 1 (the original's D0) */
	scratch = old_cammy_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case CANNON_SPIKE:
		reversal_commit(cannon_spike_move(), committed, scratch, strength_table, p_zero);
		return committed;
	case SPIRAL_ARROW:
		reversal_commit(spiral_arrow_move(), committed, scratch, strength_table, p_zero);
		return committed;
	case SPINNING_KNUCKLE:
		reversal_commit(spinning_knuckle_move(), committed, scratch, strength_table, p_zero);
		return committed;
	default:
		invalid_jump(old_cammy_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* Counts down a motion's window: at its end the motion starts over and true is handed back. As
   cammy::motion_window_out. */
bool old_cammy::motion_window_out(uint8_t &step, uint8_t &window)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
		return false;
	step = 0u;
	cycles(32);
	return true;
}

/* Whether the stick (curr_input_facing & 0xF) is at direction; when not, charges the miss. As
   cammy::stick_at. */
bool old_cammy::stick_at(uint16_t direction)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick == direction)
		return true;
	cycles(16);
	return false;
}

/* Moves a motion on to its next step and opens a window for it at random (one of 0x20). 'rng_taps' the taps
   word rng leaves (the original's D1). As cammy::motion_advance. */
void old_cammy::motion_advance(const motion &m, uint32_t &rng_taps)
{
	bool zero = false;

	m.step += 2u;
	cycles(26);
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	m.window = m.windows[random & 0x1Fu];
	cycles(46);
}

/* A motion's first step: with the stick at direction, moves on. 'rng_taps' the taps word rng leaves (the original's
   D1). As cammy::motion_start. */
void old_cammy::motion_start(uint16_t direction, const motion &m, uint32_t &rng_taps)
{
	if (!stick_at(direction))
		return;
	motion_advance(m, rng_taps);
}

/* A motion's step by the stick alone: within the window (else the motion starts over), with the stick at
   direction moves on. 'rng_taps' the taps word rng leaves (the original's D1). As cammy::motion_direction. */
void old_cammy::motion_direction(uint16_t direction, const motion &m, uint32_t &rng_taps)
{
	if (motion_window_out(m.step, m.window))
		return;
	if (!stick_at(direction))
		return;
	motion_advance(m, rng_taps);
}

/* A motion's last direction: within the window, with the stick at direction, one of buttons pressed or
   released hands back true (p_pressed its bits); without one the motion moves on to the button alone with
   a window of 0xC frames. 'mask_word' the buttons' mask, left in its low word (the original's D1). As
   cammy::motion_last. */
bool old_cammy::motion_last(uint16_t direction, uint16_t buttons, const motion &m, uint32_t &mask_word, uint32_t &p_pressed)
{
	if (motion_window_out(m.step, m.window))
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
			m.window = 0xCu;
			cycles(48);
			return false;
		}
	}
	return true;
}

/* A motion's button alone: within the window (else the motion starts over), one of buttons pressed or
   released hands back true (p_pressed its bits). 'mask_word' the buttons' mask, left in its low word (the
   original's D1). As cammy::motion_button. */
bool old_cammy::motion_button(uint16_t buttons, const motion &m, uint32_t &mask_word, uint32_t &p_pressed)
{
	if (motion_window_out(m.step, m.window))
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
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* Steps the Cannon Spike's motion by its step (table 0x0A3C18). Hands back D1. 'motion_word' the motion's work
   word (jump table's offset, tested buttons), handed back (the original's D1). As cammy::cannon_spike_motion. */
uint32_t old_cammy::cannon_spike_motion(uint32_t motion_word)
{
	const motion m = cannon_spike_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, old_cammy_cannon_spike_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(FORWARD, m, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN, m, ignored);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(DOWN_FORWARD, KICKS, m, motion_word, pressed))
			return motion_word;
		return strength_pick(cannon_spike_move(), (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, m, motion_word, pressed))
			return motion_word;
		return strength_pick(cannon_spike_move(), (uint16_t)pressed);
	default:
		invalid_jump(old_cammy_cannon_spike_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks a special move's strength (light, medium or heavy) by its light and medium button bits in pressed;
   with the motion's window not below the strength's least keeps it as pending and records it as the
   reversal's unless one is latched; with the button still held commits the move with it, else (the latch
   read again first for the Spiral Arrow) with the reversal flag set latches the reversal. Hands back D1:
   the strength, then what the hold test leaves. As cammy::strength_pick. */
uint32_t old_cammy::strength_pick(const special_move &move, uint16_t pressed)
{
	uint32_t strength_word = STRENGTH_LIGHT;    /* the strength, then what action_hold_plain leaves */
	const uint16_t medium_button = (uint16_t)(move.light_button << 1);
	cycles((pressed & move.light_button) != 0u ? 24 : 22);
	if ((pressed & move.light_button) == 0u)
	{
		strength_word = STRENGTH_MEDIUM;
		cycles((pressed & medium_button) != 0u ? 28 : 26);
		if ((pressed & medium_button) == 0u)
		{
			strength_word = STRENGTH_HEAVY;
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
		uint32_t ignored = 0, ignored_2 = 0;
		special_commit(move, ignored, strength_word, ignored_2, released);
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

/* A reversal's commit of one of the three: the reversal's strength as the move's, then its commit. As
   cammy::reversal_commit. */
void old_cammy::reversal_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	move.strength = player->reversal_strength;
	cycles(20);
	special_commit(move, committed, scratch, strength_table, p_zero);
}

/* Commits one of the three: the special move state, its motion over, the substate and variant cleared, no
   hit landed yet (not the Spiral Arrow), the attack flag set and counted, the difficulty event. D0's low byte
   1, p_zero clear. 'committed' the difficulty event's word with its low byte 1: committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). As cammy::special_commit, without the super meter. */
void old_cammy::special_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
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
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* Steps the Spiral Arrow's motion by its step (table 0x0A3D76). Hands back D1. 'motion_word' the motion's work
   word (jump table's offset, tested buttons), handed back (the original's D1). As cammy::spiral_arrow_motion. */
uint32_t old_cammy::spiral_arrow_motion(uint32_t motion_word)
{
	const motion m = spiral_arrow_input();
	const uint8_t step = m.step;
	set_low_word(motion_word, old_cammy_spiral_arrow_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(DOWN, m, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_direction(DOWN_FORWARD, m, ignored);    /* (honda_oicho_throw_motion_dir6's code) */
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, KICKS, m, motion_word, pressed))
			return motion_word;
		return strength_pick(spiral_arrow_move(), (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, m, motion_word, pressed))
			return motion_word;
		return strength_pick(spiral_arrow_move(), (uint16_t)pressed);
	default:
		invalid_jump(old_cammy_spiral_arrow_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The standing punch by its strength (table 0x0A4054): the light one, or the medium and heavy one or a throw.
   'sound_id' the dispatch entry, then the sound request's id pair (the original's D1). As cammy::stand_punch_pick. */
void old_cammy::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_cammy_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light(0u, 0x10u, 1u, 0x14u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_normal_or_throw(3u, 0x40u, 1u, FACING_LEFT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(5u, 4u, 2u, FACING_LEFT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_cammy_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing kick by its strength (table 0x0A4144): the light one, or the medium and heavy one or a throw.
   'sound_id' the dispatch entry, then the sound request's id pair (the original's D1). As cammy::stand_kick_pick. */
void old_cammy::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_cammy_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light(1u, 0u, 0xFFu, 8u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_normal_or_throw(3u, 0x18u, 1u, FACING_RIGHT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_normal_or_throw(5u, 0x18u, 2u, FACING_RIGHT, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_cammy_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing light normal (the punch's and the kick's code): marks the light attack with its button for
   the chain (button_high, button_low), its near and far choices (the far one's start mode and range), the
   step 1, or 0 within range of the opponent, and requests sound variant 0. 'sound_id' the sound request's id pair
   (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the sound request's kept value (the original's A4). As
   cammy::stand_light. */
void old_cammy::stand_light(uint8_t button_high, uint8_t button_low, uint8_t far_start_mode, uint8_t far_range, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   tries the throw (throw_attempt_grounded, kind 0), and when it is made faces facing_forward (the other way
   without forward) with the throw's step; else the normal (stand_near_far). The stick is read as it is
   (curr_input), not by facing. As cammy::stand_normal_or_throw (whose kick throw is of another kind). */
void old_cammy::stand_normal_or_throw(uint8_t far_step, uint16_t range, uint8_t sound_variant, uint8_t facing_forward, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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
	uint32_t kind = 0u;
	cycles(22);
	throw_attempt_grounded(kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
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
	player->action_step = STEP_THROW;
	cycles(32);
}

/* A standing normal's step: far_step, or the one before it within range of the opponent, with its sound
   variant. 'sound_id' the sound request's id pair (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound request's
   kept value (the original's A4). As cammy::stand_near_far. */
void old_cammy::stand_near_far(uint8_t far_step, uint16_t range, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* A jumping normal by its strength (table; the punch's and the kick's code): the light and medium ones (the
   shared action_step_0_or_3 and action_step_1_or_4: the original has its own copies), or the heavy one or an
   air throw of kind throw_kind; then its animation (group anim_group). 'frame_word' the dispatch table's entry,
   then the animation group set_animation is handed, left in its low word (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the air
   throw (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept
   value on the way (the original's A4). As cammy::jump_normal_pick (whose medium one may also throw). */
void old_cammy::jump_normal_pick(const uint16_t *table, uint32_t table_address, uint32_t anim_group, uint32_t throw_kind, uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t group_word = frame_word;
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
		action_step_1_or_4(kept_loader, player, group_word, loader_facing, sound_third);
		break;
	case STRENGTH_HEAVY:
		jump_normal_or_throw(throw_kind, curr_input, anim_record, kept_loader, group_word, loader_facing, sound_third, hit_offset_x);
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
	anim_loader = new_loader;
}

/* A jumping heavy normal (the punch's and the kick's code): near the ground (the shared
   player_ground_proximity_test_30: the original has its own copy) or without a direction the normal (the
   shared action_step_2_or_5: the original has its own copy); else tries the air throw of kind throw_kind, and
   when it is made marks it (my.plain_jump_attack) with the throw's step 6. 'anim_record' the animation record
   handed to the air throw (the original's A0). 'kept_loader' the animation loader entry handed to the normal and
   the throw (the original's A4). 'sound_id' the sound request's id pair (the original's D1). 'loader_facing' the
   sound request's pan, or what the throw leaves (the original's D2). 'sound_third' the sound request's third
   longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the throw (the original's D4).
   As cammy::jump_normal_or_throw. */
void old_cammy::jump_normal_or_throw(uint32_t throw_kind, uint8_t curr_input, uint32_t anim_record, uint32_t kept_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x)
{
	cycles(18);
	const bool near_ground = player_ground_proximity_test_30(player);
	cycles(near_ground ? 10 : 8);
	if (near_ground)
	{
		action_step_2_or_5(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	const uint16_t direction = curr_input & 7u;
	cycles((direction == 0u) ? 18 : 16);
	if (direction == 0u)
	{
		action_step_2_or_5(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	bool zero = false, negative = false;
	cycles(22);
	sound_id = throw_attempt_air_ok(throw_kind, loader_facing, sound_third, hit_offset_x, anim_record, kept_loader, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		action_step_2_or_5(kept_loader, player, sound_id, loader_facing, sound_third);
		return;
	}
	my.plain_jump_attack = 1u;
	player->action_step = 6u;
	cycles(48);
}

/* The normal's state (player_states' entry): during the hit freeze counts it down; else runs the normal by its
   action mode (table 0x0A4416): standing (normal_stand), crouching (normal_crouch) or in the air (her air
   throws, air_throw). 'state_index' the dispatch word whose high byte the index keeps (the original's D0).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). As
   cammy::normal_state. */
void old_cammy::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_cammy_normal_state_table[(int16_t)action_mode / 2]);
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
		invalid_jump(old_cammy_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing normal by its action phase (table 0x0A4428): the punches here (normal_stand_punch), the kicks
   by the shared old_cammy_normal_step. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'throw_reach' the throw reach word handed down (the original's
   D4). As cammy::normal_stand. */
void old_cammy::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_cammy_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		old_cammy_normal_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_cammy_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its action step (table 0x0A443A): steps 0 to 5 the plain normals, 6 the throw.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). As
   cammy::normal_stand_punch. */
void old_cammy::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_cammy_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(old_cammy_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching normal by its action step (her table has no phase level): its three (steps 0 to 2, table
   0x0A4472) are plain. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach word handed down (the original's D4). As cammy::normal_crouch. */
void old_cammy::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_cammy_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_cammy_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The air throw by its action phase (table 0x0A4484): the punch's or the kick's. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'frames_left' the frames-left word handed down (the original's
   D3). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). As cammy::air_throw. */
void old_cammy::air_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_cammy_air_throw_table[(int16_t)action_phase / 2]);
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
		invalid_jump(old_cammy_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (table 0x0A4494): its animation's start, then its run. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw
   reach word handed down (the original's D4). As cammy::normal_plain. */
void old_cammy::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_cammy(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_cammy_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: steps the substate and starts the animation group the table
   old_cammy_normal_step_phase_animation_start_b_normal_anim_group holds for the action mode doubled plus the
   action phase (kept as the normal's group for a chain), at the action step (ken_action_phase_animation_start_b's
   code, which the original has again here). 'state_index' the register whose high byte the table index keeps
   (the original's D0). 'group_out' the animation group started, in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). Returns the animation
   loader's address (the original's A4). As cammy::normal_plain_start. */
uint32_t old_cammy::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = old_cammy_normal_step_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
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
   chained normal, the throw reach word on the way (the original's D4). As cammy::normal_plain_animate. */
void old_cammy::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &mode_byte, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->old_cammy.light_attack == 0u) ? 22 : 24);
	if (player->old_cammy.light_attack == 0u)
	{
		animate();
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->old_cammy.attack_button_high << 8u) | player->old_cammy.attack_button_low);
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
		player->action_step = player->old_cammy.near_action_step;
		set_low_byte(mode_byte, player->old_cammy.near_start_mode);
		const uint16_t far_range = (((uint32_t)player->old_cammy.far_range_high << 8u) | player->old_cammy.far_range_low);
		cycles((player->x_gap < far_range) ? 66 : 64);
		if (far_range <= player->x_gap)
		{
			player->action_step = player->old_cammy.far_action_step;
			set_low_byte(mode_byte, player->old_cammy.far_start_mode);
			cycles(32);
		}
		const uint8_t last_action_step = player->old_cammy.last_action_step;
		player->old_cammy.last_action_step = player->action_step;
		cycles((last_action_step == player->old_cammy.last_action_step) ? 54 : 52);
		if (last_action_step != player->old_cammy.last_action_step)
		{
			mode_byte &= ~0xFFu;
			cycles(4);
		}
		set_low_word(frame_word, player->old_cammy.normal_anim_group);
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
	const uint16_t button = (((uint32_t)player->old_cammy.attack_button_high << 8u) | player->old_cammy.attack_button_low);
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
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, mode_byte, anim_loader, p_player);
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
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw by its substate (table 0x0A46D8): its animation (the shared group 0x42 start,
   stand_animation_42_set: the original has its own copy), the hold, the slam, then animated back to neutral
   (the shared advance_or_return_neutral_b_copy: the original has its own copy).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'frames_left' the
   frames-left word handed down (the original's D3). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). As cammy::punch_throw. */
void old_cammy::punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		stand_animation_42_set(p_player, frame_word, loader_facing, anim_loader);
		return;
	case THROW_HOLD:
		old_cammy(p_player).punch_throw_hold(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case THROW_SLAM:
		old_cammy(p_player).punch_throw_slam(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_cammy_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw's hold: animates and moves her by the frame's high byte (the shared cpu_anim_nudge_x_hi: the
   original has its own copy); with the frame's low byte clear, keeps her by the opponent's frame
   (old_cammy_throw_place_by_opponent); else moves on, the low byte cleared, on the ground, with the throw's
   voice. 'frame_word' the frame word the animation advance leaves, then the voice's sound id (the original's D1).
   As cammy::punch_throw_hold. */
void old_cammy::punch_throw_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(18);
	cpu_anim_nudge_x_hi(player);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = old_cammy_throw_place_by_opponent(frame_word);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->pos_y = stage_ground_y;
	frame_word = 0x17E00A8u;
	cycles(74);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* The punch throw's slam: animates (nudged by the frame: the shared cpu_anim_nudge_x_hi, the original has its
   own copy) to the frame whose low byte is set; there, on, the hit freeze 0xC for both, and the opponent hit
   (reaction 2, D2 0xB, damage 8, pushed 0x32 toward the side she faces) with the dust. 'attacker_facing' the
   side the opponent is hit from, the frame word the animation advance leaves on the way (the original's D1).
   'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the
   original's D3). 'offset_x' the push's x offset (the original's D4). 'effect_object' the hit effect object the hit
   leaves (the original's A4). As cammy::punch_throw_slam. */
void old_cammy::punch_throw_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, attacker_facing, ignored);
		cycles(10);
		cpu_anim_nudge_x_hi(player);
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

/* The kick throw by its substate (table 0x0A47A2; reached from the shared old_cammy_normal_step): its
   animation (the shared group 0x44 start, stand_animation_44_set: the original has its own copy), the leap and
   the landing (shared), the slam, the fall, then animated back to neutral. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'frames_left' the frames-left word
   handed down (the original's D3). As cammy::kick_throw. */
void old_cammy::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		stand_animation_44_set(p_player, frame_word, loader_facing, anim_loader);
		return;
	case KICK_THROW_LEAP:
		player_methods(p_player).old_cammy_kick_throw_leap(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_LAND:
		frame_word = player_methods(p_player).cammy_kick_throw_land(frame_word);    /* (the original has its own copy) */
		return;
	case KICK_THROW_SLAM:
		frame_word = old_cammy(p_player).kick_throw_slam(loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case KICK_THROW_FALL:
		old_cammy(p_player).kick_throw_fall(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_cammy_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's slam: on, the hit freeze 0xC for both, the opponent hit (reaction 2, D2 0xB, damage 0xB,
   pushed 0x16 away from the side she faces) with the dust, and her bounce off him (0x130 back, 0x800 up).
   'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the
   original's D3). 'offset_x' the push's x offset (the original's D4). 'effect_object' the hit effect object the
   hit leaves (the original's A4). Returns the side the opponent is hit from (the original's D1). As
   cammy::kick_throw_slam. */
uint32_t old_cammy::kick_throw_slam(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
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
   leaves (the original's D1). As cammy::kick_throw_fall. */
void old_cammy::kick_throw_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The air punch throw by its substate (table 0x0A48EA): its start, the hit, the landing (the shared
   landing_clamp_pair_sound_b: the original has its own copy), then back to neutral. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte
   the animation loader may leave, cleared for the neutral (the original's D2). 'frames_left' the frames-left word
   handed down (the original's D3). 'anim_loader' the animation loader entry set_animation leaves (the original's
   A4). As cammy::air_punch_throw. */
void old_cammy::air_punch_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = old_cammy(p_player).air_punch_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_HIT:
		old_cammy(p_player).air_punch_throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_END:
	{
		uint32_t ignored = 0;
		cycles(12);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	default:
		invalid_jump(old_cammy_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air punch throw's start: on, facing left with the stick's bit 1 (curr_input & 2) set, else right, the hit
   freeze 8 and the throw's voice. Returns the sound request's id pair (the original's D1). As
   cammy::air_punch_throw_start. */
uint32_t old_cammy::air_punch_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The air punch throw's hit: with friction; rising, or falling short of the floor, the hit at the frame whose
   low byte is set (on, reaction 8, D2 0xE, from the side she faces); landed, the landing's sound (once out of
   the air) and at that frame the hit of the landing (substate AIR_THROW_END, reaction 0xC, D2 0xC); else
   animates. 'frame_word' the frame word the animation advance leaves, then the hit's facing latch or the
   landing's sound id (the original's D1). 'hit_class' the hit's class byte, the sound request's pan on the way
   (the original's D2). 'effect_object' the hit effect object the hit leaves, the sound request's kept value on
   the way (the original's A4). As cammy::air_punch_throw_hit. */
void old_cammy::air_punch_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t anim_record = 0;    /* the animation record the advance goes on to (the original's A0) */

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
		set_low_byte(hit_class, landed ? 0xCu : 0xEu);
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
		cycles(34);
		sound_req_pair(player, frame_word, hit_class, third, effect_object);
	}
	hit(true);
}

/* The air kick throw by its substate (table 0x0A49A6): its start, the slam, the landing, then animated back
   to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'frames_left' the frames-left word handed down (the original's D3). 'anim_loader' the animation loader entry
   set_animation leaves (the original's A4). As cammy::air_kick_throw. */
void old_cammy::air_kick_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = old_cammy(p_player).air_kick_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_HIT:
		old_cammy(p_player).air_kick_throw_slam(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		old_cammy(p_player).air_kick_throw_land(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_END:
		air_kick_throw_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_cammy_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air kick throw's start: on, facing right with the stick's bit 1 (curr_input & 2) set, else left, stopped
   with a light fall (0x40), the hit freeze 8 for both and the throw's voice. Returns the sound request's id pair
   (the original's D1). As cammy::air_kick_throw_start. */
uint32_t old_cammy::air_kick_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   0xB, pushed 0x16 away from the side she faces) with the dust. 'attacker_facing' the side the opponent is hit
   from, the frame word the animation advance leaves on the way (the original's D1). 'hit_class' the hit's class
   byte (the original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the
   push's x offset (the original's D4). 'effect_object' the hit effect object the hit leaves (the original's A4).
   As cammy::air_kick_throw_slam. */
void old_cammy::air_kick_throw_slam(uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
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

/* The air kick throw's landing: animates at the frame whose low byte is clear; with friction, not rising,
   landed on the floor, on, out of the air, with the landing's sound. 'frame_word' the frame word the animation
   advance leaves (the original's D1). As cammy::air_kick_throw_land. */
void old_cammy::air_kick_throw_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, ignored);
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
   neutral. 'frame_word' the frame word the animation advance leaves (the original's D1). As
   cammy::air_kick_throw_recover. */
void old_cammy::air_kick_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The special move state (player_arm_special's row 29 of char_dispatch_f_reversal_state): outside the hit
   freeze, runs the special move by its id (table 0x0A4AE2); in it, counts the freeze down, what is left kept
   as special_hit_landed until its last frame. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'third' the sound request's third longword (the original's D3).
   As cammy::special_move_state. */
void old_cammy::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		const uint8_t left = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			p_player->old_cammy.special_hit_landed = p_player->hitfreeze_counter;
			cycles(20);
		}
		cycles(16);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_cammy.special_id);
	set_low_word(frame_word, old_cammy_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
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
		invalid_jump(old_cammy_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spiral Arrow by its substate (table 0x0A4AF4): its start, the takeoff, the landing, the slide, then
   animated back to neutral (anim::advance_or_neutral). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'frames_left' the frames-left word handed
   down (the original's D3). 'throw_reach' the throw reach word handed down (the original's D4). As
   cammy::spiral_arrow. */
void old_cammy::spiral_arrow(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_spiral_arrow_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ARROW_START:
		old_cammy(p_player).spiral_arrow_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ARROW_TAKEOFF:
		old_cammy(p_player).spiral_arrow_takeoff(substate, frame_word, anim_record);
		return;
	case ARROW_FLY:
		old_cammy(p_player).spiral_arrow_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ARROW_SLIDE:
		old_cammy(p_player).spiral_arrow_slide(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ARROW_END:
		anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_cammy_spiral_arrow_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spiral Arrow's start: on, its animation (group 0x50) by the strength and its voice (by the region)
   from the side she faces away from. 'sound_id' the sound request's id pair (the original's D1). 'third' the sound
   request's third longword (the original's D3). As cammy::spiral_arrow_start. */
void old_cammy::spiral_arrow_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
   tables old_cammy_spiral_arrow_takeoff_*), mirrored facing left; animates. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'substate_word' the substate word whose high byte the strength index keeps (the original's D0).
   As cammy::spiral_arrow_takeoff. */
void old_cammy::spiral_arrow_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | my.spiral_arrow_strength) << 2);
		player->vel_x = old_cammy_spiral_arrow_takeoff_vel_x[(int16_t)strength_x4 / 2];
		player->accel_x = old_cammy_spiral_arrow_takeoff_accel_x[(int16_t)strength_x4 / 2];
		player->vel_y = old_cammy_spiral_arrow_takeoff_vel_y[(int16_t)strength_x4 / 2];
		player->accel_y = old_cammy_spiral_arrow_takeoff_accel_y[(int16_t)strength_x4 / 2];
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

/* The Spiral Arrow's landing: with friction; landed on the floor, on, the dust's wait cleared, sliding by the
   strength (old_cammy_spiral_arrow_sub_4_data, old_cammy_spiral_arrow_land_accel_x), mirrored facing left, its
   animation (3 of group 0x50) and the slide's sound from the side she faces away from; else animates.
   'frame_word' the frame word the animation advance leaves (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). As cammy::spiral_arrow_land. */
void old_cammy::spiral_arrow_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
			my.object_launch_timer = 0u;
			const uint8_t strength = my.spiral_arrow_strength;
			player->vel_x = old_cammy_spiral_arrow_sub_4_data[strength];
			player->accel_x = old_cammy_spiral_arrow_land_accel_x[strength];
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
			uint32_t new_loader = 0;
			cycles(30);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, new_loader, negative);
			const uint8_t side = player->facing ^ 1u;
			frame_word = 0x1A30195u;
			set_low_word(third, 0xA0u);
			cycles(50);
			anim_loader = new_loader;
			sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Spiral Arrow's slide: with friction, out of the air at a frame whose low byte is set; stopped (the speed
   past zero), on, still, its last animation by the strength (4 on, group 0x50); else at a frame with a stance,
   the dust at its wait (projectile_random); animates. 'frame_word' the frame word the animation advance leaves,
   or the animation group (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, or the dust object launched (the original's A4). As cammy::spiral_arrow_slide. */
void old_cammy::spiral_arrow_slide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto stop = [&] {
		player->substate += 2u;
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		frame_word = 0x50u;
		uint32_t anim_index = (uint8_t)((my.spiral_arrow_strength >> 1) + 4u);
		bool negative = false;
		cycles(126);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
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
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((my.object_launch_timer != 0u) ? 22 : 20);
	if (my.object_launch_timer == 0u)
	{
		cycles(18);
		frame_word = projectile_random(loader_facing, anim_record, anim_loader);
	}
	my.object_launch_timer--;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Launches the slide's dust: a projectile object (projectile_launch) of a kind at random
   (old_cammy_projectile_random_data_2), and the wait for the next at random (old_cammy_projectile_random_data).
   A copy of cammy_projectile_random (the same C, at its own addresses). 'rng_taps' the word the second rng leaves
   (the original's D1). 'dust_kind' the dust's kind, in its low word (the original's D2). 'launched_object' the
   projectile object the launch fills in (the original's A4). As cammy::projectile_random. */
uint32_t old_cammy::projectile_random(uint32_t &dust_kind, uint32_t &new_free_sp, uint32_t &launched_object)
{
	uint32_t rng_taps = 0, ignored = 0;
	bool zero = false;

	cycles(18);
	const uint32_t kind_random = rng(ignored, zero);
	const uint16_t kind = old_cammy_projectile_random_data_2[(kind_random & 0xEu) / 2u];
	cycles(42);
	{ uint32_t scratch = 0; projectile_launch((uint8_t)kind, player, new_free_sp, launched_object); }
	cycles(18);
	const uint32_t wait_random = rng(rng_taps, zero);
	my.object_launch_timer = old_cammy_projectile_random_data[wait_random & 7u];
	cycles(46);
	set_low_word(dust_kind, kind);
	return rng_taps;
}

/* The Cannon Spike by its substate (table 0x0A4CBA): its start, the takeoff, the hold, the rise, the landing
   (cammy_landing_clamp_air_state_advance_pair_sound) and the end
   (anim::high_byte_advance_or_neutral). 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'throw_reach' the throw reach word handed down (the original's
   D4). As cammy::cannon_spike. */
void old_cammy::cannon_spike(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_cannon_spike_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPIKE_START:
		old_cammy(p_player).cannon_spike_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SPIKE_TAKEOFF:
		old_cammy(p_player).cannon_spike_takeoff(substate, frame_word, anim_record);
		return;
	case SPIKE_HOLD:
		old_cammy(p_player).cannon_spike_hold(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_RISE:
		old_cammy(p_player).spike_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SPIKE_LAND:
		player_methods(p_player).cammy_landing_clamp_air_state_advance_pair_sound(frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case SPIKE_END:
		anim::high_byte_advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_cammy_cannon_spike_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Cannon Spike's start: on, no hit landed yet, its animation (group 0x4E) by the strength and its voice
   (by the region). 'sound_id' the sound request's id pair (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). As cammy::cannon_spike_start. */
void old_cammy::cannon_spike_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	my.special_hit_landed = 0u;
	uint32_t anim_index = my.cannon_spike_strength >> 1;
	uint32_t anim_group = 0x4Eu;
	cycles(78);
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

/* The Cannon Spike's takeoff: at the animation's step, on, in the air with its speeds and its hold's length
   (the speed select timer's high byte) by the strength (the tables old_cammy_cannon_spike_takeoff_* and
   old_cammy_cannon_spike_sub_2_data), mirrored facing left; animates. 'frame_word' the frame word the animation's
   advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). 'substate_word' the substate word whose high byte the strength index keeps (the original's D0). As
   cammy::cannon_spike_takeoff. */
void old_cammy::cannon_spike_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | my.cannon_spike_strength) << 2);
		player->vel_x = old_cammy_cannon_spike_takeoff_vel_x[(int16_t)strength_x4 / 2];
		player->accel_x = old_cammy_cannon_spike_takeoff_accel_x[(int16_t)strength_x4 / 2];
		player->vel_y = old_cammy_cannon_spike_takeoff_vel_y[(int16_t)strength_x4 / 2];
		player->accel_y = old_cammy_cannon_spike_takeoff_accel_y[(int16_t)strength_x4 / 2];
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((old_cammy_cannon_spike_sub_2_data[strength_x4 >> 3] & 0xFFu) << 8u);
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

/* The Cannon Spike's hold: animates at the frame whose low byte is clear; with a hit landed, the jump off
   (jump_start); else with friction counts the speed select timer's high byte down, and at its end, on, rising
   by the strength (old_cammy_cannon_spike_sub_4_data, old_cammy_cannon_spike_flight_*), mirrored facing left. As
   cammy::cannon_spike_hold. */
void old_cammy::cannon_spike_hold(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles((my.special_hit_landed != 0u) ? 22 : 24);
	if (my.special_hit_landed != 0u)
		anim_loader = jump_start(frame_slot, loader_facing, anim_record);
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
			const uint8_t strength = my.cannon_spike_strength;
			player->accel_x = old_cammy_cannon_spike_sub_4_data[strength / 2u];
			player->vel_y = old_cammy_cannon_spike_flight_vel_y[strength];
			player->accel_y = old_cammy_cannon_spike_flight_accel_y[strength];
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

/* The Cannon Spike's rise: animates at the frame whose low byte is clear; with a hit landed, the jump off
   (jump_start); else stops going back, and at the top, on, the frame's low byte cleared, drifting forward by
   the strength (old_cammy_cannon_spike_sub_6_data), with friction. As cammy::spike_rise. */
void old_cammy::spike_rise(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles((my.special_hit_landed != 0u) ? 22 : 24);
	if (my.special_hit_landed != 0u)
		anim_loader = jump_start(frame_slot, loader_facing, anim_record);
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
			player->vel_x = old_cammy_cannon_spike_sub_6_data[my.cannon_spike_strength / 2u];
			player->accel_x = 0;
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

/* The Cannon Spike's jump off the opponent after a hit: substate SPIKE_LAND, back up and away (0xC0, 0xA00 up),
   the fraction of the position cleared, the jump's animation (3 on by the strength, group 0x4E). The old roster's
   counterpart of cammy_jump_start (its C but for a few statements, 95% alike: no Spin Drive Smasher to
   tell apart). 'group_word' the animation group, left in its low word (the original's D1). As cammy::jump_start. */
uint32_t old_cammy::jump_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate = SPIKE_LAND;
	player->vel_x = 0xC0;
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0x80;
	player->pos_x_frac = 0u;
	player->pos_y_frac = 0u;
	cycles((player->facing == FACING_LEFT) ? 134 : 132);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = (uint8_t)((my.cannon_spike_strength >> 1) + 3u);
	uint32_t anim_group = 0x4Eu;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Spinning Knuckle by its substate (table 0x0A4E9C): its start, the takeoff, the landing and the
   recovery. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'frames_left' the
   frames-left word handed down (the original's D3). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). As cammy::spinning_knuckle. */
void old_cammy::spinning_knuckle(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_cammy_spinning_knuckle_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KNUCKLE_START:
		anim_loader = old_cammy(p_player).spinning_knuckle_start(frame_word, loader_facing, anim_record);
		return;
	case KNUCKLE_TAKEOFF:
		old_cammy(p_player).spinning_knuckle_takeoff(substate, frame_word, anim_record);
		return;
	case KNUCKLE_LAND:
		old_cammy(p_player).spinning_knuckle_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KNUCKLE_END:
		spinning_knuckle_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_cammy_spinning_knuckle_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Spinning Knuckle's start: on, its animation (group 0x54) by the strength. 'group_word' the animation group,
   left in its low word (the original's D1). As cammy::spinning_knuckle_start. */
uint32_t old_cammy::spinning_knuckle_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.spinning_knuckle_strength >> 1;
	uint32_t anim_group = 0x54u;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The Spinning Knuckle's takeoff: at the animation's step, on, in the air with its speeds by the strength (the
   tables old_cammy_spinning_knuckle_takeoff_*), mirrored facing left; animates. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'substate_word' the substate word whose high byte the strength index keeps (the original's D0).
   As cammy::spinning_knuckle_takeoff. */
void old_cammy::spinning_knuckle_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | my.spinning_knuckle_strength) << 2);
		player->air_state = 1u;
		player->vel_x = old_cammy_spinning_knuckle_takeoff_vel_x[(int16_t)strength_x4 / 2];
		player->accel_x = old_cammy_spinning_knuckle_takeoff_accel_x[(int16_t)strength_x4 / 2];
		player->vel_y = old_cammy_spinning_knuckle_takeoff_vel_y[(int16_t)strength_x4 / 2];
		player->accel_y = old_cammy_spinning_knuckle_takeoff_accel_y[(int16_t)strength_x4 / 2];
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

/* The Spinning Knuckle's landing: with friction, animates at the frame whose low byte is clear; landed on the
   floor, on, the landing's sound, still, 0x18 on toward the side she faces, one frame on, animated, and the
   knuckle's voice. A copy of cammy_cpu_phase_4_land (the same C, at its own addresses). 'frame_word' the frame
   word the animation advance leaves, then the voice's sound id (the original's D1). As
   cammy::spinning_knuckle_land. */
void old_cammy::spinning_knuckle_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The Spinning Knuckle's recovery: at the animation's end (its frame negative), back to neutral; at a frame
   not zero, out of the air with the frame cleared; animates. 'frame_word' the frame word the animation advance
   leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave, cleared for the
   neutral (the original's D2). As cammy::spinning_knuckle_recover. */
void old_cammy::spinning_knuckle_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	const bool zero = (anim_frame == 0u);
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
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
