/**
 *    Name:        characters/old/old_dictator.cpp
 *    Description: the earlier versions' Dictator (M. Bison, the old roster's, picked with the old
 *                 characters): his normals' starts, his special moves' commands (Psycho Crusher, Double
 *                 Knee Press, Head Stomp, Devil Reverse) and their commits, his reversal, his standing
 *                 normals and throw, and the moves themselves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    Mostly the same moves as characters/dictator.cpp with older numbers (no Knee Press Nightmare, no
 *    super meter, no computer's moves of his own); the names and the states are borrowed from there. The
 *    player record's directions: curr_input's bits 1 right, 2 left, 4 down, 8 up; curr_input_facing's
 *    bits 1 back, 2 forward (by the side he faces), 4 down, 8 up (BACK, FORWARD, DOWN, UP). The buttons:
 *    0x70 the punches (0x10 light, 0x20 medium, 0x40 heavy), 0x700 the kicks (0x100, 0x200, 0x400).
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, sets action mode ACTION_STAND and picks the
   standing normal by the button (action_anim_sel) through the punches' or the kicks' table by the action
   phase (the table at 0x0A02B4), then counts the attack. p_zero set: no attack. 'picked_strength' the decoded
   strength, the jump offset, then the sound's first word (the original's D1). 'sound_pan' the sound request's
   pan word, saved around it (the original's D2). 'third' the sound request's third word, saved around it (the
   original's D3). 'kept_pointer' the pointer the sound request saves and restores (the original's A4). */
void old_dictator::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_dictator_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		old_dictator_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		old_dictator_stand_kick_pick(player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_dictator_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_CROUCH and
   its step by the button and requests its sound; the crouching heavy kick (step 2 of the kicks) its own
   sound on the opponent's side. The crouching light punch may chain into itself (by button 4, animation
   group 0x48). p_zero set: no attack. 'sound_id' the decoded strength, then the sound pair requested (the
   original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the
   sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound
   request saves and restores (the original's A4). */
void old_dictator::input_edge_j(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t decoded = 0;

	cycles(18);
	attack_edge_decode(decoded, sound_id, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	/* the decoded word's high byte shifts into the step's top bit, as in the original */
	const uint16_t action_step = (uint16_t)((decoded & 0xFF00u) | player->action_anim_sel) >> 1;
	player->action_step = action_step;
	cycles((uint8_t)action_step != 2u ? 82 : 80);
	if ((uint8_t)action_step == 2u)
	{
		cycles((player->action_phase == ATTACK_PUNCH) ? 22 : 20);
		if (player->action_phase != ATTACK_PUNCH)
		{
			const uint8_t side = player->facing ^ 1u;
			sound_id = 0x1A30195u;
			set_low_word(third, 0xB0u);
			cycles(58);
			sound_req_side(side, player, sound_id, sound_pan, third, kept_pointer);
			cycles(10);
			cycles(20);
			return;
		}
	}
	cycles(18);
	sound_req_variant((uint8_t)action_step, player, sound_id, sound_pan, third, kept_pointer);
	my.chain_allowed = 0u;
	cycles((player->action_phase != ATTACK_PUNCH) ? 38 : 36);
	if (player->action_phase == ATTACK_PUNCH)
	{
		cycles((player->action_anim_sel != 0u) ? 22 : 20);
		if (player->action_anim_sel == 0u)
		{
			my.chain_allowed = 1u;
			my.attack_button_bit = 4u;
			my.near_action_step = 0u;
			my.far_action_step = 0u;
			my.far_range_high = 0u;
			my.far_range_low = 0u;
			my.normal_anim_group = 0x48u;
			cycles(96);
		}
	}
	cycles(20);
}

/* The K bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_JUMP, its
   step by the button (three on for a jump with motion) with its sound and animation (group 0x4C, the
   kicks' 0x4E). p_zero (and p_negative) set: no attack. 'anim_group' the decoded strength, then the animation
   group (0x4C or 0x4E) (the original's D1). 'third' the sound request's third word, saved around it (the
   original's D3). */
void old_dictator::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, anim_group, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(82);
	sound_req_variant(action_step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x4Cu);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Eu);
		cycles(8);
	}
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step += 3u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* The special moves' commands: clears the reversal's latch and steps each move's command, the Head Stomp's
   last (by my.head_stomp_motion_step, the table at 0x0A0116). 'motion_word' the jump offset, then what the
   command's steps leave (the original's D1). */
uint32_t old_dictator::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = psycho_crusher_motion(motion_word);
	cycles(18);
	motion_word = double_knee_press_motion(motion_word);
	cycles(18);
	motion_word = devil_reverse_motion(motion_word);
	cycles(10);
	const uint8_t step = my.head_stomp_motion_step;
	set_low_word(motion_word, old_dictator_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		head_stomp_charge_start();
		return motion_word;
	case CHARGE_HOLD:
		head_stomp_charge_hold();
		return motion_word;
	case CHARGE_LET_GO:
		return head_stomp_let_go(motion_word);
	case CHARGE_RELEASE_DIRECTION:
		return head_stomp_up(motion_word);
	case CHARGE_BUTTON:
		return charge_button(head_stomp_charge(), motion_word);
	default:
		invalid_jump(old_dictator_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Devil Reverse's command (charge down, up and a punch), stepped by my.devil_reverse_motion_step (the
   table at 0x09FCE2). 'motion_word' the jump offset, then what the command's steps leave (the original's D1). */
uint32_t old_dictator::devil_reverse_motion(uint32_t motion_word)
{
	const uint8_t step = my.devil_reverse_motion_step;
	set_low_word(motion_word, old_dictator_devil_reverse_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		devil_reverse_charge_start();
		return motion_word;
	case CHARGE_HOLD:
		devil_reverse_charge_hold();
		return motion_word;
	case CHARGE_LET_GO:
		devil_reverse_let_go();
		return motion_word;
	case CHARGE_RELEASE_DIRECTION:
		return devil_reverse_up(motion_word);
	case CHARGE_BUTTON:
		return devil_reverse_punch(motion_word);
	default:
		invalid_jump(old_dictator_devil_reverse_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With down held, starts the charge: the next step, with the charge's time
   (old_dictator_devil_reverse_charge_start_data). */
void old_dictator::devil_reverse_charge_start(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.devil_reverse_motion_step += 2u;
		my.devil_reverse_motion_window = old_dictator_devil_reverse_charge_start_data;
		cycles(48);
	}
	cycles(16);
}

/* While down is held counts the charge down and steps on at its end; letting go drops the command. */
void old_dictator::devil_reverse_charge_hold(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.devil_reverse_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.devil_reverse_motion_window;
	my.devil_reverse_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.devil_reverse_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (old_dictator_move_ac_windows). */
void old_dictator::devil_reverse_let_go(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return;
	}
	my.devil_reverse_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.devil_reverse_motion_window = old_dictator_move_ac_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up steps on to the punch's window (12 frames), and a punch pressed or let go already
   picks the strength; the window's end drops the command. 'button_mask' the button mask tested (low word),
   handed back (the original's D1). */
uint32_t old_dictator::devil_reverse_up(uint32_t button_mask)
{
	const uint8_t window = my.devil_reverse_motion_window;
	my.devil_reverse_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.devil_reverse_motion_step = CHARGE_START;
		cycles(32);
		return button_mask;
	}
	const uint16_t up = player->curr_input_facing & UP;
	cycles((up == 0u) ? 30 : 28);
	if (up == 0u)
	{
		cycles(16);
		return button_mask;
	}
	my.devil_reverse_motion_step += 2u;
	my.devil_reverse_motion_window = 0xCu;
	set_low_word(button_mask, PUNCHES);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(button_mask, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return devil_reverse_strength_pick((uint8_t)pressed);
}

/* Within the punch's window, a punch pressed or let go picks the strength; the window's end drops the
   command. The original charges 26 cycles on the window's last frame and 28 on the others (the other
   windows 24). 'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t old_dictator::devil_reverse_punch(uint32_t button_mask)
{
	const uint8_t window = my.devil_reverse_motion_window;
	my.devil_reverse_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.devil_reverse_motion_step = CHARGE_START;
		cycles(32);
		return button_mask;
	}
	set_low_word(button_mask, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(button_mask, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return devil_reverse_strength_pick((uint8_t)pressed);
}

/* Picks the Devil Reverse's strength (0 light, 2 medium, 4 heavy) from the punch in pressed (LIGHT_PUNCH,
   MEDIUM_PUNCH, else the heavy); with less of the punch's window left than the strength needs
   (old_dictator_strength_pick_data) nothing happens. Else notes it as the reversal's unless the reversal's
   latch is set, and with the button still held commits the move; else a pending reversal sets the latch. */
uint32_t old_dictator::devil_reverse_strength_pick(uint8_t pressed)
{
	/* the strength, then what action_hold_plain hands back in D1 */
	uint32_t strength_word = 0u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength_word = 2u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength_word = 4u;
			cycles(8);
		}
	}
	const uint8_t window_needed = (uint8_t)old_dictator_strength_pick_data[strength_word / 2u];
	cycles((my.devil_reverse_motion_window < window_needed) ? 36 : 38);
	if (my.devil_reverse_motion_window < window_needed)
	{
		cycles(16);
		return strength_word;
	}
	my.devil_reverse_strength_pending = strength_word;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = DEVIL_REVERSE;
		player->reversal_strength = strength_word;
		cycles(28);
	}

	bool released = false;
	cycles(18);
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = DEVIL_REVERSE;
		my.devil_reverse_strength = my.devil_reverse_strength_pending;
		cycles(46);
		uint32_t ignored = 0, ignored_2 = 0;
		devil_reverse_commit(ignored, strength_word, ignored_2, released);
		return strength_word;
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
	return strength_word;
}

/* The Devil Reverse as a reversal: its strength is the reversal's, and the move starts. Quirk of the
   original: it writes the reversal id (DEVIL_REVERSE already) where the new Dictator writes the special id,
   so the special id keeps what it had. 'committed' the difficulty event's D0, its low byte then 1 (the
   original's D0). 'scratch' the difficulty event's scratch word (the original's D1). 'strength_table' the
   difficulty event's scratch pointer (the original's A0). */
void old_dictator::devil_reverse_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->reversal_id = DEVIL_REVERSE;
	my.devil_reverse_strength = player->reversal_strength;
	cycles(36);
	devil_reverse_commit(committed, scratch, strength_table, p_zero);
}

