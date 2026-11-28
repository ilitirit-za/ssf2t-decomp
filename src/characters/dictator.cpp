/**
 *    Name:        characters/dictator.cpp
 *    Description: M. Bison's (the Dictator's) own code: his stage piece, his attack starts, his special
 *                 moves' commands (Psycho Crusher, Double Knee Press, Head Stomp, Devil Reverse, the Knee
 *                 Press Nightmare), the moves themselves, and the computer's moves when it plays him
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The player record's directions: curr_input's bits 1 right, 2 left, 4 down, 8 up; curr_input_facing's
 *    bits 1 back, 2 forward (by the side he faces), 4 down, 8 up (BACK, FORWARD, DOWN, UP). The buttons:
 *    0x70 the punches (0x10 light, 0x20 medium, 0x40 heavy), 0x700 the kicks (0x100, 0x200, 0x400).
 */
#include "game.h"

/* The state handler of a piece of his stage (0x077BC8): set up, spawn, free. 'work' the jump offset, then the
   contact test's and cull's scratch (the original's D1). 'effect' the contact effect the spawn allocated (the
   original's A4). */
void dictator::stage_obj6_3(ram_ptr<struct object> object, uint32_t &work, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &effect)
{
	const uint16_t state = object->state;
	set_low_word(work, dictator_stage_obj6_3_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case STAGE_PIECE_INIT:
		stage_obj6_3_init(object);
		return;
	case STAGE_PIECE_SPAWN:
		stage_piece_contact_effect(object, work, kept_pan, third, overlap, effect);
		return;
	case STAGE_PIECE_FREE:
		stage_obj6_3_free(object);
		return;
	default:
		invalid_jump(dictator_stage_obj6_3_table_ADDRESS + (int16_t)work);
	}
}

/* Moves on, with its hit box and its animation. */
void dictator::stage_obj6_3_init(ram_ptr<struct object> object)
{
	object->state += 2u;
	object->hitbox_ptr = 0x77C38u;
	cycles(58);
	anim::install_resolved(rom_pointer(dictator_stage_obj6_3_init_anim_record_ADDRESS), object);
}

/* Frees the piece's slot. */
void dictator::stage_obj6_3_free(ram_ptr<struct object> object)
{
	cycles(10);
	obj6_free(object);
}

/* The I bank's attack start (in the Dhalsim module's span: dc.l $0008C176 at 0x07B17E): on an attack button's
   edge, sets action mode ACTION_STAND and picks the standing normal by the button (action_anim_sel) through
   the punches' or the kicks' table by the action phase, then counts the attack. p_zero set: no attack.
   'picked_strength' the decoded strength, the jump offset, then the sound's first word (the original's D1).
   'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound request's
   third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and
   restores (the original's A4). */
void dictator::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, dictator_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		dictator_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		dictator_stand_kick_pick(player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(dictator_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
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
void dictator::input_edge_j(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
   kicks' 0x4E). The forward jump's heavy punch is a normal attack of its own (p_negative set). p_zero set:
   no attack. 'anim_group' the decoded strength, then the animation group (0x4C or 0x4E) (the original's D1).
   'third' the sound request's third word, saved around it (the original's D3). */
void dictator::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, anim_group, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		p_negative = false;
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
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
		if (player->action_phase == ATTACK_PUNCH)
		{
			cycles((player->action_anim_sel != 2u) ? 26 : 24);
			if (player->action_anim_sel == 2u)
			{
				player->state = PLAYER_NORMAL_ATTACK;
				cycles(36);
				p_negative = true;
				return;
			}
		}
	}
	cycles(20);
	p_negative = false;
}

/* The special moves' commands (the H bank's row 8: dc.l $0008C19A): clears the reversal's latch and
   steps each move's command, the Head Stomp's last (by my.head_stomp_motion_step, table 0x08C7A2).
   'motion_word' the jump offset, then what the command's steps leave (the original's D1). */
uint32_t dictator::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = devil_reverse_motion(motion_word);
	cycles(18);
	motion_word = psycho_crusher_motion(motion_word);
	cycles(18);
	motion_word = knee_press_nightmare_motion(motion_word);
	cycles(18);
	motion_word = double_knee_press_motion(motion_word);
	cycles(10);
	const uint8_t step = my.head_stomp_motion_step;
	set_low_word(motion_word, dictator_head_stomp_motion_table[step / 2u]);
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
		invalid_jump(dictator_head_stomp_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Knee Press Nightmare's command (charge back, forward, back, forward and a kick), stepped by
   my.knee_press_nightmare_motion_step (table 0x08C1C8) when the super gauge's gate is open (reaction_gate).
   'motion_word' the jump offset, then what the command's steps leave (the original's D1). */
uint32_t dictator::knee_press_nightmare_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 12);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.knee_press_nightmare_motion_step;
	set_low_word(motion_word, dictator_knee_press_nightmare_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUPER_START:
		charge_start(my.knee_press_nightmare_motion_step, my.knee_press_nightmare_charge_timer, dictator_charge_data);
		return motion_word;
	case SUPER_HOLD_BACK:
		charge_hold(my.knee_press_nightmare_motion_step, my.knee_press_nightmare_charge_timer, dictator_charge_data);
		return motion_word;
	case SUPER_LET_GO:
		super_let_go();
		return motion_word;
	case SUPER_FORWARD:
		super_direction(FORWARD);
		return motion_word;
	case SUPER_BACK:
		super_direction(BACK);
		return motion_word;
	case SUPER_FORWARD_KICK:
		return super_forward_kick(motion_word);
	case SUPER_KICK:
		return super_kick(motion_word);
	default:
		invalid_jump(dictator_knee_press_nightmare_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts a charge: the next step, with the charge's time (the Knee Press Nightmare's 0x0981EC, the
   Psycho Crusher's 0x0981E9, the Double Knee Press's 0x0981E8). */
void dictator::charge_start(uint8_t &step, uint8_t &timer, uint8_t charge_time)
{
	step += 2u;
	timer = charge_time;
	cycles(64);
}

/* While back is held counts the charge down and steps on at its end; letting go restarts the count. */
void dictator::charge_hold(uint8_t &step, uint8_t &timer, uint8_t charge_time)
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

/* Once back is let go, steps on with a random window (0x08C2E0). */
void dictator::super_let_go(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	my.knee_press_nightmare_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.knee_press_nightmare_motion_window = dictator_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, the direction (FORWARD or BACK) steps on with a new random window; the window's end
   drops the command. */
void dictator::super_direction(uint16_t direction)
{
	const uint8_t window = my.knee_press_nightmare_motion_window;
	my.knee_press_nightmare_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.knee_press_nightmare_motion_step = SUPER_START;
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
	my.knee_press_nightmare_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.knee_press_nightmare_motion_window = dictator_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, forward steps on to the kick's window (14 frames), and a kick pressed or let go
   already picks the strength. 'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t dictator::super_forward_kick(uint32_t button_mask)
{
	const uint8_t window = my.knee_press_nightmare_motion_window;
	my.knee_press_nightmare_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.knee_press_nightmare_motion_step = SUPER_START;
		cycles(32);
		return button_mask;
	}
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 28);
	if (forward == 0u)
	{
		cycles(16);
		return button_mask;
	}
	my.knee_press_nightmare_motion_step += 2u;
	my.knee_press_nightmare_press_window = 0xEu;
	set_low_word(button_mask, KICKS);
	cycles(58);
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
	return knee_press_nightmare_strength_pick((uint16_t)pressed);
}

/* Within the kick's window, a kick pressed or let go picks the strength; the window's end drops the
   command. 'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t dictator::super_kick(uint32_t button_mask)
{
	const uint8_t window = my.knee_press_nightmare_press_window;
	my.knee_press_nightmare_press_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.knee_press_nightmare_motion_step = SUPER_START;
		cycles(32);
		return button_mask;
	}
	set_low_word(button_mask, KICKS);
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
			cycles(16);
			return button_mask;
		}
	}
	return knee_press_nightmare_strength_pick((uint16_t)pressed);
}

/* Picks the Knee Press Nightmare's strength (0 light, 1 medium, 2 heavy) from the kick in pressed (LIGHT_KICK,
   MEDIUM_KICK, else the heavy), notes it as the reversal's unless the reversal's latch is set, and with the
   button still held commits the move; else a pending reversal sets the latch. Hands back action_hold's D1
   (the commit's scratch where it commits). */
uint32_t dictator::knee_press_nightmare_strength_pick(uint16_t pressed)
{
	uint8_t strength = 0u;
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
	my.knee_press_nightmare_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = KNEE_PRESS_NIGHTMARE;
		player->reversal_strength = my.knee_press_nightmare_strength_pending;
		cycles(36);
	}

	bool released = false;
	cycles(18);
	uint32_t result = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		my.special_id = KNEE_PRESS_NIGHTMARE;
		my.knee_press_nightmare_strength = my.knee_press_nightmare_strength_pending;
		cycles(46);
		uint32_t ignored = 0;
		knee_press_nightmare_commit(result, ignored, released);
		return result;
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
	return result;
}

/* The Knee Press Nightmare as a reversal: its strength is the reversal's, and the move starts. Hands back 1
   (committed, the original's D0). 'scratch' the difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dictator::knee_press_nightmare_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.special_id = KNEE_PRESS_NIGHTMARE;
	my.knee_press_nightmare_strength = player->reversal_strength;
	cycles(36);
	return knee_press_nightmare_commit(scratch, strength_table, p_zero);
}

/* Commits the Knee Press Nightmare: the special move's state, the command dropped, the substate and variant
   cleared, the attack flag set and counted, with the difficulty's event. Hands back 1 (committed, the
   original's D0), p_zero clear. 'scratch' the difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dictator::knee_press_nightmare_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.knee_press_nightmare_motion_step = SUPER_START;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Devil Reverse's command (charge down, up, alone or with back or forward, and a punch), stepped by
   my.devil_reverse_motion_step (table 0x08C33E). 'motion_word' the jump offset, then what the command's steps
   leave (the original's D1). */
