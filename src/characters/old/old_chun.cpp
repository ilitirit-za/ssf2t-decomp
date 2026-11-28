/**
 *    Name:        characters/old/old_chun.cpp
 *    Description: the earlier versions' Chun-Li (the old roster's, picked with the old characters): her
 *                 attack checks, her special moves' commands, strengths and commits (Spinning Bird Kick,
 *                 Hyakuretsukyaku, Kikoken), her normals and throws, and her special moves' states
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    Mostly the same moves as characters/chun.cpp with older numbers (no Up Kicks, no Senretsukyaku, no
 *    super meter; the Spinning Bird Kick charged down then up); the names and the states are borrowed from
 *    there.
 */
#include "game.h"

/* The I bank's attack start (0x09C34C): on an attack button's edge, clears the light normal's flag, counts
   the attack, sets action mode ACTION_STAND and picks the punch or the kick by the action phase. p_zero set
   where there was no edge. 'picked_strength' the attack edge's strength, then the normal's jump-table offset (the
   original's D1). 'kept_pointer' the pointer kept across the voice request (the original's A4). */
void old_chun::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.light_attack = 0u;
	attacks_started++;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_chun_input_edge_i_table[action_phase / 2u]);
	cycles(108);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_chun_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start (0x09C358): on an attack button's edge, counts the attack, sets action mode
   ACTION_CROUCH and picks the crouching normal by the action phase (the punch's and the kick's the same code).
   p_zero set where there was no edge. 'picked_strength' the attack edge's strength, then the normal's jump-table
   offset (the original's D1). 'sound_pan' the sound pan, kept across the voice request (the original's D2).
   'third' the sound request's third value, kept across it (the original's D3). 'kept_pointer' the pointer kept
   across the voice request (the original's A4). */
void old_chun::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_chun_input_edge_j_table[action_phase / 2u]);
	cycles(84);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		crouch_normal(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_chun_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The K bank's attack start (0x09C364): on an attack button's edge, sets action mode ACTION_JUMP, picks the
   jumping punch or kick by the action phase and counts the attack; an air throw or the head stomp (the plain
   jump attack flag, my.plain_jump_attack) puts the player in PLAYER_NORMAL_ATTACK, with p_negative set. p_zero
   set where there was no edge. 'picked_strength' the attack edge's strength, then the jump attack's animation
   group (the original's D1). 'third' the sound request's third value, kept across it (the original's D3).
   'throw_reach' the throw attempt's reach word (the original's D4). 'anim_loader' the animation loader the jump
   attack leaves (the original's A4). */
void old_chun::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_chun_input_edge_k_table[action_phase / 2u]);
	cycles(80);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_chun_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	const uint8_t plain_jump_attack = my.plain_jump_attack;
	cycles((plain_jump_attack != 0u) ? 38 : 36);
	if (plain_jump_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		cycles(36);
		p_negative = true;
		return;
	}
	cycles(28);
}

/* Steps each special move's command by the input (0x09C370): clears the reversal latch, then the Spinning
   Bird Kick's and the Kikoken's commands, and the Hyakuretsukyaku's button counting by its step. 'motion_word'
   the motion word the commands leave, handed back (the original's D1). 'pressed_word' the last kick button counted
   pressed (the original's D2). */
void old_chun::motion_driver(uint32_t &motion_word, uint32_t &pressed_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = spinning_bird_kick_motion(motion_word);
	cycles(18);
	motion_word = kikoken_motion(motion_word);
	cycles(10);
	const uint8_t step = my.hyakuretsu_kyaku_motion_step;
	set_low_word(motion_word, old_chun_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case RAPID_MOTION_ARM:
		hyakuretsu_kyaku_arm();
		break;
	case RAPID_MOTION_COUNT:
		pressed_word = hyakuretsu_kyaku_count(motion_word);
		break;
	default:
		invalid_jump(old_chun_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Kikoken's command (charge back, then forward and a punch) by its step (0x09C38E). 'motion_word' the
   motion word: the step's table offset or the buttons tested, handed back (the original's D1). */
uint32_t old_chun::kikoken_motion(uint32_t motion_word)
{
	const uint8_t step = my.kikoken_motion_step;
	set_low_word(motion_word, old_chun_kikoken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case MOTION_START:
		kikoken_wait();
		return motion_word;
	case MOTION_CHARGE:
		kikoken_charge();
		return motion_word;
	case MOTION_RELEASE:
		kikoken_release();
		return motion_word;
	case MOTION_DIRECTION:
		return kikoken_direction(motion_word);
	case MOTION_BUTTON:
		return kikoken_button(motion_word);
	default:
		invalid_jump(old_chun_kikoken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_START of the Kikoken's command: with back held steps on and starts the charge's count (from
   old_chun_kikoken_wait_data). */
void old_chun::kikoken_wait(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held == 0u) ? 30 : 28);
	if (held != 0u)
	{
		my.kikoken_motion_step += 2u;
		my.kikoken_motion_window = old_chun_kikoken_wait_data;
		cycles(48);
	}
	cycles(16);
}

/* MOTION_CHARGE: while back is held counts the charge down and steps on at its end; letting go goes back
   to MOTION_START. */
void old_chun::kikoken_charge(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		my.kikoken_motion_step = MOTION_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.kikoken_motion_window;
	my.kikoken_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.kikoken_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* MOTION_RELEASE: once back is let go, steps on with a window from old_chun_move_b0_windows, by rng. */
void old_chun::kikoken_release(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held != 0u) ? 30 : 28);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	my.kikoken_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.kikoken_motion_window = old_chun_move_b0_windows[random & 0x1Fu];
	cycles(46);
}

/* MOTION_DIRECTION: within the window (out of it, back to MOTION_START), forward alone steps on with a window
   of 0xC and looks for a punch pressed or else released, to the strength pick. 'motion_word' the motion word: the
   punch buttons tested, handed back (the original's D1). */
uint32_t old_chun::kikoken_direction(uint32_t motion_word)
{
	const uint8_t left = my.kikoken_motion_window;
	my.kikoken_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.kikoken_motion_step = MOTION_START;
		cycles(32);
		return motion_word;
	}
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		cycles(16);
		return motion_word;
	}
	my.kikoken_motion_step += 2u;
	my.kikoken_motion_window = 0xCu;
	set_low_word(motion_word, PUNCHES);
	cycles(58);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(PUNCHES, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released(PUNCHES, pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return kikoken_strength_pick((uint8_t)pressed);
}

/* MOTION_BUTTON: within the window (out of it, back to MOTION_START), a punch pressed or else released goes
   to the strength pick. 'motion_word' the motion word: the punch buttons tested, handed back (the original's
   D1). */
uint32_t old_chun::kikoken_button(uint32_t motion_word)
{
	const uint8_t left = my.kikoken_motion_window;
	my.kikoken_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 28);
	if (left == 1u)
	{
		my.kikoken_motion_step = MOTION_START;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(PUNCHES, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released(PUNCHES, pressed, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return kikoken_strength_pick((uint8_t)pressed);
}

/* The Kikoken's command made: the strength by the punch (light, medium, else heavy: 0, 2, 4), if the window
   left is long enough for it (old_chun_kikoken_strength_pick_data) and no fireball of hers is out; names
   the reversal (unless latched) and starts the move at once if the button is let go, or else latches the
   reversal while its flag is up. Its D1 handed back: the strength, then the hold's. */
uint32_t old_chun::kikoken_strength_pick(uint8_t pressed)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(8);
		}
	}
	const uint8_t needed = (uint8_t)old_chun_kikoken_strength_pick_data[strength / 2u];
	const uint8_t left = my.kikoken_motion_window;
	cycles((left < needed) ? 36 : 38);
	if (left < needed)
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
	my.kikoken_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = KIKOKEN;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = KIKOKEN;
		my.kikoken_strength = my.kikoken_strength_pending;
		cycles(46);
		uint32_t ignored = 0;
		kikoken_commit(strength, ignored);
		return strength;
	}
	reversal_latch();
	return strength;
}

/* Unless the reversal is latched already, latches it while its flag is up (the strength picks' tails). */
void old_chun::reversal_latch(void)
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

/* Starts the Kikoken: the special-move state at its start, the command cleared, the attack flag, the attack
   counted and the difficulty event. 'scratch' the difficulty update's scratch word (the original's D1).
   'strength_table' the difficulty update's scratch address (the original's A0). */
void old_chun::kikoken_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.kikoken_motion_step = MOTION_START;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(24);
}

/* The Spinning Bird Kick's command (charge down, then up and a kick pressed again and again: the presses
   counted give the strength) by its step (0x09C4FC). 'motion_word' the motion word: the step's table offset or
   the buttons tested, handed back (the original's D1). */