/* Commits the Devil Reverse: the special move's state, the command dropped, the substate and variant
   cleared, the attack flag set and counted, with the difficulty's event. D0's low byte 1 (committed), p_zero
   clear. 'committed' the difficulty event's D0, its low byte then 1 (the original's D0). 'scratch' the
   difficulty event's scratch word (the original's D1). 'strength_table' the difficulty event's scratch
   pointer (the original's A0). */
void old_dictator::devil_reverse_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.devil_reverse_motion_step = CHARGE_START;
	player->substate = DEVIL_START;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	difficulty_event(committed, scratch, strength_table);
	p_zero = false;
	set_low_byte(committed, 1u);
	cycles(24);
}

/* The Psycho Crusher's command bytes (its buttons the punches). */
old_dictator::charge_command old_dictator::psycho_crusher_charge(void)
{
	return { PSYCHO_CRUSHER, LIGHT_PUNCH, my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, my.psycho_crusher_motion_window,
		my.psycho_crusher_press_timer, my.psycho_crusher_strength_limit, my.psycho_crusher_strength_pending, my.psycho_crusher_strength };
}

/* The Double Knee Press's command bytes (its buttons the kicks). */
old_dictator::charge_command old_dictator::double_knee_press_charge(void)
{
	return { DOUBLE_KNEE_PRESS, LIGHT_KICK, my.double_knee_press_motion_step, my.double_knee_press_charge_timer, my.double_knee_press_motion_window,
		my.double_knee_press_press_timer, my.double_knee_press_strength_limit, my.double_knee_press_strength_pending, my.double_knee_press_strength };
}

/* The Head Stomp's command bytes (its buttons the kicks). */
old_dictator::charge_command old_dictator::head_stomp_charge(void)
{
	return { HEAD_STOMP, LIGHT_KICK, my.head_stomp_motion_step, my.head_stomp_charge_timer, my.head_stomp_motion_window,
		my.head_stomp_press_timer, my.head_stomp_strength_limit, my.head_stomp_strength_pending, my.head_stomp_strength };
}

/* The Psycho Crusher's command (charge back, forward and a punch), stepped by my.psycho_crusher_motion_step
   (the table at 0x09FE52). 'motion_word' the jump offset, then what the command's steps leave (the original's
   D1). */
uint32_t old_dictator::psycho_crusher_motion(uint32_t motion_word)
{
	const uint8_t step = my.psycho_crusher_motion_step;
	set_low_word(motion_word, old_dictator_psycho_crusher_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, old_dictator_charge_data);
		return motion_word;
	case CHARGE_HOLD:
		charge_hold(my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, old_dictator_charge_data);
		return motion_word;
	case CHARGE_LET_GO:
		charge_let_go(psycho_crusher_charge(), old_dictator_psycho_crusher_motion_window_seed_random_data);
		return motion_word;
	case CHARGE_RELEASE_DIRECTION:
		return charge_forward(psycho_crusher_charge(), motion_word);
	case CHARGE_BUTTON:
		return charge_button(psycho_crusher_charge(), motion_word);
	default:
		invalid_jump(old_dictator_psycho_crusher_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts a charge: the next step, with the charge's time (the Psycho Crusher's 0x0983BC, the Double Knee
   Press's own). The original has it twice. */
void old_dictator::charge_start(uint8_t &step, uint8_t &timer, uint8_t charge_time)
{
	step += 2u;
	timer = charge_time;
	cycles(64);
}

/* While back is held counts the charge down and steps on at its end; letting go restarts the count. The
   original has it twice (the Psycho Crusher's, the Double Knee Press's). */
void old_dictator::charge_hold(uint8_t &step, uint8_t &timer, uint8_t charge_time)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		timer = charge_time;
		cycles(48);
		return;
	}
	const uint8_t left = timer;
	timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window. The original has it twice (the Psycho Crusher's, the
   Double Knee Press's), and the new Blanka's blanka::rolling_attack_let_go is the same C. */
void old_dictator::charge_let_go(const charge_command &command, const uint8_t *windows)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back == 0u)
	{
		command.step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		command.window = windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* Within the window, forward alone steps on to the button's presses (8 frames each, three presses' worth),
   and a button pressed or let go already picks the strength; the window's end drops the command. The
   original has it twice (the Psycho Crusher's, the Double Knee Press's). 'button_mask' the button mask
   tested (low word), handed back (the original's D1). */
uint32_t old_dictator::charge_forward(const charge_command &command, uint32_t button_mask)
{
	const uint8_t window = command.window;
	command.window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		command.step = CHARGE_START;
		cycles(16);
		cycles(16);
		return button_mask;
	}
	const uint16_t direction = player->curr_input_facing & (BACK | FORWARD | DOWN | UP);
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		cycles(16);
		return button_mask;
	}
	command.step += 2u;
	command.press_timer = 8u;
	command.strength_limit = 6u;
	set_low_word(button_mask, command.light * 7u);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return charge_strength_pick(command, (uint16_t)pressed);
}

/* While the presses last, a button pressed or let go picks the strength; else counts the presses' time
   down. The original has it three times (the Psycho Crusher's, the Double Knee Press's, the Head
   Stomp's). 'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t old_dictator::charge_button(const charge_command &command, uint32_t button_mask)
{
	set_low_word(button_mask, command.light * 7u);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			charge_press_window(command);
			return button_mask;
		}
	}
	return charge_strength_pick(command, (uint16_t)pressed);
}

/* Picks the strength (0 light, 1 medium, 2 heavy) from the button in pressed; a strength the presses left
   no longer reach (2, 4 or 6 against the limit) only counts the presses' time down. Else notes it as the
   reversal's unless the reversal's latch is set, and with the button still held commits the move; else a
   pending reversal sets the latch, and the presses' time counts down. The Psycho Crusher's notes the
   reversal whatever the latch, and sets the latch without testing it. The original has it three times. */
uint32_t old_dictator::charge_strength_pick(const charge_command &command, uint16_t pressed)
{
	uint32_t strength = 0u;
	cycles((pressed & command.light) != 0u ? 24 : 22);
	if ((pressed & command.light) == 0u)
	{
		strength = 1u;
		cycles((pressed & (uint16_t)(command.light << 1)) != 0u ? 24 : 22);
		if ((pressed & (uint16_t)(command.light << 1)) == 0u)
		{
			strength = 2u;
			cycles(4);
		}
	}
	command.strength_pending = strength;
	/* the limit it needs, then what action_hold_plain hands back in D1 */
	uint32_t limit_word = (uint8_t)(strength * 2u + 2u);
	cycles((command.strength_limit < limit_word) ? 42 : 40);
	if (command.strength_limit < limit_word)
	{
		charge_press_window(command);
		return limit_word;
	}
	const bool psycho_crusher = command.move == PSYCHO_CRUSHER;
	if (psycho_crusher)
	{
		player->reversal_id = command.move;
		player->reversal_strength = command.strength_pending;
		cycles(54);
	}
	else
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			player->reversal_id = command.move;
			player->reversal_strength = command.strength_pending;
			cycles(36);
		}
		cycles(18);
	}

	bool released = false;
	limit_word = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		command.strength = command.strength_pending;
		cycles(30);
		uint32_t ignored = 0;
		charge_commit(command, limit_word, ignored, released);
		return limit_word;
	}
	if (!psycho_crusher)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
		{
			charge_press_window(command);
			return limit_word;
		}
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	charge_press_window(command);
	return limit_word;
}

