/**
 *    Name:        characters/fei.cpp
 *    Description: Fei Long's own code: his attack starts, his special moves' motions, strengths and commits
 *                 (Rekkaken and its chain, Shien Kyaku, Rekku Kyaku and the Rekka Shinken), his normals and
 *                 throws, his special moves' states, his win poses, and the computer's play of them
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
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1). */
void fei::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, fei_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		fei_stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(fei_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void fei::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, fei_input_edge_j_table[action_phase / 2u]);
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
		invalid_jump(fei_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, clears the air throw's flag and the light attack's, a
   jumping normal (action mode ACTION_JUMP), the punch's or the kick's by the action phase, then its animation,
   counted in attacks_started; an air throw (plain_jump_attack set) makes the state PLAYER_NORMAL_ATTACK. p_zero
   set where there was no edge, else clear; p_negative set for the air throw, else clear. 'picked_strength' the
   attack's picked strength, then the jump table's offset (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the air throw's reach word (the original's D4). */
void fei::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.light_attack = 0u;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, fei_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(anim_record, anim_loader, picked_strength, loader_facing, third, throw_reach);
		break;
	case ATTACK_KICK:
		jump_kick_pick(anim_loader, picked_strength, loader_facing, third);
		break;
	default:
		invalid_jump(fei_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(18);
	anim_loader = normal_anim_group_start(picked_strength, loader_facing, anim_record);
	attacks_started++;
	cycles((my.plain_jump_attack == 0u) ? 38 : 36);
	if (my.plain_jump_attack == 0u)
	{
		cycles(20);
		p_negative = false;
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	cycles(40);
	p_negative = true;
}

/* The Rekkaken's motion fields: down, down-forward, forward and a punch. */
fei::motion fei::rekkaken_input(void)
{
	return { my.rekkaken_motion_step, my.rekkaken_motion_window, my.rekkaken_motion_window, fei_move_windows, 0u,
		PUNCHES, 24u, 24u, false, false, false };
}

/* The Shien Kyaku's: back, down, down-back and a kick (rng's D1 handed back as the motion's). */
fei::motion fei::shien_kyaku_input(void)
{
	return { my.shien_kyaku_motion_step, my.shien_kyaku_motion_window, my.shien_kyaku_motion_window,
		fei_motion_windows, 0u, KICKS, 24u, 24u, true, false, false };
}

/* The Rekku Kyaku's: back, down, down-forward, up-forward and a kick, the kick's window its own. */
fei::motion fei::rekku_kyaku_input(void)
{
	return { my.rekku_kyaku_motion_step, my.rekku_kyaku_motion_window, my.rekku_kyaku_press_window,
		fei_rekku_kyaku_windows, 0u, KICKS, 28u, 28u, false, true, false };
}

/* The Rekka Shinken's: down, down-forward, forward twice over and a punch, its windows 8 frames longer. */
fei::motion fei::rekka_shinken_input(void)
{
	return { my.rekka_shinken_motion_step, my.rekka_shinken_motion_window, my.rekka_shinken_motion_window,
		fei_motion_b0_windows, 8u, PUNCHES, 24u, 28u, false, false, false };
}

/* The Rekkaken chain's (its next hit during the Rekkaken): down, down-forward, forward and a punch. */
fei::motion fei::rekka_chain_input(void)
{
	return { my.rekka_chain_step, my.rekka_chain_window, my.rekka_chain_window,
		fei_motion_d_df_f_punch_move_state_a0_windows, 0u, PUNCHES, 24u, 24u, true, false, true };
}

/* The Rekkaken's fields and constants for its strength pick and commit. */
fei::special_move fei::rekkaken_move(void)
{
	return { REKKAKEN, my.rekkaken_motion_step, my.rekkaken_motion_window, my.rekkaken_strength,
		my.rekkaken_strength_pending, fei_rekkaken_strength_pick_data, 0x10u, 6u, 146u };
}

/* The Shien Kyaku's. */
fei::special_move fei::shien_kyaku_move(void)
{
	return { SHIEN_KYAKU, my.shien_kyaku_motion_step, my.shien_kyaku_motion_window, my.shien_kyaku_strength,
		my.shien_kyaku_strength_pending, fei_shien_kyaku_strength_pick_data, 0x100u, 8u, 114u };
}

/* The Rekku Kyaku's (its window at the strength pick is the kick's). */
fei::special_move fei::rekku_kyaku_move(void)
{
	return { REKKU_KYAKU, my.rekku_kyaku_motion_step, my.rekku_kyaku_press_window, my.rekku_kyaku_strength,
		my.rekku_kyaku_strength_pending, fei_strength_pick_data, 0x100u, 7u, 150u };
}

/* Clears the reversal latch and steps each special move's motion by the input: the Rekka Shinken's, the
   Rekkaken's, the Rekku Kyaku's and the Shien Kyaku's (by its step, 0x0955BA). Hands back D1. 'motion_word' the
   motion's work word (dispatch entry, rng taps, tested buttons), handed back (the original's D1). */
uint32_t fei::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = rekka_shinken_motion(motion_word);
	cycles(18);
	motion_word = rekkaken_motion(motion_word);
	cycles(18);
	motion_word = rekku_kyaku_motion(motion_word);
	cycles(10);

	const motion input = shien_kyaku_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, fei_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case SHIEN_MOTION_BACK:
		motion_first(input, BACK, motion_word);
		return motion_word;
	case SHIEN_MOTION_DOWN:
		motion_direction(input, DOWN, motion_word);
		return motion_word;
	case SHIEN_MOTION_DOWN_BACK:
		if (!motion_direction_button(input, DOWN_BACK, motion_word, pressed))
			return motion_word;
		return strength_pick(shien_kyaku_move(), (uint16_t)pressed);
	case SHIEN_MOTION_KICK:
		if (!motion_button(input, motion_word, pressed))
			return motion_word;
		return strength_pick(shien_kyaku_move(), (uint16_t)pressed);
	default:
		invalid_jump(fei_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (char_dispatch_e_reversal_entry): with the reversal flag set and the button held
   (action_hold for the Rekka Shinken, action_hold_plain for the others), commits the reversal's special
   move. D0 and p_zero hand back the commit's (0 and set without one). 'committed' nonzero once a special move
   commits, else 0 (the original's D0). 'scratch' the hold test's word, then the commit's scratch (the original's
   D1). */
uint32_t fei::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t reversal_id = player->reversal_id;
	cycles((reversal_id != REKKA_SHINKEN) ? 26 : 24);
	cycles(18);
	if (reversal_id != REKKA_SHINKEN)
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
	if (reversal_id == REKKA_SHINKEN)
		cycles(10);
	my.special_id = player->reversal_id;
	uint32_t committed = my.special_id;
	scratch = fei_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case REKKU_KYAKU:
		committed = reversal_commit(rekku_kyaku_move(), scratch, strength_table, p_zero);
		break;
	case REKKA_SHINKEN:
		rekka_shinken_commit(committed, scratch, strength_table, p_zero);
		break;
	case REKKAKEN:
		committed = reversal_commit(rekkaken_move(), scratch, strength_table, p_zero);
		break;
	case SHIEN_KYAKU:
		committed = reversal_commit(shien_kyaku_move(), scratch, strength_table, p_zero);
		break;
	default:
		invalid_jump(fei_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
	return committed;
}

/* Counts a motion's window down: at its end (true) the motion starts over. While it runs its test charges
   open_cycles; split_end charges the end as two 16s (the Rekkaken chain's first steps have it so). */
bool fei::motion_window_out(uint8_t &step, uint8_t &window, uint32_t open_cycles, bool split_end)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : open_cycles);
	if (left != 1u)
		return false;
	step = 0u;
	if (split_end)
	{
		cycles(16);
		cycles(16);
	}
	else
		cycles(32);
	return true;
}

/* Whether the stick is at direction (curr_input_facing & 0xF). */
bool fei::motion_stick(uint8_t direction)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick == direction)
		return true;
	cycles(16);
	return false;
}

/* A random window from windows (by rng's low 5 bits). 'rng_taps' the taps word rng leaves (the original's D1). */
uint8_t fei::random_window(const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	return windows[random & 0x1Fu];
}

/* Moves the motion on to its next step with a random window (its bonus frames more). 'rng_taps' rng's leftover taps
   word, where the motion keeps it (the original's D1). */
void fei::motion_next(const motion &input, uint32_t rng_taps)
{
	uint32_t ignored = 0;

	input.step += 2u;
	cycles(26);
	input.window = random_window(input.windows, input.keeps_rng_d1 ? rng_taps : ignored);
	if (input.bonus != 0u)
	{
		input.window += input.bonus;
		cycles(62);
	}
	else
		cycles(46);
}

/* A motion's first step: the stick at direction starts it. 'rng_taps' rng's leftover taps word, where the motion
   keeps it (the original's D1). */
void fei::motion_first(const motion &input, uint8_t direction, uint32_t rng_taps)
{
	if (motion_stick(direction))
		motion_next(input, rng_taps);
}

/* A motion's step by the stick alone: within the window, the stick at direction moves it on (the Rekku
   Kyaku's after 10 cycles more). 'rng_taps' rng's leftover taps word, where the motion keeps it (the original's D1). */
void fei::motion_direction(const motion &input, uint8_t direction, uint32_t rng_taps)
{
	if (motion_window_out(input.step, input.window, input.open_cycles, input.split_end))
		return;
	if (!motion_stick(direction))
		return;
	if (input.settle)
		cycles(10);
	motion_next(input, rng_taps);
}

/* Whether one of buttons was pressed (or, without, released: p_pressed holds them); D1's low word left
   at buttons. last: the motion's button step, whose release test charges the other way round. 'tested_buttons' the
   buttons tested, in its low word (the original's D1). */