uint32_t old_chun::spinning_bird_kick_motion(uint32_t motion_word)
{
	const uint8_t step = my.spinning_bird_kick_motion_step;
	set_low_word(motion_word, old_chun_spinning_bird_kick_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case MOTION_START:
		bird_arm();
		return motion_word;
	case MOTION_CHARGE:
		bird_charge();
		return motion_word;
	case MOTION_RELEASE:
		bird_release();
		return motion_word;
	case MOTION_DIRECTION:
		return bird_direction(motion_word);
	case MOTION_BUTTON:
		return bird_button(motion_word);
	default:
		invalid_jump(old_chun_spinning_bird_kick_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_START of the Spinning Bird Kick's command: steps on with the charge's count from
   old_chun_spinning_bird_kick_charge_time. */
void old_chun::bird_arm(void)
{
	my.spinning_bird_kick_motion_step += 2u;
	my.spinning_bird_kick_charge_timer = old_chun_spinning_bird_kick_charge_time;
	cycles(64);
}

/* MOTION_CHARGE: while down is held (curr_input) counts the charge down and steps on at its end; letting go
   restarts the count. */
void old_chun::bird_charge(void)
{
	const uint16_t held = player->curr_input & DOWN;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		my.spinning_bird_kick_charge_timer = old_chun_spinning_bird_kick_charge_time;
		cycles(48);
		return;
	}
	const uint8_t left = my.spinning_bird_kick_charge_timer;
	my.spinning_bird_kick_charge_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.spinning_bird_kick_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* MOTION_RELEASE: once down is let go, steps on with a window from
   old_chun_spinning_bird_kick_motion_windows, by rng. */
void old_chun::bird_release(void)
{
	const uint16_t held = player->curr_input & DOWN;
	cycles((held != 0u) ? 30 : 28);
	if (held == 0u)
	{
		my.spinning_bird_kick_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.spinning_bird_kick_motion_window = old_chun_spinning_bird_kick_motion_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* MOTION_DIRECTION: within the window (out of it, back to MOTION_START), up (curr_input) steps on, starts
   the presses' window (8 frames: spinning_bird_kick_press_timer) and count (6:
   spinning_bird_kick_strength_limit), and looks for a kick pressed or else released, to the strength pick.
   'motion_word' the motion word: the kick buttons tested, handed back (the original's D1). */
uint32_t old_chun::bird_direction(uint32_t motion_word)
{
	const uint8_t left = my.spinning_bird_kick_motion_window;
	my.spinning_bird_kick_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.spinning_bird_kick_motion_step = MOTION_START;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	const uint16_t held = player->curr_input & UP;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.spinning_bird_kick_motion_step += 2u;
	my.spinning_bird_kick_press_timer = 8u;
	my.spinning_bird_kick_strength_limit = 6u;
	set_low_word(motion_word, KICKS);
	cycles(74);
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
	return spinning_bird_kick_strength_pick((uint16_t)pressed);
}

/* MOTION_BUTTON: a kick pressed or else released goes to the strength pick; with none the presses' window
   counts down. 'motion_word' the motion word: the kick buttons tested, handed back (the original's D1). */
uint32_t old_chun::bird_button(uint32_t motion_word)
{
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
			bird_press_window_step();
			return motion_word;
		}
	}
	return spinning_bird_kick_strength_pick((uint16_t)pressed);
}

/* A kick of the Spinning Bird Kick's command: the strength by the kick (light, medium, else heavy: 0, 1, 2);
   once the presses' count (spinning_bird_kick_strength_limit) is down to 2, 4 or 6 for it, the move: in
   the air (above 0x58) at once if the button is let go (action_hold_mode0_human), on the ground naming the
   reversal (latched or not) and starting at once if the button is let go, or else latching the reversal
   while its flag is up. Otherwise the presses' window counts down. Its D1 handed back: the presses needed,
   then the hold's. */
uint32_t old_chun::spinning_bird_kick_strength_pick(uint16_t pressed)
{
	bool released = false;
	uint32_t strength = 0u;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength = 1u;
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength = 2u;
			cycles(4);
		}
	}
	my.spinning_bird_kick_strength_pending = strength;
	uint32_t needed = (uint8_t)(strength * 2u + 2u);
	const uint8_t presses = my.spinning_bird_kick_strength_limit;
	cycles((presses < needed) ? 42 : 40);
	if (presses < needed)
	{
		bird_press_window_step();
		return needed;
	}
	cycles((player->air_state != 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		const uint16_t pos_y = player->pos_y;
		cycles((pos_y < 0x58u) ? 26 : 24);
		if (pos_y >= 0x58u)
		{
			cycles(18);
			needed = action_hold_mode0_human(released);
			cycles((!released) ? 10 : 8);
			if (released)
			{
				my.spinning_bird_kick_in_air = 1u;
				my.special_id = SPINNING_BIRD_KICK;
				my.spinning_bird_kick_strength = my.spinning_bird_kick_strength_pending;
				cycles(62);
				spinning_bird_kick_commit();
				return needed;
			}
		}
		cycles(16);
		return needed;
	}
	player->reversal_id = SPINNING_BIRD_KICK;
	player->reversal_strength = my.spinning_bird_kick_strength_pending;
	cycles(54);
	needed = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		spinning_bird_kick_ground_commit();
		return needed;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	bird_press_window_step();
	return needed;
}

/* Counts the presses' window down (spinning_bird_kick_press_timer); at each end the presses' count
   (spinning_bird_kick_strength_limit) drops by two and the window starts again at 2, and at its last the
   command goes back to MOTION_START. */
void old_chun::bird_press_window_step(void)
{
	const uint8_t window = my.spinning_bird_kick_press_timer;
	my.spinning_bird_kick_press_timer = window - 1u;
	cycles((window != 1u) ? 26 : 24);
	if (window != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t count = my.spinning_bird_kick_strength_limit;
	my.spinning_bird_kick_strength_limit = count - 2u;
	cycles((count == 2u) ? 26 : 24);
	if (count == 2u)
	{
		my.spinning_bird_kick_motion_step = MOTION_START;
		cycles(32);
		return;
	}
	my.spinning_bird_kick_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* The Spinning Bird Kick from the ground: the in-air flag cleared, then the commit. */
void old_chun::spinning_bird_kick_ground_commit(void)
{
	my.spinning_bird_kick_in_air = 0u;
	cycles(16);
	spinning_bird_kick_commit();
}

/* Starts the Spinning Bird Kick: the special-move state at its start, the strength from the pending one,
   the command cleared, the attack flag. */
void old_chun::spinning_bird_kick_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_bird_kick_strength = my.spinning_bird_kick_strength_pending;
	player->substate = 0u;
	player->state_variant = 0u;
	my.spinning_bird_kick_motion_step = MOTION_START;
	my.special_id = SPINNING_BIRD_KICK;
	player->attack_flag = 1u;
	cycles(136);
}

/* The reversal's commit (char_dispatch_e_reversal_entry, 0x09C658): with the reversal flag up and its button
   let go (action_hold_plain), starts the named special with the latched strength. p_zero set when it does not.
   Hands back 1 when it does, else 0 (the original's D0). 'scratch' the hold test's result, then the difficulty
   update's scratch (the original's D1). 'strength_table' the difficulty update's scratch address (the original's
   A0). */
uint32_t old_chun::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	cycles(18);
	bool released = false;
	scratch = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t strength = player->reversal_strength;
	const uint8_t special = player->reversal_id;
	my.special_id = special;
	cycles((special != SPINNING_BIRD_KICK) ? 42 : 40);
	if (special == SPINNING_BIRD_KICK)
	{
		my.spinning_bird_kick_in_air = 0u;
		my.spinning_bird_kick_strength_pending = strength;
		cycles(46);
		spinning_bird_kick_ground_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((my.special_id == KIKOKEN) ? 26 : 24);
	if (my.special_id == KIKOKEN)
	{
		cycles(18);
		kikoken_commit(scratch, strength_table);
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles(18);
	hyakuretsu_kyaku_commit(strength);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* RAPID_MOTION_ARM of the Hyakuretsukyaku's button counting: steps on and opens the three kicks' windows.
   It clears the light kick's count three times and leaves the medium and heavy kicks' (the original's). */
void old_chun::hyakuretsu_kyaku_arm(void)
{
	my.hyakuretsu_kyaku_motion_step += 2u;
	my.hyakuretsu_kyaku_lk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	my.hyakuretsu_kyaku_mk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	my.hyakuretsu_kyaku_hk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	cycles(128);
}

/* RAPID_MOTION_COUNT: counts each kick's presses within its window (the light kick's at +0x99, 15 frames;
   the medium's at +0x9B, 12; the heavy's at +0x9D, 9); a kick pressed now with five presses counted (the
   lightest such) is the move's strength (0, 1, 2): names the reversal (unless latched) and starts the move
   at once if the button is let go (action_hold_plain, handed a D1 of 0), or else latches the reversal while
   its flag is up. 'work' the press window length, the new buttons, then the hold result (the original's D1).
   'pressed_word' the last kick button counted pressed (the original's D2). */
uint32_t old_chun::hyakuretsu_kyaku_count(uint32_t &work)
{
	uint32_t pressed_word = 0;

	my.hyakuretsu_kyaku_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(work, 0xFu);
	cycles(82);
	button_count(LIGHT_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x99u);
	set_low_byte(work, 0xCu);
	cycles(42);
	button_count(MEDIUM_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x9Bu);
	set_low_byte(work, 9u);
	cycles(42);
	pressed_word = button_count(HEAVY_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x9Du);
	set_low_word(work, my.hyakuretsu_kyaku_new_buttons);
	my.unread_a6 = 0u;
	uint8_t strength = 0u;
	for (;;)
	{
		const uint16_t button = (uint16_t)(LIGHT_KICK << strength);
		const bool pressed = (work & button) != 0u;
		if (strength == 0u)
			cycles((!pressed) ? 52 : 50);
		else
			cycles((!pressed) ? 24 : 22);
		if (pressed)
		{
			const uint8_t presses = (strength == 0u) ? my.hyakuretsu_kyaku_lk_presses
				: (strength == 1u) ? my.hyakuretsu_kyaku_mk_presses : my.hyakuretsu_kyaku_hk_presses;
			cycles((presses >= 5u) ? 26 : 24);
			if (presses >= 5u)
				break;
		}
		if (strength == 2u)
		{
			cycles(20);
			return pressed_word;
		}
		strength++;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = HYAKURETSU_KYAKU;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	const uint32_t hold = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
		hyakuretsu_kyaku_commit(strength);
	else
		reversal_latch();
	work = hold;
	return pressed_word;
}

/* Starts the Hyakuretsukyaku of the strength given: the special-move state at its start, the attack
   flag. */
void old_chun::hyakuretsu_kyaku_commit(uint8_t strength)
{
	my.hyakuretsu_kyaku_strength = strength;
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	my.special_id = HYAKURETSU_KYAKU;
	cycles(112);
}

/* One kick's count (window at counter, count at counter + 1): pressed now (in the new buttons), counts it
   and opens the window again (length); else the window counts down, the count cleared and the window opened
   again at its end. Hands back D2: the new buttons masked by the button. 'pressed_word' the new buttons word, left
   with the button's pressed bit (the original's D2). */
uint32_t old_chun::button_count(uint16_t button, uint8_t length, uint32_t pressed_word, uint32_t counter)
{
	set_low_word(pressed_word, my.hyakuretsu_kyaku_new_buttons);
	const uint16_t pressed = pressed_word & button;
	set_low_word(pressed_word, pressed);
	cycles((pressed == 0u) ? 26 : 24);
	if (pressed != 0u)
	{
		mem_write8(counter + 1u, mem_read8(counter + 1u) + 1u);
		mem_write8(counter, length);
		cycles(44);
		return pressed_word;
	}
	const uint8_t left = mem_read8(counter);
	mem_write8(counter, left - 1u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		mem_write8(counter + 1u, 0u);
		mem_write8(counter, length);
		cycles(28);
	}
	cycles(16);
	return pressed_word;
}

/* A standing punch (the I bank's ATTACK_PUNCH, 0x09C7DA): the normal by its strength (old_chun_attack_check_i_punch's
   table, 0x09C7EA): the light one by stand_light, the medium and heavy ones a throw when one takes (the shared
   chun_stand_medium_punch and _heavy). 'sound_id' the strength's jump-table offset, then the sound word, kept
   across the voice request (the original's D1). */
void old_chun::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_chun_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		stand_light(0x15u, 1u, LIGHT_PUNCH, sound_id, sound_pan, third, kept_pointer);
		return;
	case MEDIUM:
		chun_stand_medium_punch(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);    /* (the original has its own copy) */
		return;
	case HEAVY:
		chun_stand_heavy_punch(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_chun_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A light standing normal (the light punch's with a near range of 0x15, the light flag and the light punch;
   the light kick's with 0x24, no light flag and the light kick): the far step (1), or the near one (0) within
   near_range; the chain's fields (light flag, near range, near and far steps, the button), and sound variant 0.
   'sound_id' the sound word, kept across the voice request (the original's D1). 'sound_pan' the sound pan, kept
   across the voice request (the original's D2). 'third' the sound request's third value, kept across it (the
   original's D3). 'kept_pointer' the pointer kept across the voice request (the original's A4). */
void old_chun::stand_light(uint8_t near_range, uint8_t light, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 1u;
	cycles((player->x_gap >= near_range) ? 42 : 40);
	if (player->x_gap < near_range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	my.light_attack = light;
	my.near_range_high = 0u;
	my.near_range_low = near_range;
	my.near_action_step = 0u;
	my.far_action_step = 1u;
	my.attack_button = attack_button;
	cycles(94);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing kick (the I bank's ATTACK_KICK): the normal by its strength (old_chun_attack_check_i_kick's table,
   0x09C894). 'sound_id' the strength's jump-table offset, then the sound word, kept across the voice request (the
   original's D1). */
void old_chun::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_chun_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		stand_light(0x24u, 0u, LIGHT_KICK, sound_id, sound_pan, third, kept_pointer);
		return;
	case MEDIUM:
		stand_medium_kick(curr_input, sound_id, sound_pan, third, kept_pointer);
		return;
	case HEAVY:
		stand_heavy_kick(curr_input, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(old_chun_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The medium standing kick: the far step (4); within 0x29 the near one (2), or with a direction held (but
   down) the hop kick (HOP_KICK); sound variant 1 but for the hop kick. 'sound_id' the sound word, kept across the
   voice request (the original's D1). 'sound_pan' the sound pan, kept across the voice request (the original's D2).
   'third' the sound request's third value, kept across it (the original's D3). 'kept_pointer' the pointer kept
   across the voice request (the original's A4). */
void old_chun::stand_medium_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 4u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x29u) ? 42 : 40);
	if (x_gap >= 0x29u)
	{
		cycles(14);
		sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = 2u;
	const uint16_t direction = curr_input & 0xBu;
	cycles((direction == 0u) ? 34 : 32);
	if (direction == 0u)
	{
		cycles(14);
		sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = HOP_KICK;
	cycles(32);
}

/* The heavy standing kick: the far step (7) with sound variant 2; within 0x38 step 5 with the kick's shout
   (0x6B), or within 0x29 with a direction held (but down) the flip kick (FLIP_KICK) with sound variant 2.
   'sound_id' the sound word, kept across the voice request (the original's D1). */
void old_chun::stand_heavy_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 7u;
	cycles((player->x_gap >= 0x38u) ? 42 : 40);
	if (player->x_gap >= 0x38u)
	{
		cycles(14);
		sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = 5u;
	cycles((player->x_gap >= 0x29u) ? 42 : 40);
	if (player->x_gap < 0x29u)
	{
		const uint16_t direction = curr_input & 0xBu;
		cycles((direction == 0u) ? 18 : 16);
		if (direction != 0u)
		{
			player->action_step = FLIP_KICK;
			cycles(16);
			cycles(14);
			sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
			return;
		}
	}
	sound_id = 0x141006Bu;
	cycles(22);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
}

/* A crouching normal (the J bank's ATTACK_PUNCH and ATTACK_KICK, 0x09C94E; chun::crouch_punch's code): the step
   by the strength; the light one sets the chain's fields (near range 0x33, both steps 0, the light punch, or the
   light kick out of the punch phase), and its sound (the variant the step). 'sound_id' the sound word, kept across
   the voice request (the original's D1). 'sound_pan' the sound pan, kept across the voice request (the original's
   D2). 'third' the sound request's third value, kept across it (the original's D3). 'kept_pointer' the pointer kept
   across the voice request (the original's A4). */
void old_chun::crouch_normal(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t action_step = player->action_anim_sel >> 1;
	player->action_step = (uint8_t)action_step;
	cycles((action_step != 0u) ? 42 : 40);
	if (action_step == 0u)
	{
		my.light_attack = 0u;
		my.near_range_high = 0u;
		my.near_range_low = 0x33u;
		my.near_action_step = 0u;
		my.far_action_step = 0u;
		my.attack_button = LIGHT_PUNCH;
		cycles((player->action_phase == ATTACK_PUNCH) ? 102 : 100);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button = LIGHT_KICK;
			cycles(16);
		}
	}
	cycles(10);
	sound_req_variant((uint8_t)action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping punch (the K bank's ATTACK_PUNCH, 0x09C9C0): the plain jump attack flag cleared, the step by the
   strength (old_chun_attack_check_k_punch's table, 0x09C9E0: the light one by action_step_0_or_3, the medium and
   heavy ones an air throw when they can), then its animation (group 0x48). 'frame_word' the strength's jump-table
   offset, then the animation group handed back (the original's D1). 'third' the sound request's third value (the
   original's D3). 'throw_reach' the throw attempt's reach word (the original's D4). 'anim_loader' the animation
   loader the new animation leaves (the original's A4). */
void old_chun::jump_punch_pick(uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;
	const uint32_t kept_pointer = anim_loader;

	my.plain_jump_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(work, old_chun_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		action_step_0_or_3(kept_pointer, player, work, loader_facing, third);    /* (the original has its own copy) */
		break;
	case MEDIUM:
		jump_normal_or_throw(1u, curr_input, anim_record, kept_pointer, work, loader_facing, third, throw_reach);
		break;
	case HEAVY:
		jump_normal_or_throw(2u, curr_input, anim_record, kept_pointer, work, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(old_chun_jump_punch_pick_table_ADDRESS + (int16_t)work);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(work, 0x48u);
	uint32_t new_loader = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, work, loader_facing, anim_record, new_loader, negative);
	frame_word = work;
	anim_loader = new_loader;
}

/* The medium (strength 1) or heavy (2) jumping punch: away from the ground, with a direction held (but up), an
   air throw when one takes (throw_attempt_air_ok): the plain jump attack flag and the throw's step (strength +
   5); otherwise the punch's step (strength, + 3 while moving across) and its sound. 'anim_record' the animation
   record handed to the throw attempt (the original's A0). 'frame_word' the frame word handed to the throw attempt
   and kept across the voice (the original's D1). 'loader_facing' the loader's facing word handed to the throw
   attempt (the original's D2). 'third' the sound request's third value (the original's D3). 'throw_reach' the throw
   attempt's reach word (the original's D4). */
void old_chun::jump_normal_or_throw(uint8_t strength, uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	cycles(18);
	const bool near_ground = player_ground_proximity_test_30(player);    /* (the original has its own copy) */
	cycles(near_ground ? 10 : 8);
	if (!near_ground)
	{
		const uint16_t direction = curr_input & 7u;
		cycles((direction == 0u) ? 18 : 16);
		if (direction != 0u)
		{
			uint32_t throw_move = 1u;
			bool zero = false, negative = false;
			cycles(22);
			frame_word = throw_attempt_air_ok(throw_move, loader_facing, third, throw_reach, anim_record, kept_pointer, zero, negative);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				my.plain_jump_attack = 1u;
				player->action_step = (uint8_t)(strength + 5u);
				cycles(48);
				return;
			}
		}
	}
	player->action_step = strength;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = (uint8_t)(strength + 3u);
		cycles(16);
	}
	cycles(14);
	sound_req_variant(strength, player, frame_word, loader_facing, third, kept_pointer);
}

/* A jumping kick (the K bank's ATTACK_KICK): the plain jump attack flag cleared, the step by the strength
   (old_chun_attack_check_k_kick's table, 0x09CA8E), then its animation (group 0x4A). 'frame_word' the strength's
   jump-table offset, then the animation group handed back (the original's D1). 'third' the sound request's third
   value (the original's D3). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void old_chun::jump_kick_pick(uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;
	const uint32_t kept_pointer = anim_loader;

	my.plain_jump_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(work, old_chun_jump_kick_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_light_kick(kept_pointer, work, loader_facing, third);
		break;
	case MEDIUM:
		jump_medium_kick(curr_input, kept_pointer, work, loader_facing, third);
		break;
	case HEAVY:
		jump_heavy_kick(kept_pointer, work, loader_facing, third);
		break;
	default:
		invalid_jump(old_chun_jump_kick_pick_table_ADDRESS + (int16_t)work);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(work, 0x4Au);
	cycles(30);
	frame_word = work;
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The light jumping kick: step 0, or 5 while moving across; sound variant 0. 'kept_pointer' the pointer kept across
   the voice request (the original's A4). 'sound_id' the sound word, kept across the voice request (the original's
   D1). 'loader_facing' the loader's facing word, kept across the voice request (the original's D2). 'third' the
   sound request's third value (the original's D3). */
void old_chun::jump_light_kick(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = 0u;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
}

/* The medium jumping kick: step 3, or 6 while moving across; with down held (with or without another
   direction) the head stomp (step 1, or 8 moving), with the plain jump attack flag and the hit cleared; sound
   variant 1. 'kept_pointer' the pointer kept across the voice request (the original's A4). 'sound_id' the sound
   word, kept across the voice request (the original's D1). 'loader_facing' the loader's facing word, kept across
   the voice request (the original's D2). 'third' the sound request's third value (the original's D3). */
void old_chun::jump_medium_kick(uint8_t curr_input, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	const uint8_t sound_variant = 1u;
	const uint16_t down_held = curr_input & DOWN;

	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step = 6u;
		cycles((down_held == 0u) ? 34 : 32);
		if (down_held == 0u)
		{
			cycles(14);
			sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
			return;
		}
		player->action_step = 8u;
		my.plain_jump_attack = 1u;
		my.hit_landed = 0u;
		cycles(62);
		sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
		return;
	}
	player->action_step = 3u;
	cycles((down_held == 0u) ? 34 : 32);
	if (down_held != 0u)
	{
		player->action_step = 1u;
		my.plain_jump_attack = 1u;
		my.hit_landed = 0u;
		cycles(48);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
}

/* The heavy jumping kick: step 4, or 7 while moving across; sound variant 2. 'kept_pointer' the pointer kept across
   the voice request (the original's A4). 'sound_id' the sound word, kept across the voice request (the original's
   D1). 'loader_facing' the loader's facing word, kept across the voice request (the original's D2). 'third' the
   sound request's third value (the original's D3). */
void old_chun::jump_heavy_kick(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	const uint8_t sound_variant = 2u;

	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step = 7u;
		cycles(30);
		sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
		return;
	}
	player->action_step = 4u;
	cycles(30);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
}

/* The normal-attack state (char_dispatch_c_action, 0x09CB38): out of the hit freeze, the normal by the action
   mode (standing, crouching, jumping: 0x09CB58); in it, counts it down, what is left kept in hit_landed until
   its last frame. 'char_x4' the character word whose high byte rides into the mode (the original's D0).
   'frame_word' the mode's jump-table offset, then the frame word the normal leaves (the original's D1). */
void old_chun::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, old_chun_normal_state_table[(int16_t)mode / 2]);
		cycles(40);
		switch (mode)
		{
		case ACTION_STAND:
			normal_stand(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			normal_crouch(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case ACTION_JUMP:
			normal_jump(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_chun_normal_state_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint8_t left = p_player->hitfreeze_counter;
	p_player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		p_player->old_chun.hit_landed = p_player->hitfreeze_counter;
		cycles(20);
	}
	cycles(16);
}

/* A standing normal by the action phase (0x09CB6A). 'frame_word' the phase's jump-table offset, then the frame word
   the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void old_chun::normal_stand(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_chun_normal_stand_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (0x09CB7C): the six normals, or the throws. 'frame_word' the step's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void old_chun::normal_stand_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_chun_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
	case 2 * THROW_MEDIUM:
	case 2 * THROW_HEAVY:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (0x09CB98): its start, then its animation. 'frame_word' the substate's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void old_chun::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_chun(p_player).normal_plain_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* NORMAL_START: steps the substate on and sets the animation of the action's mode and phase (group from
   old_chun_anim_group, 0x09CBBC) at its step. 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader'
   the animation loader's address, handed back (the original's A4). */
uint32_t old_chun::normal_plain_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	uint32_t anim_group = old_chun_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u];
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(96);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* NORMAL_ANIMATE (chun::normal_plain_animate's code at its own addresses): back to neutral at the animation's
   end; a light normal (light flag) on a frame that allows it chains into itself again with its button pressed
   anew: when the stand checks allow, the attack counted, the opponent's +0x4A cleared, the near or far step by
   the range, its sound and animation; when not (the punch buttons taken out of the input for the light kick),
   the player's neutral pose takes over (by the table neutral_handlers). Otherwise the animation advances.
   'frame_word' the frame word the animation step leaves (the original's D1). 'throw_reach' the throw's reach word,
   handed to the neutral return (the original's D4). */
void old_chun::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->old_chun.light_attack == 0u) ? 22 : 20);
	if (player->old_chun.light_attack == 0u)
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
	const uint16_t pressed = ~player->prev_input & player->curr_input & player->old_chun.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool can_stand = player_methods(player).player_stand_checks();
	cycles(can_stand ? 10 : 8);
	if (can_stand)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		player->action_step = player->old_chun.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = (((uint32_t)player->old_chun.near_range_high << 8u) | player->old_chun.near_range_low);
		cycles((near_range <= x_gap) ? 98 : 100);
		if (x_gap < near_range)
		{
			player->action_step = player->old_chun.near_action_step;
			cycles(20);
		}
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, frame_word, loader_facing, frames_left, anim_loader);
		cycles(10);
		const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
		set_low_word(frame_word, old_chun_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(68);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->old_chun.attack_button != LIGHT_KICK) ? 26 : 24);
	if (player->old_chun.attack_button == LIGHT_KICK)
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
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing throws by their substate (0x09CC4A). 'frame_word' the substate's jump-table offset, then the frame
   word the throw leaves (the original's D1). 'throw_reach' the throw's reach and damage word (the original's D4). */
void old_chun::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = old_chun(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		old_chun(p_player).throw_hit(frame_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case THROW_WAIT:
		throw_wait(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case THROW_RECOVER:
		anim::advance_then_neutral_on_sign_b(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_chun_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* THROW_START: steps on, faces the way the stick is held (right with bit 0 of the input) and starts the
   throw's animation (group 0x40). 'group_word' the animation group, left in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
uint32_t old_chun::throw_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	player->facing = FACING_LEFT;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 1u) == 0u ? 64 : 62);
	if ((curr_input & 1u) != 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* THROW_HIT: advances the animation; on a marked frame its sound (0x6C, 0x142 for the second player), and
   at its sign the throw's hit (reaction 0xC, 0xD for the medium throw, 0xB for the heavy). 'frame_word' the frame
   word, then the sound word, then the facing latched for the hit (the original's D1). 'hit_class' the sound pan,
   then the hit reaction's minor class (the original's D2). 'anim_loader' the animation loader, handed to the sound
   and the hit (the original's A4). */
void old_chun::throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool negative = frame >> 7;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(16);
		return;
	}
	cycles((!negative) ? 10 : 8);
	if (!negative)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x142006Cu;
		cycles(38);
		sound_req_player_saved(player, frame_word, hit_class, third, anim_loader);
		return;
	}
	player->substate += 2u;
	const uint8_t hit_reaction_major = 0xCu;
	hit_class = 0xDu;
	cycles((player->action_step == THROW_MEDIUM) ? 50 : 48);
	if (player->action_step != THROW_MEDIUM)
	{
		hit_class = 0xBu;
		cycles(4);
	}
	set_low_byte(frame_word, player->facing);
	player->facing_latch = frame_word;
	cycles(34);
	hit_apply(hit_reaction_major, frame_word, hit_class, damage, ignored, anim_loader);
}

/* THROW_WAIT: advances the animation, back to neutral at its end; once the hit is applied steps on with five
   frames less of the animation's frame (one at least). 'frame_word' the frame word the animation step leaves (the
   original's D1). 'third' the third word handed to the neutral return (the original's D3). */
void old_chun::throw_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, third, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(18);
	opponent_hit_cornered(player, ignored, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		uint16_t frames_left = (uint16_t)(player->anim_frames_left - 5u);
		cycles((int16_t)frames_left >= 1 ? 50 : 48);
		if ((int16_t)frames_left < 1)
		{
			frames_left = 1u;
			cycles(4);
		}
		player->anim_frames_left = frames_left;
		cycles(12);
	}
	cycles(16);
}

/* A standing kick by its action step (0x09CCFC): the six normals, the hop kick or the flip kick. 'frame_word' the
   step's jump-table offset, then the frame word the normal leaves (the original's D1). */
void old_chun::normal_stand_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_chun_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 8:
	case 10:
	case 14:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * HOP_KICK:
		kick_hop(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * FLIP_KICK:
		flip_kick(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing hop kick (HOP_KICK) by its substate (0x09CD18). 'frame_word' the substate's jump-table offset, then
   the frame word the hop leaves (the original's D1). 'frames_left' the frames-left word handed to the landing (the
   original's D3). */
void old_chun::kick_hop(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_kick_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOP_START:
		stand_animation_42_set(p_player, frame_word, loader_facing, anim_loader);    /* (the original has its own copy) */
		return;
	case HOP_TAKEOFF:
		frame_word = old_chun(p_player).kick_hop_takeoff(frame_word);
		return;
	case HOP_LAND:
		kick_hop_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_kick_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* HOP_TAKEOFF: advances the animation; at its marked frame steps on and hops (0x180 across toward, 0x780 up,
   gravity 0x68), in the air 0x10 higher. Hands back D1. 'frame_slot' the frame slot the animation step leaves (the
   original's D1). */
uint32_t old_chun::kick_hop_takeoff(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_slot, ignored);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return frame_slot;
	}
	player->substate += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x780;
	player->accel_x = 0;
	player->accel_y = 0x68;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	player->pos_y += 0x10u;
	cycles(36);
	cycles(16);
	return frame_slot;
}

/* HOP_LAND: friction; on the floor its sound pair, on the ground and back to neutral; in the air the
   animation advances. 'frame_word' the ground gap and frame word, kept across the landing sound (the original's D1).
   'loader_facing' the loader's facing word, handed to the sound and the neutral return (the original's D2).
   'frames_left' the frames-left word, handed to the sound and the neutral return (the original's D3). 'anim_loader'
   the animation loader, handed to the sound and the neutral return (the original's A4). */
void old_chun::kick_hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool above = false;
	uint32_t ignored = 0, anim_record = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	player->air_state = 0u;
	cycles(26);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The standing flip kick (FLIP_KICK) by its substate (0x09CD90). 'frame_word' the substate's jump-table offset,
   then the frame word the flip leaves (the original's D1). 'frames_left' the frames-left word handed to the landing
   (the original's D3). */
void old_chun::flip_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_flip_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FLIP_START:
		anim_loader = old_chun(p_player).flip_kick_start(frame_word, loader_facing);
		return;
	case FLIP_LAND:
		flip_kick_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_flip_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* FLIP_START: steps on and leaps (0x180 across, the way she faces, 0x780 up, gravity 0x50), in the air 0x10
   higher, with the animation of group 0x42 at her step. 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader'
   the animation loader's address, handed back (the original's A4). */
uint32_t old_chun::flip_kick_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x780;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	player->pos_y += 0x10u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x42u;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(66);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* FLIP_LAND: as HOP_LAND, turned round on landing. 'frame_word' the ground gap and frame word, kept across the
   landing sound (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the neutral
   return (the original's D2). 'frames_left' the frames-left word, handed to the sound and the neutral return (the
   original's D3). 'anim_loader' the animation loader, handed to the sound and the neutral return (the original's
   A4). */
void old_chun::flip_kick_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool above = false;
	uint32_t ignored = 0, anim_record = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	player->air_state = 0u;
	player->facing ^= 1u;
	cycles(46);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* A crouching normal by the action phase (0x09CDFC): the punch's and the kick's are the same, by their
   action step. 'frame_word' the phase's jump-table offset, then the frame word the normal leaves (the original's
   D1). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void old_chun::normal_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_chun_normal_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		break;
	default:
		invalid_jump(old_chun_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_crouch_step(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A crouching normal by its action step (0x09CE0E): the three plain normals. 'frame_word' the step's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void old_chun::normal_crouch_step(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_chun_normal_crouch_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_chun_normal_crouch_step_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A jumping normal by the action phase (0x09CE20): the air throw, or the head stomp. 'frame_word' the phase's
   jump-table offset, then the frame word the attack leaves (the original's D1). */
void old_chun::normal_jump(uint16_t mode, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_chun_normal_jump_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		air_throw(phase, frame_word, sound_pan, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		head_stomp(frame_word, sound_pan, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_normal_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air throw by its substate (0x09CE30). 'frame_word' the substate's jump-table offset, then the frame word the
   throw leaves (the original's D1). 'damage' the throw's reach, the hit's damage on the fall (the original's D4).
   'kept_pointer' the animation loader, handed back (the original's A4). */
void old_chun::air_throw(uint16_t phase, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = old_chun(p_player).air_throw_start(sound_pan, third, kept_pointer);
		return;
	case AIR_THROW_FALL:
		old_chun(p_player).air_throw_fall(frame_word, sound_pan, damage, kept_pointer);
		return;
	case AIR_THROW_SLAM:
		old_chun(p_player).air_throw_slam();
		return;
	case AIR_THROW_RECOVER:
	{
		uint32_t anim_record = 0;
		anim::advance_or_neutral(frame_word, sound_pan, third, damage, kept_pointer, anim_record, p_player);    /* (the original has its own copy) */
		return;
	}
	default:
		invalid_jump(old_chun_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* AIR_THROW_START: steps on, faces the way the stick is held (right with bit 0 of the input), 12 frames of
   hit freeze, and the throw's sound (0x6C, 0x142 for the second player). Hands back the throw voice's sound word
   (the original's D1). */
uint32_t old_chun::air_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->facing = FACING_RIGHT;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 1u) != 0u ? 64 : 62);
	if ((curr_input & 1u) == 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	player->hitfreeze_counter = 0xCu;
	uint32_t sound_id = 0x142006Cu;
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* AIR_THROW_FALL: friction; rising, or falling still above the floor, the animation advances until its sign,
   which lets the opponent go (PLAYER_JUMPING's fall, reaction 8, 0xC); on the floor, steps on with the
   slam's animation (group 0x48, 8) and the throw's hit (reaction 0xC, 0xE). 'frame_word' the ground gap and frame
   word, then the facing latched for the hit (the original's D1). 'loader_facing' the loader's facing word, its low
   word left with the hit class (the original's D2). 'anim_loader' the animation loader, handed to the animation and
   the hit (the original's A4). */
void old_chun::air_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t facing_latch = frame_word;
	uint32_t hit_class = loader_facing;
	uint32_t anim_record = 0;

	cycles(18);
	apply_friction(player);
	const bool rising = (int16_t)player->vel_y >= 0;
	cycles(rising ? 22 : 20);
	if (!rising)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, facing_latch, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate += 2u;
			uint32_t anim_index = 8u;
			set_low_word(facing_latch, 0x48u);
			bool negative = false;
			cycles(46);
			set_animation(player, anim_index, facing_latch, hit_class, anim_record, anim_loader, negative);
			set_low_byte(facing_latch, player->facing);
			set_low_byte(hit_class, 0xEu);
			player->facing_latch = facing_latch;
			cycles(46);
			hit_apply(0xCu, facing_latch, hit_class, damage, anim_record, anim_loader);
			frame_word = facing_latch;
			set_low_word(loader_facing, hit_class);
			return;
		}
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame < 0 ? 22 : 20);
	if ((int8_t)frame >= 0)
	{
		cycles(10);
		anim::advance(player, facing_latch, anim_record);
		frame_word = facing_latch;
		set_low_word(loader_facing, hit_class);
		return;
	}
	player->state = PLAYER_JUMPING;
	player->substate = 6u;
	player->state_variant = 0u;
	player->attack_flag = 0u;
	set_low_byte(facing_latch, player->facing);
	set_low_byte(hit_class, 0xCu);
	player->facing_latch = facing_latch;
	cycles(110);
	hit_apply(8u, facing_latch, hit_class, damage, anim_record, anim_loader);
	frame_word = facing_latch;
	set_low_word(loader_facing, hit_class);
}

/* AIR_THROW_SLAM: steps on. */
void old_chun::air_throw_slam(void)
{
	player->substate += 2u;
	cycles(32);
}

/* The head stomp (the jumping medium kick with down): without a hit, friction and the animation, until the
   floor sends her back to neutral; with one (my.hit_landed), she bounces off (PLAYER_JUMPING at its
   substate 2: 0x400 across, 0x600 up), across the way she was going (the way she faces when she was not
   moving), unless the screen's middle band turned her round already (screen_middle_check). 'frame_word' the ground
   gap and frame word the step leaves (the original's D1). 'loader_facing' the loader's facing word, cleared for the
   neutral return (the original's D2). */
void old_chun::head_stomp(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((player->old_chun.hit_landed != 0u) ? 22 : 20);
	if (player->old_chun.hit_landed == 0u)
	{
		uint32_t anim_record = 0;
		cycles(18);
		apply_friction(player);
		cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
		if ((int16_t)player->vel_y < 0)
		{
			bool above = false;
			cycles(18);
			{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
			cycles(above ? 10 : 8);
			if (!above)
			{
				cycles(12);
				loader_facing = 0u;
				p_player = player;
				player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
				return;
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->state = PLAYER_JUMPING;
	player->substate = 2u;
	player->state_variant = 0u;
	player->attack_flag = 0u;
	const uint16_t vel_x = (uint16_t)player->vel_x;
	player->vel_x = 0x400;
	player->vel_y = 0x600;
	player->accel_x = 5;
	player->accel_y = 0x48;
	cycles(158);
	const bool in_middle = old_chun(player).screen_middle_check();
	cycles((!in_middle) ? 10 : 8);
	if (!in_middle)
	{
		cycles(16);
		return;
	}
	cycles((vel_x == 0u) ? 14 : 12);
	if (vel_x == 0u)
	{
		cycles((player->facing != FACING_LEFT) ? 22 : 20);
		if (player->facing != FACING_LEFT)
		{
			cycles(16);
			return;
		}
		player->vel_x = 0u - player->vel_x;
		cycles(32);
		return;
	}
	cycles((int16_t)vel_x >= 0 ? 10 : 8);
	if ((int16_t)vel_x >= 0)
	{
		cycles(16);
		return;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(32);
	cycles(16);
}

/* Whether the player is in the screen's middle band (screen_x plus 0x60 to plus 0x120; chun::screen_middle_check's
   code at its own addresses); right of it, her speed and acceleration across are turned round. */
bool old_chun::screen_middle_check(void)
{
	const uint16_t band_left = (uint16_t)(screen_x + 0x60u);
	const uint16_t pos_x = player->pos_x;
	cycles((pos_x < band_left) ? 42 : 40);
	if (pos_x < band_left)
	{
		cycles(20);
		return false;
	}
	const uint16_t band_right = (uint16_t)(band_left + 0xC0u);
	cycles((band_right < pos_x) ? 30 : 28);
	if (pos_x <= band_right)
	{
		cycles(20);
		return true;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(32);
	cycles(20);
	return false;
}

/* The special-move state (0x0C, 0x09CF72), entered from player_arm_special: while the hit freeze lasts it
   counts it down; otherwise the move by its special_id. 'frame_word' the special's jump-table offset, then the
   frame word the move leaves (the original's D1). 'frames_left' the third word, passed through to the move (the
   original's D3). */
void old_chun::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_chun.special_id);
	set_low_word(frame_word, old_chun_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case KIKOKEN:
		kikoken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPINNING_BIRD_KICK:
		spinning_bird_kick(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HYAKURETSU_KYAKU:
		hyakuretsu_kyaku(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Kikoken by its substate (0x09CF9C). 'frame_word' the substate's jump-table offset, then the frame word the
   move leaves (the original's D1). 'anim_loader' the animation loader, passed through (the original's A4). */
void old_chun::kikoken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_chun_kikoken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KIKOKEN_START:
		anim_loader = old_chun(p_player).kikoken_start(frame_word, loader_facing, anim_record);
		return;
	case KIKOKEN_THROW:
		old_chun(p_player).kikoken_throw(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KIKOKEN_RECOVER:
		kikoken_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_chun_kikoken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* KIKOKEN_START: steps on with the throw's animation (group 0x5E) by the strength. 'group_word' the animation group
   0x5E, handed back (the original's D1). */
uint32_t old_chun::kikoken_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x5Eu;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* KIKOKEN_THROW: advances the animation; at its marked frame steps on and, with an object free, sends the
   fireball (PROJ_KIKOKEN_06, owned by her, its variant kikoken_strength) with her shout (0x6D, 0x143 for the
   second player, panned by her facing); then the timer's record and the animation again. Its last parameter,
   the address register the object is allocated into, comes in as the caller's A4. 'frame_word' the frame word,
   kept across the projectile's sound (the original's D1). 'loader_facing' the loader's facing word, kept across the
   projectile's sound (the original's D2). 'third' the sound request's third value (the original's D3). 'anim_record'
   the animation record the steps leave (the original's A0). 'anim_loader' the animation loader, passed through
   untouched (the original's A4). */
void old_chun::kikoken_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		p_object = object;
		return;
	}
	player->substate += 2u;
	cycles(34);
	ignored = obj4_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_KIKOKEN_06;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = my.kikoken_strength;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(154);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		uint16_t sound_id = 0x6Du;
		cycles((player->index == PLAYER_1) ? 34 : 32);
		if (player->index != PLAYER_1)
		{
			sound_id = 0x143u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		cycles((player->facing == FACING_LEFT) ? 34 : 32);
		if (player->facing != FACING_LEFT)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		third = 0x1500078u;
		cycles(30);
		sound_req_post(sound_id, sound_pan, third, address_of(object));
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored_3, object.address);
	}
	cycles(20);
	anim_record = old_chun_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* KIKOKEN_RECOVER: counts the recovery (speed_select_timer's high byte) down; the animation advances until
   its end, back to neutral. 'frame_word' the frame word the animation step leaves (the original's D1).
   'loader_facing' the loader's facing word, cleared for the neutral return (the original's D2). */
void old_chun::kikoken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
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

/* The Spinning Bird Kick by its substate: in the air (my.spinning_bird_kick_in_air, 0x09D216) or from the
   ground (0x09D056). 'frame_word' the substate's jump-table offset, then the frame word the move leaves (the
   original's D1). 'loader_facing' the loader's facing word, passed through (the original's D2). 'frames_left' the
   third word, passed through (the original's D3). 'anim_record' the animation record, passed through (the
   original's A0). 'anim_loader' the animation loader, passed through (the original's A4). */
void old_chun::spinning_bird_kick(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->old_chun.spinning_bird_kick_in_air != 0u) ? 22 : 24);
	if (p_player->old_chun.spinning_bird_kick_in_air != 0u)
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, old_chun_spinning_bird_kick_substate_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_BIRD_START:
			old_chun(p_player).air_bird_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_BIRD_RISE:
			old_chun(p_player).air_bird_rise(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_BIRD_SPIN:
			old_chun(p_player).air_bird_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_BIRD_FALL:
			old_chun(p_player).air_bird_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_BIRD_RECOVER:
			air_bird_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_chun_spinning_bird_kick_substate_table_ADDRESS + (int16_t)frame_word);
		}
	}
	else
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, old_chun_spinning_bird_kick_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case BIRD_START:
			old_chun(p_player).bird_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case BIRD_LEAP:
			old_chun(p_player).bird_leap(frame_word, anim_record);
			return;
		case BIRD_SPIN_START:
			anim_loader = old_chun(p_player).bird_spin_start(frame_word, loader_facing, frames_left, anim_record);
			return;
		case BIRD_SPIN_RISE:
			old_chun(p_player).bird_spin_rise(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case BIRD_SPIN:
			old_chun(p_player).bird_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case BIRD_SPIN_DOWN:
			old_chun(p_player).bird_spin_down(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case BIRD_LANDED:
			old_chun(p_player).bird_landed(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case BIRD_RECOVER:
			anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
			return;
		default:
			invalid_jump(old_chun_spinning_bird_kick_table_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* BIRD_START: steps on with the leap's animation (group 0x52) by the strength, her shout by her facing (0x6A,
   0x140 for the second player), then BIRD_LEAP at once. 'frame_word' the leap voice's sound word, then the frame word
   the leap leaves (the original's D1). 'loader_facing' the loader's facing word, handed to the animation and the
   sound (the original's D2). 'third' the sound request's third value (the original's D3). 'anim_loader' the
   animation loader the new animation leaves (the original's A4). */
void old_chun::bird_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	uint32_t anim_index = my.spinning_bird_kick_strength;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x140006Au;
	set_low_word(third, 0x80u);
	cycles(38);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
	bird_leap(frame_word, anim_record);
}

/* BIRD_LEAP: at the animation's end steps on: the spin's first frame, its speed, slowing and length by the
   strength (the old_chun_spinning_bird_kick_leap_ tables), the leap (0x400 up, gravity 0x60, 0x380 across the
   way she faces) with the difficulty event, in the air; the animation advances. 'frame_word' the frame word the
   animation's advance leaves (kept through the difficulty event) (the original's D1). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void old_chun::bird_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		my.spinning_bird_kick_frame = 0u;
		const uint16_t strength_x2 = (uint16_t)((int8_t)my.spinning_bird_kick_strength * 2u);
		my.spinning_bird_kick_speed = old_chun_spinning_bird_kick_leap_spinning_bird_kick_speed[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_accel = old_chun_spinning_bird_kick_leap_spinning_bird_kick_accel[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_speed_limit = my.spinning_bird_kick_speed;
		my.spinning_bird_kick_duration = old_chun_spinning_bird_kick_leap_spinning_bird_kick_duration[(int16_t)strength_x2 / 2];
		player->vel_y = 0x400;
		player->accel_y = 0x60;
		player->vel_x = 0x380;
		player->accel_x = 0;
		cycles(220);
		difficulty_event(ignored, frame_word, anim_record);
		player->air_state = 1u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* BIRD_SPIN_START: steps on to the spin's first frame. 'frame_word' the frame word the spin frame leaves (the
   original's D1). 'third' the sound request's third value (the original's D3). */
uint32_t old_chun::bird_spin_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(16);
	return spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* A spin's frame: its count from the speed's high byte, its animation (by the strength's group,
   old_chun_spin_frame_set_data) at the spin's frame, its sound on a marked frame, and friction. 'group_word' the
   spin's animation group (the original's D1). 'third' the sound request's third value (the original's D3). */
uint32_t old_chun::spin_frame_set(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	my.spinning_bird_kick_frame_timer = (uint8_t)(my.spinning_bird_kick_speed >> 8u);
	set_low_word(group_word, old_chun_spin_frame_set_data[my.spinning_bird_kick_strength]);
	uint32_t anim_index = my.spinning_bird_kick_frame;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(84);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(22);
		sound_req_variant(2u, player, group_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	apply_friction(player);
	return anim_loader;
}

/* BIRD_SPIN_RISE: at the leap's top she stops rising; the spin goes on. 'frame_word' the frame word the spin step
   leaves (the original's D1). 'third' the sound request's third value (the original's D3). */
void old_chun::bird_spin_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->vel_y = 0;
		player->accel_y = 0;
		cycles(32);
	}
	spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* Counts the spin's frame down (friction meanwhile); at its end the next of its 8 frames, the spin slowing
   (speed less its slowing); at the slowest (below 0x100) the substate moves on. 'frame_word' the frame word the spin
   frame leaves (the original's D1). 'third' the sound request's third value (the original's D3). */
void old_chun::spin_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t left = my.spinning_bird_kick_frame_timer;
	my.spinning_bird_kick_frame_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_frame++;
	my.spinning_bird_kick_frame &= 7u;
	my.spinning_bird_kick_speed -= my.spinning_bird_kick_accel;
	const uint16_t speed = my.spinning_bird_kick_speed;
	cycles((speed >= 0x100u) ? 94 : 96);
	if (speed < 0x100u)
	{
		player->substate += 2u;
		my.spinning_bird_kick_speed = 0x100u;
		cycles(42);
	}
	anim_loader = spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* BIRD_SPIN: counts the spin's length down; at its end steps on with a recovery of 12 (speed_select_timer's
   high byte) and friction; otherwise spin_step, staying in BIRD_SPIN (the substate stepped back when
   spin_step moved it on). 'frame_word' the frame word the spin step leaves (the original's D1). 'third' the sound
   request's third value (the original's D3). */
void old_chun::bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t left = my.spinning_bird_kick_duration;
	my.spinning_bird_kick_duration = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		player->substate += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xC00u;
		cycles(42);
		apply_friction(player);
		return;
	}
	cycles(18);
	spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
	player->substate -= 2u;
	cycles(32);
}

/* BIRD_SPIN_DOWN: counts the recovery down; past it, on the floor, steps on with the landing's animation
   (group 0x56) by the strength; still above, coming down (0x400, gravity -0x60). Meanwhile the spin's
   frames go on, the spin speeding up (speed plus its slowing) to its first speed at most. 'frame_word' the ground
   gap, then the animation group 0x56 or the spin frame's (the original's D1). 'third' the sound request's third
   value (the original's D3). 'anim_record' the animation record the steps leave (the original's A0). */
void old_chun::bird_spin_down(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t recovery = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((recovery & 0xFFu) << 8u);
	cycles((int8_t)recovery >= 0 ? 26 : 24);
	if ((int8_t)recovery < 0)
	{
		bool above = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		floor_clamp(player, ignored, frame_word, above);
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			uint32_t anim_index = my.spinning_bird_kick_strength;
			set_low_word(frame_word, 0x56u);
			bool negative = false;
			cycles(54);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		player->vel_y = -0x400;
		player->accel_y = -0x60;
		cycles(32);
	}
	const uint8_t left = my.spinning_bird_kick_frame_timer;
	my.spinning_bird_kick_frame_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_frame++;
	my.spinning_bird_kick_frame &= 7u;
	my.spinning_bird_kick_speed += my.spinning_bird_kick_accel;
	const uint16_t limit = my.spinning_bird_kick_speed_limit;
	const uint16_t speed = my.spinning_bird_kick_speed;
	cycles((speed <= limit) ? 102 : 104);
	if (speed > limit)
	{
		my.spinning_bird_kick_speed = my.spinning_bird_kick_speed_limit;
		cycles(30);
	}
	anim_loader = spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* BIRD_LANDED: at the animation's marked frame steps on, on the ground, with the landing's sound pair;
   otherwise the animation advances. 'frame_word' the frame word, kept across the landing sound (the original's
   D1). */
void old_chun::bird_landed(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(42);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* AIR_BIRD_START: steps on, a lift up (0x200, or 0x80 when already rising faster than 0x600), the spin's
   animation (group 0x60) by the strength, her shout by her facing (0x6A, 0x140 for the second player).
   'frame_word' the start voice's sound word (the original's D1). 'loader_facing' the loader's facing word, handed
   to the animation and the sound (the original's D2). 'third' the sound request's third value (the original's D3).
   'anim_loader' the animation loader the new animation leaves (the original's A4). */
void old_chun::air_bird_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint16_t lift = 0x200u;
	cycles((int16_t)player->vel_y <= 0x600 ? 50 : 48);
	if ((int16_t)player->vel_y > 0x600)
	{
		lift = 0x80u;
		cycles(8);
	}
	player->vel_y += lift;
	uint32_t anim_group = 0x60u;
	uint32_t anim_index = my.spinning_bird_kick_strength;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x140006Au;
	set_low_word(third, 0x80u);
	cycles(30);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
}

/* AIR_BIRD_RISE: until the animation's end, friction and the animation (moving across, landing turns her
   round: air_bird_turn); at its end steps on: the spin's length by the strength
   (old_chun_spinning_bird_kick_sub_2_data), the difficulty event, 0x380 across the way she was going (0x180
   the way she faces when she was not moving), and the spin's animation (group 0x60, strength + 3). 'frame_word'
   the ground gap, then the animation group 0x60 (the original's D1). 'anim_record' the animation record the steps
   leave (the original's A0). */
void old_chun::air_bird_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool above = false, negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(18);
		apply_friction(player);
		cycles((player->vel_x == 0) ? 22 : 20);
		if (player->vel_x != 0)
		{
			cycles(18);
			{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
			cycles((!above) ? 10 : 8);
			if (!above)
			{
				air_bird_turn(frame_word, loader_facing, third, anim_record, anim_loader);
				return;
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	my.spinning_bird_kick_timer = old_chun_spinning_bird_kick_sub_2_data[my.spinning_bird_kick_strength];
	cycles(72);
	difficulty_event(ignored, frame_word, ignored_2);
	my.spinning_bird_kick_vel_x = 0x380u;
	player->accel_x = 0;
	const uint16_t vel_x = player->vel_x;
	negative = vel_x >> 15;
	cycles((vel_x != 0u) ? 54 : 52);
	if (vel_x != 0u)
	{
		cycles((!negative) ? 10 : 8);
		if (negative)
		{
			my.spinning_bird_kick_vel_x = 0u - my.spinning_bird_kick_vel_x;
			cycles(16);
		}
	}
	else
	{
		my.spinning_bird_kick_vel_x = 0x180u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			my.spinning_bird_kick_vel_x = 0u - my.spinning_bird_kick_vel_x;
			cycles(26);
		}
	}
	player->vel_x = my.spinning_bird_kick_vel_x;
	set_low_word(frame_word, 0x60u);
	uint32_t anim_index = (uint8_t)(my.spinning_bird_kick_strength + 3u);
	cycles(58);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* AIR_BIRD_SPIN: advances the animation; at its sign the spin's sound and a turn counted (spinning_bird_kick_timer):
   after the last, steps on with the fall's animation (group 0x60, 6). Friction, and falling onto the floor
   lands her turned round (air_bird_turn). 'frame_word' the frame word, then the ground gap or the animation group
   0x60 (the original's D1). 'anim_record' the animation record the steps leave (the original's A0). */
void old_chun::air_bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool above = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(22);
		sound_req_variant(2u, player, frame_word, loader_facing, third, anim_loader);
		const uint8_t left = my.spinning_bird_kick_timer;
		my.spinning_bird_kick_timer = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left == 1u)
		{
			player->substate += 2u;
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 6u;
			cycles(42);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			air_bird_turn(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* Landed during the air Spinning Bird Kick: AIR_BIRD_RECOVER, turned round, the landing's sound pair, on the
   ground and stopped, with the landing's animation (group 0x60, 7). 'frame_word' the frame word, then the animation
   group 0x60 (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the animation
   (the original's D2). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void old_chun::air_bird_turn(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate = AIR_BIRD_RECOVER;
	player->facing ^= 1u;
	cycles(54);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	player->air_state = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	set_low_word(frame_word, 0x60u);
	uint32_t anim_index = 7u;
	cycles(106);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* AIR_BIRD_FALL: advances the animation; friction, and falling onto the floor steps on, stopped, on the
   ground and turned round, with the landing's sound pair and animation (group 0x60, 8). 'frame_word' the frame word,
   then the ground gap or the animation group 0x60 (the original's D1). 'loader_facing' the loader's facing word,
   handed to the sound and the animation (the original's D2). 'anim_record' the animation record the steps leave (the
   original's A0). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void old_chun::air_bird_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool above = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			player->air_state = 0u;
			player->facing ^= 1u;
			cycles(134);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 8u;
			cycles(26);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(16);
}

/* AIR_BIRD_RECOVER: the animation advances; at its end the in-air flag cleared and back to neutral. 'frame_word' the
   frame word the animation step leaves (the original's D1). 'loader_facing' the loader's facing word, cleared for
   the neutral return (the original's D2). */
void old_chun::air_bird_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->old_chun.spinning_bird_kick_in_air = 0u;
	cycles(26);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Hyakuretsukyaku by its substate (0x09D38E). 'frame_word' the substate's jump-table offset, then the frame
   word the move leaves (the original's D1). 'throw_reach' the throw's reach word, handed to the recovery (the
   original's D4). */
void old_chun::hyakuretsu_kyaku(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, old_chun_hyakuretsu_kyaku_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case RAPID_START:
		anim_loader = old_chun(p_player).hyakuretsu_kyaku_start(frame_word, loader_facing, third, anim_record);
		return;
	case RAPID_WINDUP:
		old_chun(p_player).hyakuretsu_kyaku_windup(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case RAPID_KICKING:
		old_chun(p_player).hyakuretsu_kyaku_kicking(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case RAPID_RECOVER:
		anim::high_byte_zero_advance_or_neutral_b(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_chun_hyakuretsu_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* RAPID_START: steps on with the kicks' animation (group 0x58) by the strength, then RAPID_WINDUP at once.
   'group_word' the animation group 0x58 (the original's D1). */
uint32_t old_chun::hyakuretsu_kyaku_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.hyakuretsu_kyaku_strength;
	set_low_word(group_word, 0x58u);
	cycles(54);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	hyakuretsu_kyaku_windup(group_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* RAPID_WINDUP: the animation advances until its frame's high byte is set; then steps on with the difficulty
   event and 15 frames to keep kicking, and RAPID_KICKING at once. 'frame_word' the frame word the steps leave (the
   original's D1). 'loader_facing' the loader's facing word, handed to the kicking (the original's D2). 'anim_record'
   the animation record the steps leave (the original's A0). 'anim_loader' the animation loader, handed to the
   kicking (the original's A4). */
void old_chun::hyakuretsu_kyaku_windup(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame_high = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_high != 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(34);
	difficulty_event(ignored, frame_word, anim_record);
	my.hyakuretsu_kyaku_timer = 0xFu;
	cycles(16);
	hyakuretsu_kyaku_kicking(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The Hyakuretsukyaku's end: steps on with the recovery's animation (group 0x58, strength + 3). 'frame_word' the
   animation group 0x58, left in its low word (the original's D1). */
uint32_t old_chun::hyakuretsu_kyaku_finish(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	set_low_word(frame_word, 0x58u);
	uint32_t anim_index = (uint8_t)(3u + my.hyakuretsu_kyaku_strength);
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	return anim_loader;
}

/* RAPID_KICKING: the kicks' sound on the animation's sign (0x6B, 0x141 for the second player); the round's
   end finishes the move, off the floor she falls (jump_plain_clear_entry). A kick pressed anew within the
   time its strength needs (old_chun_hyakuretsu_kyaku_sub_4_data) keeps the kicks going 15 frames more,
   switching to its strength's animation at the same frame; otherwise the time counts down to the move's end.
   'frame_word' the frame word, the new kicks, then the animation group (the original's D1). 'loader_facing' the
   loader's facing word, the strength's time limit, then the frame offset (the original's D2). 'anim_record' the
   animation record, then the frame's address (the original's A0). 'anim_loader' the animation loader, kept across
   the sound and the animation (the original's A4). */
void old_chun::hyakuretsu_kyaku_kicking(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		frame_word = 0x141006Bu;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	}
	cycles((round_timer_expired != 0u) ? 22 : 20);
	if (round_timer_expired != 0u)
	{
		anim_loader = hyakuretsu_kyaku_finish(frame_word, loader_facing, anim_record);
		return;
	}
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner != 0u)
	{
		anim_loader = hyakuretsu_kyaku_finish(frame_word, loader_facing, anim_record);
		return;
	}
	bool on_floor = false;
	cycles(20);
	pos_y_floor_clamp(on_floor);
	cycles(on_floor ? 10 : 8);
	if (!on_floor)
	{
		cycles(12);
		jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	set_low_word(frame_word, my.hyakuretsu_kyaku_new_buttons);
	const uint16_t kicks = frame_word & KICKS;
	set_low_word(frame_word, kicks);
	cycles((kicks == 0u) ? 30 : 28);
	bool keep_counting = kicks == 0u;
	uint32_t strength = 0u;
	if (!keep_counting)
	{
		cycles((frame_word & LIGHT_KICK) != 0u ? 24 : 22);
		if ((frame_word & LIGHT_KICK) == 0u)
		{
			strength = 1u;
			cycles((frame_word & MEDIUM_KICK) != 0u ? 24 : 22);
			if ((frame_word & MEDIUM_KICK) == 0u)
			{
				strength = 2u;
				cycles(12);
			}
		}
		set_low_byte(loader_facing, old_chun_hyakuretsu_kyaku_sub_4_data[strength]);
		const uint8_t time = my.hyakuretsu_kyaku_timer;
		cycles((time <= (uint8_t)loader_facing) ? 36 : 34);
		keep_counting = time <= (uint8_t)loader_facing;
	}
	if (keep_counting)
	{
		const uint8_t left = my.hyakuretsu_kyaku_timer;
		my.hyakuretsu_kyaku_timer = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left != 1u)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		anim_loader = hyakuretsu_kyaku_finish(frame_word, loader_facing, anim_record);
		return;
	}
	my.hyakuretsu_kyaku_timer = 0xFu;
	const uint8_t current = my.hyakuretsu_kyaku_strength;
	cycles((strength == current) ? 38 : 36);
	if (strength == current)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	my.hyakuretsu_kyaku_strength = strength;
	loader_facing = player->anim_frame & 0x1FFu;
	set_low_word(frame_word, 0x58u);
	uint32_t ignored = 0;
	bool negative = false;
	cycles(62);
	set_animation(player, strength, frame_word, loader_facing, ignored, anim_loader, negative);
	anim_record = player->anim_ptr + (int16_t)loader_facing;
	cycles(38);
	anim::install_resolved(rom_pointer(anim_record), player);
}