/* Counts the presses' time down; at its end the reach drops by a strength (the limit by 2) and the time
   starts again (2 frames), until no strength is left and the command drops. The original has it three
   times, and the new Blanka's blanka::rolling_attack_press_window_step is the same C. */
void old_dictator::charge_press_window(const charge_command &command)
{
	const uint8_t press_timer = command.press_timer;
	command.press_timer = press_timer - 1u;
	cycles((press_timer != 1u) ? 26 : 24);
	if (press_timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t strength_limit = command.strength_limit;
	command.strength_limit = strength_limit - 2u;
	cycles((strength_limit == 2u) ? 26 : 24);
	if (strength_limit == 2u)
	{
		command.step = CHARGE_START;
		cycles(32);
		return;
	}
	command.press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* A charge move as a reversal: its strength is the reversal's, and the move commits (charge_commit). Hands
   back 1 (committed, the original's D0). The original has it three times. 'scratch' the difficulty event's
   scratch word (the original's D1). 'strength_table' the difficulty event's scratch pointer (the original's
   A0). */
uint32_t old_dictator::charge_reversal(const charge_command &command, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	command.strength_pending = player->reversal_strength;
	command.strength = player->reversal_strength;
	cycles(40);
	return charge_commit(command, scratch, strength_table, p_zero);
}

/* Starts a charge move: the special move's state, the substate and variant cleared, the command dropped,
   the move's id, the attack flag set and counted, with the difficulty's event (the Head Stomp's also clears
   its hit and sets the attack flag after the event). Hands back 1 (committed, the original's D0), p_zero
   clear. The original has it three times. 'scratch' the difficulty event's scratch word (the original's D1).
   'strength_table' the difficulty event's scratch pointer (the original's A0). */
uint32_t old_dictator::charge_commit(const charge_command &command, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	command.step = CHARGE_START;
	if (command.move == HEAD_STOMP)
	{
		my.hit_landed = 0u;
		my.special_id = HEAD_STOMP;
		attacks_started++;
		cycles(130);
		difficulty_event(ignored, scratch, strength_table);
		player->attack_flag = 1u;
		p_zero = false;
		cycles(36);
		return 1u;
	}
	my.special_id = command.move;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(130);
	difficulty_event(ignored, scratch, strength_table);
	p_zero = false;
	cycles(20);
	return 1u;
}

/* The Double Knee Press's command (charge back, forward and a kick), stepped by
   my.double_knee_press_motion_step (the table at 0x09FFAE). 'motion_word' the jump offset, then what the
   command's steps leave (the original's D1). */
uint32_t old_dictator::double_knee_press_motion(uint32_t motion_word)
{
	const uint8_t step = my.double_knee_press_motion_step;
	set_low_word(motion_word, old_dictator_double_knee_press_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.double_knee_press_motion_step, my.double_knee_press_charge_timer, old_dictator_double_knee_press_motion_double_knee_press_charge_timer);
		return motion_word;
	case CHARGE_HOLD:
		charge_hold(my.double_knee_press_motion_step, my.double_knee_press_charge_timer, old_dictator_double_knee_press_motion_double_knee_press_charge_timer);
		return motion_word;
	case CHARGE_LET_GO:
		charge_let_go(double_knee_press_charge(), old_dictator_double_knee_press_motion_windows);
		return motion_word;
	case CHARGE_RELEASE_DIRECTION:
		return charge_forward(double_knee_press_charge(), motion_word);
	case CHARGE_BUTTON:
		return charge_button(double_knee_press_charge(), motion_word);
	default:
		invalid_jump(old_dictator_double_knee_press_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the Head Stomp's charge: the next step, with the charge's time (0x0983BD). */
void old_dictator::head_stomp_charge_start(void)
{
	my.head_stomp_motion_step += 2u;
	my.head_stomp_charge_timer = old_dictator_charge_d_data;
	cycles(68);
}

/* While down is held (curr_input's) counts the charge down and steps on at its end; letting go restarts the
   count. */
void old_dictator::head_stomp_charge_hold(void)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.head_stomp_charge_timer = old_dictator_charge_d_data;
		cycles(52);
		return;
	}
	const uint8_t left = my.head_stomp_charge_timer;
	my.head_stomp_charge_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.head_stomp_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (0x0A0168). The random number's second word is
   handed back in D1. 'rng_taps' the random number's second word (the original's D1). */
uint32_t old_dictator::head_stomp_let_go(uint32_t rng_taps)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down != 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.head_stomp_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(rng_taps, zero);
		my.head_stomp_motion_window = old_dictator_charge_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return rng_taps;
}

/* Within the window, up (curr_input's) steps on to the kick's presses (8 frames each, three presses'
   worth), and a kick pressed or let go already picks the strength; the window's end drops the command.
   'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t old_dictator::head_stomp_up(uint32_t button_mask)
{
	const uint8_t window = my.head_stomp_motion_window;
	my.head_stomp_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.head_stomp_motion_step = CHARGE_START;
		cycles(16);
		cycles(16);
		return button_mask;
	}
	const uint16_t up = player->curr_input & 8u;
	cycles((up == 0u) ? 30 : 28);
	if (up == 0u)
	{
		cycles(16);
		return button_mask;
	}
	my.head_stomp_motion_step += 2u;
	my.head_stomp_press_timer = 8u;
	my.head_stomp_strength_limit = 6u;
	set_low_word(button_mask, KICKS);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return charge_strength_pick(head_stomp_charge(), (uint16_t)pressed);
}

/* The reversal's start (the E bank's row): with a reversal pending and the action held, starts the move
   noted as the reversal's (by its id, the table at 0x0A028E). Hands back the committed word (1, the Devil
   Reverse's the difficulty event's D0 with its low byte 1) and p_zero clear when a move started; else 0 and
   p_zero set. 'scratch' the hold test's, jump offset's and difficulty event's scratch (the original's D1). */
uint32_t old_dictator::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		cycles(18);
		scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero)
		{
			/* the move's id, the Devil Reverse's D0 into its commit */
			uint32_t committed = player->reversal_id;
			scratch = old_dictator_reversal_entry_e_table[committed / 2u];
			cycles(44);
			switch (committed)
			{
			case DEVIL_REVERSE:
				devil_reverse_reversal(committed, scratch, strength_table, p_zero);
				return committed;
			case PSYCHO_CRUSHER:
				return charge_reversal(psycho_crusher_charge(), scratch, strength_table, p_zero);
			case DOUBLE_KNEE_PRESS:
				return charge_reversal(double_knee_press_charge(), scratch, strength_table, p_zero);
			case HEAD_STOMP:
				return charge_reversal(head_stomp_charge(), scratch, strength_table, p_zero);
			default:
				invalid_jump(old_dictator_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
			}
		}
	}
	p_zero = true;
	cycles(20);
	return 0u;
}

/* A light normal that may chain into itself: by its button (bit button_bit), its far step (1) from range on, in
   animation group anim_group; its step by the opponent's distance now, and sound 0. The original has it
   twice (the light punch's, the light kick's). 'sound_id' the sound request's first word, saved around it (the
   original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound
   request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and
   restores (the original's A4). */
void old_dictator::chain_normal_start(uint8_t button_bit, uint8_t range, uint16_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.chain_allowed = 1u;
	my.attack_button_bit = button_bit;
	my.near_action_step = 0u;
	my.far_action_step = 1u;
	my.far_range_high = 0u;
	my.far_range_low = range;
	my.normal_anim_group = anim_group;
	player->action_step = 1u;
	cycles((player->x_gap >= range) ? 138 : 136);
	if (player->x_gap < range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing punch that may be a throw: with left or right held (curr_input & 3, the stick as read) and the
   throw caught (throw_attempt_grounded), action step throw_action_step, facing the way held; else the far step
   (far_step) from reach on, the near one (far_step - 1) closer, with its sound. The original has it twice (the
   medium punch's, the heavy punch's), each with the punch's path written twice. */
void old_dictator::punch_or_throw_start(uint8_t curr_input, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	bool punch = (curr_input & 3u) == 0u;
	cycles(punch ? 34 : 32);
	if (!punch)
	{
		bool zero = false;
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 8);
		punch = zero;
	}
	if (punch)
	{
		player->action_step = far_step;
		cycles((player->x_gap >= reach) ? 42 : 40);
		if (player->x_gap < reach)
		{
			player->action_step = far_step - 1u;
			cycles(16);
		}
		cycles(14);
		sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
	}
	else
	{
		player->action_step = throw_action_step;
		player->facing = FACING_LEFT;
		const uint16_t left = player->curr_input & 2u;
		cycles((left == 0u) ? 62 : 60);
		if (left != 0u)
		{
			player->facing = FACING_RIGHT;
			cycles(16);
		}
		cycles(16);
	}
}

/* A standing kick: the far step (far_step) from reach on, the near one (far_step - 1) closer, with its
   sound. The original has it twice (the medium kick's, the heavy kick's). 'sound_id' the sound request's first word,
   saved around it (the original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's
   D2). 'third' the sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the
   sound request saves and restores (the original's A4). */
void old_dictator::far_or_near_kick_start(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	player->action_step = far_step;
	cycles((player->x_gap >= reach) ? 58 : 56);
	if (player->x_gap < reach)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing light punch (old_dictator_stand_punch_pick's entry 0, 0x0A02C4): chains by button
   bit 4, far from 0x2A, in group 0x44. 'sound_id' the sound request's first word, saved around it (the original's D1).
   'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound request's third
   word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and restores (the
   original's A4). */
void old_dictator::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	chain_normal_start(4u, 0x2Au, 0x44u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium punch (entry 2): steps 3 and 2 by 0x1D, or the medium throw. */
void old_dictator::stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw_start(curr_input, 3u, 0x1Du, 1u, MEDIUM_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing heavy punch (entry 4): steps 5 and 4 by 0x35, or the heavy throw. */
void old_dictator::stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw_start(curr_input, 5u, 0x35u, 2u, HEAVY_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing light kick (old_dictator_stand_kick_pick's entry 0, 0x0A03A8): chains by button
   bit 8, far from 0x18, in group 0x46. 'sound_id' the sound request's first word, saved around it (the original's D1).
   'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound request's third
   word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and restores (the
   original's A4). */
void old_dictator::stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	chain_normal_start(8u, 0x18u, 0x46u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium kick (entry 2): steps 3 and 2 by 0x10. 'sound_id' the sound request's first word, saved around
   it (the original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the
   sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request
   saves and restores (the original's A4). */
void old_dictator::stand_medium_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	far_or_near_kick_start(3u, 0x10u, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing heavy kick (entry 4): steps 5 and 4 by 0x35. 'sound_id' the sound request's first word, saved around
   it (the original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the
   sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request
   saves and restores (the original's A4). */
void old_dictator::stand_heavy_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	far_or_near_kick_start(5u, 0x35u, 2u, sound_id, sound_pan, third, kept_pointer);
}

/* His normals' state: during the hit freeze counts it down; otherwise runs the normal by its action mode (the
   table at 0x0A04F2): standing or crouching (its jumping entry is never reached here). 'char_x4' the word whose
   high byte the action mode index keeps (the original's D0). 'frame_word' the frame word: the jump offset, then
   what the animation calls leave (the original's D1). 'frames_left' the neutral handlers' frames-left word,
   passed through (the original's D3). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void old_dictator::normal_state(uint32_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint32_t mode = (char_x4 & ~0xFFu) | p_player->action_mode;
	set_low_word(frame_word, old_dictator_normal_state_table[(int16_t)mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)mode)
	{
	case ACTION_STAND:
		normal_stand(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing normal by its action step (the table at 0x0A0504): the six normals, or the two throws.
   'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1).
   'overlap_flag' the overlap flag word, passed through (the original's D4). */
void old_dictator::normal_stand(uint32_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	set_low_word(frame_word, old_dictator_normal_stand_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * 0:
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
		normal_by_substate(step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	case 2 * MEDIUM_THROW:
	case 2 * HEAVY_THROW:
		throw_step((uint16_t)step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A normal by its substate (the table at 0x0A0520; the crouching normals' too): its start, then its animation.
   'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1).
   'overlap_flag' the overlap flag word, passed through (the original's D4). */
void old_dictator::normal_by_substate(uint32_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t substate = (step_x2 & ~0xFFu) | p_player->substate;

	set_low_word(frame_word, old_dictator_normal_start_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case NORMAL_START:
		anim_loader = old_dictator(p_player).normal_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_normal_start_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps the substate on and sets the normal's animation by its action step, in the group of its mode and
   button: standing 0x44 (punches) and 0x46 (kicks), crouching 0x48 and 0x4A. 'group_out' the animation group
   started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t old_dictator::normal_start(uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	uint32_t anim_group = 0;
	cycles((player->action_mode == ACTION_STAND) ? 38 : 36);
	if (player->action_mode == ACTION_STAND)
	{
		anim_group = 0x44u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase != ATTACK_PUNCH)
		{
			anim_group = 0x46u;
			cycles(8);
		}
	}
	else
	{
		anim_group = 0x48u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase != ATTACK_PUNCH)
		{
			anim_group = 0x4Au;
			cycles(18);
		}
	}
	uint32_t anim_index = player->action_step;
	cycles(22);
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Animates the normal and returns to neutral at its end. A chaining normal, from a frame of its own on,
   chains when its button is pressed again: with the stand checks passed it starts again (counted, the
   hit forgotten), its step by the opponent's distance, with its sound and animation; else (for the light
   kick, the punches dropped from curr_input first) the neutral pose's handler (neutral_handlers, the table at
   0x078858) runs. The same C as dictator::normal_animate, at its own addresses. 'work' the frame word, button
   bit, distance, sound and group in turn (the original's D1). 'overlap_flag' the overlap flag word, passed
   through (the original's D4). */
void old_dictator::normal_animate(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->old_dictator.chain_allowed == 0u) ? 22 : 20);
	if (player->old_dictator.chain_allowed == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		p_player = player;
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		p_player = player;
		return;
	}
	const uint32_t pressed = (uint16_t)~player->prev_input & player->curr_input;
	set_low_byte(work, player->old_dictator.attack_button_bit);
	const uint32_t button = shl32(1u, (int)(work & 0x1Fu));
	cycles((pressed & button) == 0u ? 56 : 54);
	if ((pressed & button) == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool zero = player_methods(player).player_stand_checks();
	cycles(zero ? 10 : 8);
	if (zero)
	{
		attacks_started++;
		player->hit_id_last = 0u;
		uint8_t action_step = player->old_dictator.near_action_step;
		set_low_word(work, player->x_gap);
		const uint16_t far_range = (((uint32_t)player->old_dictator.far_range_high << 8u) | player->old_dictator.far_range_low);
		cycles((uint16_t)work < far_range ? 90 : 88);
		if (far_range <= (uint16_t)work)
		{
			action_step = player->old_dictator.far_action_step;
			cycles(12);
		}
		player->action_step = action_step;
		cycles(50);
		sound_req_variant(player->action_anim_sel >> 1, player, work, loader_facing, frames_left, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(work, player->old_dictator.normal_anim_group);
		cycles(34);
		bool negative = false;
		set_animation(player, anim_index, work, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->old_dictator.attack_button_bit != 8u) ? 26 : 24);
	if (player->old_dictator.attack_button_bit == 8u)
	{
		player->curr_input &= 0x70Fu;
		cycles(30);
	}
	cycles(12);
	set_low_word(work, neutral_handlers[player->neutral_pose / 2u]);
	cycles(44);
	switch (player->neutral_pose)
	{
	case 0:
		p_player = player;
		human_neutral_stand(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	case 10:
		p_player = player;
		player_crouch_enter(work, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(work, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(work, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 4:
		p_player = player;
		state_decide_chain(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader);
		p_player = player;
		return;
	case 8:
		player_methods(player).set_state_jump_directional(work, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)work);
	}
}

/* The standing throw by its substate (the table at 0x0A05E6): its start, the hit, the turn, its end. 'step_x2'
   the action step doubled; its high byte joins the substate (the original's D0). 'frame_word' the frame word: the
   jump offset, then what the animation calls leave (the original's D1). 'throw_reach' the throw reach, the throw's
   damage on the way (the original's D4). */
void old_dictator::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, old_dictator_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (p_player->substate)
	{
	case THROW_START:
		anim_loader = old_dictator(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		old_dictator(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_TURN:
		frame_word = old_dictator(p_player).throw_turn(frame_word);
		return;
	case THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_dictator_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps the substate on and sets the throw's animation (its action step in group 0x44). 'group_out' the animation
   group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves
   (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t old_dictator::throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	uint32_t anim_group = 0x44u;
	uint32_t anim_index = player->action_step;
	cycles(46);
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* At the animation's frame of its own: steps on, requests the throw's sound and hits the opponent (hit
   0xB, from the side he faces); else animates. 'work' the frame slot, the throw's sound pair, then the attacker's
   side (the original's D1). 'hit_class' the sound's pan, then the hit's class (0xB) (the original's D2).
   'kept_pointer' the pointer the sound saves and the hit's effect object (the original's A4). */
void old_dictator::throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer)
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
	work = 0x16D0097u;
	cycles(46);
	sound_req_player_saved(player, work, hit_class, third, kept_pointer);
	work = player->facing ^ 1u;
	set_low_word(hit_class, 0xBu);
	cycles(46);
	hit_apply(0u, work, hit_class, damage, ignored, kept_pointer);
}

/* Animates; at frame 2 steps on and turns around (the latched facing too). 'frame_slot' the advance's frame word,
   handed back (the original's D1). */
uint32_t old_dictator::throw_turn(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_slot, ignored);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->facing ^= 1u;
		player->facing_latch = player->facing;
		cycles(56);
	}
	cycles(16);
	return frame_slot;
}

/* The crouching normal by its action step, through the punches' table (0x0A0672) or the kicks' (0x0A0678): the
   normal (normal_by_substate), or old_dictator_slide's. The switch keeps the decompiler's addresses: the
   tables overlap the code after them and were not checked entry by entry. 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). 'frames_left' the neutral handlers'
   frames-left word, passed through (the original's D3). */
void old_dictator::normal_crouch(uint32_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);
	uint32_t table = old_dictator_normal_crouch_data_2_ADDRESS;
	cycles((p_player->action_phase == ATTACK_PUNCH) ? 46 : 44);
	if (p_player->action_phase != ATTACK_PUNCH)
	{
		table = old_dictator_normal_crouch_data_3_ADDRESS;
		cycles(8);
	}
	set_low_word(frame_word, DATA16(table + (int16_t)step_x2));
	cycles(28);
	const uint32_t jump_target = table + (int16_t)frame_word;
	switch (jump_target)
	{
	case old_dictator_normal_start_ADDRESS:
		normal_by_substate(step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	case old_dictator_slide_ADDRESS:
		old_dictator_slide((uint16_t)step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(jump_target);
	}
}

/* The special move's state (player_arm_special's row 25 of char_dispatch_f_reversal_state): runs the move by
   my.special_id (the table at 0x0A0726). 'frame_word' the frame word: the jump offset, then what the animation
   calls leave (the original's D1). */
void old_dictator::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_dictator.special_id);

	set_low_word(frame_word, old_dictator_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case DEVIL_REVERSE:
		devil_reverse(move, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case PSYCHO_CRUSHER:
		psycho_crusher(move, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DOUBLE_KNEE_PRESS:
		double_knee_press(move, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HEAD_STOMP:
		head_stomp(move, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* In the hit freeze, counts it down and, unless it ended, copies what is left (to hit) and holds the move
   there (true). The original has it in two moves (the Psycho Crusher's, the Double Knee Press's). */
bool old_dictator::hit_freeze_hold(uint8_t &hit)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		const uint8_t left = player->hitfreeze_counter;
		player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			hit = player->hitfreeze_counter;
			cycles(36);
			return true;
		}
	}
	return false;
}

/* In the hit freeze, counts it down, copying what is left (to hit) unless it ended, and holds the move for
   the frame (true). The Devil Reverse's. */
bool old_dictator::hit_freeze_count(uint8_t &hit)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter == 0u)
		return false;
	const uint8_t left = player->hitfreeze_counter;
	player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		hit = player->hitfreeze_counter;
		cycles(20);
	}
	cycles(16);
	return true;
}

/* The Devil Reverse, out of the hit freeze, by its substate (the table at 0x0A074E): the start, the takeoff,
   the leap, the fall, the landing, the recovery. 'frame_word' the frame word: the jump offset, then what the
   animation calls leave (the original's D1). 'frames_left' the neutral handlers' frames-left word, passed
   through (the original's D3). 'anim_record' the animation record the advance went on to (the original's A0). */
void old_dictator::devil_reverse(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_dictator(p_player).hit_freeze_count(p_player->old_dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_dictator_devil_reverse_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case DEVIL_START:
		anim_loader = old_dictator(p_player).devil_reverse_start(substate, frame_word, loader_facing, anim_record);
		return;
	case DEVIL_TAKEOFF:
		old_dictator(p_player).devil_reverse_takeoff(frame_word, anim_record);
		return;
	case DEVIL_LEAP:
		old_dictator(p_player).devil_reverse_leap(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_FALL:
		old_dictator(p_player).devil_reverse_fall(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_LAND:
		old_dictator(p_player).devil_reverse_land(frame_word, anim_record);
		return;
	case DEVIL_RECOVER:
		devil_reverse_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_devil_reverse_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on and leaps: the opponent's x kept as the anchor, the sideways speed by the distance to him, the
   rise by the strength, with the strength's animation of group 0x5A. 'substate_word's high byte comes with the
   strength, as in the original. 'substate_word' the substate word; its high byte joins the strength (the
   original's D0). 'group_out' the animation group started, in its low word (the original's D1). */
uint32_t old_dictator::devil_reverse_start(uint16_t substate_word, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	my.anchor_x = mem_read16((int16_t)player->opponent + 6u);
	const uint16_t gap_x2 = (player->x_gap >> 4) & 0x1Eu;
	player->vel_x = old_dictator_devil_reverse_start_data[gap_x2 / 2u];
	player->accel_x = old_dictator_devil_reverse_start_accel_x[gap_x2 / 2u];
	const uint16_t strength = (uint16_t)((substate_word & ~0xFFu) | my.devil_reverse_strength);
	player->vel_y = old_dictator_devil_reverse_start_vel_y[(int16_t)strength / 2];
	player->accel_y = old_dictator_devil_reverse_start_accel_y[(int16_t)strength / 2];
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = my.devil_reverse_strength >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(220);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Animates; once the animation's frame of its own comes, steps on, into the air. 'frame_word' the advance's
   frame word (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void old_dictator::devil_reverse_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(16);
}

/* Leaps with friction (mirrored when facing left); against the wall ahead drops (jump_plain_clear_entry);
   animates until the sideways speed turns, then steps on with the speed that brings him over the anchor
   (0x20 short of it, by the facing) in 0x14 frames, with the fall's animation (3 on, group 0x5A).
   'frame_word' the wall contact, then the advance's frame word, then the group started (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void old_dictator::devil_reverse_leap(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles(18);
		apply_friction(player);
	}
	else
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		apply_friction(player);
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(42);
	}
	set_low_byte(frame_word, player->wall_contact);
	const uint8_t ahead = (player->facing + 1u) & frame_word;
	cycles((ahead != 0u) ? 42 : 44);
	if (ahead != 0u)
	{
		cycles(12);
		jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
	if ((int16_t)player->vel_x >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t distance = (uint16_t)(my.anchor_x - player->pos_x);
	uint16_t margin = 0x20u;
	cycles((player->facing == FACING_LEFT) ? 70 : 68);
	if (player->facing != FACING_LEFT)
	{
		margin = (uint16_t)(0u - margin);
		cycles(4);
	}
	distance = (int16_t)(distance - margin);
	cycles(divs_cycles(distance, 0x14u));
	distance = m68k_divs(distance, 0x14u);
	cycles(12);
	player->vel_x = distance << 8;
	player->accel_x = 0;
	frame_word = 0x5Au;
	uint32_t anim_index = (uint8_t)((my.devil_reverse_strength >> 1) + 3u);
	bool negative = false;
	cycles(96);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* Falls with friction, animating while 0x18 above the ground and falling; then steps on, facing the latched
   way, with the landing's animation (6 on, group 0x5A). 'frame_word' the advance's frame word, then the group
   started (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0).
   'anim_loader' the animation loader's address (the original's A4). */
void old_dictator::devil_reverse_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		const uint16_t above = (uint16_t)(player->pos_y - 0x18u);
		cycles((int16_t)stage_ground_y < (int16_t)above ? 42 : 40);
		if ((int16_t)stage_ground_y < (int16_t)above)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	player->substate += 2u;
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = (uint8_t)((my.devil_reverse_strength >> 1) + 6u);
	player->facing = player->facing_latch;
	anim_loader = 0;
	bool negative = false;
	cycles(78);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* Animates at the animation's frame 0, with friction; on the floor steps on, out of the air. 'ground_gap' the
   floor's gap, handed back in its low word (the original's D1). 'anim_record' the animation record the advance
   went on to (the original's A0). */
void old_dictator::devil_reverse_land(uint32_t &ground_gap, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(player, ignored, anim_record);
	}
	cycles(18);
	apply_friction(player);
	bool zero = false;
	uint32_t floor_gap = 0, ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, floor_gap, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		player->air_state = 0u;
		cycles(32);
	}
	cycles(16);
	set_low_word(ground_gap, floor_gap);
}

/* Animates to the end (the frame word's sign), then requests the landing's sound pair and returns to neutral.
   'frame_word' the advance's frame word, then the sound pair (the original's D1). 'loader_facing' the sound's pan,
   then the low byte the animation's loader leaves (the original's D2). 'frames_left' the sound request's third
   word, then the neutral handlers' frames-left word (the original's D3). */
void old_dictator::devil_reverse_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame_high = (uint8_t)(player->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high >= 0)
	{
		cycles(16);
		return;
	}
	cycles(18);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Psycho Crusher, out of the hit freeze, by its substate (the table at 0x0A0902). 'frame_word' the frame word:
   the jump offset, then what the animation calls leave (the original's D1). 'frames_left' the sound request's
   third word, then the neutral handlers' frames-left word (the original's D3). 'throw_reach' the throw's reach
   word, passed through (the original's D4). */
void old_dictator::psycho_crusher(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_dictator(p_player).hit_freeze_hold(p_player->old_dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_dictator_psycho_crusher_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case PSYCHO_START:
		anim_loader = old_dictator(p_player).psycho_crusher_start(frame_word, loader_facing, anim_record);
		return;
	case PSYCHO_SOUND:
		frame_word = old_dictator(p_player).psycho_crusher_sound(substate, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case PSYCHO_WINDUP:
		old_dictator(p_player).psycho_crusher_windup(substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_RISE:
		old_dictator(p_player).psycho_crusher_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_FLY:
		old_dictator(p_player).psycho_crusher_fly(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_LAND:
		frame_word = old_dictator(p_player).psycho_crusher_land(anim_record);
		return;
	case PSYCHO_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_dictator_psycho_crusher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on and resets the animation to the strength's group (kept for its later animations, the table at
   old_dictator_psycho_crusher_start_data). 'group_out' the animation group started, in its low word (the
   original's D1). */
uint32_t old_dictator::psycho_crusher_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	const uint16_t strength_x2 = (uint16_t)(my.psycho_crusher_strength * 2u);
	uint32_t anim_group = old_dictator_psycho_crusher_start_data[strength_x2 / 2u];
	my.psycho_crusher_anim_group = anim_group;
	cycles(72);
	const uint32_t anim_loader = set_animation_reset(strength_x2, player, anim_group, loader_facing, anim_record);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Steps on, requests the move's sound on the opponent's side and winds up at once. 'substate_word' the substate
   word; its high byte joins the side (the original's D0). 'third' the sound request's third word (0x50) (the
   original's D3). 'anim_record' the animation record the advance went on to (the original's A0). Returns the
   move's sound pair as the wind-up leaves it, its frame word (the original's D1). */
uint32_t old_dictator::psycho_crusher_sound(uint16_t substate_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint16_t side = (uint16_t)(((substate_word & ~0xFFu) | player->facing) ^ 1u);
	uint32_t work = 0x18E018Du;
	set_low_word(third, 0x50u);
	cycles(74);
	sound_req_side((uint8_t)side, player, work, loader_facing, third, anim_loader);
	psycho_crusher_windup(side, work, loader_facing, anim_record, anim_loader);
	return work;
}

/* Animates the wind-up to its end, then steps on and flies: up 0x400 slowing by 0xC0, ahead by the
   strength (its speed, distance and frames), into the air from where he stands, with animation 1 of his
   group. 'substate_word's high byte comes with the strength, as in the original. 'substate_word' the substate (or
   side) word; its high byte joins the strength (the original's D0). 'frame_word' the advance's frame word, or the
   animation group (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void old_dictator::psycho_crusher_windup(uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0x400;
	player->accel_x = 0;
	player->accel_y = 0xC0;
	const uint16_t strength_x4 = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | my.psycho_crusher_strength) << 2);
	player->vel_x = old_dictator_psycho_crusher_windup_vel_x[(int16_t)strength_x4 / 2];
	my.psycho_crusher_distance = old_dictator_psycho_crusher_windup_psycho_crusher_distance[(int16_t)strength_x4 / 2];
	my.psycho_crusher_frames = old_dictator_psycho_crusher_windup_psycho_crusher_frames[(int16_t)strength_x4 / 2];
	cycles((player->facing != FACING_LEFT) ? 174 : 172);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	my.anchor_x = player->pos_x;
	uint32_t anim_index = 1u;
	frame_word = my.psycho_crusher_anim_group;
	bool negative = false;
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* Rises with friction; once falling, steps on and flies level, with animation 2 of his group. 'anim_group' the
   animation group, his own (the original's D1). */
void old_dictator::psycho_crusher_rise(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		apply_friction(player);
	}
	else
	{
		player->substate += 2u;
		player->vel_y = 0;
		player->accel_y = 0;
		uint32_t anim_index = 2u;
		anim_group = my.psycho_crusher_anim_group;
		bool negative = false;
		cycles(74);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	}
}

/* Flies, animating with friction, for its frames until a corner or wall ahead; then steps on and falls
   (0xC0), with animation 1 of his group. 'work' the corner and wall bits, the frame word, then the group started
   (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). 'anim_loader'
   the animation loader's address (the original's A4). */
void old_dictator::psycho_crusher_fly(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t frames = my.psycho_crusher_frames;
	my.psycho_crusher_frames = frames - 1u;
	cycles((frames == 1u) ? 26 : 24);
	if (frames != 1u)
	{
		set_low_byte(work, player->cornered_flag);
		work |= player->wall_contact;
		const uint8_t ahead = (player->facing + 1u) & work;
		cycles((ahead == 0u) ? 54 : 52);
		if (ahead == 0u)
		{
			cycles(18);
			anim::advance(player, work, anim_record);
			cycles(10);
			apply_friction(player);
			return;
		}
	}
	player->substate += 2u;
	player->accel_y = 0xC0;
	uint32_t anim_index = 1u;
	uint32_t anim_group = my.psycho_crusher_anim_group;
	anim_loader = 0;
	bool negative = false;
	cycles(66);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	apply_friction(player);
	set_low_word(work, anim_group);
}

/* Falls with friction to the floor, then steps on, out of the air. 'anim_record' the animation record the advance
   went on to (the original's A0). Returns the floor's gap, then the advance's frame word (the original's D1). */
uint32_t old_dictator::psycho_crusher_land(uint32_t &anim_record)
{
	uint32_t frame_word = 0, ignored = 0;
	bool zero = false;

	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		apply_friction(player);
		return frame_word;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(42);
	anim::advance(player, frame_word, anim_record);
	return frame_word;
}

/* The Double Knee Press, out of the hit freeze, by its substate (the table at 0x0A0A60). 'frame_word' the frame
   word: the jump offset, then what the animation calls leave (the original's D1). 'frames_left' the sound
   request's third word, then the neutral handlers' frames-left word (the original's D3). 'throw_reach' the throw's
   reach word, passed through (the original's D4). */
void old_dictator::double_knee_press(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_dictator(p_player).hit_freeze_hold(p_player->old_dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_dictator_double_knee_press_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case KNEE_START:
		anim_loader = old_dictator(p_player).double_knee_press_start(frame_word, loader_facing, frames_left, anim_record);
		return;
	case KNEE_LAUNCH:
		old_dictator(p_player).double_knee_press_launch(substate, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KNEE_LAND:
		old_dictator(p_player).double_knee_press_land(frame_word, anim_record);
		return;
	case KNEE_RECOVER:
		crouch_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_double_knee_press_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on with the strength's animation of group 0x58, and launches at once. 'anim_group' the animation group
   (0x58), then the launch's frame word (the original's D1). 'third' the sound request's third word, saved around it
   (the original's D3). */
uint32_t old_dictator::double_knee_press_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_index = my.double_knee_press_strength;
	set_low_word(anim_group, 0x58u);
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	double_knee_press_launch((uint16_t)anim_index, anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* At frame 0 of the animation steps on and leaps by the strength (its speed and acceleration ahead and up),
   into the air with sound 2; else animates. 'substate_word's high byte comes with the strength, as in the
   original. 'substate_word' the substate word; its high byte joins the strength (the original's D0). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). 'third' the sound request's third word, saved
   around it (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void old_dictator::double_knee_press_launch(uint16_t substate_word, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	const uint16_t strength_x8 = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | my.double_knee_press_strength) << 3);
	player->vel_x = old_dictator_double_knee_press_launch_vel_x[(int16_t)strength_x8 / 2];
	player->accel_x = old_dictator_double_knee_press_launch_accel_x[(int16_t)strength_x8 / 2];
	player->vel_y = old_dictator_double_knee_press_launch_vel_y[(int16_t)strength_x8 / 2];
	player->accel_y = old_dictator_double_knee_press_launch_accel_y[(int16_t)strength_x8 / 2];
	cycles((player->facing != FACING_LEFT) ? 150 : 148);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	cycles(34);
	anim::advance(player, frame_slot, anim_record);
	cycles(22);
	sound_req_variant(2u, player, frame_slot, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* Rising, or falling above the floor, animates at frame 0 with friction; on the floor steps on, out of the
   air. The same C as dictator::double_knee_press_land, at its own addresses. 'frame_word' the floor's gap, then the
   advance's frame word (the original's D1). 'anim_record' the animation record the advance went on to (the
   original's A0). */
void old_dictator::double_knee_press_land(uint32_t &frame_word, uint32_t &anim_record)
{
	const auto animate_and_slow = [&] {
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(18);
			anim::advance(player, frame_word, anim_record);
		}
		cycles(10);
		apply_friction(player);
	};

	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		animate_and_slow();
		return;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		animate_and_slow();
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->anim_frames_left = 1u;
	cycles(58);
	anim::advance(player, frame_word, anim_record);
}

/* Animates to the end, then crouches in the neutral: the computer's (its attack and projectile request
   cleared) or the human's. The same C as dictator::crouch_recover, at its own addresses. 'frame_word' the frame
   word: the jump offset, then what the animation calls leave (the original's D1). 'frames_left' the neutral
   handlers' frames-left word, passed through (the original's D3). 'throw_reach' the throw's reach word, passed
   through (the original's D4). 'anim_record' the animation record the advance went on to (the original's A0). */
void old_dictator::crouch_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	cycles((p_player->human_controlled == 0u) ? 22 : 20);
	if (p_player->human_controlled == 0u)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(12);
	loader_facing = human_neutral_crouch(frame_word, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Head Stomp by its substate (the table at 0x0A0B22). 'frame_word' the frame word: the jump offset, then what
   the animation calls leave (the original's D1). 'anim_record' the animation record, or the opponent the aim
   leaves (the original's A0). */
void old_dictator::head_stomp(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, old_dictator_head_stomp_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case STOMP_START:
		old_dictator(p_player).head_stomp_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case STOMP_AIM:
		old_dictator(p_player).head_stomp_aim(frame_word, anim_record);
		return;
	case STOMP_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case STOMP_FALL:
		head_stomp_fall(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STOMP_CONTACT:
		head_stomp_contact(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	case STOMP_BOUNCE:
		old_dictator(p_player).head_stomp_bounce(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case STOMP_FOLLOW_UP:
		head_stomp_follow_up(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_head_stomp_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on with the strength's animation of group 0x56, and aims at once. 'aim_height' cleared, then the height
   aimed at in its low word (the original's D1). 'opponent_ptr' the opponent the aim hands back (the original's
   A0). */
void old_dictator::head_stomp_start(uint32_t &aim_height, uint32_t &loader_facing, uint32_t &opponent_ptr, uint32_t &anim_loader)
{
	aim_height = 0u;
	player->substate += 2u;
	uint32_t anim_index = my.head_stomp_strength;
	uint32_t anim_group = 0x56u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	head_stomp_aim(aim_height, opponent_ptr);
}

/* Steps on and aims at the opponent: his distance ahead, as high as his head (by his character: in the
   air, on the ground, with stance 0, from three tables), at most 0x90 up, with the arc cleared. 'aim_height' the
   height aimed at, handed back in its low word (the original's D1). 'p_opponent' the opponent, handed back (the
   original's A0). */
void old_dictator::head_stomp_aim(uint32_t &aim_height, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	player->vel_x = (uint32_t)(opponent->pos_x - player->pos_x) << 3;
	uint32_t heads = old_dictator_head_stomp_aim_data_4_ADDRESS;
	cycles((opponent->air_state != 0u) ? 106 : 104);
	if (opponent->air_state == 0u)
	{
		heads = old_dictator_head_stomp_aim_data_3_ADDRESS;
		const uint8_t stance = ANIM_RECORD(opponent->anim_ptr)->stance;
		cycles((stance != 0u) ? 46 : 44);
		if (stance == 0u)
		{
			heads = old_dictator_head_stomp_aim_data_2_ADDRESS;
			cycles(8);
		}
	}
	const uint16_t head = DATA16(heads + (uint16_t)(opponent->character * 2u));
	uint16_t rise = (uint16_t)(opponent->pos_y + head - player->pos_y);
	cycles((rise <= 0x90u) ? 80 : 78);
	if (rise > 0x90u)
	{
		rise = 0x90u;
		cycles(8);
	}
	player->vel_y = (uint32_t)rise << 3;
	player->accel_y = 0x400;
	my.head_stomp_contact = 0u;
	my.head_stomp_frames = 0u;
	my.head_stomp_phase = 0u;
	cycles(104);
	set_low_word(aim_height, head);
	p_opponent = opponent;
}

/* Flies the arc to the opponent until the floor returns him to neutral; stops at a corner or wall ahead,
   animates, and at the animation's frame of its own steps on. 'frame_word' the floor's gap, then the advance's frame
   word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2).
   'anim_record' the animation record the advance went on to (the original's A0). */
void old_dictator::head_stomp_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	old_dictator(player).arc_step();
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		loader_facing = 0u;
		p_player = player;
		player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t ahead = (uint8_t)(player->facing + 1u);
	cycles((ahead == player->cornered_flag) ? 38 : 36);
	if (ahead == player->cornered_flag)
	{
		player->vel_x = 0;
		cycles(16);
	}
	else
	{
		cycles((ahead != player->wall_contact) ? 22 : 20);
		if (ahead == player->wall_contact)
		{
			player->vel_x = 0;
			cycles(16);
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->substate += 2u;
	cycles(32);
}

/* Flies the arc until the floor returns him to neutral, stopping in a corner; once the stomp touched,
   steps on, notes the way the opponent faces and stops the hit freeze. p_opponent: the anim record's
   register, which holds the opponent then, as the original leaves A0. 'frame_word' the floor's gap, then the
   advance's frame word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_record' the animation record (also reached as p_opponent) (the original's A0). */
void old_dictator::head_stomp_contact(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_opponent, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	old_dictator(player).arc_step();
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		loader_facing = 0u;
		p_player = player;
		player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_opponent.address, anim_loader, p_player);
		return;
	}
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles((player->old_dictator.head_stomp_contact == 0u) ? 22 : 20);
	if (player->old_dictator.head_stomp_contact == 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	p_opponent = pointer_to((int16_t)player->opponent);
	player->old_dictator.head_stomp_facing = p_opponent->facing;
	player->anim_frames_left = 1u;
	player->hitfreeze_counter = 0u;
	cycles(90);
	anim::advance(player, frame_word, p_opponent.address);
	p_player = player;
}

/* After the stomp: animates to the end, then steps on and bounces off (state_variant cleared). Off a
   stomp that touched while the opponent stands, high (0x40 or more) and his byte 0x123 clear, it glides
   (phase STOMP_GLIDE: faster toward the side the opponent faced, animation 3 on by the strength): the way left
   or right held, else a random way off the screen's middle, else toward the screen's middle. Otherwise it
   drifts (phase STOMP_DRIFT, animation 0xC) the way held, else a random way. The same C as
   dictator::head_stomp_bounce, at its own addresses. 'work' the frame word, the random taps and way mask, then the
   group (the original's D1). 'loader_facing' the left or right held, then the loader's facing byte (the
   original's D2). 'anim_record' the animation record the advance went on to (the original's A0). */
void old_dictator::head_stomp_bounce(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	bool glide = false;
	cycles((int8_t)my.head_stomp_contact < 0 ? 54 : 56);
	if ((int8_t)my.head_stomp_contact >= 0)
	{
		cycles(((uint16_t)player->pos_y < 0x40u) ? 26 : 28);
		if ((uint16_t)player->pos_y >= 0x40u)
		{
			const uint8_t opponent_byte = mem_read8((int16_t)player->opponent + 0x123u);
			cycles((opponent_byte != 0u) ? 34 : 36);
			glide = opponent_byte == 0u;
		}
	}
	if (glide)
	{
		uint32_t side = 0;
		cycles(18);
		cpu_screen_middle_check(player, side, negative);    /* (the original has its own copy) */
		cycles(negative ? 10 : 8);
		bool by_stick = negative;
		if (!by_stick)
		{
			const uint16_t held = player->curr_input & 3u;
			loader_facing = held;
			cycles((held != 0u) ? 30 : 28);
			by_stick = held != 0u;
			if (!by_stick)
			{
				const uint8_t away = side ^ player->facing;
				cycles((away == 0u) ? 26 : 24);
				if (away != 0u)
				{
					player->facing ^= 1u;
					cycles(30);
				}
			}
		}
		if (by_stick)
		{
			const uint8_t held = (uint8_t)(player->curr_input & 3u);
			cycles((held == 0u) ? 30 : 28);
			if (held == 0u)
			{
				cycles(18);
				const uint32_t random = rng(work, zero);
				set_low_word(work, 0xAAAAu);
				player->facing = FACING_LEFT;
				const uint32_t bit = shl32(1u, (int)(random & 0xFu));
				cycles((work & bit) != 0u ? 48 : 46);
				if ((work & bit) == 0u)
				{
					player->facing = FACING_RIGHT;
					cycles(16);
				}
			}
			else
			{
				player->facing = FACING_LEFT;
				cycles((held & 2u) == 0u ? 36 : 34);
				if ((held & 2u) != 0u)
				{
					player->facing = FACING_RIGHT;
					cycles(26);
				}
			}
		}
		my.head_stomp_phase = STOMP_GLIDE;
		player->vel_x = 0x680;
		player->vel_y = 0x800;
		player->accel_x = 0x4E;
		player->accel_y = 0x80;
		cycles((my.head_stomp_facing != player->facing) ? 114 : 112);
		if (my.head_stomp_facing == player->facing)
		{
			player->vel_x = 0x900;
			player->vel_y = 0x800;
			player->accel_x = 0x50;
			player->accel_y = 0x80;
			cycles(64);
		}
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		uint32_t anim_index = (uint8_t)(my.head_stomp_strength + 3u);
		work = 0x56u;
		cycles(34);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	const uint16_t held = player->curr_input & 3u;
	cycles((held != 0u) ? 30 : 28);
	if (held != 0u)
	{
		const uint8_t curr_input = (uint8_t)player->curr_input;
		player->facing = FACING_LEFT;
		cycles((curr_input & 2u) == 0u ? 48 : 46);
		if ((curr_input & 2u) != 0u)
		{
			player->facing = FACING_RIGHT;
			cycles(16);
		}
	}
	else
	{
		cycles(18);
		const uint32_t random = rng(work, zero);
		player->facing = FACING_LEFT;
		set_low_word(work, 0x5555u);
		const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
		cycles((work & bit) == 0u ? 40 : 38);
		if ((work & bit) != 0u)
		{
			player->facing = FACING_RIGHT;
			cycles(26);
		}
	}
	my.head_stomp_phase = STOMP_DRIFT;
	player->vel_x = 0x380;
	player->vel_y = 0x500;
	player->accel_x = 5;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	uint32_t anim_index = 0xCu;
	work = 0x56u;
	cycles(22);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* After the bounce, by the phase (the table at 0x0A0E0E): the drift, or the glide. 'frame_word' the frame word: the
   jump offset, then what the animation calls leave (the original's D1). */
void old_dictator::head_stomp_follow_up(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((substate & ~0xFFu) | p_player->old_dictator.head_stomp_phase);

	set_low_word(frame_word, old_dictator_head_stomp_follow_up_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case STOMP_DRIFT:
		head_stomp_drift(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STOMP_GLIDE:
		head_stomp_glide(phase, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dictator_head_stomp_follow_up_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves 5 pixels by left or right held, with friction, stopping in a corner; falling, the floor returns
   him to neutral; animates. 'frame_word' the floor's gap, then the advance's frame word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   the advance went on to (the original's A0). */
void old_dictator::head_stomp_drift(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	old_dictator(player).stick_drift();
	cycles(18);
	apply_friction(player);
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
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
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* Moves 5 pixels left with left held, else right with right held. The original has it twice (the
   drift's, the glide's attack). */
void old_dictator::stick_drift(void)
{
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 2u) != 0u ? 32 : 30);
	if ((curr_input & 2u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x50000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(42);
	}
	else
	{
		cycles((curr_input & 1u) != 0u ? 20 : 18);
		if ((curr_input & 1u) != 0u)
		{
			const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x50000u;
			player->pos_x = (uint16_t)(pos_x_long >> 16u);
			player->pos_x_frac = (uint16_t)pos_x_long;
			cycles(32);
		}
		else
			cycles(10);
	}
}

/* The glide, outside the hit freeze, by its state_variant (the table at 0x0A0E76): to the animation's frame 0 (the
   shared code's), the attack, its end; in the hit freeze counts it down. 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). */
void old_dictator::head_stomp_glide(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t variant = (uint16_t)((phase & ~0xFFu) | p_player->state_variant);
		set_low_word(frame_word, old_dictator_head_stomp_glide_table[(int16_t)variant / 2]);
		cycles(40);
		switch (p_player->state_variant)
		{
		case GLIDE_FLY:
			anim::advance_step_variant_at_frame_zero(p_player, frame_word, anim_record);    /* (the original has its own copy) */
			return;
		case GLIDE_ATTACK:
			head_stomp_glide_attack(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		case GLIDE_RECOVER:
			head_stomp_glide_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_dictator_head_stomp_glide_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_player->hitfreeze_counter--;
	cycles(32);
}

/* Moves by left or right held and animates; a punch held steps on to the attack (animation 6, 7 or 8 of
   group 0x56, light, medium or heavy), counted. The landing (land_check) returns him to neutral. 'work' the frame
   word, the punch held, the group, then the floor's gap (the original's D1). 'anim_record' the animation record the
   advance went on to (the original's A0). */
void old_dictator::head_stomp_glide_attack(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	old_dictator(player).stick_drift();
	cycles(18);
	anim::advance(player, work, anim_record);
	const uint16_t punch = player->curr_input & PUNCHES;
	set_low_word(work, punch);
	cycles((punch == 0u) ? 30 : 28);
	if (punch != 0u)
	{
		player->state_variant += 2u;
		attacks_started++;
		uint32_t anim_index = 6u;
		cycles((punch & LIGHT_PUNCH) != 0u ? 56 : 54);
		if ((punch & LIGHT_PUNCH) == 0u)
		{
			anim_index = 7u;
			cycles((punch & MEDIUM_PUNCH) != 0u ? 24 : 22);
			if ((punch & MEDIUM_PUNCH) == 0u)
			{
				anim_index = 8u;
				cycles(4);
			}
		}
		set_low_word(work, 0x56u);
		bool negative = false;
		cycles(26);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
	}
	bool zero = false;
	cycles(18);
	work = old_dictator(player).land_check(zero);
	cycles(zero ? 10 : 8);
	if (zero)
		cycles(16);
	else
	{
		cycles(12);
		player_return_to_neutral(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* Animates the attack; the landing (land_check) returns him to neutral. 'frame_word' the advance's frame word, then
   the floor's gap (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void old_dictator::head_stomp_glide_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	bool zero = false;
	cycles(18);
	frame_word = old_dictator(p_player).land_check(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(12);
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* Applies friction, stops in a corner and checks for the floor (p_zero set: not on it). The same C as
   dictator::land_check, at its own addresses. Returns the gap to the floor the clamp leaves (the original's D1). */
uint32_t old_dictator::land_check(bool &p_zero)
{
	cycles(18);
	apply_friction(player);
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	uint32_t ground_gap = 0, ignored = 0, scratch = 0;
	cycles(10);
	floor_clamp(player, ignored, ground_gap, p_zero);
	return ground_gap;
}

/* Moves him by his speed along the Head Stomp's arc: rising, the height grows by accel_y, which drops by
   0x40 a frame until it runs out (then my.head_stomp_frames counts once, falling); falling, the height
   shrinks by accel_y, which grows by 0x40 a frame. The same C as dictator::arc_step, at its own addresses. */
void old_dictator::arc_step(void)
{
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)player->vel_y << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
	const uint8_t falling = my.head_stomp_frames;
	cycles((falling != 0u) ? 150 : 148);
	if (falling != 0u)
	{
		const uint32_t fall_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) - ((uint32_t)(uint16_t)player->accel_y << 8);
		player->pos_y = (uint16_t)(fall_long >> 16u);
		player->pos_y_frac = (uint16_t)fall_long;
		player->accel_y += 0x40u;
		cycles(100);
		return;
	}
	const uint32_t rise_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)(uint16_t)player->accel_y << 8);
	player->pos_y = (uint16_t)(rise_long >> 16u);
	player->pos_y_frac = (uint16_t)rise_long;
	const uint16_t accel_y = player->accel_y - 0x40u;
	player->accel_y = accel_y;
	cycles((int16_t)accel_y >= 0 ? 94 : 92);
	if ((int16_t)accel_y < 0)
	{
		player->accel_y = 0;
		my.head_stomp_frames++;
		cycles(32);
	}
	cycles(16);
}