uint32_t dictator::devil_reverse_motion(uint32_t motion_word)
{
	const uint8_t step = my.devil_reverse_motion_step;
	set_low_word(motion_word, dictator_devil_reverse_motion_table[step / 2u]);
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
		invalid_jump(dictator_devil_reverse_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With down held, starts the charge: the next step, with the charge's time (0x0981EB). */
void dictator::devil_reverse_charge_start(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.devil_reverse_motion_step += 2u;
		my.devil_reverse_motion_window = dictator_devil_reverse_charge_start_data;
		cycles(48);
	}
	cycles(16);
}

/* While down is held counts the charge down and steps on at its end; letting go drops the command. */
void dictator::devil_reverse_charge_hold(void)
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

/* Once down is let go, steps on with a random window (0x08C39E). */
void dictator::devil_reverse_let_go(void)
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
	my.devil_reverse_motion_window = dictator_move_ac_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up steps on to the punch's window (12 frames), noting back or forward with it, and a
   punch pressed or let go already picks the strength; the window's end drops the command. 'button_mask' the
   button mask tested (low word), handed back (the original's D1). */
uint32_t dictator::devil_reverse_up(uint32_t button_mask)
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
	my.devil_reverse_direction_pending = player->curr_input_facing & (BACK | FORWARD);
	set_low_word(button_mask, PUNCHES);
	cycles(90);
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
   command. 'button_mask' the button mask tested (low word), handed back (the original's D1). */
uint32_t dictator::devil_reverse_punch(uint32_t button_mask)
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
   MEDIUM_PUNCH, else the heavy); with less of the punch's window left than the strength needs (0x08C474)
   nothing happens. Else notes it as the reversal's unless the reversal's latch is set, and with the button
   still held commits the move; else a pending reversal sets the latch. */
uint32_t dictator::devil_reverse_strength_pick(uint8_t pressed)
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
	const uint8_t window_needed = (uint8_t)dictator_devil_reverse_strength_pick_data[strength_word / 2u];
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
		uint32_t ignored = 0;
		devil_reverse_commit(strength_word, ignored, released);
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

/* The Devil Reverse as a reversal: its strength is the reversal's, and the move starts. Hands back 1
   (committed, the original's D0). 'scratch' the difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dictator::devil_reverse_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.special_id = DEVIL_REVERSE;
	my.devil_reverse_strength = player->reversal_strength;
	cycles(36);
	return devil_reverse_commit(scratch, strength_table, p_zero);
}

/* Commits the Devil Reverse: the special move's state, its direction taken from the command, the command
   dropped, the substate and variant cleared, the attack flag set and counted, with the difficulty's event
   and 8 for the super meter. Hands back 1 (committed, the original's D0), p_zero clear. 'scratch' the
   difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch
   pointer (the original's A0). */
uint32_t dictator::devil_reverse_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.devil_reverse_direction = my.devil_reverse_direction_pending;
	my.devil_reverse_motion_step = CHARGE_START;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(134);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(8u);
	cycles(24);
	p_zero = false;
	return 1u;
}

/* The Psycho Crusher's command bytes (its buttons the punches). */
dictator::charge_command dictator::psycho_crusher_charge(void)
{
	return { PSYCHO_CRUSHER, LIGHT_PUNCH, my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, my.psycho_crusher_motion_window,
		my.psycho_crusher_press_timer, my.psycho_crusher_strength_limit, my.psycho_crusher_strength_pending, my.psycho_crusher_strength };
}

/* The Double Knee Press's command bytes (its buttons the kicks). */
dictator::charge_command dictator::double_knee_press_charge(void)
{
	return { DOUBLE_KNEE_PRESS, LIGHT_KICK, my.double_knee_press_motion_step, my.double_knee_press_charge_timer, my.double_knee_press_motion_window,
		my.double_knee_press_press_timer, my.double_knee_press_strength_limit, my.double_knee_press_strength_pending, my.double_knee_press_strength };
}

/* The Head Stomp's command bytes (its buttons the kicks). */
dictator::charge_command dictator::head_stomp_charge(void)
{
	return { HEAD_STOMP, LIGHT_KICK, my.head_stomp_motion_step, my.head_stomp_charge_timer, my.head_stomp_motion_window,
		my.head_stomp_press_timer, my.head_stomp_strength_limit, my.head_stomp_strength_pending, my.head_stomp_strength };
}

/* The Psycho Crusher's command (charge back, forward and a punch), stepped by my.psycho_crusher_motion_step
   (table 0x08C4C6). 'motion_word' the jump offset, then what the command's steps leave (the original's D1). */
uint32_t dictator::psycho_crusher_motion(uint32_t motion_word)
{
	const uint8_t step = my.psycho_crusher_motion_step;
	set_low_word(motion_word, dictator_psycho_crusher_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, dictator_psycho_crusher_charge_time);
		return motion_word;
	case CHARGE_HOLD:
		charge_hold(my.psycho_crusher_motion_step, my.psycho_crusher_charge_timer, dictator_psycho_crusher_charge_time);
		return motion_word;
	case CHARGE_LET_GO:
		charge_let_go(psycho_crusher_charge(), dictator_psycho_crusher_motion_window_seed_random_data);
		return motion_word;
	case CHARGE_RELEASE_DIRECTION:
		return charge_forward(psycho_crusher_charge(), motion_word);
	case CHARGE_BUTTON:
		return charge_button(psycho_crusher_charge(), motion_word);
	default:
		invalid_jump(dictator_psycho_crusher_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Once back is let go, steps on with a random window (the Psycho Crusher's 0x08C516, the Double Knee
   Press's 0x08C684). The original has it twice, and Blanka's Rolling Attack a third time. */
void dictator::charge_let_go(const charge_command &command, const uint8_t *windows)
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
uint32_t dictator::charge_forward(const charge_command &command, uint32_t button_mask)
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
uint32_t dictator::charge_button(const charge_command &command, uint32_t button_mask)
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
   pending reversal sets the latch, and the presses' time counts down. The original has it three times. */
uint32_t dictator::charge_strength_pick(const charge_command &command, uint16_t pressed)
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
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = command.move;
		player->reversal_strength = command.strength_pending;
		cycles(36);
	}

	bool released = false;
	cycles(18);
	limit_word = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		command.strength = command.strength_pending;
		cycles(30);
		uint32_t ignored = 0, ignored_2 = 0;
		charge_commit(command, ignored, limit_word, ignored_2, released);
		return limit_word;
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
	charge_press_window(command);
	return limit_word;
}

/* Counts the presses' time down; at its end the reach drops by a strength (the limit by 2) and the time
   starts again (2 frames), until no strength is left and the command drops. The original has it three
   times (and Blanka's Rolling Attack a fourth). */
void dictator::charge_press_window(const charge_command &command)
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

/* A charge move as a reversal: its strength is the reversal's, and the move commits (charge_commit). The
   original has it three times. 'scratch' the difficulty event's scratch, low word handed back (the original's D1). */
void dictator::charge_reversal(const charge_command &command, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	command.strength_pending = player->reversal_strength;
	command.strength = player->reversal_strength;
	cycles(40);
	charge_commit(command, committed, scratch, strength_table, p_zero);
}

/* Starts a charge move: the special move's state, the substate and variant cleared, the command dropped,
   the move's id, the attack flag set and counted, with the difficulty's event and its share of the super
   meter (6; the Head Stomp's 8, which also clears its hit and sets the attack flag after the event).
   p_zero clear. 'committed' 1: the special move was committed (the original's D0). 'scratch' the difficulty
   event's scratch, low word handed back (the original's D1). 'strength_table' the difficulty event's strength table
   pointer (the original's A0). */
void dictator::charge_commit(const charge_command &command, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t scratch_full = scratch;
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
		difficulty_event(ignored, scratch_full, strength_table);
		player->attack_flag = 1u;
		cycles(38);
		super_meter_add(8u);
	}
	else
	{
		my.special_id = command.move;
		player->attack_flag = 1u;
		attacks_started++;
		cycles(130);
		difficulty_event(ignored, scratch_full, strength_table);
		cycles(22);
		super_meter_add(6u);
	}
	committed = 1u;
	cycles(20);
	set_low_word(scratch, scratch_full);
	p_zero = false;
}

/* The Double Knee Press's command (charge back, forward and a kick), stepped by
   my.double_knee_press_motion_step (0x08C634). 'motion_word' the jump offset, then what the command's steps leave
   (the original's D1). */
uint32_t dictator::double_knee_press_motion(uint32_t motion_word)
{
	const uint8_t step = my.double_knee_press_motion_step;
	set_low_word(motion_word, dictator_double_knee_press_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.double_knee_press_motion_step, my.double_knee_press_charge_timer, dictator_double_knee_press_motion_double_knee_press_charge_timer);
		return motion_word;
	case CHARGE_HOLD:
		charge_hold(my.double_knee_press_motion_step, my.double_knee_press_charge_timer, dictator_double_knee_press_motion_double_knee_press_charge_timer);
		return motion_word;
	case CHARGE_LET_GO:
		charge_let_go(double_knee_press_charge(), dictator_double_knee_press_motion_windows);
		return motion_word;
	case CHARGE_RELEASE_DIRECTION:
		return charge_forward(double_knee_press_charge(), motion_word);
	case CHARGE_BUTTON:
		return charge_button(double_knee_press_charge(), motion_word);
	default:
		invalid_jump(dictator_double_knee_press_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the Head Stomp's charge: the next step, with the charge's time (0x0981EA). */
void dictator::head_stomp_charge_start(void)
{
	my.head_stomp_motion_step += 2u;
	my.head_stomp_charge_timer = dictator_charge_d_data;
	cycles(68);
}

/* While down is held counts the charge down and steps on at its end; letting go restarts the count. */
void dictator::head_stomp_charge_hold(void)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.head_stomp_charge_timer = dictator_charge_d_data;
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

/* Once down is let go, steps on with a random window (0x08C7F4). The random number's second word is
   handed back in D1. 'rng_taps' the random number's second word (the original's D1). */
uint32_t dictator::head_stomp_let_go(uint32_t rng_taps)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down != 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.head_stomp_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(rng_taps, zero);
		my.head_stomp_motion_window = dictator_charge_d_release_head_stomp_motion_window[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return rng_taps;
}

/* Within the window, up steps on to the kick's presses (8 frames each, three presses' worth), and a kick
   pressed or let go already picks the strength; the window's end drops the command. 'button_mask' the button mask
   tested (low word), handed back (the original's D1). */
uint32_t dictator::head_stomp_up(uint32_t button_mask)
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

/* The reversal's start (the E bank's row 8: dc.l $0008C902): with a reversal pending and the action held,
   starts the move noted as the reversal's (by its id, 0x08C932); the Knee Press Nightmare checks the
   action its own way. D0 1 and p_zero clear when a move started; else D0 0 and p_zero set. 'committed' 1 once a move
   commits, else 0 (the original's D0). 'scratch' the hold test's, jump offset's and difficulty event's scratch (the
   original's D1). */
void dictator::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		cycles((player->reversal_id != KNEE_PRESS_NIGHTMARE) ? 26 : 24);
		if (player->reversal_id != KNEE_PRESS_NIGHTMARE)
		{
			cycles(18);
			scratch = action_hold_plain(p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				const uint8_t move = player->reversal_id;
				scratch = dictator_reversal_entry_e_table[move / 2u];
				cycles(44);
				switch (move)
				{
				case PSYCHO_CRUSHER:
					charge_reversal(psycho_crusher_charge(), committed, scratch, strength_table, p_zero);
					return;
				case DOUBLE_KNEE_PRESS:
					charge_reversal(double_knee_press_charge(), committed, scratch, strength_table, p_zero);
					return;
				case HEAD_STOMP:
					charge_reversal(head_stomp_charge(), committed, scratch, strength_table, p_zero);
					return;
				case DEVIL_REVERSE:
					committed = devil_reverse_reversal(scratch, strength_table, p_zero);
					return;
				case KNEE_PRESS_NIGHTMARE:
					committed = knee_press_nightmare_reversal(scratch, strength_table, p_zero);
					return;
				default:
					invalid_jump(dictator_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
				}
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
				committed = knee_press_nightmare_reversal(scratch, strength_table, p_zero);
				return;
			}
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* A light normal that may chain into itself: by its button (bit button_bit), its far step (1) from range on, in
   animation group anim_group; its step by the opponent's distance now, and sound 0. The original has it
   twice (the light punch's, the light kick's). 'sound_id' the sound request's first word, saved around it (the
   original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound
   request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and
   restores (the original's A4). */
void dictator::chain_normal_start(uint8_t button_bit, uint8_t range, uint16_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   medium punch's, the heavy punch's). */
void dictator::punch_or_throw_start(uint8_t curr_input, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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
void dictator::far_or_near_kick_start(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The standing light punch (dictator_stand_punch_pick's entry 0, 0x08C96A): chains by button
   bit 4, far from 0x2A, in group 0x44. 'sound_id' the sound request's first word, saved around it (the original's D1).
   'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound request's third
   word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and restores (the
   original's A4). */
void dictator::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	chain_normal_start(4u, 0x2Au, 0x44u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium punch (entry 2): steps 3 and 2 by 0x1D, or the medium throw. */
void dictator::stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw_start(curr_input, 3u, 0x1Du, 1u, MEDIUM_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing heavy punch (entry 4): steps 5 and 4 by 0x35, or the heavy throw. */
void dictator::stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw_start(curr_input, 5u, 0x35u, 2u, HEAVY_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing light kick (dictator_stand_kick_pick's entry 0, 0x08CA4E): chains by button
   bit 8, far from 0x18, in group 0x46. 'sound_id' the sound request's first word, saved around it (the original's D1).
   'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the sound request's third
   word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request saves and restores (the
   original's A4). */
void dictator::stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	chain_normal_start(8u, 0x18u, 0x46u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium kick (entry 2): steps 3 and 2 by 0x10. 'sound_id' the sound request's first word, saved around
   it (the original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the
   sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request
   saves and restores (the original's A4). */
void dictator::stand_medium_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	far_or_near_kick_start(3u, 0x10u, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* The standing heavy kick (entry 4): steps 5 and 4 by 0x35. 'sound_id' the sound request's first word, saved around
   it (the original's D1). 'sound_pan' the sound request's pan word, saved around it (the original's D2). 'third' the
   sound request's third word, saved around it (the original's D3). 'kept_pointer' the pointer the sound request
   saves and restores (the original's A4). */
void dictator::stand_heavy_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	far_or_near_kick_start(5u, 0x35u, 2u, sound_id, sound_pan, third, kept_pointer);
}

/* His normals' state (as guile::normal_state): during the hit freeze counts it down; otherwise runs the
   normal by its action mode (0x08CBB6): jumping, standing or crouching. 'char_x4' the word whose high byte the
   action mode index keeps (the original's D0). 'frame_word' the frame word: the jump offset, then what the
   animation calls leave (the original's D1). 'frames_left' the neutral handlers' frames-left word, passed through
   (the original's D3). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void dictator::normal_state(uint32_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint32_t mode = (char_x4 & ~0xFFu) | p_player->action_mode;
	set_low_word(frame_word, dictator_normal_state_table[(int16_t)mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)mode)
	{
	case ACTION_JUMP:
		normal_jump((uint16_t)mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_STAND:
		normal_stand(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jumping normal of its own (the forward jump's heavy punch), by its substate (0x08CBC8). 'mode' the
   action mode word; its high byte joins the substate (the original's D0). 'frame_word' the frame word: the jump offset, then what the animation calls leave (the
   original's D1). */
void dictator::normal_jump(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, dictator_normal_jump_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case JUMP_NORMAL:
		jump_normal(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case JUMP_NORMAL_FOLLOW_UP:
		jump_normal_follow_up(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_normal_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Falls with friction until the floor, which returns him to neutral; from a frame of its own on, a medium
   punch pressed follows up (animation 6 of group 0x4C). 'frame_word' the floor's gap, then the animation group or
   the advance's frame word (the original's D1). */
void dictator::jump_normal(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		const uint8_t pressed = (uint8_t)(~player->prev_input & player->curr_input);
		cycles((pressed & MEDIUM_PUNCH) == 0u ? 48 : 46);
		if ((pressed & MEDIUM_PUNCH) != 0u)
		{
			player->substate += 2u;
			uint32_t anim_index = 6u;
			set_low_word(frame_word, 0x4Cu);
			cycles(38);
			bool negative = false;
			set_animation(player, anim_index, frame_word, loader_facing, ignored_2, anim_loader, negative);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, ignored_2);
}

/* The follow-up falls with friction until the floor, which returns him to neutral. 'frame_word' the floor's gap,
   then the advance's frame word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). */
void dictator::jump_normal_follow_up(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(p_player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored_2);
		return;
	}
	cycles(12);
	loader_facing = 0u;
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
}

/* The standing normal by its action step (0x08CC22): the six normals, or the two throws. 'frame_word'
   the frame word: the jump offset, then what the animation calls leave (the original's D1). */
void dictator::normal_stand(uint32_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	set_low_word(frame_word, dictator_normal_stand_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * 0:
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
		normal_by_substate(step_x2, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);
		return;
	case 2 * MEDIUM_THROW:
	case 2 * HEAVY_THROW:
		throw_step((uint16_t)step_x2, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A normal by its substate (0x08CC3E): its start, then its animation. 'frame_word' the frame word: the jump offset,
   then what the animation calls leave (the original's D1). 'overlap_flag' the overlap flag word, passed through (the
   original's D4). */
void dictator::normal_by_substate(uint32_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t substate = (step_x2 & ~0xFFu) | p_player->substate;

	set_low_word(frame_word, dictator_normal_start_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case NORMAL_START:
		anim_loader = dictator(p_player).normal_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_normal_start_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps the substate on and sets the normal's animation by its action step, in the group of its mode and
   button: standing 0x44 (punches) and 0x46 (kicks), crouching 0x48 and 0x4A. 'group_out' the animation group
   started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dictator::normal_start(uint32_t &group_out, uint32_t &loader_facing)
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
   kick, the punches dropped from curr_input first) the neutral pose's handler (neutral_handlers) runs. 'work' the frame word,
   button bit, distance, sound and group in turn (the original's D1). 'overlap_flag' the overlap flag word, passed
   through (the original's D4). */
void dictator::normal_animate(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->dictator.chain_allowed == 0u) ? 22 : 20);
	if (player->dictator.chain_allowed == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		return;
	}
	const uint32_t pressed = (uint16_t)~player->prev_input & player->curr_input;
	set_low_byte(work, player->dictator.attack_button_bit);
	const uint32_t button = shl32(1u, (int)(work & 0x1Fu));
	cycles((pressed & button) == 0u ? 56 : 54);
	if ((pressed & button) == 0u)
	{
		cycles(10);
		anim::advance(player, work, ignored);
		return;
	}
	cycles(20);
	const bool zero = player_methods(player).player_stand_checks();
	cycles(zero ? 10 : 8);
	if (zero)
	{
		attacks_started++;
		player->hit_id_last = 0u;
		uint8_t action_step = player->dictator.near_action_step;
		set_low_word(work, player->x_gap);
		const uint16_t far_range = (((uint32_t)player->dictator.far_range_high << 8u) | player->dictator.far_range_low);
		cycles((uint16_t)work < far_range ? 90 : 88);
		if (far_range <= (uint16_t)work)
		{
			action_step = player->dictator.far_action_step;
			cycles(12);
		}
		player->action_step = action_step;
		cycles(50);
		sound_req_variant(player->action_anim_sel >> 1, player, work, loader_facing, frames_left, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(work, player->dictator.normal_anim_group);
		cycles(34);
		bool negative = false;
		set_animation(player, anim_index, work, loader_facing, ignored, anim_loader, negative);
		return;
	}
	cycles((player->dictator.attack_button_bit != 8u) ? 26 : 24);
	if (player->dictator.attack_button_bit == 8u)
	{
		player->curr_input &= 0x70Fu;
		cycles(30);
	}
	cycles(12);
	const uint8_t pose = player->neutral_pose;
	set_low_word(work, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case 0:
		human_neutral_stand(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	case 10:
		player_crouch_enter(work, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(work, loader_facing, ignored, anim_loader);
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(work, loader_facing, ignored, anim_loader);
		return;
	case 4:
		state_decide_chain(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(work, loader_facing, frames_left, overlap_flag, ignored, anim_loader);
		return;
	case 8:
		player_methods(player).set_state_jump_directional(work, loader_facing, ignored, anim_loader);
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)work);
	}
}

/* The standing throw by its substate (0x08CD04): its start, the hit, the turn, its end. 'step_x2' the action step
   doubled; its high byte joins the substate (the original's D0). 'frame_word' the frame word: the jump offset, then
   what the animation calls leave (the original's D1). */
void dictator::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, dictator_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		anim_loader = dictator(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		dictator(p_player).throw_hit(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader);
		return;
	case THROW_TURN:
		frame_word = dictator(p_player).throw_turn(frame_word);
		return;
	case THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(dictator_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps the substate on and sets the throw's animation (its action step in group 0x44). 'group_out' the animation
   group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves
   (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dictator::throw_start(uint32_t &group_out, uint32_t &loader_facing)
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
void dictator::throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer)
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

/* Animates; at frame 2 steps on and turns around. 'frame_slot' the advance's frame word, handed back (the original's
   D1). */
uint32_t dictator::throw_turn(uint32_t frame_slot)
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

/* The crouching normal by its action step, through the punches' table (0x08CD90) or the kicks'
   (0x08CD96): the normal (normal_by_substate), or dictator_slide's. 'frame_word' the frame word: the jump offset,
   then what the animation calls leave (the original's D1). 'frames_left' the neutral handlers' frames-left word,
   passed through (the original's D3). */
void dictator::normal_crouch(uint32_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);
	uint32_t table = dictator_normal_crouch_data_2_ADDRESS;
	cycles((p_player->action_phase == ATTACK_PUNCH) ? 46 : 44);
	if (p_player->action_phase != ATTACK_PUNCH)
	{
		table = dictator_normal_crouch_data_3_ADDRESS;
		cycles(8);
	}
	set_low_word(frame_word, DATA16(table + (int16_t)step_x2));
	cycles(28);
	const uint32_t jump_target = table + (int16_t)frame_word;
	switch (jump_target)
	{
	case dictator_normal_start_ADDRESS:
		normal_by_substate(step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	case dictator_slide_ADDRESS:
		dictator_slide((uint16_t)step_x2, frame_word, loader_facing, frames_left, overlap_flag, anim_loader, p_player);
		return;
	default:
		invalid_jump(jump_target);
	}
}

/* The special move's state (player_arm_special's row 8 of char_dispatch_f_reversal_state): runs the move by
   my.special_id (0x08CE44). 'frame_word' the frame word: the jump offset, then what the animation calls leave (the
   original's D1). */
void dictator::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->dictator.special_id);

	set_low_word(frame_word, dictator_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case KNEE_PRESS_NIGHTMARE:
		knee_press_nightmare(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DEVIL_REVERSE:
		devil_reverse(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case PSYCHO_CRUSHER:
		psycho_crusher(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DOUBLE_KNEE_PRESS:
		double_knee_press(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HEAD_STOMP:
		head_stomp(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* In the hit freeze, counts it down and, unless it ended, copies what is left (to hit) and holds the move
   there (true). The original has it in five moves. */
bool dictator::hit_freeze_hold(uint8_t &hit)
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
   the frame (true). The original has it in three moves. */
bool dictator::hit_freeze_count(uint8_t &hit)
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

/* The Knee Press Nightmare, out of the hit freeze, by its substate (0x08CE6E). 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void dictator::knee_press_nightmare(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_hold(p_player->dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_knee_press_nightmare_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NIGHTMARE_START:
		dictator(p_player).nightmare_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case NIGHTMARE_LOCKED:
		dictator(p_player).nightmare_release_lock();
		return;
	case NIGHTMARE_TAKEOFF:
		dictator(p_player).nightmare_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case NIGHTMARE_SECOND_KNEE:
		dictator(p_player).nightmare_second_knee(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case NIGHTMARE_LAND:
		dictator(p_player).nightmare_land(frame_word, anim_record);
		return;
	case NIGHTMARE_RECOVER:
		crouch_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_knee_press_nightmare_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on, freezes himself 5 frames and the opponent 8, locks the action and starts the super's effect,
   with animation 3 of group 0x58. The original has it twice (the computer's at 0x0B0AB4). 'anim_group' the super
   effect's scratch, then the animation group (0x58) (the original's D1). */
void dictator::nightmare_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_self = 5u;
	player->hitfreeze_target = 8u;
	player->action_lock = 1u;
	cycles(84);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = 3u;
	set_low_word(anim_group, 0x58u);
	cycles(26);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Once the hold gate opens, steps on, unlocks the action and turns the sprite trails on. The original has
   it twice (the computer's at 0x0B0ADC), and E. Honda's Oni Muso a third time. */
void dictator::nightmare_release_lock(void)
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

/* At frame 0 of the animation steps on and leaps forward (the first knee: 0x800 ahead, 0x200 up), into
   the air with sound 2; else animates. The original has it twice (the computer's at 0x0B0AF2). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'third' the sound request's third word, saved around
   it (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::nightmare_takeoff(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_x = 0x800;
	player->vel_y = 0x200;
	player->accel_x = -0x10;
	player->accel_y = 0x30;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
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

/* Rising, or falling above the floor, animates at frame 0 with friction; on the floor steps on and leaps
   again (the second knee: 0xA00 ahead, 0x200 up) with sound 2. The original has it twice (the computer's
   at 0x0B0B38). 'frame_word' the floor's gap, then the advance's frame word (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'third' the sound request's third word, saved around
   it (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::nightmare_second_knee(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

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

	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		animate_and_slow();
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		animate_and_slow();
		return;
	}
	player->substate += 2u;
	player->vel_x = 0xA00;
	player->vel_y = 0x200;
	player->accel_x = -0x10;
	player->accel_y = 0x30;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(22);
	sound_req_variant(2u, player, frame_word, loader_facing, third, anim_loader);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}

/* Rising, or falling above the floor, animates at frame 0 with friction; on the floor steps on, out of the
   air and still. The original has it twice (the computer's at 0x0B0B8C). 'frame_word' the floor's gap, then the
   advance's frame word, low word handed back (the original's D1). */
void dictator::nightmare_land(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t frame_full = frame_word;
	bool zero = false;
	uint32_t ignored = 0;

	const auto animate_and_slow = [&] {
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(18);
			anim::advance(player, frame_full, anim_record);
		}
		cycles(10);
		apply_friction(player);
		set_low_word(frame_word, frame_full);
	};

	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		animate_and_slow();
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_full, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		animate_and_slow();
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	player->anim_frames_left = 1u;
	cycles(122);
	anim::advance(player, frame_full, anim_record);
	set_low_word(frame_word, frame_full);
}

/* Animates to the end, then crouches in neutral (the computer's with its attack and projectile request
   cleared). The original has it twice (the Knee Press Nightmare's, the Double Knee Press's). 'frame_word' the frame
   word: the jump offset, then what the animation calls leave (the original's D1). 'frames_left' the neutral
   handlers' frames-left word, passed through (the original's D3). 'throw_reach' the throw's reach word, passed
   through (the original's D4). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::crouch_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The Devil Reverse, out of the hit freeze, by its substate (0x08CFAE). 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves (the original's D2). 'frames_left' the neutral handlers' frames-left word, passed through (the
   original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::devil_reverse(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_count(p_player->dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_devil_reverse_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case DEVIL_START:
		anim_loader = dictator(p_player).devil_reverse_start(substate, frame_word, loader_facing, anim_record);
		return;
	case DEVIL_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case DEVIL_FLY:
		devil_reverse_fly(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DEVIL_HOVER:
		devil_reverse_hover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DEVIL_ATTACK:
		dictator(p_player).devil_reverse_attack(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_DROP:
		dictator(p_player).devil_reverse_drop(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case DEVIL_RECOVER:
		devil_reverse_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_devil_reverse_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on and leaps at the opponent: ahead of him by the direction held (0x08D05A), as high as his head
   (by his character: in the air 0x08D0A0, on the ground 0x08D080, with stance 0
   0x08D060), at most 0x90 up; with
   the Head Stomp's arc cleared and the strength's animation of group 0x5A. 'substate_word's high byte comes with the
   direction, as in the original. 'substate_word' the substate word; its high byte joins the direction (the
   original's D0). 'group_out' the animation group started, in its low word (the original's D1). */
uint32_t dictator::devil_reverse_start(uint16_t substate_word, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	uint16_t ahead = TABLE16(dictator_devil_reverse_start_data, (uint32_t)(int16_t)(((substate_word & ~0xFFu) | my.devil_reverse_direction) * 2u));
	cycles((player->facing != FACING_LEFT) ? 88 : 86);
	if (player->facing == FACING_LEFT)
	{
		ahead = (uint16_t)(0u - ahead);
		cycles(4);
	}
	player->vel_x = (uint32_t)(opponent->pos_x + ahead - player->pos_x) << 3;
	player->accel_x = 0;
	uint32_t heads = dictator_devil_reverse_start_data_4_ADDRESS;
	cycles((opponent->air_state != 0u) ? 98 : 96);
	if (opponent->air_state == 0u)
	{
		heads = dictator_devil_reverse_start_data_3_ADDRESS;
		const uint8_t stance = ANIM_RECORD(opponent->anim_ptr)->stance;
		cycles((stance != 0u) ? 46 : 44);
		if (stance == 0u)
		{
			heads = dictator_devil_reverse_start_data_2_ADDRESS;
			cycles(8);
		}
	}
	uint16_t rise = (uint16_t)(opponent->pos_y + DATA16(heads + (uint16_t)(opponent->character * 2u)) - player->pos_y);
	cycles((rise <= 0x90u) ? 80 : 78);
	if (rise > 0x90u)
	{
		rise = 0x90u;
		cycles(8);
	}
	player->vel_y = (uint32_t)rise << 3;
	my.devil_reverse_landed = 0u;
	player->accel_y = 0x400;
	my.head_stomp_contact = 0u;
	my.head_stomp_frames = 0u;
	my.head_stomp_phase = 0u;
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = my.devil_reverse_strength >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(142);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Flies the arc, animating, until the floor returns him to neutral; stops in a corner, and from the arc's
   top on steps on to hover (0x1D frames). 'frame_word' the advance's frame word, then the floor's gap (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::devil_reverse_fly(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	dictator(player).arc_step(player->dictator.head_stomp_frames);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	dictator(player).corner_stop();
	cycles((player->dictator.head_stomp_frames == 0u) ? 22 : 20);
	if (player->dictator.head_stomp_frames != 0u)
	{
		player->substate += 2u;
		player->dictator.devil_reverse_timer = 0x1Du;
		cycles(32);
	}
	cycles(16);
}

/* Falls the arc, animating, until the floor returns him to neutral; stops in a corner. While the hover
   lasts, a punch pressed steps on to the attack: animation 3, 4 or 5 of group 0x5A by the punch held
   (light, medium, heavy), diving forward (0x800 ahead, 0x580 up) the way he faced. 'work' the frame word, the
   floor's gap, the punch mask and input, then the group (the original's D1). 'anim_record' the animation record the
   advance went on to (the original's A0). */
void dictator::devil_reverse_hover(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	dictator(player).arc_step(player->dictator.head_stomp_frames);
	cycles(18);
	anim::advance(player, work, anim_record);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, work, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_return_to_neutral(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	dictator(player).corner_stop();
	cycles((player->dictator.devil_reverse_timer == 0u) ? 22 : 20);
	if (player->dictator.devil_reverse_timer != 0u)
	{
		player->dictator.devil_reverse_timer--;
		set_low_word(work, PUNCHES);
		cycles(42);
		player_methods(player).input_edge((uint16_t)work, ignored, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			const uint16_t buttons = player->curr_input;
			set_low_word(work, buttons);
			uint32_t anim_index = 3u;
			bool held = (buttons & LIGHT_PUNCH) != 0u;
			set_low_word(work, buttons >> 5);
			cycles(held ? 58 : 56);
			if (!held)
			{
				anim_index = 4u;
				held = (buttons & MEDIUM_PUNCH) != 0u;
				cycles(held ? 22 : 20);
				if (!held)
				{
					anim_index = 5u;
					cycles(4);
				}
			}
			player->vel_x = 0x800;
			player->vel_y = 0x580;
			player->accel_x = 0xE0;
			player->accel_y = 0x40;
			player->facing = player->facing_latch;
			cycles((player->facing != FACING_LEFT) ? 106 : 104);
			if (player->facing == FACING_LEFT)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			set_low_word(work, 0x5Au);
			cycles(18);
			set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(16);
}

/* Animates the attack; at frame 0 steps on to the drop (state_variant cleared) and drops at once. */
void dictator::devil_reverse_attack(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->state_variant = 0u;
		cycles(32);
		devil_reverse_drop(frame_slot, loader_facing, anim_record, anim_loader);
	}
	else
		cycles(16);
}

/* Drops (devil_reverse_drop_motion) while 0x18 above the ground, animating; at the animation's frame of its own,
   once, turns around and moves 0x18 the new way. Near the ground steps on to the landing, facing the way
   he faced, with the strength's landing animation (6 on, group 0x5A). 'work' the advance's frame word, the turn's
   step, then the group started (the original's D1). 'anim_record' the animation record the advance went on to (the
   original's A0). */
void dictator::devil_reverse_drop(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	devil_reverse_drop_motion();
	const uint16_t above = (uint16_t)(player->pos_y - 0x18u);
	cycles((int16_t)stage_ground_y < (int16_t)above ? 42 : 40);
	if ((int16_t)stage_ground_y < (int16_t)above)
	{
		cycles(18);
		anim::advance(player, work, anim_record);
		cycles((my.devil_reverse_landed != 0u) ? 22 : 20);
		if (my.devil_reverse_landed == 0u)
		{
			cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
			if ((uint8_t)player->anim_frame != 0u)
			{
				my.devil_reverse_landed = 1u;
				work = 0x18u;
				const uint8_t facing = player->facing ^ 1u;
				player->facing = facing;
				cycles((facing != FACING_LEFT) ? 54 : 52);
				if (facing == FACING_LEFT)
				{
					work = (uint16_t)(0u - work);
					cycles(4);
				}
				player->pos_x += work;
				cycles(16);
			}
		}
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	uint32_t anim_index = (uint8_t)((my.devil_reverse_strength >> 1) + 6u);
	uint32_t anim_group = 0x5Au;
	player->facing = player->facing_latch;
	bool negative = false;
	cycles(94);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(work, anim_group);
}

/* The drop's motion, with friction: with state_variant negative, moves 5 pixels by left or right held;
   at 0 waits for the fall and then slows (state_variant 2, 8 frames, the acceleration an eighth of the
   speed); in between counts the 8 frames down and stops (state_variant 2 - 4, negative). */
void dictator::devil_reverse_drop_motion(void)
{
	cycles(18);
	apply_friction(player);
	const uint8_t state_variant = player->state_variant;
	cycles((int8_t)state_variant < 0 ? 22 : 20);
	if ((int8_t)state_variant < 0)
	{
		const uint8_t curr_input = (uint8_t)player->curr_input;
		cycles((curr_input & 1u) == 0u ? 32 : 30);
		if ((curr_input & 1u) != 0u)
		{
			const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x50000u;
			player->pos_x = (uint16_t)(pos_x_long >> 16u);
			player->pos_x_frac = (uint16_t)pos_x_long;
			cycles(32);
		}
		cycles((curr_input & 2u) == 0u ? 20 : 18);
		if ((curr_input & 2u) != 0u)
		{
			const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x50000u;
			player->pos_x = (uint16_t)(pos_x_long >> 16u);
			player->pos_x_frac = (uint16_t)pos_x_long;
			cycles(32);
		}
		cycles(16);
		return;
	}
	cycles((state_variant != 0u) ? 10 : 8);
	if (state_variant != 0u)
	{
		const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((frames - 1u) & 0xFFu) << 8u);
		cycles((frames != 1u) ? 26 : 24);
		if (frames != 1u)
		{
			cycles(16);
			return;
		}
		player->state_variant -= 4u;
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(64);
		return;
	}
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(16);
		return;
	}
	player->state_variant += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
	player->accel_x = (int16_t)player->vel_x >> 3;
	cycles(68);
	cycles(16);
}

/* Animates to the end (the frame word's sign), then returns to neutral. 'frame_word' the advance's frame word (the
   original's D1). */
void dictator::devil_reverse_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high >= 0)
	{
		cycles(16);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* Stops the motion (vel_x 0) when cornered on the side he faces. */
void dictator::corner_stop(void)
{
	const uint8_t corner = (uint8_t)(player->facing + 1u);
	cycles((corner != player->cornered_flag) ? 38 : 36);
	if (corner == player->cornered_flag)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles(16);
}

/* The Psycho Crusher, out of the hit freeze, by its substate (0x08D2A2). 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). 'third' the sound request's third word, saved
   around it (the original's D3). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void dictator::psycho_crusher(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_hold(p_player->dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_psycho_crusher_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case PSYCHO_START:
		anim_loader = dictator(p_player).psycho_crusher_start(frame_word, loader_facing, anim_record);
		return;
	case PSYCHO_SOUND:
		frame_word = dictator(p_player).psycho_crusher_sound(substate, loader_facing, third, anim_record, anim_loader);
		return;
	case PSYCHO_WINDUP:
		dictator(p_player).psycho_crusher_windup(substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_RISE:
		dictator(p_player).psycho_crusher_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_FLY:
		dictator(p_player).psycho_crusher_fly(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case PSYCHO_LAND:
		frame_word = dictator(p_player).psycho_crusher_land(anim_record);
		return;
	case PSYCHO_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(dictator_psycho_crusher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on, overrides his reach (0x68) and resets the animation to the strength's group (0x08D2D4). 'group_out' the
   animation group started, in its low word (the original's D1). */
uint32_t dictator::psycho_crusher_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	player->reach_override_on = 1u;
	player->reach_override = (player->reach_override & 0xFFu) | 0x6800u;
	const uint16_t strength_x2 = (uint16_t)(my.psycho_crusher_strength * 2u);
	uint32_t anim_group = dictator_psycho_crusher_start_data[strength_x2 / 2u];
	my.psycho_crusher_anim_group = anim_group;
	cycles(104);
	const uint32_t anim_loader = set_animation_reset(strength_x2, player, anim_group, loader_facing, anim_record);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Steps on, requests the move's sound on the opponent's side and winds up at once. 'substate_word' the substate
   word; its high byte joins the side (the original's D0). 'third' the sound request's third word (0x50) (the
   original's D3). 'anim_record' the animation record the advance went on to (the original's A0). Returns the
   move's sound pair as the wind-up leaves it, its frame word (the original's D1). */
uint32_t dictator::psycho_crusher_sound(uint16_t substate_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
   strength (speed 0x08D34A, distance 0x08D34C, frames 0x08D356), into the air from where he stands, with
   animation 1 of his group. 'substate_word's high byte comes with the strength, as in the original. 'substate_word' the substate
   (or side) word; its high byte joins the strength (the original's D0). 'frame_word' the advance's frame word, or
   the animation group (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void dictator::psycho_crusher_windup(uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
	player->vel_x = dictator_psycho_crusher_windup_vel_x[(int16_t)strength_x4 / 2];
	my.psycho_crusher_distance = dictator_psycho_crusher_windup_psycho_crusher_distance[(int16_t)strength_x4 / 2];
	my.psycho_crusher_frames = dictator_psycho_crusher_windup_psycho_crusher_frames[(int16_t)strength_x4 / 2];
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
void dictator::psycho_crusher_rise(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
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
void dictator::psycho_crusher_fly(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
uint32_t dictator::psycho_crusher_land(uint32_t &anim_record)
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

/* The Double Knee Press, out of the hit freeze, by its substate (0x08D40C). 'frame_word' the frame word: the jump
   offset, then what the animation calls leave (the original's D1). 'third' the sound request's third word, saved
   around it (the original's D3). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void dictator::double_knee_press(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_hold(p_player->dictator.hit_landed))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_double_knee_press_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case KNEE_START:
		anim_loader = dictator(p_player).double_knee_press_start(frame_word, loader_facing, third, anim_record);
		return;
	case KNEE_LAUNCH:
		dictator(p_player).double_knee_press_launch(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case KNEE_LAND:
		dictator(p_player).double_knee_press_land(frame_word, anim_record);
		return;
	case KNEE_RECOVER:
		crouch_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_double_knee_press_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on with the strength's animation of group 0x58, and launches at once. 'anim_group' the animation group
   (0x58), then the launch's frame word (the original's D1). 'third' the sound request's third word, saved around it
   (the original's D3). */
uint32_t dictator::double_knee_press_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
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

/* At frame 0 of the animation steps on and leaps by the strength (0x08D470 on: speed and acceleration ahead
   and up), into the air with sound 2; else animates. 'substate_word's high byte comes with the strength, as in the
   original. 'substate_word' the substate word; its high byte joins the strength (the original's D0). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). 'third' the sound request's third word, saved
   around it (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::double_knee_press_launch(uint16_t substate_word, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	player->vel_x = dictator_double_knee_press_launch_vel_x[(int16_t)strength_x8 / 2];
	player->accel_x = dictator_double_knee_press_launch_accel_x[(int16_t)strength_x8 / 2];
	player->vel_y = dictator_double_knee_press_launch_vel_y[(int16_t)strength_x8 / 2];
	player->accel_y = dictator_double_knee_press_launch_accel_y[(int16_t)strength_x8 / 2];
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

/* The Head Stomp by its substate (0x08D4CE). 'frame_word' the frame word: the jump offset, then what the animation
   calls leave (the original's D1). 'anim_record' the animation record, or the opponent the aim leaves (the
   original's A0). */
void dictator::head_stomp(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, dictator_head_stomp_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case STOMP_START:
		dictator(p_player).head_stomp_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case STOMP_AIM:
		dictator(p_player).head_stomp_aim(frame_word, anim_record);
		return;
	case STOMP_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case STOMP_FALL:
		head_stomp_fall(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STOMP_CONTACT:
		head_stomp_contact(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	case STOMP_BOUNCE:
		dictator(p_player).head_stomp_bounce(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case STOMP_FOLLOW_UP:
		head_stomp_follow_up(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_head_stomp_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Out of the hit freeze, steps on with the strength's animation of group 0x56, and aims at once. 'aim_height' the
   height aimed at, low word handed back (the original's D1). 'opponent_ptr' the opponent the aim hands back (the
   original's A0). */
void dictator::head_stomp_start(uint32_t &aim_height, uint32_t &loader_facing, uint32_t &opponent_ptr, uint32_t &anim_loader)
{
	if (hit_freeze_hold(my.hit_landed))
		return;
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
   air 0x08D5AC, on the ground 0x08D58C, with stance 0 0x08D56C), at most 0x90 up, with the arc cleared.
   'aim_height' the height aimed at, handed back in its low word (the original's D1). 'p_opponent' the opponent,
   handed back (the original's A0). */
void dictator::head_stomp_aim(uint32_t &aim_height, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	player->vel_x = (uint32_t)(opponent->pos_x - player->pos_x) << 3;
	uint32_t heads = dictator_head_stomp_aim_data_4_ADDRESS;
	cycles((opponent->air_state != 0u) ? 106 : 104);
	if (opponent->air_state == 0u)
	{
		heads = dictator_head_stomp_aim_data_3_ADDRESS;
		const uint8_t stance = ANIM_RECORD(opponent->anim_ptr)->stance;
		cycles((stance != 0u) ? 46 : 44);
		if (stance == 0u)
		{
			heads = dictator_head_stomp_aim_data_2_ADDRESS;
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
void dictator::head_stomp_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	dictator(player).arc_step(player->dictator.head_stomp_frames);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		loader_facing = 0u;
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
void dictator::head_stomp_contact(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_opponent, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	dictator(player).arc_step(player->dictator.head_stomp_frames);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		loader_facing = 0u;
		player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_opponent.address, anim_loader, p_player);
		return;
	}
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles((player->dictator.head_stomp_contact == 0u) ? 22 : 20);
	if (player->dictator.head_stomp_contact == 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	p_opponent = pointer_to((int16_t)player->opponent);
	player->dictator.head_stomp_facing = p_opponent->facing;
	player->anim_frames_left = 1u;
	player->hitfreeze_counter = 0u;
	cycles(90);
	anim::advance(player, frame_word, p_opponent.address);
}

/* After the stomp: animates to the end, then steps on and bounces off (state_variant cleared). Off a
   stomp that touched while the opponent stands, high (0x40 or more) and his byte 0x123 clear, it glides
   (phase 2: faster toward the side the opponent faced, animation 3 on by the strength): the way left or
   right held, else a random way off the screen's middle, else toward the screen's middle. Otherwise it
   drifts (phase 0, animation 0xC) the way held, else a random way. 'work' the frame word, the random taps and way
   mask, then the group (the original's D1). 'loader_facing' the left or right held, then the loader's facing byte
   (the original's D2). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::head_stomp_bounce(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
		my.head_stomp_phase = 2u;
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
	my.head_stomp_phase = 0u;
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

/* After the bounce, by the phase (0x08D7CE): the drift, or the glide. 'frame_word' the frame word: the jump offset,
   then what the animation calls leave (the original's D1). */
void dictator::head_stomp_follow_up(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((substate & ~0xFFu) | p_player->dictator.head_stomp_phase);

	set_low_word(frame_word, dictator_head_stomp_follow_up_table[(int16_t)phase / 2]);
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
		invalid_jump(dictator_head_stomp_follow_up_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves 5 pixels by left or right held, with friction, stopping in a corner; falling, the floor returns
   him to neutral; animates. 'frame_word' the floor's gap, then the advance's frame word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   the advance went on to (the original's A0). */
void dictator::head_stomp_drift(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	dictator(player).stick_drift();
	cycles(18);
	apply_friction(player);
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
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
	anim::advance(player, frame_word, anim_record);
}

/* Moves 5 pixels left with left held, else right with right held. The original has it twice (the
   drift's, the glide's attack). */
void dictator::stick_drift(void)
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

/* The glide, outside the hit freeze, by its state_variant (0x08D836): to the animation's frame 0, the
   landing (its attack), its end; in the hit freeze counts it down. 'frame_word' the frame word: the jump offset,
   then what the animation calls leave (the original's D1). */
void dictator::head_stomp_glide(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t variant = (uint16_t)((phase & ~0xFFu) | p_player->state_variant);
		set_low_word(frame_word, dictator_head_stomp_glide_table[(int16_t)variant / 2]);
		cycles(40);
		switch ((int16_t)variant)
		{
		case GLIDE_FLY:
			anim::advance_step_variant_at_frame_zero(p_player, frame_word, anim_record);
			return;
		case GLIDE_ATTACK:
			head_stomp_glide_attack(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		case GLIDE_RECOVER:
			head_stomp_glide_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(dictator_head_stomp_glide_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_player->hitfreeze_counter--;
	cycles(32);
}

/* Moves by left or right held and animates; a punch held steps on to the attack (animation 6, 7 or 8 of
   group 0x56, light, medium or heavy), counted. The landing (land_check) returns him to neutral. 'work' the frame
   word, the punch held, the group, then the floor's gap (the original's D1). 'anim_record' the animation record the
   advance went on to (the original's A0). */
void dictator::head_stomp_glide_attack(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	dictator(player).stick_drift();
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
	work = dictator(player).land_check(zero);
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
void dictator::head_stomp_glide_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	bool zero = false;
	cycles(18);
	frame_word = dictator(p_player).land_check(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(12);
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* Applies friction, stops in a corner and checks for the floor (p_zero set: not on it). 'ground_gap' the gap to the
   floor the clamp leaves (the original's D1). */
uint32_t dictator::land_check(bool &p_zero)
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

/* Moves him by his speed along the arc: rising, the height grows by accel_y, which drops by 0x40 a frame
   until it runs out (then falling counts once); falling, the height shrinks by accel_y, which grows by
   0x40 a frame. The original has it twice: the moves' (falling in my.head_stomp_frames) and the
   computer's (in my.double_knee_press_press_timer). */
void dictator::arc_step(uint8_t &falling)
{
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)player->vel_y << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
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
		falling++;
		cycles(32);
	}
	cycles(16);
}

/* The computer's moves (0x0B06DA): outside a special move (cpu_move_mode clear) the normal by its action
   mode, out of the hit freeze; in one, the move by its action phase (0x0B0A7E). 'frame_word' the frame word: the
   jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		if (dictator(p_player).hit_freeze_count(p_player->dictator.double_knee_press_motion_window))
			return;
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, dictator_cpu_table[(int16_t)mode / 2]);
		cycles(40);
		switch ((int16_t)mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(mode, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(mode, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(dictator_cpu_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, dictator_cpu_dispatch_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case CPU_KNEE_PRESS_NIGHTMARE:
		cpu_knee_press_nightmare(move, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_DEVIL_REVERSE:
		cpu_devil_reverse(move, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_PSYCHO_CRUSHER:
		cpu_psycho_crusher(move, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_HEAD_STOMP:
		cpu_head_stomp(move, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_DOUBLE_KNEE_PRESS:
		dictator_cpu_double_knee_press(move, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal by its action phase (0x0B06EA): the punches or the kicks. 'frame_word' the frame
   word: the jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);

	set_low_word(frame_word, dictator_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its button (action_anim_sel, 0x0B06FA): light, medium, heavy. 'frame_word' the
   frame word: the jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);

	set_low_word(frame_word, dictator_cpu_punch_table[(int16_t)button / 2]);
	cycles(40);
	switch ((int16_t)button)
	{
	case LIGHT:
		cpu_far_or_near_normal(cpu_light_punch(), button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_punch_or_throw(false, button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_punch_or_throw(true, button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normals with a far and a near step: their tables, steps, reaches, groups and
   sounds. */
dictator::cpu_normal_kind dictator::cpu_light_punch(void)
{
	return { dictator_cpu_far_or_near_normal_table, dictator_cpu_far_or_near_normal_table_ADDRESS, 1u, 0x2Au, 0x44u, 0u };
}

dictator::cpu_normal_kind dictator::cpu_light_kick(void)
{
	return { dictator_cpu_phase_g_kick_light_table, dictator_cpu_phase_g_kick_light_table_ADDRESS, 1u, 0x18u, 0x46u, 0u };
}

dictator::cpu_normal_kind dictator::cpu_medium_kick(void)
{
	return { dictator_normal_by_substate_table, dictator_normal_by_substate_table_ADDRESS, 3u, 0x10u, 0x46u, 1u };
}

dictator::cpu_normal_kind dictator::cpu_heavy_kick(void)
{
	return { dictator_cpu_phase_g_kick_heavy_table, dictator_cpu_phase_g_kick_heavy_table_ADDRESS, 5u, 0x35u, 0x46u, 2u };
}

/* A standing normal with a far and a near step by its substate (its table: the light punch's 0x0B070C,
   the kicks' 0x0B08BE, 0x0B08F8, 0x0B0932): its start, then its animation. The original has it four
   times. 'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_far_or_near_normal(const cpu_normal_kind &kind, uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, kind.table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_NORMAL_START:
		dictator(p_player).cpu_far_or_near_start(kind, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(kind.table_address + (int16_t)frame_word);
	}
}

/* Steps on with the far step from the reach on, the near one closer, with its animation and sound. The
   original has it four times. 'group_word' the animation group, then the sound's first word (the original's D1).
   'third' the sound request's third word, saved around it (the original's D3). */
void dictator::cpu_far_or_near_start(const cpu_normal_kind &kind, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_step = kind.far_step;
	cycles((player->x_gap >= kind.reach) ? 58 : 56);
	if (player->x_gap < kind.reach)
	{
		player->action_step = kind.far_step - 1u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, kind.anim_group);
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(kind.sound_variant, player, group_word, loader_facing, third, anim_loader);
}

/* The computer's standing normal's animation: at its end (the frame word's sign) the neutral pick; from a
   frame of its own on, unless the projectile gate holds it, the next normal when the stand checks pass
   (by the action mode, 0x0B06DA; the substate cleared), else the neutral pose's handler. Else animates. 'frame_word'
   the frame word: the jump offset, then what the animation calls leave (the original's D1). 'anim_record' the
   animation record the advance went on to (the original's A0). */
void dictator::cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		dictator_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	bool zero = false;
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
	uint32_t ignored = 0;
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
	set_low_word(frame_word, dictator_cpu_table[mode / 2u]);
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
		invalid_jump(dictator_cpu_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy punch by its substate (the medium's table 0x0B0776, the
   heavy's 0x0B0830): its start (the punch, or the throw), its animation, the throw's hit, turn and end. 'frame_word'
   the frame word: the jump offset, then what the animation calls leave (the original's D1). 'push_scratch' the
   neutral handlers' push scratch word, passed through (the original's D3). 'overlap_flag' the overlap flag word, or
   the throw's damage (the original's D4). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::cpu_punch_or_throw(bool heavy, uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, (heavy ? dictator_cpu_phase_g_punch_heavy_table : dictator_cpu_punch_or_throw_table)[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_NORMAL_START:
		if (heavy)
			anim_loader = dictator(p_player).cpu_heavy_punch_start(frame_word, loader_facing, push_scratch, overlap_flag, anim_record);
		else
			dictator(p_player).cpu_medium_punch_start(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_HIT:
		dictator(p_player).cpu_throw_hit(frame_word, loader_facing, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_TURN:
		dictator(p_player).cpu_throw_turn(frame_word, anim_record);
		return;
	case CPU_THROW_RECOVER:
		player_stand_request_check_b(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump((heavy ? dictator_cpu_phase_g_punch_heavy_table_ADDRESS : dictator_cpu_punch_or_throw_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* Steps on; unless the computer tries a throw and catches it, the punch (steps 3 and 2 by 0x1D, group
   0x44, sound 1); caught, the throw (substate CPU_THROW_HIT, step 6), facing away from the way he faced
   when it was saved. 'anim_group' the throw's sound word, then the animation group (0x44) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   the advance went on to (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::cpu_medium_punch_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	bool punch = player->throw_try == 0u;
	cycles(punch ? 38 : 36);
	if (!punch)
	{
		bool zero = false;
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		punch = zero;
	}
	if (punch)
	{
		player->action_step = 3u;
		cycles((player->x_gap >= 0x1Du) ? 42 : 40);
		if (player->x_gap < 0x1Du)
		{
			player->action_step = 2u;
			cycles(16);
		}
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x44u);
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
	}
	else
	{
		player->substate = CPU_THROW_HIT;
		player->facing = player->facing_saved;
		player->facing ^= 1u;
		player->action_step = 6u;
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x44u);
		bool negative = false;
		cycles(102);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	}
}

/* At the animation's frame of its own steps on and hits the opponent (hit 0xD, from the side he faces);
   else animates. 'work' the frame word, then the attacker's side (the original's D1). 'hit_class' the hit's class
   (0xD) (the original's D2). 'anim_record' the animation record, then the hit's threshold table (the original's A0). */
void dictator::cpu_throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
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
	hit_class = 0xDu;
	hit_apply(0u, work, hit_class, damage, anim_record, effect_object);
}

/* Animates; at frame 2 steps on and turns around. 'frame_word' the frame word of the record the advance left (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_throw_turn(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->facing ^= 1u;
		player->facing_latch = player->facing;
		cycles(56);
	}
	cycles(16);
}

/* Steps on; unless the computer tries a throw and catches it, the punch (steps 5 and 4 by 0x35, group
   0x44, sound 2); caught, the throw (substate CPU_THROW_HIT, step 7) with its sound, facing away from the
   way he faced when it was saved. 'work' the throw's and the punch's sound words, or the animation group (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the
   animation record the advance went on to (the original's A0). 'anim_loader' the animation loader's address (the
   original's A4). */
uint32_t dictator::cpu_heavy_punch_start(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	bool punch = player->throw_try == 0u;
	cycles(punch ? 38 : 36);
	if (!punch)
	{
		bool zero = false;
		uint32_t throw_move = 0u, ignored = 0;
		cycles(22);
		throw_attempt_grounded(throw_move, work, loader_facing, third, throw_reach, anim_record, ignored, zero);
		cycles(zero ? 10 : 8);
		punch = zero;
	}
	if (punch)
	{
		player->action_step = 5u;
		cycles((player->x_gap >= 0x35u) ? 42 : 40);
		if (player->x_gap < 0x35u)
		{
			player->action_step = 4u;
			cycles(16);
		}
		uint32_t anim_index = player->action_step;
		set_low_word(work, 0x44u);
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(2u, player, work, loader_facing, third, anim_loader);
	}
	else
	{
		player->substate = CPU_THROW_HIT;
		player->facing = player->facing_saved;
		player->facing ^= 1u;
		player->action_step = 7u;
		uint32_t anim_index = player->action_step;
		uint32_t anim_group = 0x44u;
		bool negative = false;
		cycles(110);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		work = 0x16D0097u;
		cycles(22);
		sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	}
	return anim_loader;
}

/* The computer's standing kick by its button (action_anim_sel, 0x0B08AC): light, medium, heavy. 'frame_word' the
   frame word: the jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);

	set_low_word(frame_word, dictator_cpu_kick_table[(int16_t)button / 2]);
	cycles(40);
	switch ((int16_t)button)
	{
	case LIGHT:
		cpu_far_or_near_normal(cpu_light_kick(), button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_far_or_near_normal(cpu_medium_kick(), button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_far_or_near_normal(cpu_heavy_kick(), button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching normal by its substate (0x0B096C): its start, its animation, the slide (the
   heavy kick's) and its stop, its end. 'frame_word' the frame word: the jump offset, then what the animation calls
   leave (the original's D1). */
void dictator::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, dictator_cpu_crouch_normal_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CROUCH_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CROUCH_START:
		anim_loader = dictator(p_player).cpu_crouch_start(frame_word, loader_facing, push_scratch, anim_record);
		return;
	case CROUCH_SLIDE:
		dictator(p_player).cpu_crouch_slide(substate, frame_word, anim_record);
		return;
	case CROUCH_SLIDE_STOP:
		dictator(p_player).cpu_slide_stop(frame_word, loader_facing, anim_record);
		return;
	case CROUCH_RECOVER:
		cpu_crouch_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on with the crouching normal's step by its button, its animation (group 0x48, the kicks' 0x4A)
   and sound; the heavy kick slides (substate CROUCH_SLIDE) with its own sound on the opponent's side. 'anim_group'
   the animation group (0x48 or 0x4A), then the sound's first word (the original's D1). 'third' the sound request's
   third word, saved around it (the original's D3). */
uint32_t dictator::cpu_crouch_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->action_step = player->action_anim_sel >> 1;
	set_low_word(anim_group, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 78 : 76);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Au);
		cycles((player->action_anim_sel != HEAVY) ? 34 : 32);
		if (player->action_anim_sel == HEAVY)
		{
			player->substate = CROUCH_SLIDE;
			uint32_t anim_index = player->action_step;
			bool negative = false;
			cycles(46);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			const uint8_t side = player->facing ^ 1u;
			set_low_word(third, 0xB0u);
			cycles(50);
			anim_group = 0x1A30195u;
			sound_req_side(side, player, anim_group, loader_facing, third, anim_loader);
			return anim_loader;
		}
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	const uint8_t action_step = player->action_step;
	cycles(22);
	sound_req_variant(action_step, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* At the animation's frame of its own steps on and slides by the button (speed 0x0B09FC, slowing
   0x0B09FE) the way he faces; animates. 'substate_word' the substate word; its high byte joins the button, as in
   the original (the original's D0). 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_crouch_slide(uint16_t substate_word, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		const uint16_t button_x2 = (uint16_t)(((substate_word & ~0xFFu) | player->action_anim_sel) * 2u);
		player->vel_x = dictator_cpu_substate_g_animate_vel_x[(int16_t)button_x2 / 2];
		player->accel_x = dictator_cpu_substate_g_animate_accel_x[(int16_t)button_x2 / 2];
		cycles((player->facing != FACING_LEFT) ? 98 : 96);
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

/* Slows the slide; once stopped, steps on to the animation's next record (0x18 on). 'positive_mask' the friction
   stop's positive mask (the original's D1). 'kept_sign' the friction stop's kept sign (the original's D2).
   'anim_record' the animation record, the next once stopped (the original's A0). */
void dictator::cpu_slide_stop(uint32_t &positive_mask, uint32_t &kept_sign, uint32_t &anim_record)
{
	bool zero = false;
	positive_mask = 0;
	kept_sign = 0;
	cycles(18);
	apply_friction_x_stop(positive_mask, kept_sign, zero);
	cycles((player->vel_x != 0u) ? 22 : 24);
	if (player->vel_x == 0u)
	{
		player->substate += 2u;
		anim_record = player->anim_ptr + 0x18u;
		player->anim_ptr = anim_record;
		player->anim_frames_left = ANIM_RECORD(anim_record)->duration;
		player->anim_frame = ANIM_RECORD(anim_record)->frame;
		cycles(96);
	}
	cycles(16);
}

/* The computer's Knee Press Nightmare, out of the hit freeze, by its substate (0x0B0AA8): the player's
   own steps (the original has them twice), but its end. 'frame_word' the frame word: the jump offset, then what the
   animation calls leave (the original's D1). 'push_scratch' the neutral handlers' push scratch word, passed through
   (the original's D3). */
void dictator::cpu_knee_press_nightmare(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_hold(p_player->dictator.double_knee_press_motion_window))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_cpu_knee_press_nightmare_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NIGHTMARE_START:
		dictator(p_player).nightmare_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NIGHTMARE_LOCKED:
		dictator(p_player).nightmare_release_lock();
		return;
	case NIGHTMARE_TAKEOFF:
		dictator(p_player).nightmare_takeoff(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NIGHTMARE_SECOND_KNEE:
		dictator(p_player).nightmare_second_knee(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NIGHTMARE_LAND:
		dictator(p_player).nightmare_land(frame_word, anim_record);
		return;
	case NIGHTMARE_RECOVER:
		cpu_nightmare_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_knee_press_nightmare_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Animates to the end, then crouches in the computer's neutral, its attack and projectile request
   cleared. 'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record
   the advance went on to (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void dictator::cpu_nightmare_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The computer's Devil Reverse, out of the hit freeze, by its substate (0x0B0BE8). 'frame_word' the frame word: the
   jump offset, then what the animation calls leave (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves (the original's D2). 'push_scratch' the neutral handlers' push scratch word, passed through (the
   original's D3). 'anim_record' the animation record the advance went on to (the original's A0). 'anim_loader' the
   animation loader's address (the original's A4). */
void dictator::cpu_devil_reverse(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_count(p_player->dictator.double_knee_press_motion_window))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_cpu_devil_reverse_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case DEVIL_START:
		anim_loader = dictator(p_player).cpu_devil_reverse_start(substate, frame_word, loader_facing, anim_record);
		return;
	case DEVIL_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case DEVIL_FLY:
		cpu_devil_reverse_fly(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case DEVIL_HOVER:
		cpu_devil_reverse_hover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case DEVIL_ATTACK:
		dictator(p_player).cpu_devil_reverse_attack(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_DROP:
		dictator(p_player).cpu_devil_reverse_drop(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case DEVIL_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case DEVIL_RECOVER:
		cpu_devil_reverse_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_devil_reverse_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on and leaps at the opponent: ahead of him by the move's variant (0x0B0C9A), as high as his head
   (by his character: in the air 0x0B0CE0, on the ground 0x0B0CC0, with stance 0 0x0B0CA0), at most 0x90 up; its
   bytes cleared, with the button's animation of group 0x5A and 8 for the super meter. 'substate_word' the substate
   word; its high byte joins the variant, as in the original (the original's D0). 'group_out' the animation group
   started, in its low word (the original's D1). */
uint32_t dictator::cpu_devil_reverse_start(uint16_t substate_word, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	uint16_t ahead = TABLE16(dictator_cpu_devil_reverse_start_data, (uint32_t)(int16_t)(((substate_word & ~0xFFu) | player->cpu_move_variant) * 2u));
	cycles((player->facing != FACING_LEFT) ? 88 : 86);
	if (player->facing == FACING_LEFT)
	{
		ahead = (uint16_t)(0u - ahead);
		cycles(4);
	}
	player->vel_x = (uint32_t)(opponent->pos_x + ahead - player->pos_x) << 3;
	player->accel_x = 0;
	uint32_t heads = dictator_cpu_devil_reverse_start_data_4_ADDRESS;
	cycles((opponent->air_state != 0u) ? 98 : 96);
	if (opponent->air_state == 0u)
	{
		heads = dictator_cpu_devil_reverse_start_data_3_ADDRESS;
		const uint8_t stance = ANIM_RECORD(opponent->anim_ptr)->stance;
		cycles((stance != 0u) ? 46 : 44);
		if (stance == 0u)
		{
			heads = dictator_cpu_devil_reverse_start_data_2_ADDRESS;
			cycles(8);
		}
	}
	uint16_t rise = (uint16_t)(opponent->pos_y + DATA16(heads + (uint16_t)(opponent->character * 2u)) - player->pos_y);
	cycles((rise <= 0x90u) ? 80 : 78);
	if (rise > 0x90u)
	{
		rise = 0x90u;
		cycles(8);
	}
	player->vel_y = (uint32_t)rise << 3;
	my.double_knee_press_strength_pending = 0u;
	player->accel_y = 0x400;
	my.head_stomp_contact = 0u;
	my.double_knee_press_press_timer = 0u;
	my.double_knee_press_strength_limit = 0u;
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(150);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	super_meter_add(8u);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* Flies the arc, animating, until the floor sends him to the computer's neutral jump (its attack and
   projectile request cleared); stops in a corner, and from the arc's top on steps on to hover for a
   random time (0x0B0D42). 'frame_word' the advance's frame word, the floor's gap, then the random taps (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_devil_reverse_fly(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	dictator(player).arc_step(player->dictator.double_knee_press_press_timer);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	uint32_t ignored = 0, scratch = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).cpu_corner_stop();
	cycles((player->dictator.double_knee_press_press_timer == 0u) ? 22 : 20);
	if (player->dictator.double_knee_press_press_timer != 0u)
	{
		player->substate += 2u;
		cycles(34);
		const uint32_t random = rng(frame_word, zero);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((dictator_cpu_phase_8_sub_4_data[random & 0xFu] & 0xFFu) << 8u);
		cycles(30);
	}
	cycles(16);
}

/* Falls the arc, animating, until the floor sends him to the computer's neutral jump; stops in a corner.
   At the hover's end steps on to the attack: animation 3 on by the button, of group 0x5A, diving forward
   (0x800 ahead, 0x580 up) the way he faced. 'frame_word' the advance's frame word, the floor's gap, then the group
   (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_devil_reverse_hover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	dictator(player).arc_step(player->dictator.double_knee_press_press_timer);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	uint32_t ignored = 0, scratch = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).cpu_corner_stop();
	const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((frames - 1u) & 0xFFu) << 8u);
	cycles((frames != 1u) ? 26 : 24);
	if (frames == 1u)
	{
		player->substate += 2u;
		player->vel_x = 0x800;
		player->vel_y = 0x580;
		player->accel_x = 0xE0;
		player->accel_y = 0x40;
		player->facing = player->facing_latch;
		cycles((player->facing != FACING_LEFT) ? 122 : 120);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
		set_low_word(frame_word, 0x5Au);
		bool negative = false;
		cycles(42);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(16);
}

/* Animates the attack; at frame 0 steps on to the drop (state_variant cleared) and drops at once. 'step_x' the
   drop's step toward the opponent, or the loader's facing byte (the original's D2). */
void dictator::cpu_devil_reverse_attack(uint32_t &frame_slot, uint32_t &step_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->state_variant = 0u;
		cycles(32);
		cpu_devil_reverse_drop(frame_slot, step_x, anim_record, anim_loader);
	}
	else
		cycles(16);
}

/* Drops (cpu_devil_reverse_drop_motion) while 0x18 above the ground, animating; at the animation's frame
   of its own, once, turns around and moves 0x18 the new way. Near the ground steps on to the landing,
   facing the way he faced, with the button's landing animation (6 on, group 0x5A). 'work' the advance's
   frame word, the turn's step, then the group started (the original's D1). 'step_x' the drop's step toward
   the opponent, or the loader's facing byte (the original's D2). 'anim_record' the opponent the drop's step
   leaves, then the animation record (the original's A0). */
void dictator::cpu_devil_reverse_drop(uint32_t &work, uint32_t &step_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	cpu_devil_reverse_drop_motion(step_x, anim_record);
	const uint16_t above = (uint16_t)(player->pos_y - 0x18u);
	cycles((int16_t)stage_ground_y < (int16_t)above ? 42 : 40);
	if ((int16_t)stage_ground_y < (int16_t)above)
	{
		cycles(18);
		anim::advance(player, work, anim_record);
		cycles((my.double_knee_press_strength_pending != 0u) ? 22 : 20);
		if (my.double_knee_press_strength_pending == 0u)
		{
			cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
			if ((uint8_t)player->anim_frame != 0u)
			{
				my.double_knee_press_strength_pending = 1u;
				work = 0x18u;
				const uint8_t facing = player->facing ^ 1u;
				player->facing = facing;
				cycles((facing != FACING_LEFT) ? 54 : 52);
				if (facing == FACING_LEFT)
				{
					work = (uint16_t)(0u - work);
					cycles(4);
				}
				player->pos_x += work;
				cycles(16);
			}
		}
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 6u);
	uint32_t anim_group = 0x5Au;
	player->facing = player->facing_latch;
	bool negative = false;
	cycles(94);
	set_animation(player, anim_index, anim_group, step_x, anim_record, anim_loader, negative);
	set_low_word(work, anim_group);
}

/* The computer's devil_reverse_drop_motion, with friction: with state_variant negative, moves 5 pixels
   toward the opponent while 0x40 or more away; at 0 waits for the fall and then slows (state_variant 2, 8
   frames, the acceleration an eighth of the speed); in between counts the 8 frames down and stops
   (state_variant 2 - 4, negative). 'step_x' the step toward the opponent, 16.16 (the original's D2).
   'p_opponent' the opponent, while moving (the original's A0). */
void dictator::cpu_devil_reverse_drop_motion(uint32_t &step_x, ram_ref<struct player> p_opponent)
{
	cycles(18);
	apply_friction(player);
	const uint8_t state_variant = player->state_variant;
	cycles((int8_t)state_variant < 0 ? 22 : 20);
	if ((int8_t)state_variant < 0)
	{
		step_x = 0x50000u;
		p_opponent = pointer_to((int16_t)player->opponent);
		const uint16_t opponent_x = p_opponent->pos_x;
		const uint16_t pos_x = player->pos_x;
		uint16_t distance = (uint16_t)(pos_x - opponent_x);
		cycles((pos_x < opponent_x) ? 58 : 56);
		if (opponent_x <= pos_x)
		{
			step_x = 0u - step_x;
			distance = (uint16_t)(0u - distance);
			cycles(10);
		}
		cycles((distance < 0x40u) ? 18 : 16);
		if (distance < 0x40u)
		{
			cycles(16);
			return;
		}
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + step_x;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(24);
		cycles(16);
		return;
	}
	cycles((state_variant != 0u) ? 10 : 8);
	if (state_variant != 0u)
	{
		const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((frames - 1u) & 0xFFu) << 8u);
		cycles((frames != 1u) ? 26 : 24);
		if (frames != 1u)
		{
			cycles(16);
			return;
		}
		player->state_variant -= 4u;
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(64);
		return;
	}
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(16);
		return;
	}
	player->state_variant += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
	player->accel_x = (int16_t)player->vel_x >> 3;
	cycles(68);
	cycles(16);
}

/* Animates to the end (the frame word's sign), then the computer's neutral pick. 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). */
void dictator::cpu_devil_reverse_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_slot, anim_record);
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high >= 0)
	{
		cycles(16);
		return;
	}
	cycles(10);
	dictator_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Psycho Crusher, out of the hit freeze, by its substate (0x0B0EDC). 'frame_word' the frame word: the
   jump offset, then what the animation calls leave (the original's D1). */
void dictator::cpu_psycho_crusher(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (dictator(p_player).hit_freeze_count(p_player->dictator.double_knee_press_motion_window))
		return;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_cpu_psycho_crusher_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_PSYCHO_START:
		dictator(p_player).cpu_psycho_crusher_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_PSYCHO_WINDUP:
		dictator(p_player).cpu_psycho_crusher_windup(substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_PSYCHO_RISE:
		dictator(p_player).cpu_psycho_crusher_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_PSYCHO_FLY:
		dictator(p_player).cpu_psycho_crusher_fly(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_PSYCHO_LAND:
		frame_word = dictator(p_player).cpu_psycho_crusher_land(anim_record);
		return;
	case CPU_PSYCHO_RECOVER:
		player_stand_request_check_b(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_psycho_crusher_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps on with 6 for the super meter, overrides his reach (0x68), starts the button's animation and
   requests the move's sound on the opponent's side, and winds up at once. 'work' the move's sound pair, then the
   wind-up's frame word (the original's D1). 'third' the sound request's third word (0x50) (the original's D3). */
void dictator::cpu_psycho_crusher_start(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->reach_override_on = 1u;
	player->reach_override = 0x68u;
	/* the animation's index, then the side of the sound: the side he does not face */
	uint32_t sound_side = 0u;
	uint32_t ignored = 0;
	cycles(54);
	action_anim_sel_start(sound_side, ignored, loader_facing, anim_record, anim_loader);
	set_low_byte(sound_side, player->facing);
	sound_side ^= 1u;
	work = 0x18E018Du;
	set_low_word(third, 0x50u);
	cycles(58);
	sound_req_side((uint8_t)sound_side, player, work, loader_facing, third, anim_loader);
	cpu_psycho_crusher_windup((uint16_t)sound_side, work, loader_facing, anim_record, anim_loader);
}

/* Animates the wind-up to its end, then steps on and flies: up 0x400 slowing by 0xC0, ahead by the
   button (speed 0x0B0F6C, two bytes 0x0B0F6E, frames 0x0B0F78), into the air from where he stands, with
   animation 1. 'substate_word' the substate (or the sound's side) word; its high byte joins the button in
   the tables' index, as in the original (the original's D0). */
void dictator::cpu_psycho_crusher_windup(uint16_t substate_word, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0x400;
	player->accel_x = 0;
	player->accel_y = 0xC0;
	const uint16_t button_x2 = (uint16_t)(((substate_word & ~0xFFu) | player->action_anim_sel) * 2u);
	player->vel_x = dictator_cpu_punch_animate_vel_x[(int16_t)button_x2 / 2];
	const uint32_t step_and_timer = dictator_cpu_punch_animate_double_knee_press_motion_step_halfword[(int16_t)button_x2 / 2];
	my.double_knee_press_motion_step = (uint8_t)(step_and_timer >> 8u);
	my.double_knee_press_charge_timer = (uint8_t)step_and_timer;
	my.psycho_crusher_frames = dictator_cpu_punch_animate_psycho_crusher_frames[(int16_t)button_x2 / 2];
	cycles((player->facing != FACING_LEFT) ? 168 : 166);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	my.cpu_anchor_x = player->pos_x;
	uint32_t anim_index = 1u;
	cycles(50);
	action_anim_sel_start(anim_index, frame_slot, loader_facing, anim_record, anim_loader);
}

/* Rises; once falling, steps on and flies level with animation 2; with friction. 'anim_group' the animation group
   the start leaves (the original's D1). */
void dictator::cpu_psycho_crusher_rise(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		player->substate += 2u;
		player->vel_y = 0;
		player->accel_y = 0;
		uint32_t anim_index = 2u;
		cycles(70);
		action_anim_sel_start(anim_index, anim_group, loader_facing, anim_record, anim_loader);
	}
	cycles(10);
	apply_friction(player);
}

/* Flies, animating with friction, for its frames until a corner or wall ahead; then steps on and falls
   (0xC0), with animation 1. 'work' the corner and wall bits, the frame word, then the group started (the original's
   D1). 'anim_record' the animation record the advance went on to (the original's A0). 'anim_loader' the animation
   loader's address (the original's A4). */
void dictator::cpu_psycho_crusher_fly(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
	uint32_t anim_group = 0;
	anim_loader = 0;
	cycles(54);
	action_anim_sel_start(anim_index, anim_group, loader_facing, anim_record, anim_loader);
	cycles(10);
	apply_friction(player);
	work = anim_group;
}

/* Falls with friction to the floor, then steps on, animating. Hands back the floor's gap, or the advance's frame
   word (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
uint32_t dictator::cpu_psycho_crusher_land(uint32_t &anim_record)
{
	uint32_t frame_word = 0;
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		apply_friction(player);
		return frame_word;
	}
	player->substate += 2u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
	return frame_word;
}

/* The computer's Head Stomp by its substate (0x0B1012); the hit freeze is copied first, as in the
   original. 'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1).
   'anim_record' the animation record, or the opponent the contact leaves (the original's A0). */
void dictator::cpu_head_stomp(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	p_player->dictator.double_knee_press_motion_window = p_player->hitfreeze_counter;
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_cpu_head_stomp_table[(int16_t)substate / 2]);
	cycles(60);
	switch ((int16_t)substate)
	{
	case CPU_STOMP_START:
		dictator(p_player).cpu_head_stomp_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_STOMP_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case CPU_STOMP_FALL:
		cpu_head_stomp_fall(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_STOMP_CONTACT:
		cpu_head_stomp_contact(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	case CPU_STOMP_BOUNCE:
		dictator(p_player).cpu_head_stomp_bounce(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_STOMP_FOLLOW_UP:
		cpu_head_stomp_follow_up(substate, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_head_stomp_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Out of the hit freeze, steps on with 8 for the super meter and aims at the opponent: his distance ahead,
   as high as his head (by his character: in the air 0x0B10EE, on the ground 0x0B10CE, with stance 0
   0x0B10AE), at most 0x90 up; its bytes cleared, with the button's animation (0x0B110E) of group 0x56.
   'group_out' the animation group started, in its low word (the original's D1). */
void dictator::cpu_head_stomp_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		const uint8_t left = player->hitfreeze_counter;
		player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			cycles(16);
			return;
		}
	}
	player->substate += 2u;
	cycles(38);
	super_meter_add(8u);
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	player->vel_x = (uint32_t)(opponent->pos_x - player->pos_x) << 3;
	uint32_t heads = dictator_cpu_head_stomp_start_data_4_ADDRESS;
	cycles((opponent->air_state != 0u) ? 90 : 88);
	if (opponent->air_state == 0u)
	{
		heads = dictator_cpu_head_stomp_start_data_3_ADDRESS;
		const uint8_t stance = ANIM_RECORD(opponent->anim_ptr)->stance;
		cycles((stance != 0u) ? 46 : 44);
		if (stance == 0u)
		{
			heads = dictator_cpu_head_stomp_start_data_2_ADDRESS;
			cycles(8);
		}
	}
	uint16_t rise = (uint16_t)(opponent->pos_y + DATA16(heads + (uint16_t)(opponent->character * 2u)) - player->pos_y);
	cycles((rise <= 0x90u) ? 80 : 78);
	if (rise > 0x90u)
	{
		rise = 0x90u;
		cycles(8);
	}
	player->vel_y = (uint32_t)rise << 3;
	player->accel_y = 0x400;
	my.head_stomp_contact = 0u;
	my.double_knee_press_press_timer = 0u;
	my.double_knee_press_strength_limit = 0u;
	uint32_t anim_index = dictator_cpu_head_stomp_start_data[player->action_anim_sel / 2u];
	uint32_t anim_group = 0x56u;
	bool negative = false;
	cycles(136);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
}

/* Flies the arc to the opponent until the floor sends him to the computer's neutral jump; stops at a
   corner or wall ahead, animates, and at the animation's frame of its own steps on. 'frame_word' the floor's gap,
   then the advance's frame word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_head_stomp_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	cycles(18);
	dictator(player).arc_step(player->dictator.double_knee_press_press_timer);
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 12);
	if (!above)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		loader_facing = 0u;
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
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
		return;
	}
	player->substate += 2u;
	cycles(32);
}

/* Flies the arc until the floor sends him to the computer's neutral jump, stopping in a corner; once the
   stomp touched, steps on, notes the way the opponent faces (in my.head_stomp_motion_step) and stops the
   hit freeze. p_opponent: the anim record's register, which holds the opponent then, as the original
   leaves A0. 'frame_word' the floor's gap, then the advance's frame word (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'anim_record' the animation record (also reached as
   p_opponent) (the original's A0). */
void dictator::cpu_head_stomp_contact(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_opponent, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	cycles(18);
	dictator(player).arc_step(player->dictator.double_knee_press_press_timer);
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 12);
	if (!above)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		loader_facing = 0u;
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, p_opponent.address, anim_loader, p_player);
		return;
	}
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles((player->dictator.head_stomp_contact == 0u) ? 22 : 20);
	if (player->dictator.head_stomp_contact == 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	p_opponent = pointer_to((int16_t)player->opponent);
	player->dictator.head_stomp_motion_step = p_opponent->facing;
	player->anim_frames_left = 1u;
	player->hitfreeze_counter = 0u;
	cycles(90);
	anim::advance(player, frame_word, p_opponent.address);
}

/* After the stomp: animates to the end, then steps on and bounces off (state_variant cleared). Off a
   stomp that touched while the opponent stands, high (0x40 or more) and his byte 0x123 clear, it glides
   (phase 2 in my.double_knee_press_strength_limit: faster toward the side the opponent faced, animation 9
   on by the button) a random way off the screen's middle, else toward it. Otherwise it drifts (phase 0,
   animation 0xC) away from the screen's side he is on. 'work' the frame word, the random taps and way mask, then the
   group (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void dictator::cpu_head_stomp_bounce(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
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
	/* the side of the screen he is on (side), or in its middle (negative) */
	uint32_t side = 0;
	bool negative = false;
	if (glide)
	{
		cycles(18);
		cpu_screen_middle_check(player, side, negative);
		cycles(negative ? 10 : 8);
		if (negative)
		{
			bool zero = false;
			cycles(18);
			const uint32_t random = rng(work, zero);
			set_low_word(work, 0x5555u);
			player->facing = FACING_LEFT;
			const uint32_t bit = shl32(1u, (int)(random & 0xFu));
			cycles((work & bit) == 0u ? 48 : 46);
			if ((work & bit) != 0u)
			{
				player->facing = FACING_RIGHT;
				cycles(16);
			}
		}
		else
		{
			const uint8_t away = side ^ player->facing;
			cycles((away == 0u) ? 26 : 24);
			if (away != 0u)
			{
				player->facing ^= 1u;
				cycles(30);
			}
		}
		my.double_knee_press_strength_limit = STOMP_GLIDE;
		player->vel_x = 0x680;
		player->vel_y = 0x800;
		player->accel_x = 0x4E;
		player->accel_y = 0x80;
		cycles((my.head_stomp_motion_step != player->facing) ? 114 : 112);
		if (my.head_stomp_motion_step == player->facing)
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
		uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 9u);
		work = 0x56u;
		cycles(46);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(18);
	cpu_screen_middle_check(player, side, negative);
	cycles(negative ? 10 : 8);
	if (!negative)
	{
		player->facing = side ^ 1u;
		cycles(20);
	}
	my.double_knee_press_strength_limit = STOMP_DRIFT;
	player->vel_x = 0x380;
	player->vel_y = 0x500;
	player->accel_x = 5;
	player->accel_y = 0x48;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	uint32_t anim_index = 0xCu;
	work = 0x56u;
	cycles(22);
	set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
}

/* After the bounce, by the phase (my.double_knee_press_strength_limit, 0x0B12C0): the drift, or the
   glide. 'frame_word' the frame word: the jump offset, then what the animation calls leave (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). */
void dictator::cpu_head_stomp_follow_up(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((substate & ~0xFFu) | p_player->dictator.double_knee_press_strength_limit);
	set_low_word(frame_word, dictator_cpu_head_stomp_follow_up_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case STOMP_DRIFT:
		cpu_head_stomp_drift(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STOMP_GLIDE:
		cpu_head_stomp_glide(phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_head_stomp_follow_up_table_ADDRESS + (int16_t)frame_word);
	}
}

/* With friction, stopping in a corner; falling, the floor sends him to the computer's neutral jump;
   animates. 'frame_word' the floor's gap, then the advance's frame word (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves (the original's D2). 'anim_record' the animation record the advance went on to
   (the original's A0). */
void dictator::cpu_head_stomp_drift(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	cycles(18);
	apply_friction(player);
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		bool above = false;
		uint32_t ignored = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->ai_attack_active = 0u;
			player->ai_projectile_request = 0u;
			cycles(44);
			loader_facing = 0u;
			cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The glide, outside the hit freeze, by its state_variant (0x0B12FC): to the animation's frame of its
   own, then the landing; in the hit freeze counts it down. 'frame_word' the frame word: the jump offset, then what
   the animation calls leave (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). */
void dictator::cpu_head_stomp_glide(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t variant = (uint16_t)((phase & ~0xFFu) | p_player->state_variant);
		set_low_word(frame_word, dictator_cpu_head_stomp_glide_table[(int16_t)variant / 2]);
		cycles(40);
		switch ((int16_t)variant)
		{
		case GLIDE_FLY:
			dictator(p_player).cpu_head_stomp_glide_fly(frame_word, anim_record);
			return;
		case GLIDE_ATTACK:
			cpu_head_stomp_landing(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(dictator_cpu_head_stomp_glide_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_player->hitfreeze_counter--;
	cycles(32);
}

/* At the animation's frame of its own steps on (state_variant); animates. 'frame_word' the frame word of the record
   the advance left (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void dictator::cpu_head_stomp_glide_fly(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->state_variant += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* With friction, stopping in a corner, until the floor sends him to the computer's neutral jump;
   animates. 'frame_word' the floor's gap, then the advance's frame word (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves (the original's D2). 'anim_record' the animation record the advance went on to
   (the original's A0). */
void dictator::cpu_head_stomp_landing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	cycles(18);
	apply_friction(player);
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag != 0u)
	{
		player->vel_x = 0;
		cycles(16);
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 12);
	if (!above)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		loader_facing = 0u;
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's Double Knee Press (dictator_cpu_double_knee_press, 0x0B1398), its start: steps on with 6 for the
   super meter and the button's animation of group 0x58; hands back the animation's loader. 'group_out' the
   animation group started, in its low word (the original's D1). */
uint32_t dictator::cpu_double_knee_press_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x58u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* At frame 0 of the animation steps on and leaps (0x800 ahead, 0x200 up), into the air with sound 2; else
   animates. 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'third' the sound
   request's third word, saved around it (the original's D3). 'anim_loader' the animation loader's address (the
   original's A4). */
void dictator::cpu_double_knee_press_launch(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	player->vel_x = 0x800;
	player->vel_y = 0x200;
	player->accel_x = -0x10;
	player->accel_y = 0x30;
	cycles((player->facing != FACING_LEFT) ? 118 : 116);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(22);
	sound_req_variant(2u, player, frame_slot, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Double Knee Press's landing, his and the computer's (the original has it twice): rising, or falling
   above the floor, animates at frame 0 with friction; on the floor steps on, out of the air. 'frame_word' the
   floor's gap, then the advance's frame word, low word handed back (the original's D1). */
void dictator::double_knee_press_land(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t frame_full = frame_word;
	const auto animate_and_slow = [&] {
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(18);
			anim::advance(player, frame_full, anim_record);
		}
		cycles(10);
		apply_friction(player);
		set_low_word(frame_word, frame_full);
	};

	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		animate_and_slow();
		return;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_full, above); }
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
	anim::advance(player, frame_full, anim_record);
	set_low_word(frame_word, frame_full);
}

/* The computer's crouching normal's and Double Knee Press's recovery (the original has it twice): animates
   to the end, then crouches in the computer's neutral, its attack and projectile request cleared. 'frame_word' the frame word: the jump offset,
   then what the animation calls leave (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). 'anim_record' the animation record the advance went on to (the original's A0).
   'anim_loader' the animation loader's address (the original's A4). */
void dictator::cpu_crouch_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		loader_facing = 0u;
		anim_loader = 0u;
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}