bool fei::button_edge(uint16_t buttons, bool last, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	bool zero = false;

	set_low_word(tested_buttons, buttons);
	cycles(26);
	input_edge((uint16_t)tested_buttons, p_pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return true;
	set_low_word(tested_buttons, buttons);
	cycles(26);
	input_newly_released((uint16_t)tested_buttons, p_pressed, zero);
	if (last)
		cycles(zero ? 10 : 8);
	else
		cycles((!zero) ? 10 : 8);
	return !zero;
}

/* A motion's last direction: within the window, the stick at direction and the button pressed or
   released (true: p_pressed holds the buttons); without the button the motion moves on to it with 0xC
   frames. 'tested_buttons' the buttons tested, in its low word (the original's D1). */
bool fei::motion_direction_button(const motion &input, uint8_t direction, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	if (motion_window_out(input.step, input.window, input.open_cycles, input.split_end))
		return false;
	if (!motion_stick(direction))
		return false;
	if (button_edge(input.buttons, false, tested_buttons, p_pressed))
		return true;
	input.step += 2u;
	input.button_window = 0xCu;
	cycles(48);
	return false;
}

/* A motion's button step: within its window, the button pressed or released (true: p_pressed holds the
   buttons). 'tested_buttons' the buttons tested, in its low word (the original's D1). */
bool fei::motion_button(const motion &input, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	if (motion_window_out(input.step, input.button_window, input.button_open_cycles, false))
		return false;
	if (button_edge(input.buttons, true, tested_buttons, p_pressed))
		return true;
	cycles(16);
	return false;
}

/* Steps the Rekku Kyaku's motion by its step (0x095176). Hands back D1. 'motion_word' the motion's work word
   (dispatch entry, rng taps, tested buttons), handed back (the original's D1). */
uint32_t fei::rekku_kyaku_motion(uint32_t motion_word)
{
	const motion input = rekku_kyaku_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, fei_move_dispatch_b4_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case REKKU_MOTION_BACK:
	{
		/* (any back: the stick's bit 0 alone) */
		const uint16_t back = player->curr_input_facing & BACK;
		cycles((back == 0u) ? 30 : 28);
		if (back == 0u)
		{
			cycles(16);
			return motion_word;
		}
		motion_next(input, motion_word);
		return motion_word;
	}
	case REKKU_MOTION_DOWN:
		motion_direction(input, DOWN, motion_word);
		return motion_word;
	case REKKU_MOTION_DOWN_FORWARD:
		motion_direction(input, DOWN_FORWARD, motion_word);
		return motion_word;
	case REKKU_MOTION_UP_FORWARD:
		if (!motion_direction_button(input, UP_FORWARD, motion_word, pressed))
			return motion_word;
		return rekku_kyaku_strength_pick((uint16_t)pressed);
	case REKKU_MOTION_KICK:
		if (!motion_button(input, motion_word, pressed))
			return motion_word;
		return rekku_kyaku_strength_pick((uint16_t)pressed);
	default:
		invalid_jump(fei_move_dispatch_b4_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the Rekku Kyaku's strength (0, 2 or 4) by the kick bits 0x100 and 0x200 of pressed; with the
   kick's window not under the strength's least, records it as pending and as the reversal's (unless one
   is latched); with the button still held commits the move, else with the reversal flag set latches the
   reversal. Hands back D1. */
uint32_t fei::rekku_kyaku_strength_pick(uint16_t pressed)
{
	uint32_t strength_word = 0u;
	cycles((pressed & 0x100u) != 0u ? 24 : 22);
	if ((pressed & 0x100u) == 0u)
	{
		strength_word = 2u;
		cycles((pressed & 0x200u) != 0u ? 24 : 22);
		if ((pressed & 0x200u) == 0u)
		{
			strength_word = 4u;
			cycles(4);
		}
	}
	const uint8_t least = (uint8_t)fei_strength_pick_data[strength_word / 2u];
	cycles((my.rekku_kyaku_press_window < least) ? 36 : 34);
	if (my.rekku_kyaku_press_window < least)
	{
		cycles(16);
		return strength_word;
	}
	my.rekku_kyaku_strength_pending = strength_word;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = REKKU_KYAKU;
		player->reversal_strength = strength_word;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t unused_table = 0;
		special_commit(rekku_kyaku_move(), strength_word, unused_table, released);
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

/* Commits a reversal's special move with the reversal's strength (the Rekku Kyaku's as its pending one,
   which its commit takes). Hands back special_commit's 1 (the original's D0). 'scratch' the difficulty event's
   scratch word, its low word handed back (the original's D1). */
uint32_t fei::reversal_commit(const special_move &move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	if (move.id == REKKU_KYAKU)
		move.pending = player->reversal_strength;
	else
		move.strength = player->reversal_strength;
	cycles(20);
	return special_commit(move, scratch, strength_table, p_zero);
}

/* Commits the Rekkaken, the Shien Kyaku or the Rekku Kyaku: the special move state, its motion over (the
   Rekkaken's chain too), the substate and variant cleared (the Rekku Kyaku's id and strength set), the
   attack flag set and counted, the difficulty event and the move's super meter. Hands back 1 (the original's D0),
   p_zero clear. 'scratch' the difficulty event's scratch, low word handed back (the original's D1).
   'strength_table' the difficulty event's strength table pointer (the original's A0). */
uint32_t fei::special_commit(const special_move &move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t work = scratch;
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	move.step = 0u;
	if (move.id == REKKAKEN)
	{
		my.rekka_chain_step = 0u;
		my.rekka_chain_ready = 0u;
	}
	player->substate = 0u;
	player->state_variant = 0u;
	if (move.id == REKKU_KYAKU)
	{
		my.special_id = REKKU_KYAKU;
		move.strength = move.pending;
	}
	player->attack_flag = 1u;
	attacks_started++;
	cycles(move.commit_cycles);
	difficulty_event(ignored, work, strength_table);
	cycles(22);
	super_meter_add(move.meter);
	cycles(24);
	set_low_word(scratch, work);
	p_zero = false;
	return 1u;
}

/* With the super gauge's gate open, steps the Rekka Shinken's motion by its step (0x0952EA). Hands back
   D1. 'motion_word' the motion's work word (dispatch entry, rng taps, tested buttons), handed back (the original's
   D1). */
uint32_t fei::rekka_shinken_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles(open ? 12 : 10);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const motion input = rekka_shinken_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, fei_rekka_shinken_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case SHINKEN_MOTION_DOWN:
		motion_first(input, DOWN, motion_word);
		return motion_word;
	case SHINKEN_MOTION_DOWN_FORWARD:
	case SHINKEN_MOTION_DOWN_FORWARD_AGAIN:
		motion_direction(input, DOWN_FORWARD, motion_word);
		return motion_word;
	case SHINKEN_MOTION_FORWARD:
		motion_direction(input, FORWARD, motion_word);
		return motion_word;
	case SHINKEN_MOTION_DOWN_AGAIN:
		motion_direction(input, DOWN, motion_word);
		return motion_word;
	case SHINKEN_MOTION_FORWARD_AGAIN:
		if (!motion_direction_button(input, FORWARD, motion_word, pressed))
			return motion_word;
		return rekka_shinken_strength_pick(motion_word);
	case SHINKEN_MOTION_PUNCH:
		if (!motion_button(input, motion_word, pressed))
			return motion_word;
		return rekka_shinken_strength_pick(motion_word);
	default:
		invalid_jump(fei_rekka_shinken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With 4 frames or more left of the window, records the Rekka Shinken as the reversal's (unless one is
   latched); with the button still held commits it, else with the reversal flag set latches the reversal.
   Hands back D1. 'motion_word' the motion's work word (dispatch entry, rng taps, tested buttons), handed back (the
   original's D1). */
uint32_t fei::rekka_shinken_strength_pick(uint32_t motion_word)
{
	uint32_t result = motion_word;
	cycles((my.rekka_shinken_motion_window < 4u) ? 30 : 32);
	if (my.rekka_shinken_motion_window < 4u)
	{
		cycles(16);
		return result;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = REKKA_SHINKEN;
		cycles(16);
	}
	bool released = false;
	cycles(18);
	result = action_hold(player, released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = REKKA_SHINKEN;
		cycles(26);
		uint32_t ignored = 0, unused_table = 0;
		rekka_shinken_commit(ignored, result, unused_table, released);
		return result;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return result;
}

/* Commits the Rekka Shinken: the special move state, its motion and the Rekkaken's chain over, the
   substate and variant cleared, the attack flag set and counted, the difficulty event. p_zero clear.
   'committed' handed to the difficulty event, its low byte then set to 1 (the original's D0). 'scratch' the difficulty
   event's scratch word (the original's D1). 'strength_table' the difficulty event's strength table pointer (the
   original's A0). */
void fei::rekka_shinken_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.rekka_shinken_motion_step = 0u;
	my.rekka_chain_step = 0u;
	my.rekka_chain_ready = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(146);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* Steps the Rekkaken's motion by its step (0x09544C). Hands back D1. 'motion_word' the motion's work word (dispatch
   entry, rng taps, tested buttons), handed back (the original's D1). */
uint32_t fei::rekkaken_motion(uint32_t motion_word)
{
	const motion input = rekkaken_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, fei_rekkaken_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case QCF_DOWN:
		motion_first(input, DOWN, motion_word);
		return motion_word;
	case QCF_DOWN_FORWARD:
		motion_direction(input, DOWN_FORWARD, motion_word);
		return motion_word;
	case QCF_FORWARD:
		if (!motion_direction_button(input, FORWARD, motion_word, pressed))
			return motion_word;
		return strength_pick(rekkaken_move(), (uint8_t)pressed);
	case QCF_PUNCH:
		if (!motion_button(input, motion_word, pressed))
			return motion_word;
		return strength_pick(rekkaken_move(), (uint8_t)pressed);
	default:
		invalid_jump(fei_rekkaken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the Rekkaken's or the Shien Kyaku's strength (0, 2 or 4) by its light button's and medium
   button's bits of pressed; with the window not under the strength's least, records it as pending and as
   the reversal's (unless one is latched); with the button still held commits the move with it, else with
   no reversal latched and the reversal flag set latches the reversal. Hands back D1. */
uint32_t fei::strength_pick(const special_move &move, uint16_t pressed)
{
	const uint16_t medium_button = move.light_button * 2u;
	uint32_t strength_word = 0u;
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
		uint32_t unused_table = 0;
		special_commit(move, strength_word, unused_table, released);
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

/* A standing light normal: the light attack's chain fields (its button, its animation group), the far step
   or the near one within reach of the opponent, with its sound. 'sound_id' the sound request's id, its low word the
   dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the
   original's A4). */
void fei::light_normal(uint8_t reach, uint16_t button, uint8_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	player->action_step = STEP_LIGHT_FAR;
	my.near_action_step = STEP_LIGHT_FAR;
	my.near_range_high = 0u;
	my.near_range_low = reach;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 90 : 88);
	if (x_gap < reach)
	{
		player->action_step = STEP_LIGHT_NEAR;
		my.light_attack = 1u;
		cycles(32);
	}
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.normal_anim_group = anim_group;
	cycles(46);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing light punch (fei_stand_punch_pick's): within 0x2A of the opponent its near step. 'sound_id' the
   sound request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's
   pan (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value
   the sound request keeps (the original's A4). */
void fei::normal_near_far_a(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	light_normal(0x2Au, 0x10u, 0x42u, sound_id, sound_pan, third, kept_pointer);
}

/* The far step, or the near one (the step before it) within reach of the opponent, with the sound
   variant. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void fei::normal_by_reach(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap < reach)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium or heavy normal's start: its chain fields (not light, its button, its animation group). Hands
   back whether the stick is held across (curr_input's low two bits, the stick as read). */
bool fei::strong_normal_start(uint16_t button, uint8_t anim_group, uint8_t curr_input)
{
	my.light_attack = 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.normal_anim_group = anim_group;
	const uint16_t across = curr_input & 3u;
	cycles((across == 0u) ? 66 : 64);
	return across != 0u;
}

/* A standing medium or heavy punch: its chain fields; without the stick held across, the far step or the
   near one by reach, else the throw tried first (STEP_THROW when it takes). */
void fei::punch_or_throw(uint8_t button, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!strong_normal_start(button, 0x42u, curr_input))
	{
		normal_by_reach(far_step, reach, sound_variant, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	bool none = false;
	uint32_t throw_kind = 0u;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, none);
	cycles(none ? 10 : 8);
	if (none)
	{
		normal_by_reach(far_step, reach, sound_variant, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = STEP_THROW;
	cycles(32);
}

/* The standing medium punch (fei_stand_punch_pick's): within 0x1D its near step, or the throw. */
void fei::punch_throw_attempt(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw(0x20u, STEP_MEDIUM_FAR, 0x1Du, 1u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing heavy punch (fei_stand_punch_pick's): within 0x30 its near step, or the throw. */
void fei::punch_throw_attempt_b(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_or_throw(0x40u, STEP_HEAVY_FAR, 0x30u, 2u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* The standing kick by its strength (0x095810). 'sound_id' the kick's sound id, its low word the dispatch's on the
   way (the original's D1). */
void fei::kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		/* (the original writes the action step before the light flag here, and in the near case the light
		   flag before the step: no charge or call between them) */
		light_normal(0x18u, 0x100u, 0x44u, sound_id, sound_pan, third, kept_pointer);
		break;
	case STRENGTH_MEDIUM:
		kick_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case STRENGTH_HEAVY:
		kick_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(fei_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing medium kick: without the stick held across, the far step or the near one within 0x24;
   else the kick throw tried first, and without it the hop kick (toward the opponent with forward held). */
void fei::kick_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!strong_normal_start(0x200u, 0x44u, curr_input))
	{
		normal_by_reach(STEP_MEDIUM_FAR, 0x24u, 1u, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = STEP_THROW;
	bool none = false;
	uint32_t throw_kind = 1u;
	cycles(38);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		player->action_step = STEP_HOP_KICK;
		my.kick_throw_forward = 1u;
		const uint16_t forward = player->curr_input_facing & FORWARD;
		cycles((forward != 0u) ? 62 : 60);
		if (forward == 0u)
		{
			my.kick_throw_forward = 0u;
			cycles(16);
		}
	}
	cycles(16);
}

/* The standing heavy kick: without the stick held across, the far step or the near one within 0x28; else
   the kick throw tried first, and without it the leap kick with forward held, or the far or near step. */
void fei::kick_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!strong_normal_start(0x400u, 0x44u, curr_input))
	{
		normal_by_reach(STEP_HEAVY_FAR, 0x28u, 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	bool none = false;
	uint32_t throw_kind = 1u;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, none);
	cycles(none ? 10 : 8);
	if (!none)
	{
		player->action_step = STEP_THROW;
		cycles(32);
		return;
	}
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 28);
	if (forward == 0u)
	{
		normal_by_reach(STEP_HEAVY_FAR, 0x28u, 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = STEP_LEAP_KICK;
	cycles(32);
}

/* A crouching normal: its chain fields (light for the light one), its step and its sound. 'sound_id' the sound
   request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound
   request keeps (the original's A4). */
void fei::crouch_normal(uint16_t button, uint8_t anim_group, uint8_t step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = (step == 0u) ? 1u : 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.normal_anim_group = anim_group;
	player->action_step = step;
	cycles(78);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The crouching punch by its strength (0x09592C): animation group 0x46. 'sound_id' the sound request's id, its low
   word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps
   (the original's A4). */
void fei::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_normal(0x10u, 0x46u, 0u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_normal(0x20u, 0x46u, 1u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_normal(0x40u, 0x46u, 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(fei_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching kick by its strength (0x095994): animation group 0x48. 'sound_id' the sound request's id, its low
   word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps
   (the original's A4). */
void fei::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_normal(0x100u, 0x48u, 0u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_normal(0x200u, 0x48u, 1u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_normal(0x400u, 0x48u, 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(fei_crouch_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping punch by its strength (0x095A38): the light one, or the medium and heavy ones with the air
   throw tried first. 'anim_record' the animation record handed to the air throw (the original's A0).
   'kept_pointer' the value the sound request keeps (the original's A4). 'sound_id' the sound request's id, its low
   word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'throw_reach' the throw attempt's reach word (the
   original's D4). */
void fei::jump_punch_pick(uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_jump_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_normal(0x4Au, 0u, kept_pointer, sound_id, sound_pan, third);
		break;
	case STRENGTH_MEDIUM:
		jump_punch_or_throw(1u, anim_record, kept_pointer, sound_id, sound_pan, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_punch_or_throw(2u, anim_record, kept_pointer, sound_id, sound_pan, third, throw_reach);
		break;
	default:
		invalid_jump(fei_jump_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping kick by its strength (0x095A4A): animation group 0x4C, the strength's step. 'kept_pointer' the
   value the sound request keeps (the original's A4). 'sound_id' the sound request's id, its low word the
   dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the
   sound request's third longword (the original's D3). */
void fei::jump_kick_pick(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, fei_jump_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		jump_normal(0x4Cu, strength / 2u, kept_pointer, sound_id, sound_pan, third);
		return;
	default:
		invalid_jump(fei_jump_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A jumping normal: its animation group and step (3 on when moving across), with its sound. 'kept_pointer' the value
   the sound request keeps (the original's A4). 'sound_id' the sound request's id, its low word the dispatch's on the
   way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's
   third longword (the original's D3). */
void fei::jump_normal(uint8_t anim_group, uint8_t step, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	my.normal_anim_group = anim_group;
	player->action_step = step;
	cycles(50);
	moving_step_skip();
	cycles(14);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping medium or heavy punch: the air throw tried first, and without it the punch's step (3 on when
   moving across) with its sound. 'sound_id' the sound request's id, its low word the dispatch's on the way (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the throw attempt's reach word (the original's D4). */
void fei::jump_punch_or_throw(uint8_t step, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach)
{
	my.normal_anim_group = 0x4Au;
	cycles(34);
	bool no_throw = false;
	air_throw_try(anim_record, sound_id, sound_pan, third, throw_reach, kept_pointer, no_throw);
	cycles(no_throw ? 10 : 8);
	if (!no_throw)
	{
		cycles(16);
		return;
	}
	player->action_step = step;
	cycles(34);
	moving_step_skip();
	cycles(14);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* While the player moves across (vel_x not 0), advances the action step by 3. */
void fei::moving_step_skip(void)
{
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step += 3u;
		cycles(16);
	}
	cycles(16);
}

/* The air throw: high enough (air_height_check) and with the stick held back, forward or down, tries throw 2;
   when it takes sets the air throw's flag (plain_jump_attack) and STEP_THROW. p_zero set without a throw.
   'anim_record' the animation record handed to the air throw (the original's A0). 'sound_id' the sound request's
   id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw attempt's
   reach word, its low word what the attempt leaves (the original's D4). */
void fei::air_throw_try(uint32_t anim_record, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(18);
	const bool too_low = air_height_check();
	cycles(too_low ? 10 : 8);
	if (!too_low)
	{
		const uint16_t stick = player->curr_input_facing & (BACK | FORWARD | DOWN);
		cycles((stick == 0u) ? 30 : 28);
		if (stick != 0u)
		{
			uint32_t reach = throw_reach;
			bool no_throw = false, negative = false;
			uint32_t throw_kind = 2u;
			cycles(22);
			sound_id = throw_attempt_air_ok(throw_kind, sound_pan, third, reach, anim_record, kept_pointer, no_throw, negative);
			cycles(no_throw ? 10 : 8);
			if (no_throw)
				cycles(20);
			else
			{
				my.plain_jump_attack = 1u;
				player->action_step = STEP_THROW;
				cycles(52);
			}
			set_low_word(throw_reach, reach);
			p_zero = no_throw;
			return;
		}
	}
	cycles(20);
	p_zero = true;
}

/* Whether the player is too low for the air throw: its height (pos_y less 0x28) under 0x50 falling, under
   0x40 rising. */
bool fei::air_height_check(void)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	cycles((int16_t)player->vel_y < 0 ? 42 : 40);
	if ((int16_t)player->vel_y < 0)
	{
		cycles((height >= 0x50u) ? 18 : 16);
		cycles(20);
		return height < 0x50u;
	}
	cycles((height < 0x40u) ? 18 : 16);
	cycles(20);
	return height < 0x40u;
}

/* The normal's state (0x095B34, player_states' entry): during the hit freeze counts it down; else runs
   the normal by the action mode (0x095B4C): the air throw, standing (normal_stand), crouching (normal_crouch).
   'state_index' the dispatch word whose high byte the index keeps (the original's D0). 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'frames_left' the third
   register the helpers leave (the original's D3). 'throw_reach' the fourth one (the original's D4). */
void fei::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, fei_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_JUMP:
		air_throw(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air throw (the jumping normal state's only one) by its substate (0x095B5E). 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). 'frames_left' the sound
   request's third longword (the original's D3). 'throw_reach' the hit's damage word (the original's D4).
   'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void fei::air_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		fei(p_player).air_throw_start();
		return;
	case AIR_THROW_FALL:
		fei(p_player).air_throw_fall(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_HIT:
	{
		uint32_t ignored = 0;
		fei(p_player).throw_hit(frame_word, loader_facing, throw_reach, anim_loader, ignored);
		return;
	}
	case AIR_THROW_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air throw's start: 8 frames of hit freeze, and facing the way the player moves across. */
void fei::air_throw_start(void)
{
	player->substate += 2u;
	player->hitfreeze_counter = 8u;
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 54 : 52);
	if (vel_x == 0u)
	{
		cycles(16);
		return;
	}
	cycles(((int16_t)vel_x < 0) ? 10 : 8);
	if ((int16_t)vel_x < 0)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	else
	{
		player->facing = FACING_RIGHT;
		cycles(26);
	}
	cycles(16);
}

/* The air throw's fall, the opponent held: until it lands, advances at frame 0, places the player by the
   opponent and applies the friction; on landing the landing sound and the animation's next frame. 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::air_throw_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool aloft = (int16_t)player->vel_y >= 0;
	if (!aloft)
	{
		cycles(18);
		uint32_t clamped = 0, scratch = 0;
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 8);
	}
	uint32_t ignored = 0;
	if (aloft)
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(18);
			anim::advance(player, frame_word, ignored);
		}
		cycles(18);
		frame_word = fei_throw_place_by_opponent(frame_word, player);
		cycles(10);
		apply_friction(player);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	frame_word = 0x17700A1u;
	cycles(62);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, ignored);
}

/* A throw's hit (the air throw's, and the computer's): at the animation's flag, hit 0xB on the opponent
   by the player's facing; till then advances the animation. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'hit_class' the hit's class handed to the hit (the
   original's D2). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &damage, uint32_t &effect_object, uint32_t &anim_record)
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
	cycles(46);
	hit_class = 0xBu;
	hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
}

/* The standing normal by the action phase (0x095BF2). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'throw_reach' the hit's damage word handed to the hit
   helpers (the original's D4). */
void fei::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, fei_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching normal by the action phase (0x095C02). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). */
void fei::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, fei_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_step(fei_crouch_step_table, fei_crouch_step_table_ADDRESS, action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		crouch_step(fei_cpu_rekka_shinken_table, fei_cpu_rekka_shinken_table_ADDRESS, action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its step (0x095C14): the heavy near one with its own sound first, the throw, the
   others plain. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). */
void fei::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, fei_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case STEP_HEAVY_NEAR * 2:
		stand_punch_heavy_close(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_LIGHT_NEAR * 2:
	case STEP_LIGHT_FAR * 2:
	case STEP_MEDIUM_NEAR * 2:
	case STEP_MEDIUM_FAR * 2:
	case STEP_HEAVY_FAR * 2:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_THROW * 2:
		punch_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing kick by its step (0x095C30): the kick throw, the hop kick, the leap kick, the others
   plain. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). */
void fei::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, fei_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case STEP_LIGHT_NEAR * 2:
	case STEP_LIGHT_FAR * 2:
	case STEP_MEDIUM_NEAR * 2:
	case STEP_MEDIUM_FAR * 2:
	case STEP_HEAVY_NEAR * 2:
	case STEP_HEAVY_FAR * 2:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_HOP_KICK * 2:
		hop_kick(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_LEAP_KICK * 2:
		leap_kick(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_THROW * 2:
		kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching punch's or kick's step by its table (fei_crouch_step_table or _kick_table):
   its three (steps 0 to 2, light to heavy) are plain. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's loader leaves,
   the sound request's pan on the way (the original's D2). 'frames_left' the sound request's third longword (the
   original's D3). 'throw_reach' the hit's damage word handed to the hit helpers (the original's D4). 'anim_loader'
   the animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void fei::crouch_step(const uint16_t *table, uint32_t table_address, uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The standing heavy punch's near step: at its start its own sound first (0xA0 for player 1, 0x176 for
   player 2), then the plain normal. 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound
   request's pan on the way (the original's D2). 'frames_left' the sound request's third longword, the neutral
   return's frames left (the original's D3). 'throw_reach' the hit's damage word handed to the hit helpers (the
   original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the
   way (the original's A4). */
void fei::stand_punch_heavy_close(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->substate != NORMAL_START) ? 22 : 20);
	if (p_player->substate != NORMAL_START)
	{
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	}
	cycles(18);
	sound_req_save(frame_word, loader_facing, frames_left, 0u, anim_loader);
	uint16_t sound_id = 0xA0u;
	cycles((p_player->index == PLAYER_1) ? 30 : 28);
	if (p_player->index != PLAYER_1)
	{
		sound_id = 0x176u;
		cycles(8);
	}
	cycles(18);
	loader_facing = sound_pan_from_x(address_of(p_player));
	set_low_word(frames_left, 0u);
	cycles(22);
	sound_req_post(sound_id, loader_facing, frames_left, anim_loader);
	uint32_t ignored = 0;
	cycles(18);
	sound_request_restore(frame_word, loader_facing, frames_left, ignored, anim_loader);
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A plain normal by its substate (0x095C9C): its animation's start, then its run. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'throw_reach' the hit's
   damage word handed to the hit helpers (the original's D4). */
void fei::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = fei(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: steps the substate and starts the animation group the table at 0x095CBE holds for the
   action mode doubled plus the action phase, at the action step (action_phase_animation_start's code, with Fei's
   table). 'state_index' the register whose high byte the table index keeps (the original's D0). 'group_out' the
   animation group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t fei::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = fei_normal_action_phase_animation_start_anim_group[(int16_t)group_index / 2];
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral; at a frame whose low byte is set, a light one
   whose button (attack_button_high and _low) is newly pressed starts again where player_stand_checks lets it
   (counted, the opponent's byte 0x4A cleared, its sound, the step near_action_step from near_range on, the group
   normal_anim_group), or else the player goes to his neutral pose's handler (for a light kick, the punches taken
   out of the input); else it animates. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound
   request's pan on the way (the original's D2). 'throw_reach' the throw reach the neutral handlers leave (the
   original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the
   way (the original's A4). */
void fei::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->fei.light_attack == 0u) ? 22 : 20);
	if (player->fei.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->fei.attack_button_high << 8u) | player->fei.attack_button_low);
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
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
		const uint16_t near_range = (uint16_t)(((uint32_t)player->fei.near_range_high << 8u) | player->fei.near_range_low);
		cycles((player->x_gap < near_range) ? 34 : 32);
		if (player->x_gap >= near_range)
		{
			player->action_step = player->fei.near_action_step;
			cycles(20);
		}
		anim_loader = fei(player).normal_anim_group_start(frame_word, loader_facing, ignored);
		p_player = player;
		return;
	}
	const uint16_t button = (uint16_t)(((uint32_t)player->fei.attack_button_high << 8u) | player->fei.attack_button_low);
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

/* Starts the animation of the normal's group (normal_anim_group) at the action step. 'group_out' the animation
   group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves
   (the original's D2). 'anim_record' the animation record set_animation leaves (the original's A0). Returns the
   animation loader's address (the original's A4). */
uint32_t fei::normal_anim_group_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_group = my.normal_anim_group;
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(34);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The hop kick (the standing medium kick with the stick held across) by its substate (0x095D4E). 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'overlap_flag' handed to the recovery's
   shared code (the original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void fei::hop_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_rekkaken_last_hit_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t ignored = 0;
	switch (substate)
	{
	case HOP_START:
		fei(p_player).hop_kick_start(frame_word, loader_facing, anim_loader);
		return;
	case HOP_TAKEOFF:
		fei(p_player).hop_kick_takeoff(p_player->fei.kick_throw_forward, frame_word, loader_facing, third, anim_loader, ignored);
		return;
	case HOP_AIR:
		frame_word = fei(p_player).hop_kick_air(frame_word, ignored);
		return;
	case HOP_LAND:
		fei(p_player).hop_kick_land(frame_word, loader_facing, third, anim_loader);
		return;
	case HOP_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, third, overlap_flag, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_cpu_rekkaken_last_hit_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hop kick's start: its animation (group 0x44, the action step). 'anim_group' the animation group started (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). */
void fei::hop_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	anim_group = 0x44u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The hop kick's takeoff (the computer's too): at the animation's flag, up at 0x300 (toward the opponent
   at 0x200 with forward set: kick_throw_forward, or the computer's ai_attack_setup), airborne, with its
   sound; till then advances the animation. 'frame_word' the frame word the animation advance leaves, the sound
   request's id on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'anim_loader' the sound request's kept value (the
   original's A4). 'p_anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::hop_kick_takeoff(const uint8_t &forward, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, p_anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_x = 0;
	player->vel_y = 0x300;
	player->accel_x = 0;
	player->accel_y = 0x38;
	cycles((forward == 0u) ? 102 : 100);
	if (forward != 0u)
	{
		player->vel_x = 0x200;
		player->accel_x = 4;
		cycles((player->facing != FACING_LEFT) ? 54 : 52);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	player->anim_frame &= 0xFF00u;
	player->air_state = 1u;
	cycles(54);
	sound_req_variant(1u, player, frame_word, sound_pan, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, p_anim_record);
}

/* The hop kick in the air (the computer's too): applies the friction and advances the animation; at its
   flag 8 lower, to the landing. Hands back D1. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). */
uint32_t fei::hop_kick_air(uint32_t frame_word, uint32_t &p_anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->pos_y += 8u;
		cycles(36);
	}
	cycles(16);
	return frame_word;
}

/* The hop kick's landing: applies the friction; falling onto the floor, stops, with the landing sound,
   on the ground and the animation's next frame. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). */
void fei::hop_kick_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			player->substate += 2u;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			cycles(98);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(42);
			uint32_t ignored_record = 0;
			anim::advance(player, frame_word, ignored_record);
			return;
		}
	}
	cycles(16);
}

/* The leap kick (the standing heavy kick with forward held) by its substate (0x095E24). 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::leap_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t anim_record = 0;
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_leap_kick_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t ignored = 0;
	switch (substate)
	{
	case LEAP_START:
		fei(p_player).leap_kick_start(frame_word, loader_facing, anim_loader);
		return;
	case LEAP_STEP:
		frame_word = fei(p_player).leap_kick_step(frame_word, ignored);
		return;
	case LEAP_AIR:
		fei(p_player).leap_kick_air(frame_word, loader_facing, frames_left, anim_loader, ignored);
		return;
	case LEAP_RECOVER:
		leap_kick_recover(false, frame_word, loader_facing, frames_left, throw_reach, anim_loader, ignored, p_player);
		return;
	default:
		invalid_jump(fei_leap_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The leap kick's start: its animation (group 0x44, the action step), and its first step at once. 'anim_word' the
   animation group started, then the leap step's leftover (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void fei::leap_kick_start(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	anim_word = 0x44u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, anim_word, loader_facing, ignored, anim_loader, negative);
	uint32_t ignored_record = 0;
	anim_word = leap_kick_step(anim_word, ignored_record);
}

/* The leap kick's steps (the computer's too): advances the animation; at its high byte's flag leaps (0x400
   across toward the facing, 0x200 up), airborne; else moves the player across by the frame's low byte
   toward its facing. Hands back D1. 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). */
uint32_t fei::leap_kick_step(uint32_t frame_word, uint32_t &p_anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	const uint8_t flag = (uint8_t)(player->anim_frame >> 8u);
	cycles((flag != 0u) ? 22 : 20);
	if (flag != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->vel_x = 0x400;
		player->vel_y = 0x200;
		player->accel_x = 0x18;
		player->accel_y = 0x44;
		cycles((player->facing != FACING_LEFT) ? 118 : 116);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->anim_frame &= 0xFFu;
		cycles(16);
	}
	else
	{
		uint16_t step = player->anim_frame;
		cycles((step == 0u) ? 26 : 24);
		if (step != 0u)
		{
			cycles((player->facing != FACING_LEFT) ? 22 : 20);
			if (player->facing == FACING_LEFT)
			{
				step = (uint16_t)(0u - step);
				cycles(4);
			}
			player->pos_x += step;
			player->anim_frame = 0u;
			cycles(42);
		}
	}
	cycles(16);
	return frame_word;
}

/* The leap kick in the air (the computer's too): advances the animation at its high byte 0, applies the
   friction; falling onto the floor, on the ground, stopped, with its sound and the animation's next
   frame. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way
   (the original's D2). 'frames_left' the sound request's third longword, the neutral return's frames left (the
   original's D3). 'anim_loader' the sound request's kept value (the original's A4). 'p_anim_record' the animation
   record the animation advance leaves (the original's A0). */
void fei::leap_kick_air(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, p_anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->anim_frame &= 0xFFu;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			cycles(134);
			sound_req_variant(2u, player, frame_word, loader_facing, frames_left, anim_loader);
			player->anim_frames_left = 1u;
			cycles(26);
			anim::advance(player, frame_word, p_anim_record);
			return;
		}
	}
	cycles(16);
}

/* The leap kick's recovery (the computer's too): advances the animation; past its end back to neutral
   (the computer to its next pick); else moves the player across by the frame's low word toward its
   facing. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::leap_kick_recover(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, p_anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		if (cpu)
			loader_facing = fei_cpu_neutral_pick(frame_word, frames_left, throw_reach, anim_loader, p_anim_record, p_player);
		else
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
		return;
	}
	uint16_t step = p_player->anim_frame;
	cycles((step == 0u) ? 22 : 20);
	if (step != 0u)
	{
		cycles((p_player->facing != FACING_LEFT) ? 22 : 20);
		if (p_player->facing == FACING_LEFT)
		{
			step = (uint16_t)(0u - step);
			cycles(4);
		}
		p_player->pos_x += step;
		p_player->anim_frame &= 0xFF00u;
		cycles(32);
	}
	cycles(16);
}

/* The punch throw by its substate (0x095F0E). 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). */
void fei::punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		fei(p_player).throw_start(0x42u, frame_word, loader_facing, anim_loader);
		return;
	case THROW_HIT:
		fei(p_player).punch_throw_hit(frame_word, loader_facing, third, damage, anim_loader);
		return;
	case THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(frame_word, loader_facing, third, damage, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A throw's start: with back held turns the player round; its animation (anim_group, the action
   step). 'group_out' the animation group started (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void fei::throw_start(uint8_t anim_group, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_loader)
{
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
	group_out = anim_group;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, group_out, loader_facing, ignored, anim_loader, negative);
}

/* The punch throw's hold: advances the animation; at the frame flag 0x21 the slam's sound; at others the
   opponent held by the player, on the ground; at the animation's last, hit 0xB on the opponent by the
   player's facing. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'effect_object' the hit effect's
   object (the original's A4). */
void fei::punch_throw_hit(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(player, frame_word, ignored);
	const uint8_t flag = (uint8_t)player->anim_frame;
	cycles((int8_t)flag >= 0 ? 22 : 20);
	if ((int8_t)flag >= 0)
	{
		cycles((flag == 0u) ? 10 : 8);
		if (flag != 0u)
		{
			cycles((flag != 0x21u) ? 26 : 24);
			if (flag == 0x21u)
			{
				player->anim_frame &= 0xFF00u;
				frame_word = 0x17700A1u;
				cycles(38);
				sound_req_player_saved(player, frame_word, sound_pan, third, effect_object);
				return;
			}
			cycles(18);
			frame_word = fei_throw_place_by_opponent(frame_word, player);
			player->pos_y = stage_ground_y;
			cycles(20);
		}
		cycles(16);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	sound_pan = 0xBu;
	cycles(46);
	hit_apply(0u, frame_word, sound_pan, damage, ignored, effect_object);
}

/* The kick throw by its substate (0x095F90). 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the
   sound request's pan on the way (the original's D2). 'anim_loader' the animation loader set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void fei::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		fei(p_player).throw_start(0x44u, frame_word, loader_facing, anim_loader);
		return;
	case KICK_THROW_HOLD:
		fei(p_player).kick_throw_hold(frame_word, loader_facing, third, anim_loader);
		return;
	case KICK_THROW_HIT:
	{
		uint32_t ignored = 0;
		fei(p_player).kick_throw_hit(frame_word, loader_facing, damage, ignored, anim_loader);
		return;
	}
	case KICK_THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(frame_word, loader_facing, third, damage, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's hold: advances the animation; at its flag the throw's sound; the opponent held by the
   player. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). */
void fei::kick_throw_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->anim_frame &= 0xFF00u;
		frame_word = 0x17700A1u;
		cycles(62);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	frame_word = fei_throw_place_by_opponent(frame_word, player);
}

/* The kick throw's hit (the computer's too): on the ground; at the animation's flag hit 0xB on the
   opponent by the player's facing; till then advances the animation. 'frame_word' the frame word the animation
   advance leaves (the dispatch table's entry on the way) (the original's D1). 'hit_class' the hit's class handed to
   the hit (the original's D2). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'effect_object' the hit effect's object (the original's A4). */
void fei::kick_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	player->pos_y = stage_ground_y;
	cycles(((uint8_t)player->anim_frame == 0u) ? 42 : 40);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	cycles(46);
	hit_class = 0xBu;
	hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
}

/* The special move's state (0x096058, player_states' entry) by the special move (0x096064). 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void fei::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->fei.special_id);
	set_low_word(frame_word, fei_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case REKKU_KYAKU:
		rekku_kyaku(special_id, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKA_SHINKEN:
		rekka_shinken(special_id, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKAKEN:
		rekkaken(frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case SHIEN_KYAKU:
		shien_kyaku(special_id, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rekku Kyaku: outside the hit freeze by its substate (0x096084); during it counts the freeze down. 'frame_word'
   the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset
   handed to the hit helpers (the original's D4). 'anim_record' the animation record the animation advance leaves
   (the original's A0). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on
   the way (the original's A4). */
void fei::rekku_kyaku(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_rekku_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case REKKU_START:
		anim_loader = fei(p_player).rekku_kyaku_start(frame_word, loader_facing, anim_record);
		return;
	case REKKU_TAKEOFF:
	{
		fei it(p_player);
		it.rekku_kyaku_leap(it.my.rekku_kyaku_strength, fei_rekku_kyaku_sub_2_data, fei_rekku_kyaku_takeoff_accel_x,
			fei_rekku_kyaku_takeoff_vel_y, fei_rekku_kyaku_takeoff_accel_y, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	case REKKU_RISE:
		fei(p_player).rekku_kyaku_rise(frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case REKKU_FALL:
		fei(p_player).rekku_kyaku_fall(frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case REKKU_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, hit_offset_x, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_rekku_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rekku Kyaku's start: its animation (group 0x56, by the strength). 'group_out' the animation group started, in
   its low word (the original's D1). */
uint32_t fei::rekku_kyaku_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = my.rekku_kyaku_strength >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The Rekku Kyaku's takeoff (the computer's too): advances the animation; at its flag airborne, with the
   kick's sound, its motion from the tables' row by strength (0, 2 or 4: the player's strength, the
   computer's action_anim_sel) toward the facing. 'frame_word' the frame word the animation advance leaves, then the
   leap's sound id (the original's D1). 'sound_pan' the leap sound request's pan (the original's D2). 'sound_third'
   the sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation
   leaves, the sound request's kept value on the way (the original's A4). */
void fei::rekku_kyaku_leap(const uint8_t &strength, const uint16_t *vel_x, const uint16_t *accel_x, const uint16_t *vel_y, const uint16_t *accel_y, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &sound_third, uint32_t &p_anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		frame_word = 0x17600A0u;
		set_low_word(sound_third, 0x80u);
		cycles(70);
		sound_req_by_facing(player, frame_word, sound_pan, sound_third, anim_loader);
		const uint16_t row = (uint16_t)((uint32_t)strength << 2);
		player->vel_x = vel_x[row / 2u];
		player->accel_x = accel_x[row / 2u];
		player->vel_y = vel_y[row / 2u];
		player->accel_y = accel_y[row / 2u];
		cycles((player->facing != FACING_LEFT) ? 136 : 134);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Rekka Shinken: outside the hit freeze by its substate (0x096186); during it counts the freeze
   down. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way
   (the original's D2). */
void fei::rekka_shinken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_rekka_shinken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHINKEN_START:
	case SHINKEN_FREEZE:
	case SHINKEN_DASH:
	case SHINKEN_SLIDE_1:
	case SHINKEN_PUNCH_2:
	case SHINKEN_SLIDE_2:
	case SHINKEN_PUNCH_3:
	case SHINKEN_SLIDE_3:
	case SHINKEN_PUNCH_4:
	case SHINKEN_SLIDE_4:
	case SHINKEN_PUNCH_5:
	case SHINKEN_SLIDE_5:
	case SHINKEN_SLIDE_6:
	case SHINKEN_RECOVER:
		rekka_shinken_step(false, (uint8_t)substate, frame_word, loader_facing, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(fei_rekka_shinken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A Rekka Shinken substate's code, the player's or (cpu) the computer's: the computer's has its own
   counters (cpu_rekka_shinken_frames, the projectile's timer and type in attack_button_low and _high) and
   ends in its next pick. 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the
   way (the original's D2). */
void fei::rekka_shinken_step(bool cpu, uint8_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	fei it(p_player);
	switch (substate)
	{
	case SHINKEN_START:
		it.rekka_shinken_start(cpu, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_FREEZE:
		it.rekka_shinken_go(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_DASH:
		it.rekka_shinken_dash(cpu, frame_word, anim_record);
		return;
	case SHINKEN_SLIDE_1:
		frame_word = it.rekka_shinken_slide(cpu, 0x10u, false, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_PUNCH_2:
		it.rekka_shinken_punch(cpu, 8u, 1u, 0x174009Eu, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_SLIDE_2:
		frame_word = it.rekka_shinken_slide(cpu, 0x16u, false, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_PUNCH_3:
		it.rekka_shinken_punch(cpu, 0x10u, 2u, 0x174009Eu, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_SLIDE_3:
		frame_word = it.rekka_shinken_slide(cpu, 0x10u, false, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_PUNCH_4:
		it.rekka_shinken_punch(cpu, 8u, 3u, 0x174009Eu, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_SLIDE_4:
		frame_word = it.rekka_shinken_slide(cpu, 0x16u, false, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_PUNCH_5:
		it.rekka_shinken_punch(cpu, 0x10u, 4u, 0x175009Fu, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHINKEN_SLIDE_5:
		frame_word = it.rekka_shinken_slide(cpu, 0x10u, false, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_SLIDE_6:
		frame_word = it.rekka_shinken_slide(cpu, 0x10u, true, loader_facing, anim_record, kept_pointer);
		return;
	case SHINKEN_RECOVER:
		rekka_shinken_recover(cpu, frame_word, loader_facing, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	}
}

/* The Rekka Shinken's start (the computer's too): the super's freeze (6 frames on the player, 8 on the
   opponent), no vertical motion, the projectile's timer 5 and type 8, its animation (group 0x54, 0), the
   action locked, and the super's effect. 'frame_word' the frame word, the super effect's first register (the
   original's D1). 'kept_pointer' the value the super effect keeps (the original's A4). */
void fei::rekka_shinken_start(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	player->vel_y = 0;
	player->accel_y = 0;
	launch_timer(cpu) = 5u;
	launch_type(cpu) = 8u;
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = 0u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(142);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, ignored, negative);
	player->action_lock = 1u;
	cycles(28);
	super_effect_start(player, frame_word, loader_facing, third, kept_pointer);
}

/* The Rekka Shinken's freeze (the computer's too): past the hold gate, the action unlocked, the sprite
   trails on, the dash's sound and the animation's next frame. 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::rekka_shinken_go(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->action_lock = 0u;
	player->sprite_trails = 1u;
	frame_word = 0x174009Eu;
	cycles(78);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Rekka Shinken's dash (the computer's too): at the animation's frame 0, the dash's velocity; till
   then advances the animation. 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void fei::rekka_shinken_dash(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(26);
	dash_velocity_set(shinken_distance(cpu));
}

/* A Rekka Shinken slide (the computer's too): applies the friction, counting the distance; past distance
   the next substate (the last one sets 6 recovery frames) and the animation's next frame; and the
   projectile fired periodically. 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). 'launched_variant' the variant of the projectile launched (the original's
   D2). */
uint32_t fei::rekka_shinken_slide(bool cpu, uint16_t distance, bool last, uint32_t &launched_variant, uint32_t &anim_record, uint32_t &object)
{
	uint16_t &moved = shinken_distance(cpu);
	cycles(18);
	uint32_t frame_word = slide_distance_add(moved, 0u);
	cycles((moved < distance) ? 26 : 24);
	if (moved >= distance)
	{
		player->substate += 2u;
		if (last)
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x600u;
		moved = 0u;
		player->anim_frames_left = 1u;
		cycles(last ? 82 : 66);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(10);
	projectile_fire_periodic(launch_timer(cpu), launch_type(cpu), launched_variant, anim_record, object);
	return frame_word;
}

/* A Rekka Shinken punch (the computer's too): applies the friction, counting the distance; past distance
   the next substate, the dash's velocity again, the punch's voice and its animation (group 0x54,
   anim_index); before, the projectile fired periodically. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader set_animation
   leaves, the sound request's kept value on the way (the original's A4). */
void fei::rekka_shinken_punch(bool cpu, uint16_t distance, uint8_t anim_index, uint32_t voice, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint16_t &moved = shinken_distance(cpu);
	cycles(18);
	frame_word = slide_distance_add(moved, frame_word);
	cycles((moved < distance) ? 26 : 24);
	if (moved < distance)
	{
		cycles(10);
		projectile_fire_periodic(launch_timer(cpu), launch_type(cpu), loader_facing, anim_record, anim_loader);
		return;
	}
	player->substate += 2u;
	cycles(34);
	dash_velocity_set(moved);
	frame_word = voice;
	cycles(30);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	set_low_word(frame_word, 0x54u);
	uint32_t index = anim_index;
	bool negative = false;
	cycles(22);
	set_animation(player, index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Rekka Shinken's recovery (the computer's too): at each frame flag counts the recovery frames (the
   speed select timer's high byte) down, and at their end back to neutral (the computer to its next pick);
   else advances the animation. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry
   on the way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's
   pan on the way (the original's D2). */
void fei::rekka_shinken_recover(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame != 0u)
	{
		p_player->anim_frame &= 0xFF00u;
		const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
		p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
		cycles((left != 1u) ? 42 : 40);
		if (left == 1u)
		{
			cycles(10);
			loader_facing = 0u;
			if (cpu)
				loader_facing = fei_cpu_neutral_pick(frame_word, frames_left, throw_reach, anim_loader, anim_record, p_player);
			else
				return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Rekka Shinken's distance counter: the player's or (cpu) the computer's. */
uint16_t &fei::shinken_distance(bool cpu)
{
	return cpu ? my.cpu_rekka_shinken_frames : my.rekka_shinken_frames;
}

/* The periodic projectile's timer: the player's or (cpu) the computer's. */
uint8_t &fei::launch_timer(bool cpu)
{
	return cpu ? my.attack_button_low : my.object_launch_timer;
}

/* The periodic projectile's type: the player's or (cpu) the computer's. */
uint8_t &fei::launch_type(bool cpu)
{
	return cpu ? my.attack_button_high : my.object_launch_type;
}

/* The dash's velocity: 0x380 across (0x18 its acceleration) toward the facing; the distance counter
   cleared. */
void fei::dash_velocity_set(uint16_t &moved)
{
	player->vel_x = 0x380;
	player->accel_x = 0x18;
	cycles((player->facing != FACING_LEFT) ? 54 : 52);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	moved = 0u;
	cycles(32);
}

/* Applies the friction and adds how far it moved the player toward its facing to moved. Hands back D1
   (its low word the position before). 'start_x' the position before the slide, in its low word (handed back) (the
   original's D1). */
uint32_t fei::slide_distance_add(uint16_t &moved, uint32_t start_x)
{
	set_low_word(start_x, player->pos_x);
	cycles(30);
	apply_friction(player);
	uint16_t distance = (uint16_t)(player->pos_x - start_x);
	cycles((player->facing != FACING_LEFT) ? 38 : 36);
	if (player->facing == FACING_LEFT)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	moved += distance;
	cycles(32);
	return start_x;
}

/* Steps the Rekkaken chain's motion by its step (0x0963E6): its next hit's down, down-forward, forward
   and a punch, then the window the chain is ready for. Hands back D1. 'motion_word' the motion's work word (dispatch
   entry, rng taps, tested buttons), handed back (the original's D1). */
uint32_t fei::rekka_chain_motion(uint32_t motion_word)
{
	const motion input = rekka_chain_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, fei_rekka_chain_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case QCF_DOWN:
		motion_first(input, DOWN, motion_word);
		return motion_word;
	case QCF_DOWN_FORWARD:
		motion_direction(input, DOWN_FORWARD, motion_word);
		return motion_word;
	case QCF_FORWARD:
		if (!motion_direction_button(input, FORWARD, motion_word, pressed))
			return motion_word;
		return rekka_strength_pick((uint8_t)pressed);
	case QCF_PUNCH:
		if (!motion_button(input, motion_word, pressed))
			return motion_word;
		return rekka_strength_pick((uint8_t)pressed);
	case CHAIN_READY:
		rekka_chain_ready_wait();
		return motion_word;
	default:
		invalid_jump(fei_rekka_chain_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the chain's strength (0, 2 or 4) by the light and medium punch bits of pressed; with the window not
   under the strength's least, readies the chain with it for 0xA frames. Hands back the strength (old_fei
   has the same code). */
uint32_t fei::rekka_strength_pick(uint8_t pressed)
{
	uint32_t strength = 0u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = 2u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = 4u;
			cycles(8);
		}
	}
	const uint8_t least = (uint8_t)fei_rekka_strength_pick_data[strength / 2u];
	const uint8_t window = my.rekka_chain_window;
	cycles((window < least) ? 36 : 38);
	if (least <= window)
	{
		my.rekka_chain_step += 2u;
		my.rekka_chain_window = 0xAu;
		my.rekka_chain_ready = 1u;
		my.rekka_chain_strength = strength;
		cycles(60);
	}
	cycles(16);
	return strength;
}

/* The chain readied: counts its window down, and at its end unreadies it and starts the motion over. */
void fei::rekka_chain_ready_wait(void)
{
	const uint8_t left = my.rekka_chain_window;
	my.rekka_chain_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	my.rekka_chain_ready = 0u;
	cycles(26);
	my.rekka_chain_step = 0u;
	cycles(32);
}

/* The Rekkaken: steps the chain's motion; outside the hit freeze by its substate (0x096510), during it
   counts the freeze down. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on
   the way) (the original's D1). 'third' the sound request's third longword (the original's D3). */
void fei::rekkaken(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	frame_word = fei(p_player).rekka_chain_motion(frame_word);
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, fei_rekkaken_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case REKKA_START:
		fei(p_player).rekkaken_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case REKKA_FIRST_HIT:
		fei(p_player).rekkaken_first_hit(frame_word, anim_record);
		return;
	case REKKA_HIT_1:
		rekkaken_hit(fei_rekkaken_sub_4_table, fei_rekkaken_sub_4_table_ADDRESS, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_2:
		rekkaken_hit(fei_rekkaken_sub_6_table, fei_rekkaken_sub_6_table_ADDRESS, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_3:
		rekkaken_last_hit(frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_rekkaken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rekkaken's start: no vertical motion, the projectile's timer 5 and type 8, the hits counted from 0,
   its animation (group 0x52, by the strength) and its voice. 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void fei::rekkaken_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->vel_y = 0;
	player->accel_y = 0;
	my.object_launch_timer = 5u;
	my.object_launch_type = 8u;
	my.rekka_anim_offset = 0u;
	my.rekka_hits = 0u;
	uint32_t anim_index = my.rekkaken_strength >> 1;
	uint32_t anim_group = 0x52u;
	bool negative = false;
	cycles(154);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x174009Eu;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The Rekkaken's first hit: at the animation's high byte 0, its motion (the first hit's); till then
   advances the animation. 'frame_word' the advance's frame word, or the hit motion's strength times 16 (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void fei::rekkaken_first_hit(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	cycles(46);
	frame_word = rekka_hit_motion_set(0u);
}

/* A Rekkaken hit but the last by its variant (its table, 0x096578 or 0x09663A, leads to the same code):
   its two advances, the wait for the chain, the recovery or the chain. 'frame_word' the frame word the animation
   advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing
   set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers
   (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void fei::rekkaken_hit(const uint16_t *table, uint32_t table_address, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t variant = p_player->state_variant;
	set_low_word(frame_word, table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
		frame_word = fei(p_player).rekka_advance(p_player->fei.rekka_phase_1_frames, 12u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_ADVANCE_2:
		frame_word = fei(p_player).rekka_advance(p_player->fei.rekka_phase_2_frames, 22u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_CHAIN:
		fei(p_player).rekka_chain_wait(frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case REKKA_RECOVER:
		rekka_recover_or_chain(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* A Rekkaken advance: applies the friction, counting the distance (rekka_frames); its distance read (the
   read charging read_cycles), then the step. 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). 'p_object' the projectile's object pointer (the original's A4). */
uint32_t fei::rekka_advance(const uint16_t &limit, uint32_t read_cycles, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &p_object)
{
	uint32_t frame_word = 0;
	cycles(18);
	frame_word = slide_distance_add(my.rekka_frames, 0u);
	const uint16_t distance = limit;
	cycles(read_cycles);
	rekka_advance_step(distance, frame_word, loader_facing, anim_record, p_object);
	return frame_word;
}

/* Past distance (rekka_frames), the next variant with the count cleared and the animation's next frame;
   then the air step. */
void fei::rekka_advance_step(uint16_t distance, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &p_object)
{
	cycles((my.rekka_frames < distance) ? 22 : 20);
	if (my.rekka_frames >= distance)
	{
		player->state_variant += 2u;
		my.rekka_frames = 0u;
		player->anim_frames_left = 1u;
		cycles(66);
		anim::advance(player, frame_word, anim_record);
	}
	uint32_t object = 0;
	rekka_air_step(frame_word, loader_facing, anim_record, p_object);
}

/* Off the floor: the plain jump's clear; else the projectile fired periodically. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'object' the projectile's
   object pointer (the original's A4). */
void fei::rekka_air_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &p_object)
{
	cycles(20);
	bool on_floor = false;
	pos_y_floor_clamp(on_floor);
	cycles((!on_floor) ? 10 : 12);
	if (!on_floor)
	{
		uint32_t clear_group = 0;
		cycles(12);
		jump_plain_clear_entry(clear_group, loader_facing, anim_record, p_object);
		set_low_word(frame_word, clear_group);
		return;
	}
	cycles(10);
	projectile_fire_periodic(my.object_launch_timer, my.object_launch_type, loader_facing, anim_record, p_object);
}

/* The wait for the chain: with no round winner and the chain readied, its next hit; else applies the
   friction, counting the distance, and past the third's the next variant, before it the air step. 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::rekka_chain_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &p_object)
{
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner == 0u)
	{
		cycles((my.rekka_chain_ready == 0u) ? 22 : 20);
		if (my.rekka_chain_ready != 0u)
		{
			rekka_next_hit(frame_word, loader_facing, third, anim_record, p_object);
			return;
		}
	}
	cycles(18);
	frame_word = slide_distance_add(my.rekka_frames, frame_word);
	const uint16_t distance = my.rekka_phase_3_frames;
	cycles((my.rekka_frames < distance) ? 34 : 32);
	if (my.rekka_frames < distance)
	{
		uint32_t object = 0;
		rekka_air_step(frame_word, loader_facing, anim_record, p_object);
		return;
	}
	player->state_variant += 2u;
	cycles(32);
}

/* The chain's next hit: 6 super meter, the chain over, its strength the Rekkaken's, the hit counted with
   its motion, its animation (group 0x52, 3 on per hit) and its voice (the first chained hit's 0x174009E,
   the next's 0x175009F). 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the
   way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). */
void fei::rekka_next_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->state_variant = 0u;
	my.rekka_chain_step = 0u;
	my.rekka_chain_ready = 0u;
	my.rekkaken_strength = my.rekka_chain_strength;
	my.rekka_hits++;
	const uint8_t hits = my.rekka_hits;
	cycles(114);
	rekka_hit_motion_set(hits);
	my.rekka_anim_offset += 3u;
	const uint8_t anim_offset = my.rekka_anim_offset;
	cycles(38);
	uint32_t anim_index = (uint8_t)((my.rekkaken_strength >> 1) + anim_offset);
	uint32_t anim_group = 0x52u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x174009Eu;
	cycles((my.rekka_anim_offset == 3u) ? 38 : 36);
	if (my.rekka_anim_offset != 3u)
	{
		frame_word = 0x175009Fu;
		cycles(12);
	}
	cycles(10);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The Rekkaken's recovery: at a frame flag with no round winner and the chain readied, its next hit; else
   advances the animation, and past its end back to neutral. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'frames_left' the sound request's third longword,
   the neutral return's frames left (the original's D3). 'anim_loader' the animation loader set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void fei::rekka_recover_or_chain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)p_player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles((round_winner != 0u) ? 22 : 20);
		if (round_winner == 0u)
		{
			cycles((p_player->fei.rekka_chain_ready != 0u) ? 22 : 20);
			if (p_player->fei.rekka_chain_ready != 0u)
			{
				fei(p_player).rekka_next_hit(frame_word, loader_facing, frames_left, p_anim_record, anim_loader);
				return;
			}
		}
	}
	const uint8_t end = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)end >= 0 ? 22 : 20);
	if ((int8_t)end >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, p_anim_record);
		return;
	}
	cycles(12);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
}

/* The Rekkaken's last hit by its variant (0x09664E): its four advances and its recovery. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'object' the
   projectile's object pointer (the original's A4). */
void fei::rekkaken_last_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &object, ram_ref<struct player> p_player)
{
	const uint8_t variant = p_player->state_variant;
	set_low_word(frame_word, fei_rekkaken_sub_8_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
		frame_word = fei(p_player).rekka_advance(p_player->fei.rekka_phase_1_frames, 12u, loader_facing, anim_record, object);
		return;
	case REKKA_ADVANCE_2:
		frame_word = fei(p_player).rekka_advance(p_player->fei.rekka_phase_2_frames, 22u, loader_facing, anim_record, object);
		return;
	case REKKA_LAST_ADVANCE_3:
		frame_word = fei(p_player).rekka_advance(p_player->fei.rekka_phase_3_frames, 22u, loader_facing, anim_record, object);
		return;
	case REKKA_LAST_ADVANCE_4:
		frame_word = fei(p_player).rekka_last_advance(loader_facing, anim_record, object);
		return;
	case REKKA_LAST_RECOVER:
		rekkaken_last_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, object, p_player);
		return;
	default:
		invalid_jump(fei_rekkaken_sub_8_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The last hit's fourth advance: applies the friction, counting the distance; past the fourth's the next
   variant with its recovery frames (by the strength) and the animation's next frame; before it the air
   step. Hands back the frame word the animation advance leaves (the original's D1). 'anim_record' the animation
   record the animation advance leaves (the original's A0). 'object' the projectile's object pointer (the
   original's A4). */
uint32_t fei::rekka_last_advance(uint32_t &loader_facing, uint32_t &anim_record, uint32_t &object)
{
	cycles(18);
	uint32_t frame_word = slide_distance_add(my.rekka_frames, 0u);
	const uint16_t distance = my.rekka_phase_4_frames;
	cycles((my.rekka_frames < distance) ? 34 : 36);
	if (my.rekka_frames < distance)
		rekka_air_step(frame_word, loader_facing, anim_record, object);
	else
	{
		player->state_variant += 2u;
		const uint16_t strength = my.rekkaken_strength;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((fei_rekkaken_sub_8_state_variant_6_data[strength >> 1] & 0xFFu) << 8u);
		player->anim_frames_left = 1u;
		cycles(88);
		anim::advance(player, frame_word, anim_record);
	}
	return frame_word;
}

/* The last hit's recovery: rekka_shinken_recover's code, at its own address with other charges (44 where
   it has 40, then 12 where it has 10). 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the
   sound request's pan on the way (the original's D2). */
void fei::rekkaken_last_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame != 0u)
	{
		p_player->anim_frame &= 0xFF00u;
		const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
		p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
		cycles((left != 1u) ? 42 : 44);
		if (left == 1u)
		{
			cycles(12);
			loader_facing = 0u;
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* A Rekkaken hit's motion by the strength and the hit (the tables at 0x09674C on): its velocity toward the
   facing and its four distances, the count cleared. Hands back the strength times 16. */
uint32_t fei::rekka_hit_motion_set(uint16_t hits)
{
	const uint16_t hit_x4 = (uint16_t)((uint32_t)hits << 2);
	const uint16_t row = (uint16_t)(((uint32_t)my.rekkaken_strength << 3) + hit_x4);
	player->vel_x = fei_rekka_hit_motion_set_data[row / 2u];
	player->accel_x = fei_rekka_hit_motion_set_accel_x[row / 2u];
	cycles((player->facing != FACING_LEFT) ? 116 : 114);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	const uint32_t strength_x16 = (uint16_t)((uint32_t)my.rekkaken_strength << 4);
	const uint16_t distances = (uint16_t)(hit_x4 * 2u + strength_x16);
	my.rekka_phase_1_frames = fei_rekka_hit_motion_set_rekka_phase_1_frames[distances / 2u];
	my.rekka_phase_2_frames = fei_rekka_hit_motion_set_rekka_phase_2_frames[distances / 2u];
	my.rekka_phase_3_frames = fei_rekka_hit_motion_set_rekka_phase_3_frames[distances / 2u];
	my.rekka_phase_4_frames = fei_rekka_hit_motion_set_rekka_phase_4_frames[distances / 2u];
	my.rekka_frames = 0u;
	cycles(158);
	return strength_x16;
}

/* Every fifth frame (timer counting down from 5), launches the projectile whose variant alternates 8 and
   6 (type). 'launched_variant' the variant of the projectile launched (the original's D2).
   'kept_pointer' the value the projectile launch keeps (the original's A4). */
void fei::projectile_fire_periodic(uint8_t &timer, uint8_t &type, uint32_t &launched_variant, uint32_t &new_free_sp, uint32_t &p_object)
{
	cycles((timer != 0u) ? 22 : 20);
	if (timer == 0u)
	{
		timer = 5u;
		const uint32_t variant = type;
		type = 6u;
		cycles((variant == 8u) ? 66 : 64);
		if (variant != 8u)
		{
			type = 8u;
			cycles(16);
		}
		cycles(12);
		projectile_launch((uint8_t)variant, player, new_free_sp, p_object);
		launched_variant = variant;
		return;
	}
	timer--;
	cycles(32);
}

/* The Shien Kyaku by its substate (0x096824): outside the hit freeze; during it counts the freeze down. 'frame_word'
   the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4). */
void fei::shien_kyaku(uint16_t special_id, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_shien_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHIEN_START:
		fei(p_player).shien_kyaku_start(substate, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHIEN_TAKEOFF:
		fei(p_player).shien_kyaku_takeoff(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHIEN_RISE:
		fei(p_player).shien_kyaku_rise(false, frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case SHIEN_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, sound_pan, third, anim_record, kept_pointer);    /* (the original has its own copy) */
		return;
	case SHIEN_RECOVER:
		anim::high_byte_advance_or_neutral(frame_word, sound_pan, third, hit_offset_x, anim_record, kept_pointer, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(fei_shien_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shien Kyaku's start: its motion from the tables by 'substate_word' (its low byte the strength), its animation
   (group 0x50, by the strength) and its voice. 'substate_word' the substate word whose high byte the index keeps
   (the original's D0). 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the
   way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). */
void fei::shien_kyaku_start(uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint32_t row = (substate_word & ~0xFFu) | my.shien_kyaku_strength;
	player->vel_x = fei_shien_kyaku_start_vel_x[(int16_t)row / 2];
	player->vel_y = fei_shien_kyaku_start_vel_y[(int16_t)row / 2];
	player->accel_x = fei_shien_kyaku_start_accel_x[(int16_t)row / 2];
	player->accel_y = fei_shien_kyaku_start_accel_y[(int16_t)row / 2];
	uint32_t anim_index = row >> 1;
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(146);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x17600A0u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The Shien Kyaku's takeoff (the computer's too): advances the animation with the player's trail; at its
   flag airborne, with the kick's sound. 'frame_word' the value the trail and the sound request keep (the original's
   D1). 'kept_pointer' the value the sound request keeps (the original's A4). */
void fei::shien_kyaku_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(20);
	spawn_player_trail_50(player, anim_record, kept_pointer);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->air_state = 1u;
	frame_word = 0x12B005Bu;
	cycles(70);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* The Shien Kyaku's rise (the computer's too): advances the animation with the player's trail; at the top
   with the animation's flag, the fall's animation (group 0x50, 3 on: the player's by the strength); else
   no motion back, and the friction toward the facing. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'anim_record' the animation record the animation advance
   leaves (the original's A0). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). */
void fei::shien_kyaku_rise(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(20);
	spawn_player_trail_50(player, anim_record, anim_loader);
	cycles((int16_t)player->vel_y > 0 ? 22 : 20);
	if ((int16_t)player->vel_y <= 0)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			player->substate += 2u;
			cycles(34);
			apply_friction(player);
			uint32_t anim_index = 3u;
			if (!cpu)
				anim_index = (uint8_t)((my.shien_kyaku_strength >> 1) + 3u);
			frame_word = 0x50u;
			bool negative = false;
			cycles(cpu ? 18 : 42);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles((int16_t)player->vel_x > 0 ? 22 : 20);
	if ((int16_t)player->vel_x <= 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(32);
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(50);
	apply_friction(player);
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(48);
}

/* The win pose (thrown_ko's row of char_dispatch_g_substate5) by its variant (0x09692E): the pose's start
   and steps, and the final win's. 'selector' the dispatch word whose high byte the index keeps (the original's D0).
   'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's
   D1). */
void fei::win_pose(uint16_t selector, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint16_t variant = (uint16_t)((selector & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, fei_long_substate5_g_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case WIN_POSE_START:
		fei_win_pose_start(frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case WIN_POSE_STEP:
		fei_win_pose_step(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case WIN_POSE_FINAL:
		win_pose_final(variant, frame_word, sound_pan, anim_record, kept_pointer);
		return;
	default:
		invalid_jump(fei_long_substate5_g_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The final win by its step (0x0969EA): the effect spawned, the leap off and its landing, the flip and
   its landing, then the pose's animation. Only the low word of 'anim_word' and the low byte of 'loader_facing'
   take what the steps leave. 'anim_word' the advance's frame word, or the group of the animation started (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way
   (the original's D2). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void fei::win_pose_final(uint16_t variant, uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing_low = loader_facing;

	const uint32_t step = (variant & ~0xFFu) | my.final_win_step;
	uint32_t frame_low = feilong_final_win_dispatch_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FINAL_WIN_SPAWN:
		win_pose_final_spawn(frame_low, facing_low, anim_record, anim_loader);
		break;
	case FINAL_WIN_LEAP:
		win_pose_final_leap(frame_low, facing_low, anim_loader, anim_record);
		break;
	case FINAL_WIN_LAND:
		anim_loader = win_pose_final_land(false, frame_low, facing_low, anim_record);
		break;
	case FINAL_WIN_FLIP:
		win_pose_final_flip(frame_low, facing_low, anim_loader, anim_record);
		break;
	case FINAL_WIN_FLIP_LAND:
		anim_loader = win_pose_final_land(true, frame_low, facing_low, anim_record);
		break;
	case FINAL_WIN_POSE:
		{ uint32_t spare_record = 0; anim::advance_keep_frame_word(player, frame_low, anim_record); }    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(feilong_final_win_dispatch_table_ADDRESS + (int16_t)frame_low);
	}
	set_low_word(anim_word, frame_low);
	set_low_byte(loader_facing, facing_low);
}

/* The final win's start: the scene cue cleared, facing the screen's middle (0xC0 across the screen), the
   effect object 0x25 (variant 0x11) spawned facing the other way and owned by the player (its address in
   the long before the player's owner), the speed select timer 0x3C and the pose's animation (group 0x4E,
   0). p_object hands back set_animation's A4. 'anim_group' the pose's animation group, in its low byte (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_record' the
   animation record the loader leaves (the original's A0). */
void fei::win_pose_final_spawn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> effect = p_object;

	my.final_win_step += 2u;
	scene_cue = 0u;
	player->facing = FACING_LEFT;
	player->facing_latch = 0u;
	const uint16_t middle = (uint16_t)(screen_x + 0xC0u);
	cycles((int16_t)middle < (int16_t)player->pos_x ? 106 : 104);
	if ((int16_t)player->pos_x <= (int16_t)middle)
	{
		player->facing = FACING_RIGHT;
		player->facing_latch = 1u;
		cycles(32);
	}
	cycles(18);
	uint32_t new_free_sp = 0;
	bool none = false;
	obj8_alloc(new_free_sp, effect.address, none);
	cycles(none ? 10 : 8);
	if (!none)
	{
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 0x11u;
		effect->spawn_param = 0u;
		effect->facing = player->facing;
		effect->facing ^= 1u;
		const uint32_t owner = address_of(player);
		effect->owner = (uint16_t)(owner >> 16u);
		effect->owner_low = (uint16_t)owner;
		AT32(player->owner, -2) = address_of(effect);
		cycles(136);
	}
	player->speed_select_timer = 0x3Cu;
	uint32_t anim_index = 0u;
	set_low_byte(anim_group, 0x4Eu);
	ram_ptr<struct object> spawned;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, spawned.address, negative);
	p_object = spawned;
}

/* The final win's leap: at the scene's cue, off the screen's edge clamp, the leap's motion, the effect's
   +0x46 set and the leap's animation (group 8, 1); till then advances the animation. 'anim_word' the advance's frame
   word, or the group of the animation started (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void fei::win_pose_final_leap(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles((scene_cue == 0u) ? 22 : 20);
	if (scene_cue == 0u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
		return;
	}
	my.final_win_step += 2u;
	player->edge_clamp_off = 1u;
	player->vel_x = 0x200;
	player->vel_y = 0x3A0;
	player->accel_x = 2;
	player->accel_y = 0x28;
	mem_write8(AT32(player->owner, -2) + 0x46u, 1u);
	anim_word = 8u;
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(150);
	set_animation(player, anim_index, anim_word, loader_facing, anim_record, anim_loader, negative);
}

/* A final win landing (after the leap, or flipped: after the flip): the friction applied plainly facing
   left (after the flip facing right), else with the motion turned round for it; falling onto the floor,
   the landing's animation (group 0xA, 0); else advances the animation. Hands back the animation loader
   set_animation leaves, 0 where it does not run (the original's A4). 'anim_word' the floor's gap, the advance's
   frame word or the group started (the original's D1). 'loader_facing' the low byte the animation's loader leaves
   (the original's D2). */
uint32_t fei::win_pose_final_land(bool flipped, uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	const bool plain = flipped ? (player->facing != FACING_LEFT) : (player->facing == FACING_LEFT);
	cycles(plain ? 22 : 20);
	if (plain)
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
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t clamped = 0, spare_word = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, clamped, anim_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			my.final_win_step += 2u;
			uint32_t anim_group = 0xAu;
			uint32_t anim_index = 0u;
			bool negative = false;
			cycles(38);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			set_low_word(anim_word, anim_group);
			return anim_loader;
		}
	}
	cycles(10);
	anim::advance(player, anim_word, anim_record);
	return anim_loader;
}

/* The final win's flip: advances the animation; past its end turns round with the flip's motion and its
   animation (group 8, 1). 'anim_word' the advance's frame word, or the group of the animation started (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). */
void fei::win_pose_final_flip(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, anim_word, anim_record);
	const uint8_t end = (uint8_t)(player->anim_frame >> 8u);
	cycles((int8_t)end >= 0 ? 22 : 20);
	if ((int8_t)end >= 0)
	{
		cycles(16);
		return;
	}
	my.final_win_step += 2u;
	player->facing ^= 1u;
	player->vel_x = 0x400;
	player->vel_y = 0x740;
	player->accel_x = 5;
	player->accel_y = 0x50;
	set_low_byte(anim_word, 8u);
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(122);
	set_animation(player, anim_index, anim_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's normal state (0x0B5EF0, cpu_ai's entry): outside the hit freeze runs it; during it
   counts the freeze down, noting a hit landed (cpu_hit_landed) but at its last frame. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'hit_offset_x' the hit
   effect's x offset handed to the hit helpers (the original's D4). 'anim_loader' the animation loader set_animation
   leaves, the sound request's kept value on the way (the original's A4). */
void fei::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		cpu_dispatch(char_x4, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t left = p_player->hitfreeze_counter;
	p_player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		p_player->fei.cpu_hit_landed = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The computer's normal or special move: without cpu_move_mode by the action mode (0x0B5F18), with it by
   the action phase (0x0B6556: the special moves). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). */
void fei::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, fei_cpu_dispatch_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_JUMP:
			cpu_air_throw(action_mode, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case ACTION_STAND:
			cpu_stand_normal(action_mode, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(action_mode, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(fei_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, fei_cpu_dispatch_table_2[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case CPU_REKKU_KYAKU:
		fei_cpu_rekku_kyaku(move, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_REKKA_SHINKEN:
		cpu_rekka_shinken(move, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_REKKAKEN:
		cpu_rekkaken(move, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_SHIEN_KYAKU:
	case CPU_SHIEN_KYAKU_2:
		cpu_shien_kyaku(move, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air throw by its substate (0x0B5F2A). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'anim_record' the animation record the animation
   advance leaves (the original's A0). 'anim_loader' the animation loader set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void fei::cpu_air_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		anim_loader = fei(p_player).cpu_air_throw_start(frame_word, loader_facing, anim_record);
		return;
	case AIR_THROW_FALL:
		fei(p_player).cpu_air_throw_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_HIT:
		fei(p_player).throw_hit(frame_word, loader_facing, damage, anim_loader, anim_record);
		return;
	case AIR_THROW_RECOVER:
		cpu_air_throw_recover(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's air throw's start: its special flagged, 8 frames of hit freeze, facing the way it moves
   across, and the throw's animation (group 0x4A, 6). 'group_out' the animation group started, in its low word (the
   original's D1). */
uint32_t fei::cpu_air_throw_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->hitfreeze_counter = 8u;
	const uint16_t vel_x = player->vel_x;
	/* the speed's sign, also set_animation's negative flag below */
	bool negative = (int16_t)vel_x < 0;
	cycles((vel_x == 0u) ? 70 : 68);
	if (vel_x != 0u)
	{
		cycles(negative ? 10 : 8);
		if (negative)
		{
			player->facing = FACING_LEFT;
			cycles(16);
		}
		else
		{
			player->facing = FACING_RIGHT;
			cycles(26);
		}
	}
	uint32_t anim_group = 0x4Au;
	uint32_t anim_index = 6u;
	uint32_t anim_loader = 0;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The computer's air throw's fall, the opponent held: until it lands, advances at frame 0, places the
   player by the opponent and applies the friction; on landing its defense flag cleared, the landing sound
   and the animation's next frame. 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). 'anim_record' the animation record the animation advance leaves (the
   original's A0). */
void fei::cpu_air_throw_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool aloft = (int16_t)player->vel_y >= 0;
	if (!aloft)
	{
		uint32_t clamped = 0, spare_word = 0;
		cycles(18);
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 8);
	}
	if (aloft)
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			uint32_t discarded_record = 0;
			cycles(18);
			anim::advance(player, frame_word, discarded_record);
		}
		cycles(18);
		cpu_player_place_from_opponent_frame(player, frame_word, anim_record);
		cycles(10);
		apply_friction(player);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->ai_defense_flag = 0u;
	frame_word = 0x17700A1u;
	cycles(78);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's air throw's recovery: advances the animation; past its end its special over, and its
   next pick. 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the
   original's D2). */
void fei::cpu_air_throw_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->cpu_special_active = 0u;
	cycles(26);
	loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The computer's standing normal by the action phase (0x0B5FD6). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, fei_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (0x0B5FE6). 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). */
void fei::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, fei_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_light_normal(false, strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium_or_heavy(false, strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_medium_or_heavy(true, strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch or (kick) kick by its substate (0x0B5FF8 or 0x0B6178): its start,
   then its run. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
void fei::cpu_light_normal(bool kick, uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, (kick ? fei_rekkaken_last_hit_table : fei_cpu_light_normal_table)[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		if (kick)
			anim_loader = fei(p_player).cpu_light_normal_start(0x18u, 0x44u, 18u, frame_word, loader_facing, third, anim_record);
		else
			anim_loader = fei(p_player).cpu_light_normal_start(0x2Au, 0x42u, 14u, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump((kick ? fei_rekkaken_last_hit_table_ADDRESS : fei_cpu_light_normal_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* The computer's standing light normal's start: its far step, or the near one within reach of the
   opponent, its animation (anim_group) and its sound (the charge before it sound_cycles: sagat's and
   deejay's copies of this code have the punch's and the kick's). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'third' the sound request's third longword
   (the original's D3). */
uint32_t fei::cpu_light_normal_start(uint16_t reach, uint8_t anim_group, uint32_t sound_cycles, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->action_step = STEP_LIGHT_FAR;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 58 : 56);
	if (x_gap < reach)
	{
		player->action_step = STEP_LIGHT_NEAR;
		cycles(16);
	}
	set_low_word(frame_word, anim_group);
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	cycles(sound_cycles);
	sound_req_variant(0u, player, frame_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's standing medium or heavy punch by its substate (0x0B6032 or 0x0B6090): its start, its
   run, and its throw's turn, hit and recovery. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'overlap_flag' the overlap flag handed to the hit helpers
   (the original's D4). */
void fei::cpu_punch_medium_or_heavy(bool heavy, uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, (heavy ? fei_cpu_stand_punch_heavy_table : fei_cpu_punch_medium_or_heavy_table)[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		fei(p_player).cpu_punch_start(heavy, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_START:
		player_methods(p_player).fei_cpu_punch_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_THROW_HIT:
		fei(p_player).cpu_punch_throw_hit(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_RECOVER:
		cpu_punch_throw_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump((heavy ? fei_cpu_stand_punch_heavy_table_ADDRESS : fei_cpu_punch_medium_or_heavy_table_ADDRESS) + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy punch's start: with throw_try the throw tried first (its turn
   when it takes); else the far step or the near one within reach (0x1D, the heavy's 0x35), its animation
   (group 0x42) and its sound (the heavy near one's 0x17600A0). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_record' the animation record the
   animation advance leaves (the original's A0). 'anim_loader' the animation loader set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void fei::cpu_punch_start(bool heavy, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool none = false;
		uint32_t throw_kind = 0u;
		cycles(22);
		throw_attempt_grounded(throw_kind, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, none);
		cycles(none ? 10 : 8);
		if (!none)
		{
			player->substate = CPU_THROW_START;
			player->action_step = STEP_THROW;
			cycles(42);
			fei_cpu_punch_throw_turn(frame_word, loader_facing, anim_record, anim_loader);
			return;
		}
	}
	const uint8_t far_step = heavy ? STEP_HEAVY_FAR : STEP_MEDIUM_FAR;
	const uint16_t reach = heavy ? 0x35u : 0x1Du;
	player->substate += 2u;
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 58 : 56);
	if (x_gap < reach)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	set_low_word(frame_word, 0x42u);
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	if (heavy)
	{
		cycles((player->action_step == STEP_HEAVY_NEAR) ? 26 : 24);
		if (player->action_step == STEP_HEAVY_NEAR)
		{
			frame_word = 0x17600A0u;
			cycles(22);
			sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(14);
	sound_req_variant(heavy ? 2u : 1u, player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's punch throw's hold: advances the animation; at the frame flag 0x21 the slam's sound; at
   others the opponent held by the player, on the ground; at the animation's last, hit 0xB on the opponent
   by the player's facing. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on
   the way) (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'anim_record' the animation
   record the animation advance leaves (the original's A0). 'effect_object' the hit effect's object (the original's
   A4). */
void fei::cpu_punch_throw_hit(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t flag = (uint8_t)player->anim_frame;
	cycles((int8_t)flag >= 0 ? 22 : 20);
	if ((int8_t)flag >= 0)
	{
		cycles((flag == 0u) ? 10 : 8);
		if (flag != 0u)
		{
			cycles((flag != 0x21u) ? 26 : 24);
			if (flag == 0x21u)
			{
				player->anim_frame &= 0xFF00u;
				frame_word = 0x17700A1u;
				cycles(38);
				sound_req_player_saved(player, frame_word, sound_pan, third, effect_object);
				return;
			}
			cycles(18);
			cpu_player_place_from_opponent_frame(player, frame_word, anim_record);
			player->pos_y = stage_ground_y;
			cycles(20);
		}
		cycles(16);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	sound_pan = 0xBu;
	cycles(46);
	hit_apply(0u, frame_word, sound_pan, damage, anim_record, effect_object);
}

/* The computer's punch throw's recovery: at the animation's high byte flag its next pick; till then
   advances the animation. 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the
   way (the original's D2). */
void fei::cpu_punch_throw_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)(p_player->anim_frame >> 8u) == 0u) ? 22 : 20);
	if ((uint8_t)(p_player->anim_frame >> 8u) == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The computer's standing kick by its strength (0x0B6166). 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). */
void fei::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, fei_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_light_normal(true, strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium kick by its substate (0x0B61B4): its start and run, its kick throw, and
   its hop kick. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the original's
   A4). */
void fei::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		fei(p_player).cpu_kick_start(false, frame_word, sound_pan, third, damage, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_START:
		anim_loader = player_methods(p_player).fei_cpu_kick_throw_turn(frame_word, sound_pan, anim_record);
		return;
	case CPU_KICK_THROW_HOLD:
		fei(p_player).cpu_kick_throw_hold(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HIT:
		fei(p_player).kick_throw_hit(frame_word, sound_pan, damage, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_RECOVER:
		cpu_kick_throw_recover(frame_word, sound_pan, third, damage, anim_record, anim_loader, p_player);
		return;
	case CPU_HOP_START:
		fei(p_player).cpu_hop_kick_start(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_HOP_TAKEOFF:
		fei(p_player).hop_kick_takeoff(p_player->ai_attack_setup, frame_word, sound_pan, third, anim_loader, anim_record);
		return;
	case CPU_HOP_AIR:
		set_low_word(frame_word, fei(p_player).hop_kick_air(frame_word, anim_record));
		return;
	case CPU_HOP_LAND:
		fei(p_player).cpu_hop_kick_land(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_HOP_RECOVER:
		cpu_advance_or_pick(frame_word, sound_pan, third, damage, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, sound_pan, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy kick's start: with throw_try the kick throw tried first (its
   turn when it takes, else the hop kick, the heavy's leap kick); else the far step or the near one within
   reach (0x24, the heavy's 0x28), its animation (group 0x44) and its sound. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). 'anim_record' the animation
   record the animation advance leaves (the original's A0). 'anim_loader' the animation loader set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
void fei::cpu_kick_start(bool heavy, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		const uint8_t far_step = heavy ? STEP_HEAVY_FAR : STEP_MEDIUM_FAR;
		const uint16_t reach = heavy ? 0x28u : 0x24u;
		player->substate += 2u;
		player->action_step = far_step;
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= reach) ? 58 : 56);
		if (x_gap < reach)
		{
			player->action_step = far_step - 1u;
			cycles(16);
		}
		set_low_word(frame_word, 0x44u);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(heavy ? 2u : 1u, player, frame_word, loader_facing, third, anim_loader);
		return;
	}
	bool none = false;
	uint32_t throw_kind = 1u;
	cycles(22);
	throw_attempt_grounded(throw_kind, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, none);
	cycles(none ? 10 : 8);
	if (none)
	{
		player->substate = heavy ? (uint8_t)CPU_LEAP_START : (uint8_t)CPU_HOP_START;
		player->action_step = heavy ? STEP_LEAP_KICK : STEP_HOP_KICK;
		cycles(42);
		if (heavy)
			cpu_leap_kick_start(frame_word, loader_facing, anim_record, anim_loader);
		else
			cpu_hop_kick_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	player->substate = CPU_KICK_THROW_START;
	player->action_step = STEP_THROW;
	cycles(42);
	anim_loader = fei_cpu_kick_throw_turn(frame_word, loader_facing, anim_record);
}

/* The computer's standing heavy kick by its substate (0x0B622E): its start and run, its kick throw, and
   its leap kick. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the
   way (the original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw
   attempt's reach word (the original's D4). 'anim_loader' the animation loader set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void fei::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		fei(p_player).cpu_kick_start(true, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_START:
		anim_loader = player_methods(p_player).fei_cpu_kick_throw_turn(frame_word, loader_facing, anim_record);
		return;
	case CPU_KICK_THROW_HOLD:
		fei(p_player).cpu_kick_throw_hold(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_HIT:
		fei(p_player).kick_throw_hit(frame_word, loader_facing, throw_reach, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_RECOVER:
		cpu_kick_throw_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_LEAP_START:
		fei(p_player).cpu_leap_kick_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_LEAP_STEP:
		set_low_word(frame_word, fei(p_player).leap_kick_step(frame_word, anim_record));
		return;
	case CPU_LEAP_AIR:
		fei(p_player).leap_kick_air(frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	case CPU_LEAP_RECOVER:
		leap_kick_recover(true, frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's kick throw's hold: advances the animation; at its flag the throw's sound; the opponent
   held by the player. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the
   way) (the original's D1). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::cpu_kick_throw_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	uint32_t discarded_record = 0;
	cycles(18);
	anim::advance(player, frame_word, discarded_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->anim_frame &= 0xFF00u;
		frame_word = 0x17700A1u;
		cycles(62);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	cpu_player_place_from_opponent_frame(player, frame_word, anim_record);
}

/* The computer's kick throw's recovery: at the animation's high byte flag its next pick; till then
   advances the animation. 'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the
   way (the original's D2). */
void fei::cpu_kick_throw_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)(p_player->anim_frame >> 8u) != 0u) ? 22 : 24);
	if ((uint8_t)(p_player->anim_frame >> 8u) != 0u)
		loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
	else
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	}
}

/* Places the player opposite its opponent (place_from_opponent_frame's code, with Fei's table
   word): the frame's origin (by the opponent's character and +0x10 of the animation record) negated and
   added to the opponent's position. p_player hands back the opponent. 'placed_y' the player's new height, in its low
   word (the original's D1). */
void fei::cpu_player_place_from_opponent_frame(ram_ptr<struct player> player_2, uint32_t &placed_y, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player_2->opponent);
	const uint32_t table = fei_cpu_player_place_from_opponent_frame_data_2;
	const uint32_t origins = table + (int16_t)mem_read16(table + (int16_t)((int8_t)opponent->character * 2u));
	const uint16_t pose_x8 = (uint16_t)((uint32_t)ANIM_RECORD(player_2->anim_ptr)->held_pose << 3);
	uint16_t origin_x = mem_read16(origins + pose_x8);
	cycles((player_2->facing == FACING_LEFT) ? 166 : 164);
	if (player_2->facing != FACING_LEFT)
	{
		origin_x = (uint16_t)(0u - origin_x);
		cycles(4);
	}
	player_2->pos_x = 0u - (origin_x - opponent->pos_x);
	const uint16_t pos_y = (uint16_t)(0u - (mem_read16(origins + 2u + pose_x8) - opponent->pos_y));
	player_2->pos_y = pos_y;
	cycles(86);
	set_low_word(placed_y, pos_y);
	p_player = opponent;
}

/* The computer's hop kick's start: its animation (group 0x44, the action step), and its takeoff at
   once. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation record
   the animation advance leaves (the original's A0). */
void fei::cpu_hop_kick_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	frame_word = 0x44u;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	hop_kick_takeoff(player->ai_attack_setup, frame_word, loader_facing, third, anim_loader, anim_record);
}

/* The computer's hop kick's landing: applies the friction; falling onto the floor, no vertical motion,
   with the landing sound, on the ground and the animation's next frame. 'frame_word' the frame word the animation
   advance leaves (the dispatch table's entry on the way) (the original's D1). */
void fei::cpu_hop_kick_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t clamped = 0, spare_word = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			player->substate += 2u;
			player->vel_y = 0;
			player->accel_y = 0;
			cycles(66);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The computer's leap kick's start: its animation (group 0x44, the action step), and its first step at
   once. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::cpu_leap_kick_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	frame_word = 0x44u;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, leap_kick_step(frame_word, anim_record));
}

/* The computer's crouching normal by its substate (0x0B64EA): its start, then its run. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'third' the sound
   request's third longword (the original's D3). 'anim_record' the animation record the animation advance leaves (the
   original's A0). */
void fei::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_crouch_normal_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		fei(p_player).cpu_crouch_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching normal's start: its step by the strength, its sound, its animation (group 0x46,
   the kick's 0x48) and the animation's first frame. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'third' the sound request's third longword (the original's
   D3). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::cpu_crouch_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	set_low_byte(frame_word, player->action_anim_sel);
	set_low_byte(frame_word, (uint8_t)frame_word >> 1);
	player->action_step = frame_word;
	cycles(74);
	sound_req_variant((uint8_t)frame_word, player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x46u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 26 : 24);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x48u;
		cycles(4);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	frame_word = anim_group;
	anim::advance(player, frame_word, anim_record);
}

/* The computer's normal's run: past the animation's end its next pick; at a frame flag with the
   projectile gate passed, back to substate 0 and, past the stand checks, its next normal at once (else the
   neutral pose's handler); else the animation advanced. 'third' the sound request's third longword (the original's
   D3). 'anim_record' the animation record the animation advance leaves (the original's A0). */
void fei::cpu_normal_animate(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		loader_facing = fei_cpu_neutral_pick(frame_slot, third, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	bool zero = false;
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
	uint32_t char_x4 = 0;
	cycles(36);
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

/* The computer's Rekku Kyaku's start (cpu_characters' fei_cpu_rekku_kyaku): 5 super meter, its animation
   (group 0x56, by the strength). 'group_out' the animation group started, in its low word (the original's D1). */
uint32_t fei::cpu_rekku_kyaku_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The computer's Rekku Kyaku's takeoff (cpu_characters'): rekku_kyaku_leap by its strength (action_anim_sel)
   with its own tables (0x0B65E0). */
void fei::cpu_rekku_kyaku_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	rekku_kyaku_leap(player->action_anim_sel, fei_cpu_phase_4_sub_2_data, fei_cpu_phase_4_takeoff_accel_x,
		fei_cpu_phase_4_takeoff_vel_y, fei_cpu_phase_4_takeoff_accel_y, frame_word, sound_pan, sound_third, anim_record, anim_loader);
}

/* The Rekku Kyaku's rise (the computer's, cpu_characters', and the player's): applies the friction; once
   falling the next substate and the animation's next frame, else advances it at a frame flag. 'frame_word' the frame
   word of the record the advance left (the original's D1). 'anim_record' the animation record the advance went on to
   (the original's A0). */
void fei::rekku_kyaku_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Rekku Kyaku's fall (the computer's, cpu_characters', and the player's): applies the friction;
   falling onto the floor, on the ground, the animation's next frame and the landing sound; else advances
   the animation at frame 0. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on
   the way) (the original's D1). */
void fei::rekku_kyaku_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t clamped = 0, spare_word = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, clamped, frame_word, aloft);
		cycles(aloft ? 10 : 8);
		if (!aloft)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(66);
			anim::advance(player, frame_word, anim_record);
			cycles(10);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(16);
}

/* Advances the animation; past its end the computer's next pick (anim_advance_or_cpu_pick's code, with
   Fei's pick; cpu_characters' Rekku Kyaku recovery, the hop kick's and the Shien Kyaku's, which the original has
   at its own address as anim_high_byte_advance_or_cpu_pick's code). 'loader_facing' the low byte the animation's
   loader leaves, the sound request's pan on the way (the original's D2). */
void fei::cpu_advance_or_pick(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The computer's Rekka Shinken by its substate (0x0B6668): the player's code with its own counters. 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). */
void fei::cpu_rekka_shinken(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_phase_6_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHINKEN_START:
	case SHINKEN_FREEZE:
	case SHINKEN_DASH:
	case SHINKEN_SLIDE_1:
	case SHINKEN_PUNCH_2:
	case SHINKEN_SLIDE_2:
	case SHINKEN_PUNCH_3:
	case SHINKEN_SLIDE_3:
	case SHINKEN_PUNCH_4:
	case SHINKEN_SLIDE_4:
	case SHINKEN_PUNCH_5:
	case SHINKEN_SLIDE_5:
	case SHINKEN_SLIDE_6:
	case SHINKEN_RECOVER:
		rekka_shinken_step(true, (uint8_t)substate, frame_word, loader_facing, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(fei_cpu_phase_6_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Rekkaken by its substate (0x0B68C6). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'third' the sound request's third longword (the original's
   D3). */
void fei::cpu_rekkaken(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_rekkaken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case REKKA_START:
		fei(p_player).cpu_rekkaken_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case REKKA_FIRST_HIT:
		fei(p_player).cpu_rekkaken_first_hit(frame_word, anim_record);
		return;
	case REKKA_HIT_1:
		cpu_rekkaken_hit(fei_cpu_rekkaken_hit_table, fei_cpu_rekkaken_hit_table_ADDRESS, substate, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_2:
		cpu_rekkaken_hit(fei_cpu_rekkaken_hit_2_table, fei_cpu_rekkaken_hit_2_table_ADDRESS, substate, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_3:
		cpu_rekkaken_last_hit(substate, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_rekkaken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Rekkaken's start: 4 super meter, no vertical motion, the projectile's timer 5 and type 8;
   rekka_phase_3_frames' bytes cleared, the long in the four rekku_kyaku bytes the address of the player's
   +0xB2 (cpu_rekka_chain reads through it), cpu_move_variant's two low bits in rekka_shinken_frames'
   bytes, the long in the four bytes from rekka_anim_offset the address of +0xAC, and rekka_phase_4_frames'
   bytes from the table by cpu_move_operand4's nibbles; its animation (group 0x52, by the strength) and its
   voice. (The fields' names are the player's moves': the computer uses the bytes for its own.) 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void fei::cpu_rekkaken_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(4u);
	player->vel_y = 0;
	player->accel_y = 0;
	my.attack_button_low = 5u;
	my.attack_button_high = 8u;
	my.rekka_phase_3_frames &= 0xFFu;
	my.rekka_phase_3_frames &= 0xFF00u;
	const uint32_t strengths = address_of(player) + 0xB2u;
	my.rekku_kyaku_motion_step = (uint8_t)(strengths >> 24u);
	my.rekku_kyaku_motion_window = (uint8_t)(strengths >> 16u);
	my.rekku_kyaku_press_window = (uint8_t)(strengths >> 8u);
	my.rekku_kyaku_strength = (uint8_t)strengths;
	const uint8_t variant_bits = (uint8_t)(player->cpu_move_variant & 3u);
	my.rekka_shinken_frames &= 0xFFu;
	const bool bit_0 = (variant_bits & 1u) != 0u;
	cycles(!bit_0 ? 174 : 172);
	if (bit_0)
	{
		my.rekka_shinken_frames = (my.rekka_shinken_frames & 0xFFu) | 0x100u;
		my.rekka_shinken_frames &= 0xFF00u;
		const bool bit_1 = (variant_bits & 2u) != 0u;
		cycles(!bit_1 ? 50 : 48);
		if (bit_1)
		{
			my.rekka_shinken_frames = (my.rekka_shinken_frames & 0xFF00u) | 0x1u;
			cycles(16);
		}
	}
	const uint32_t anim_sels = address_of(player) + 0xACu;
	my.rekka_anim_offset = (uint8_t)(anim_sels >> 24u);
	my.rekka_hits = (uint8_t)(anim_sels >> 16u);
	my.rekka_shinken_motion_step = (uint8_t)(anim_sels >> 8u);
	my.rekka_shinken_motion_window = (uint8_t)anim_sels;
	my.rekka_phase_4_frames &= 0xFFu;
	my.rekka_phase_4_frames &= 0xFF00u;
	const uint16_t operand = player->cpu_move_operand4;
	cycles((operand == 0u) ? 78 : 76);
	if (operand != 0u)
	{
		my.rekka_phase_4_frames = (my.rekka_phase_4_frames & 0xFF00u) | (fei_cpu_punch_start_data[operand & 0xFu] & 0xFFu);
		my.rekka_phase_4_frames = (my.rekka_phase_4_frames & 0xFFu) | ((fei_cpu_punch_start_data[(operand & 0xF0u) >> 4] & 0xFFu) << 8u);
		cycles(78);
	}
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x52u;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x174009Eu;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's Rekkaken's first hit: at the animation's high byte 0, its motion by its strength; till
   then advances the animation. 'frame_word' the advance's frame word, or 0 after the hit's motion (the original's
   D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void fei::cpu_rekkaken_first_hit(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	cycles(46);
	frame_word = cpu_rekka_hit_motion_set();
}

/* A computer's Rekkaken hit but the last by its variant (its table, 0x0B6992 or 0x0B6A3A, leads to the
   same code): its two advances, the chain, the recovery. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'sound_third' the sound request's third longword
   (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_record' the animation record the animation advance leaves (the original's A0). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void fei::cpu_rekkaken_hit(const uint16_t *table, uint32_t table_address, uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
	{
		uint32_t kept_pointer = 0;
		frame_word = fei(p_player).cpu_rekka_advance_first(loader_facing, anim_record, anim_loader);
		return;
	}
	case REKKA_ADVANCE_2:
	{
		uint32_t kept_pointer = 0;
		frame_word = fei(p_player).cpu_rekka_advance(p_player->fei.rekka_frames, loader_facing, anim_record, anim_loader);
		return;
	}
	case REKKA_CHAIN:
		anim_record = fei(p_player).cpu_rekka_chain(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case REKKA_RECOVER:
		cpu_rekka_recover(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The computer's first advance of a hit: applies the friction, counting the distance (the word in
   rekka_chain_step and _window); past its limit (the word in rekka_chain_strength and _ready) the next
   variant with the count cleared and the animation's next frame; and the projectile fired
   periodically. 'frame_word' the variant of the projectile launched (the original's D1). 'launched_variant' the
   value the projectile launch keeps (the original's D2). 'kept_pointer' the value the sound request keeps (the
   original's A4). */
uint32_t fei::cpu_rekka_advance_first(uint32_t &launched_variant, uint32_t &anim_record, uint32_t &p_object)
{
	uint32_t frame_word = 0;
	cycles(18);
	frame_word = cpu_slide_distance_add(0u);
	const uint16_t limit = (uint16_t)(((uint32_t)my.rekka_chain_strength << 8u) | my.rekka_chain_ready);
	const uint16_t moved = (uint16_t)(((uint32_t)my.rekka_chain_step << 8u) | my.rekka_chain_window);
	cycles((moved < limit) ? 34 : 32);
	if (limit <= moved)
	{
		player->state_variant += 2u;
		my.rekka_chain_step = 0u;
		my.rekka_chain_window = 0u;
		player->anim_frames_left = 1u;
		cycles(66);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(10);
	projectile_fire_periodic(my.attack_button_low, my.attack_button_high, launched_variant, anim_record, p_object);
	return frame_word;
}

/* A computer's advance past the first: the same with limit (rekka_frames, or the last hit's
   rekka_phase_1_frames) read first. 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). 'launched_variant' the variant of the projectile launched (the original's
   D2). 'kept_pointer' the value the sound request keeps (the original's A4). */
uint32_t fei::cpu_rekka_advance(const uint16_t &limit, uint32_t &launched_variant, uint32_t &anim_record, uint32_t &p_object)
{
	uint32_t frame_word = 0;
	cycles(18);
	frame_word = cpu_slide_distance_add(0u);
	const uint16_t distance = limit;
	cycles(22);
	const uint16_t moved = (uint16_t)(((uint32_t)my.rekka_chain_step << 8u) | my.rekka_chain_window);
	cycles((moved < distance) ? 22 : 20);
	if (distance <= moved)
	{
		player->state_variant += 2u;
		my.rekka_chain_step = 0u;
		my.rekka_chain_window = 0u;
		player->anim_frames_left = 1u;
		cycles(66);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(10);
	projectile_fire_periodic(my.attack_button_low, my.attack_button_high, launched_variant, anim_record, p_object);
	return frame_word;
}

/* The computer's chain: with no round winner and the byte at the long in the four rekku_kyaku bytes not
   0, its next hit: that long moved on, action_anim_sel read at the long in the four bytes from
   rekka_anim_offset (moved on too), rekka_phase_3_frames' low byte counted up, the hit's motion, its
   animation (group 0x52, rekka_phase_3_frames' high byte 3 on per hit) and its voice; else applies the
   friction, counting the distance, and past rekka_phase_1_frames the next variant, before it the
   projectile fired periodically. A0 hands back the long read last. 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'chain_cursor' the chain table's pointer,
   the long read last handed back (the original's A0). 'anim_loader' the animation loader set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
uint32_t fei::cpu_rekka_chain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t chain_cursor = (((uint32_t)my.rekku_kyaku_motion_step << 24u) | ((uint32_t)my.rekku_kyaku_motion_window << 16u) | ((uint32_t)my.rekku_kyaku_press_window << 8u) | my.rekku_kyaku_strength);
	cycles((round_winner != 0u) ? 38 : 36);
	if (round_winner == 0u)
	{
		const uint8_t next = mem_read8(chain_cursor);
		cycles((next == 0u) ? 22 : 20);
		if (next != 0u)
		{
			player->substate += 2u;
			const uint32_t strengths = (((uint32_t)my.rekku_kyaku_motion_step << 24u) | ((uint32_t)my.rekku_kyaku_motion_window << 16u) | ((uint32_t)my.rekku_kyaku_press_window << 8u) | my.rekku_kyaku_strength) + 1u;
			my.rekku_kyaku_motion_step = (uint8_t)(strengths >> 24u);
			my.rekku_kyaku_motion_window = (uint8_t)(strengths >> 16u);
			my.rekku_kyaku_press_window = (uint8_t)(strengths >> 8u);
			my.rekku_kyaku_strength = (uint8_t)strengths;
			player->state_variant = 0u;
			chain_cursor = (((uint32_t)my.rekka_anim_offset << 24u) | ((uint32_t)my.rekka_hits << 16u) | ((uint32_t)my.rekka_shinken_motion_step << 8u) | my.rekka_shinken_motion_window);
			player->action_anim_sel = mem_read8(chain_cursor);
			const uint32_t anim_sels = chain_cursor + 1u;
			my.rekka_anim_offset = (uint8_t)(anim_sels >> 24u);
			my.rekka_hits = (uint8_t)(anim_sels >> 16u);
			my.rekka_shinken_motion_step = (uint8_t)(anim_sels >> 8u);
			my.rekka_shinken_motion_window = (uint8_t)anim_sels;
			my.rekka_phase_3_frames = (my.rekka_phase_3_frames & 0xFF00u) | ((uint8_t)my.rekka_phase_3_frames + 1u & 0xFFu);
			cycles(150);
			cpu_rekka_hit_motion_set();
			my.rekka_phase_3_frames = (my.rekka_phase_3_frames & 0xFFu) | (((uint8_t)(my.rekka_phase_3_frames >> 8u) + 3u & 0xFFu) << 8u);
			const uint8_t anim_offset = (uint8_t)(my.rekka_phase_3_frames >> 8u);
			cycles(38);
			uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + anim_offset);
			uint32_t anim_group = 0x52u;
			bool negative = false;
			cycles(46);
			set_animation(player, anim_index, anim_group, loader_facing, chain_cursor, anim_loader, negative);
			frame_word = 0x174009Eu;
			cycles(((uint8_t)(my.rekka_phase_3_frames >> 8u) == 3u) ? 38 : 36);
			if ((uint8_t)(my.rekka_phase_3_frames >> 8u) != 3u)
			{
				frame_word = 0x175009Fu;
				cycles(12);
			}
			cycles(10);
			sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
			return chain_cursor;
		}
	}
	cycles(18);
	frame_word = cpu_slide_distance_add(frame_word);
	const uint16_t distance = my.rekka_phase_1_frames;
	const uint16_t moved = (uint16_t)(((uint32_t)my.rekka_chain_step << 8u) | my.rekka_chain_window);
	cycles((moved < distance) ? 34 : 32);
	if (moved < distance)
	{
		cycles(10);
		projectile_fire_periodic(my.attack_button_low, my.attack_button_high, loader_facing, chain_cursor, anim_loader);
		return chain_cursor;
	}
	player->state_variant += 2u;
	cycles(32);
	return chain_cursor;
}

/* The computer's Rekkaken's recovery: past the animation's end its next pick; else advances it. 'loader_facing' the
   low byte the animation's loader leaves, the sound request's pan on the way (the original's D2). */
void fei::cpu_rekka_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const uint8_t end = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)end < 0 ? 38 : 40);
	if ((int8_t)end < 0)
	{
		loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The computer's Rekkaken's last hit by its variant (0x0B6A4E): its four advances and its recovery. 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). */
void fei::cpu_rekkaken_last_hit(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &object, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, fei_cpu_rekkaken_hit_3_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
		frame_word = fei(p_player).cpu_rekka_advance_first(loader_facing, anim_record, object);
		return;
	case REKKA_ADVANCE_2:
		frame_word = fei(p_player).cpu_rekka_advance(p_player->fei.rekka_frames, loader_facing, anim_record, object);
		return;
	case REKKA_LAST_ADVANCE_3:
		frame_word = fei(p_player).cpu_rekka_advance(p_player->fei.rekka_phase_1_frames, loader_facing, anim_record, object);
		return;
	case REKKA_LAST_ADVANCE_4:
		frame_word = fei(p_player).cpu_rekka_last_advance(loader_facing, anim_record, object);
		return;
	case REKKA_LAST_RECOVER:
		cpu_rekka_last_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, object, p_player);
		return;
	default:
		invalid_jump(fei_cpu_rekkaken_hit_3_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's last hit's fourth advance: applies the friction, counting the distance; past
   rekka_phase_2_frames the next variant with its recovery frames (by action_anim_sel) and the animation's
   next frame; before it the projectile fired periodically. Hands back the frame word the animation advance leaves
   (the original's D1). 'launched_variant' the variant of the projectile launched (the original's D2). */
uint32_t fei::cpu_rekka_last_advance(uint32_t &launched_variant, uint32_t &anim_record, uint32_t &object)
{
	cycles(18);
	uint32_t frame_word = cpu_slide_distance_add(0u);
	const uint16_t distance = my.rekka_phase_2_frames;
	const uint16_t moved = (uint16_t)(((uint32_t)my.rekka_chain_step << 8u) | my.rekka_chain_window);
	cycles((moved < distance) ? 34 : 36);
	if (moved < distance)
	{
		cycles(10);
		projectile_fire_periodic(my.attack_button_low, my.attack_button_high, launched_variant, anim_record, object);
		return frame_word;
	}
	player->state_variant += 2u;
	const uint16_t strength = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((fei_cpu_punch_sub_8_state_variant_6_data[strength >> 1] & 0xFFu) << 8u);
	player->anim_frames_left = 1u;
	cycles(88);
	anim::advance(player, frame_word, anim_record);
	return frame_word;
}

/* The computer's last hit's recovery: at each frame flag counts the recovery frames (the speed select
   timer's high byte) down, and at their end its next pick; else advances the animation. 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). */
void fei::cpu_rekka_last_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame != 0u)
	{
		p_player->anim_frame &= 0xFF00u;
		const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
		p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
		cycles((left == 1u) ? 42 : 44);
		if (left == 1u)
		{
			loader_facing = fei_cpu_neutral_pick(frame_slot, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* Applies the friction and adds how far it moved the player toward its facing to the computer's distance
   (the word in rekka_chain_step and _window): slide_distance_add's code with the computer's counter. Hands back
   start_x. 'start_x' the position before the slide, in its low word (the original's D1). */
uint32_t fei::cpu_slide_distance_add(uint32_t start_x)
{
	set_low_word(start_x, player->pos_x);
	cycles(30);
	apply_friction(player);
	uint16_t distance = (uint16_t)(player->pos_x - start_x);
	cycles((player->facing != FACING_LEFT) ? 38 : 36);
	if (player->facing == FACING_LEFT)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	const uint32_t moved = (((uint32_t)my.rekka_chain_step << 8u) | my.rekka_chain_window) + distance;
	my.rekka_chain_step = (uint8_t)(moved >> 8u);
	my.rekka_chain_window = (uint8_t)moved;
	cycles(32);
	return start_x;
}

/* The computer's hit's motion by its strength (action_anim_sel, the table at 0x0B6B40 on): its velocity
   toward the facing, its first distance's limit, its distances, the count cleared (rekka_hit_motion_set's role).
   Hands back 0. */
uint32_t fei::cpu_rekka_hit_motion_set(void)
{
	uint16_t row = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = cpu_velocity_from_anim_sel_data[row / 2u];
	player->accel_x = fei_cpu_velocity_from_anim_sel_accel_x[row / 2u];
	cycles((player->facing != FACING_LEFT) ? 116 : 114);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	row = (uint16_t)((row & ~0xFFu) | player->action_anim_sel);
	row = (uint16_t)(row * 2u);
	const uint32_t first_limit = fei_cpu_velocity_from_anim_sel_rekka_chain_strength[row / 2u];
	my.rekka_chain_strength = (uint8_t)(first_limit >> 8u);
	my.rekka_chain_ready = (uint8_t)first_limit;
	my.rekka_frames = fei_cpu_velocity_from_anim_sel_rekka_frames[row / 2u];
	my.rekka_phase_1_frames = fei_cpu_velocity_from_anim_sel_rekka_phase_1_frames[row / 2u];
	my.rekka_phase_2_frames = fei_cpu_velocity_from_anim_sel_rekka_phase_2_frames[row / 2u];
	my.rekka_chain_step = 0u;
	my.rekka_chain_window = 0u;
	cycles(158);
	return 0u;
}

/* The computer's Shien Kyaku by its substate (0x0B6C0C). 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). */
void fei::cpu_shien_kyaku(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_shien_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHIEN_START:
		fei(p_player).cpu_shien_kyaku_start(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHIEN_TAKEOFF:
		fei(p_player).shien_kyaku_takeoff(frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case SHIEN_RISE:
		fei(p_player).shien_kyaku_rise(true, frame_word, loader_facing, anim_record, kept_pointer);
		return;
	case SHIEN_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, loader_facing, third, anim_record, kept_pointer);    /* (the original has its own copy) */
		return;
	case SHIEN_RECOVER:
		cpu_advance_or_pick(frame_word, loader_facing, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(fei_cpu_shien_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Shien Kyaku's start: 6 super meter, its motion from the tables by its strength
   (action_anim_sel), its animation (group 0x50, by the strength) and its voice. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader set_animation leaves, the sound request's kept value on the way (the original's A4). */
void fei::cpu_shien_kyaku_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	uint32_t row = player->action_anim_sel;
	player->vel_x = fei_cpu_shien_kyaku_start_data[row / 2u];
	player->vel_y = fei_cpu_kick_start_vel_y[row / 2u];
	player->accel_x = fei_cpu_kick_start_accel_x[row / 2u];
	player->accel_y = fei_cpu_kick_start_accel_y[row / 2u];
	row = row >> 1;
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(130);
	set_animation(player, row, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x17600A0u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}
