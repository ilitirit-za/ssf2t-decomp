/**
 *    Name:        characters/old/old_fei.cpp
 *    Description: the earlier version's Fei Long (old Fei, the class old_fei on the player record): his attack
 *                 starts, his special moves' motions, strengths and commits (the Rekkaken and its chain, the
 *                 Shien Kyaku) and their reversals, his normals (the hop and leap kicks among them) and throws,
 *                 and his special moves' states. The same moves as characters/fei.cpp with older numbers, and
 *                 without the Rekku Kyaku and the Rekka Shinken.
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase (0x0A619C), counted in attacks_started. p_zero set where there was
   no edge, else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the
   original's D1). As fei::input_edge_i. */
void old_fei::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_fei_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_fei_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), the
   punch's or the kick's by the action phase, counted in attacks_started. p_zero set where there was no edge,
   else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). As fei::input_edge_j. */
void old_fei::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_fei_input_edge_j_table[action_phase / 2u]);
	cycles(64);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_normal_pick(old_fei_crouch_normal_pick_table, old_fei_crouch_normal_pick_table_ADDRESS, LIGHT_PUNCH, 0x46u, picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		crouch_normal_pick(old_fei_attack_check_j_kick_table, old_fei_attack_check_j_kick_table_ADDRESS, LIGHT_KICK, 0x48u, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_fei_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, a jumping normal (action mode ACTION_JUMP), the punch's
   or the kick's by the action phase, then its animation, counted in attacks_started. p_zero set where there was
   no edge, else clear; p_negative clear. 'picked_strength' the attack's picked strength, then the jump table's
   offset and the animation group (the original's D1). 'third' the sound request's third longword (the original's
   D3). As fei::input_edge_k, without the air throw. */
void old_fei::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	set_low_word(picked_strength, old_fei_input_edge_k_table[action_phase / 2u]);
	cycles(64);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_normal_pick(old_fei_jump_normal_pick_table, old_fei_jump_normal_pick_table_ADDRESS, 0x4Au, anim_loader, picked_strength, loader_facing, third);
		break;
	case ATTACK_KICK:
		jump_normal_pick(old_fei_attack_check_k_kick_table, old_fei_attack_check_k_kick_table_ADDRESS, 0x4Cu, anim_loader, picked_strength, loader_facing, third);
		break;
	default:
		invalid_jump(old_fei_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(18);
	anim_loader = normal_anim_group_start(picked_strength, loader_facing, anim_record);
	attacks_started++;
	cycles(36);
	p_negative = false;
}

/* The Rekkaken's motion fields: down, down-forward, forward and a punch. As fei's. */
old_fei::motion old_fei::rekkaken_input(void)
{
	return { my.rekkaken_motion_step, my.rekkaken_motion_window, old_fei_move_windows, PUNCHES, false };
}

/* The Shien Kyaku's: back, down, down-back and a kick (rng's D1 handed back as the motion's). As fei's. */
old_fei::motion old_fei::shien_kyaku_input(void)
{
	return { my.shien_kyaku_motion_step, my.shien_kyaku_motion_window, old_fei_motion_windows, KICKS, false };
}

/* The Rekkaken chain's (its next hit during the Rekkaken): down, down-forward, forward and a punch, the window's
   end charged as two 16s at its direction steps. As fei's. */
old_fei::motion old_fei::rekka_chain_input(void)
{
	return { my.rekka_chain_step, my.rekka_chain_window, old_fei_motion_d_df_f_punch_move_state_a0_windows, PUNCHES, true };
}

/* The Rekkaken's fields and constants for its strength pick and commit (no reversal latch tests). As fei's. */
old_fei::special_move old_fei::rekkaken_move(void)
{
	return { REKKAKEN, my.rekkaken_motion_step, my.rekkaken_motion_window, my.rekkaken_strength,
		my.rekkaken_strength_pending, old_fei_rekkaken_strength_pick_data, LIGHT_PUNCH, false, 146u };
}

/* The Shien Kyaku's. As fei's. */
old_fei::special_move old_fei::shien_kyaku_move(void)
{
	return { SHIEN_KYAKU, my.shien_kyaku_motion_step, my.shien_kyaku_motion_window, my.shien_kyaku_strength,
		my.shien_kyaku_strength_pending, old_fei_strength_pick_data, LIGHT_KICK, true, 114u };
}

/* Clears the reversal latch and steps each special move's motion by the input: the Rekkaken's and the Shien
   Kyaku's (by its step, 0x0A602C). Hands back D1. 'motion_word' the motion's work word (dispatch entry, rng
   taps, tested buttons), handed back (the original's D1). As fei::motion_driver. */
uint32_t old_fei::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = rekkaken_motion(motion_word);
	cycles(10);

	const motion input = shien_kyaku_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, old_fei_motion_driver_table[step / 2u]);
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
		invalid_jump(old_fei_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (char_dispatch_e_reversal_entry): with the reversal flag set and the button held
   (action_hold_plain), commits the reversal's special move (by its id, 0x0A5EBE) with the reversal's strength.
   D0 and p_zero hand back the commit's (0 and set without one). 'scratch' the hold test's word, then the
   difficulty event's scratch word (the original's D1). 'strength_table' an address the difficulty event leaves
   (the original's A0). As fei::reversal_entry_e. */
uint32_t old_fei::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	scratch = old_fei_reversal_entry_e_table[committed / 2u];
	cycles(64);
	switch (committed)
	{
	case REKKAKEN:
		reversal_commit(rekkaken_move(), committed, scratch, strength_table, p_zero);
		return committed;
	case SHIEN_KYAKU:
		reversal_commit(shien_kyaku_move(), committed, scratch, strength_table, p_zero);
		return committed;
	default:
		invalid_jump(old_fei_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* Counts a motion's window down: at its end (true) the motion starts over. split_end charges the end as two
   16s (the Rekkaken chain's direction steps have it so). As fei::motion_window_out. */
bool old_fei::motion_window_out(uint8_t &step, uint8_t &window, bool split_end)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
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

/* Whether the stick is at direction (curr_input_facing & 0xF). As fei::motion_stick. */
bool old_fei::motion_stick(uint8_t direction)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick == direction)
		return true;
	cycles(16);
	return false;
}

/* Moves the motion on to its next step with a random window (by rng's low 5 bits). 'rng_taps' the taps word rng
   leaves (the original's D1). As fei::motion_next. */
void old_fei::motion_next(const motion &input, uint32_t &rng_taps)
{
	bool zero = false;

	input.step += 2u;
	cycles(26);
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	input.window = input.windows[random & 0x1Fu];
	cycles(46);
}

/* A motion's first step: the stick at direction starts it. 'rng_taps' the taps word rng leaves (the original's D1).
   As fei::motion_first. */
void old_fei::motion_first(const motion &input, uint8_t direction, uint32_t &rng_taps)
{
	if (motion_stick(direction))
		motion_next(input, rng_taps);
}

/* A motion's step by the stick alone: within the window, the stick at direction moves it on. 'rng_taps' the taps
   word rng leaves (the original's D1). As fei::motion_direction. */
void old_fei::motion_direction(const motion &input, uint8_t direction, uint32_t &rng_taps)
{
	if (motion_window_out(input.step, input.window, input.split_end))
		return;
	if (!motion_stick(direction))
		return;
	motion_next(input, rng_taps);
}

/* Whether one of buttons was pressed (or, without, released: p_pressed holds them); D1's low word left at buttons.
   last: the motion's button step, whose release test charges the other way round. 'tested_buttons' the buttons
   tested, in its low word (the original's D1). As fei::button_edge. */
bool old_fei::button_edge(uint16_t buttons, bool last, uint32_t &tested_buttons, uint32_t &p_pressed)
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

/* A motion's last direction: within the window, the stick at direction and the button pressed or released (true:
   p_pressed holds the buttons); without the button the motion moves on to it with 0xC frames. 'tested_buttons'
   the buttons tested, in its low word (the original's D1). As fei::motion_direction_button. */
bool old_fei::motion_direction_button(const motion &input, uint8_t direction, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	if (motion_window_out(input.step, input.window, input.split_end))
		return false;
	if (!motion_stick(direction))
		return false;
	if (button_edge(input.buttons, false, tested_buttons, p_pressed))
		return true;
	input.step += 2u;
	input.window = 0xCu;
	cycles(48);
	return false;
}

/* A motion's button step: within its window, the button pressed or released (true: p_pressed holds the buttons).
   'tested_buttons' the buttons tested, in its low word (the original's D1). As fei::motion_button. */
bool old_fei::motion_button(const motion &input, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	if (motion_window_out(input.step, input.window, false))
		return false;
	if (button_edge(input.buttons, true, tested_buttons, p_pressed))
		return true;
	cycles(16);
	return false;
}

/* Steps the Rekkaken's motion by its step (0x0A5ED0). Hands back D1. 'motion_word' the motion's work word
   (dispatch entry, tested buttons), handed back (the original's D1). As fei::rekkaken_motion. */
uint32_t old_fei::rekkaken_motion(uint32_t motion_word)
{
	const motion input = rekkaken_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, old_fei_rekkaken_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case QCF_DOWN:
		motion_first(input, DOWN, ignored);
		return motion_word;
	case QCF_DOWN_FORWARD:
		motion_direction(input, DOWN_FORWARD, ignored);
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
		invalid_jump(old_fei_rekkaken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the Rekkaken's or the Shien Kyaku's strength (0, 2 or 4) by its light button's and medium button's bits of
   pressed; with the window not under the strength's least, records it as pending and as the reversal's (the
   Shien Kyaku's unless one is latched); with the button still held commits the move with it, else with the
   reversal flag set (the Shien Kyaku's with no reversal latched) latches the reversal. Hands back D1. As
   fei::strength_pick. */
uint32_t old_fei::strength_pick(const special_move &move, uint16_t pressed)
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
	if (move.latch_checks)
	{
		cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
		if (player->reversal_commit_latch == 0u)
		{
			player->reversal_id = move.id;
			player->reversal_strength = strength_word;
			cycles(28);
		}
		cycles(18);
	}
	else
	{
		player->reversal_id = move.id;
		player->reversal_strength = strength_word;
		cycles(58);
	}
	bool released = false;
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = move.id;
		move.strength = move.pending;
		cycles(46);
		uint32_t ignored = 0, unused_table = 0;
		special_commit(move, ignored, strength_word, unused_table, released);
		return strength_word;
	}
	if (move.latch_checks)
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

/* Commits a reversal's special move with the reversal's strength. 'committed' its low byte 1 once the move is
   committed (the original's D0). 'scratch' a scratch word the difficulty event keeps the low word of (the
   original's D1). 'strength_table' left at the computer strength table by the difficulty event (the original's
   A0). As fei::reversal_commit. */
void old_fei::reversal_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	move.strength = player->reversal_strength;
	cycles(20);
	special_commit(move, committed, scratch, strength_table, p_zero);
}

/* Commits the Rekkaken or the Shien Kyaku: the special move state, its motion over (the Rekkaken's chain too),
   the substate and variant cleared, the attack flag set and counted, the difficulty event. D0's low byte 1,
   p_zero clear. 'committed' handed to the difficulty event, its low byte then set to 1 (the original's D0).
   'scratch' a scratch word the difficulty event keeps the low word of (the original's D1). 'strength_table' left
   at the computer strength table by the difficulty event (the original's A0). As fei::special_commit, without
   the super meter. */
void old_fei::special_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	move.step = 0u;
	if (move.id == REKKAKEN)
	{
		my.rekka_chain_step = 0u;
		my.rekka_chain_ready = 0u;
	}
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(move.commit_cycles);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* The standing punch by its strength (0x0A61AC): the light one near or far, the medium and heavy ones or the
   punch throw. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1). As
   fei_stand_punch_pick. */
void old_fei::punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_fei_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		light_normal(0x2Au, LIGHT_PUNCH, 0x42u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		punch_or_throw(0x20u, STEP_MEDIUM_FAR, 0x1Du, 1u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		punch_or_throw(0x40u, STEP_HEAVY_FAR, 0x30u, 2u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_fei_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing light normal: the light attack's chain fields (its button, its animation group), the far step or the
   near one within reach of the opponent, with its sound. 'sound_id' the sound request's id, its low word the
   dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the
   original's A4). As fei::light_normal. */
void old_fei::light_normal(uint8_t reach, uint16_t button, uint8_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The far step, or the near one (the step before it) within reach of the opponent, with the sound variant.
   'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the
   sound request's pan (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the value the sound request keeps (the original's A4). As fei::normal_by_reach. */
void old_fei::normal_by_reach(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   back whether the stick is held across (curr_input's low two bits, the stick as read). As
   fei::strong_normal_start. */
bool old_fei::strong_normal_start(uint16_t button, uint8_t anim_group, uint8_t curr_input)
{
	my.light_attack = 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.normal_anim_group = anim_group;
	const uint16_t across = curr_input & 3u;
	cycles((across == 0u) ? 66 : 64);
	return across != 0u;
}

/* A standing medium or heavy punch: its chain fields; without the stick held across, the far step or the near one
   by reach, else the throw tried first (STEP_THROW when it takes). As fei::punch_or_throw. */
void old_fei::punch_or_throw(uint8_t button, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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

/* The standing kick by its strength (0x0A627C). 'sound_id' the sound request's id, its low word the dispatch's on
   the way (the original's D1). As fei::kick_pick. */
void old_fei::kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_fei_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		/* (the original writes the action step before the light flag here, and in the near case the light flag
		   before the step: no charge or call between them) */
		light_normal(0x18u, LIGHT_KICK, 0x44u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		kick_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		kick_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_fei_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing medium kick: without the stick held across, the far step or the near one within 0x24; else the
   hop kick (STEP_HOP_KICK), or the kick throw (STEP_THROW) when it takes. As fei::kick_medium, without the hop's
   forward flag. */
void old_fei::kick_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	if (!strong_normal_start(0x200u, 0x44u, curr_input))
	{
		normal_by_reach(STEP_MEDIUM_FAR, 0x24u, 1u, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = STEP_HOP_KICK;
	bool none = false;
	uint32_t throw_kind = 1u;
	cycles(38);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, none);
	cycles(none ? 10 : 8);
	if (!none)
	{
		player->action_step = STEP_THROW;
		cycles(16);
	}
	cycles(16);
}

/* The standing heavy kick: without the stick held across, the far step or the near one within 0x28; else the kick
   throw tried first, and without it the leap kick with forward held, or the far or near step. As
   fei::kick_heavy. */
void old_fei::kick_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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
   request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the
   sound request keeps (the original's A4). As fei::crouch_normal. */
void old_fei::crouch_normal(uint16_t button, uint8_t anim_group, uint8_t step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = (step == 0u) ? 1u : 0u;
	my.attack_button_high = (uint8_t)(button >> 8);
	my.attack_button_low = (uint8_t)button;
	my.normal_anim_group = anim_group;
	player->action_step = step;
	cycles(78);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The crouching punch or kick by its strength (table, 0x0A6382 the punch's and 0x0A63EA the kick's): the
   strength's button (light_button, twice it, four times it), animation group anim_group, the strength's step.
   'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the
   sound request's pan (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the value the sound request keeps (the original's A4). As fei::crouch_punch_pick and
   fei::crouch_kick_pick. */
void old_fei::crouch_normal_pick(const uint16_t *table, uint32_t table_address, uint16_t light_button, uint8_t anim_group, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		crouch_normal(light_button << (strength / 2u), anim_group, strength / 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(table_address + (int16_t)sound_id);
	}
}

/* The jumping punch or kick by its strength (table, 0x0A6478 the punch's and 0x0A648E the kick's), not light:
   animation group anim_group, the strength's step (3 on when moving across), with its sound. 'anim_loader' the
   value the sound request keeps (the original's A4). 'sound_id' the sound request's id, its low word the
   dispatch's on the way (the original's D1). 'loader_facing' the sound request's pan (the original's D2). 'third'
   the sound request's third longword (the original's D3). As fei::jump_kick_pick. */
void old_fei::jump_normal_pick(const uint16_t *table, uint32_t table_address, uint8_t anim_group, uint32_t anim_loader, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, table[strength / 2u]);
	cycles(56);
	switch (strength)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		my.normal_anim_group = anim_group;
		player->action_step = strength / 2u;
		cycles(50);
		step_bump_if_moving(player);    /* (the original has its own copy) */
		cycles(14);
		sound_req_variant(strength / 2u, player, sound_id, loader_facing, third, anim_loader);
		return;
	default:
		invalid_jump(table_address + (int16_t)sound_id);
	}
}

/* The normal's state (player_states' row 15): during the hit freeze counts it down; else runs the normal by the
   action mode (0x0A6534): standing (normal_stand), crouching (normal_crouch). 'state_index' the dispatch word whose
   high byte the index keeps (the original's D0). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). As fei::normal_state, without the air throw. */
void old_fei::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_fei_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing normal by the action phase (0x0A6544). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'throw_reach' the hit's damage word handed to the hit
   helpers (the original's D4). As fei::normal_stand. */
void old_fei::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_fei_normal_stand_table[(int16_t)action_phase / 2]);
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
		invalid_jump(old_fei_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching normal by the action phase (0x0A6554). 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). As fei::normal_crouch. */
void old_fei::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_fei_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_step(old_fei_crouch_step_table, old_fei_crouch_step_table_ADDRESS, action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		crouch_step(old_fei_normal_action_crouch_kick_table, old_fei_normal_action_crouch_kick_table_ADDRESS, action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its step (0x0A6566): the heavy near one with its own sound first, the throw, the others
   plain (old_fei_normal_plain, old Fei's plain normal). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). As fei::normal_stand_punch. */
void old_fei::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_fei_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		old_fei_normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case STEP_THROW * 2:
		punch_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing kick by its step (0x0A6582): the hop kick, the leap kick, the kick throw, the others plain
   (old_fei_normal_plain). 'frame_word' the frame word the animation advance leaves (the dispatch table's
   entry on the way) (the original's D1). As fei::normal_stand_kick. */
void old_fei::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_fei_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case STEP_LIGHT_NEAR * 2:
	case STEP_LIGHT_FAR * 2:
	case STEP_MEDIUM_NEAR * 2:
	case STEP_MEDIUM_FAR * 2:
	case STEP_HEAVY_NEAR * 2:
	case STEP_HEAVY_FAR * 2:
		old_fei_normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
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
		invalid_jump(old_fei_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching punch's or kick's step by its table (0x0A65A2 the punch's, 0x0A65B6 the kick's): its three (steps 0
   to 2, light to heavy) are plain (old_fei_normal_plain). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'throw_reach' the hit's damage word handed to
   the hit helpers (the original's D4). As fei::crouch_step. */
void old_fei::crouch_step(const uint16_t *table, uint32_t table_address, uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	old_fei_normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The standing heavy punch's near step: at its start its own sound first (0xA0 for player 1, 0x176 for player 2),
   then the plain normal (old_fei_normal_plain). 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'frames_left' the sound request's third longword,
   the neutral return's frames left (the original's D3). 'throw_reach' the hit's damage word handed to the hit
   helpers (the original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). As fei::stand_punch_heavy_close. */
void old_fei::stand_punch_heavy_close(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->substate != NORMAL_START) ? 22 : 20);
	if (p_player->substate != NORMAL_START)
	{
		old_fei_normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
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
	old_fei_normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A plain normal's animation (old_fei_normal_plain's NORMAL_ANIMATE): at its end back to neutral; at a
   frame whose low byte is set, a light one whose button (attack_button_high and _low) is newly pressed starts again
   where player_stand_checks lets it (counted, the opponent's byte 0x4A cleared, its sound, the step
   near_action_step from near_range on, the group normal_anim_group), or else the player goes to his neutral pose's
   handler (neutral_handlers; for a light kick, the punches taken out of the input); else it animates.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'throw_reach' the throw reach the neutral handlers leave (the original's D4). 'anim_loader' the animation
   loader set_animation leaves, the sound request's kept value on the way (the original's A4). As
   fei::normal_plain_animate. */
void old_fei::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->old_fei.light_attack == 0u) ? 22 : 20);
	if (player->old_fei.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->old_fei.attack_button_high << 8u) | player->old_fei.attack_button_low);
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
		const uint16_t near_range = (uint16_t)(((uint32_t)player->old_fei.near_range_high << 8u) | player->old_fei.near_range_low);
		cycles((player->x_gap < near_range) ? 34 : 32);
		if (player->x_gap >= near_range)
		{
			player->action_step = player->old_fei.near_action_step;
			cycles(20);
		}
		anim_loader = old_fei(player).normal_anim_group_start(frame_word, loader_facing, ignored);
		p_player = player;
		return;
	}
	const uint16_t button = (uint16_t)(((uint32_t)player->old_fei.attack_button_high << 8u) | player->old_fei.attack_button_low);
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

/* Starts the animation of the normal's group (normal_anim_group) at the action step. 'group_out' the animation group
   started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_record' the animation record set_animation leaves (the original's A0). Returns the
   animation loader's address (the original's A4). As fei::normal_anim_group_start. */
uint32_t old_fei::normal_anim_group_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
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

/* The hop kick (the standing medium kick with the stick held across) by its substate (0x0A66A0). 'frame_word' the
   frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'overlap_flag' handed to the recovery's
   shared code (the original's D4). 'anim_loader' the animation loader set_animation leaves, the sound request's kept
   value on the way (the original's A4). As fei::hop_kick. */
void old_fei::hop_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_fei_hop_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOP_START:
		old_fei(p_player).hop_kick_start(frame_word, loader_facing, anim_loader);
		return;
	case HOP_TAKEOFF:
		old_fei(p_player).hop_kick_takeoff(frame_word, loader_facing, third, anim_loader);
		return;
	case HOP_AIR:
		frame_word = old_fei(p_player).hop_kick_air(frame_word);
		return;
	case HOP_LAND:
		old_fei(p_player).hop_kick_land(frame_word, loader_facing, third, anim_loader);
		return;
	case HOP_RECOVER:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, third, overlap_flag, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_fei_hop_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hop kick's start: its animation (group 0x44, the action step). 'anim_group' the animation group started (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). As fei::hop_kick_start. */
void old_fei::hop_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	anim_group = 0x44u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The hop kick's takeoff: at the animation's flag, straight up at 0x300 (falling by 0x38), airborne, with its
   sound; then advances the animation. 'frame_word' the frame word the animation advance leaves, the sound request's
   id on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'anim_loader' the sound request's kept value (the original's A4).
   As fei::hop_kick_takeoff, without the move toward the opponent. */
void old_fei::hop_kick_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->vel_x = 0;
		player->vel_y = 0x300;
		player->accel_x = 0;
		player->accel_y = 0x38;
		player->anim_frame &= 0xFF00u;
		player->air_state = 1u;
		cycles(134);
		sound_req_variant(1u, player, frame_word, sound_pan, third, anim_loader);
	}
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The hop kick in the air: applies the friction and advances the animation; at its flag 8 lower, to the landing.
   Hands back D1. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). As fei::hop_kick_air. */
uint32_t old_fei::hop_kick_air(uint32_t frame_word)
{
	uint32_t ignored = 0;
	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::advance(player, frame_word, ignored);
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

/* The hop kick's landing: applies the friction; falling onto the floor, stops falling, with the landing sound, on
   the ground and the animation's next frame. 'frame_word' the ground gap, the landing sound's id, then the frame
   word the animation advance leaves (the original's D1). As fei::hop_kick_land, the across speed kept. */
void old_fei::hop_kick_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
			player->vel_y = 0;
			player->accel_y = 0;
			cycles(66);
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

/* The leap kick (the standing heavy kick with forward held) by its substate (0x0A674E). 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). As fei::leap_kick. */
void old_fei::leap_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_fei_leap_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LEAP_START:
		old_fei(p_player).leap_kick_start(frame_word, loader_facing, anim_loader);
		return;
	case LEAP_STEP:
		frame_word = old_fei(p_player).leap_kick_step(frame_word);
		return;
	case LEAP_AIR:
		old_fei(p_player).leap_kick_air(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case LEAP_RECOVER:
		leap_kick_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_leap_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The leap kick's start: its animation (group 0x44, the action step), and its first step at once. 'anim_word' the
   animation group started, then the leap step's leftover (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4).
   As fei::leap_kick_start. */
void old_fei::leap_kick_start(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	anim_word = 0x44u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, anim_word, loader_facing, ignored, anim_loader, negative);
	anim_word = leap_kick_step(anim_word);
}

/* The leap kick's steps: advances the animation; at its high byte's flag leaps (0x400 across toward the facing,
   0x200 up), airborne; else moves the player across by the frame's low byte toward its facing. Hands back D1.
   'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). As fei::leap_kick_step. */
uint32_t old_fei::leap_kick_step(uint32_t frame_word)
{
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(player, frame_word, ignored);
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

/* The leap kick in the air: advances the animation at its high byte 0, applies the friction; falling onto the
   floor, on the ground, stopped, with its sound and the animation's next frame. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). 'frames_left' the sound
   request's third longword (the original's D3). 'anim_loader' the sound request's kept value (the original's A4). As
   fei::leap_kick_air. */
void old_fei::leap_kick_air(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_loader)
{
	uint32_t ignored = 0;
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, ignored);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored_2 = 0, scratch = 0;
		bool aloft = false;
		cycles(18);
		floor_clamp(player, ignored_2, frame_word, aloft);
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
			anim::advance(player, frame_word, ignored);
			return;
		}
	}
	cycles(16);
}

/* The leap kick's recovery: advances the animation; past its end back to neutral; else moves the player across by
   the frame's low word toward its facing. 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). As fei::leap_kick_recover, without the computer's. */
void old_fei::leap_kick_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	uint16_t step = player->anim_frame;
	cycles((step == 0u) ? 22 : 20);
	if (step != 0u)
	{
		cycles((player->facing != FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			step = (uint16_t)(0u - step);
			cycles(4);
		}
		player->pos_x += step;
		player->anim_frame &= 0xFF00u;
		cycles(32);
	}
	cycles(16);
}

/* The punch throw by its substate (0x0A6838). 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). As fei::punch_throw. */
void old_fei::punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_fei_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		old_fei(p_player).throw_start(0x42u, frame_word, loader_facing, anim_loader);
		return;
	case THROW_HIT:
		old_fei(p_player).punch_throw_hit(frame_word, loader_facing, third, damage, anim_loader);
		return;
	case THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(frame_word, loader_facing, third, damage, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_fei_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A throw's start: with back held turns the player round; its animation (anim_group, the action step). 'group_out'
   the animation group started (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). As fei::throw_start. */
void old_fei::throw_start(uint8_t anim_group, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_loader)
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

/* The punch throw's hold: advances the animation; at the frame flag 0x21 the slam's sound; at others the opponent
   held by the player (fei_throw_place_by_opponent: the original has its own copy), on the ground; at the animation's
   last, hit 0xB on the opponent by the player's facing. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'sound_pan' the sound request's pan (the original's
   D2). 'effect_object' the hit effect's object (the original's A4). As fei::punch_throw_hit. */
void old_fei::punch_throw_hit(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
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

/* The kick throw by its substate (0x0A68BA). 'frame_word' the frame word the animation advance leaves (the dispatch
   table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the
   sound request's pan on the way (the original's D2). 'anim_loader' the animation loader set_animation leaves, the
   sound request's kept value on the way (the original's A4). As fei::kick_throw. */
void old_fei::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_fei_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		old_fei(p_player).throw_start(0x44u, frame_word, loader_facing, anim_loader);
		return;
	case KICK_THROW_HOLD:
		old_fei(p_player).kick_throw_hold(frame_word, loader_facing, third, anim_loader);
		return;
	case KICK_THROW_HIT:
		old_fei(p_player).kick_throw_hit(frame_word, loader_facing, damage, anim_loader);
		return;
	case KICK_THROW_RECOVER:
		anim::high_byte_zero_advance_or_neutral(frame_word, loader_facing, third, damage, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_fei_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's hold: advances the animation; at its flag the throw's sound; the opponent held by the player
   (fei_throw_place_by_opponent: the original has its own copy). 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). As fei::kick_throw_hold. */
void old_fei::kick_throw_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The kick throw's hit: on the ground; at the animation's flag hit 0xB on the opponent by the player's facing; till
   then advances the animation. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry
   on the way) (the original's D1). 'hit_class' the hit's class handed to the hit (the original's D2).
   'effect_object' the hit effect's object (the original's A4). As fei::kick_throw_hit. */
void old_fei::kick_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t ignored = 0;
	player->pos_y = stage_ground_y;
	cycles(((uint8_t)player->anim_frame == 0u) ? 42 : 40);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	cycles(46);
	hit_class = 0xBu;
	hit_apply(0u, frame_word, hit_class, damage, ignored, effect_object);
}

/* The special move's state (player_states' row 31) by the special move (0x0A698E). 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader set_animation leaves, the sound request's kept value on the way (the original's A4). As
   fei::special_move_state. */
void old_fei::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_fei.special_id);
	set_low_word(frame_word, old_fei_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case REKKAKEN:
		rekkaken(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SHIEN_KYAKU:
		shien_kyaku(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Steps the Rekkaken chain's motion by its step (0x0A69A0): its next hit's down, down-forward, forward and a punch,
   then the window the chain is ready for. Hands back D1. 'motion_word' the motion's work word (dispatch entry, rng
   taps, tested buttons), handed back (the original's D1). As fei::rekka_chain_motion. */
uint32_t old_fei::rekka_chain_motion(uint32_t motion_word)
{
	const motion input = rekka_chain_input();
	const uint8_t step = input.step;
	set_low_word(motion_word, old_fei_rekka_chain_motion_table[step / 2u]);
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
		invalid_jump(old_fei_rekka_chain_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Picks the chain's strength (0, 2 or 4) by the light and medium punch bits of pressed; with the window not under
   the strength's least, readies the chain with it for 0xA frames. Hands back the strength. As
   fei::rekka_strength_pick. */
uint32_t old_fei::rekka_strength_pick(uint8_t pressed)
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
	const uint8_t least = (uint8_t)old_fei_rekka_strength_pick_data[strength / 2u];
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

/* The chain readied: counts its window down, and at its end unreadies it and starts the motion over. As
   fei::rekka_chain_ready_wait. */
void old_fei::rekka_chain_ready_wait(void)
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

/* The Rekkaken: steps the chain's motion; outside the hit freeze by its substate (0x0A6ACA), during it counts the
   freeze down. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'third' the sound request's third longword (the original's D3). As fei::rekkaken. */
void old_fei::rekkaken(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	frame_word = old_fei(p_player).rekka_chain_motion(frame_word);
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_fei_rekkaken_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case REKKA_START:
		old_fei(p_player).rekkaken_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case REKKA_FIRST_HIT:
		old_fei(p_player).rekkaken_first_hit(frame_word, anim_record);
		return;
	case REKKA_HIT_1:
		rekkaken_hit(old_fei_rekkaken_sub_4_table, old_fei_rekkaken_sub_4_table_ADDRESS, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_2:
		rekkaken_hit(old_fei_rekkaken_sub_6_table, old_fei_rekkaken_sub_6_table_ADDRESS, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case REKKA_HIT_3:
		rekkaken_last_hit(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_rekkaken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rekkaken's start: no vertical motion, the projectile's timer 5 and type 8, the hits counted from 0, its
   animation (group 0x52, by the strength) and its voice. 'frame_word' the frame word the animation advance leaves
   (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader set_animation
   leaves, the sound request's kept value on the way (the original's A4). As fei::rekkaken_start. */
void old_fei::rekkaken_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The Rekkaken's first hit: at the animation's high byte 0, its motion (the first hit's); till then advances the
   animation. 'frame_word' the advance's frame word, or the hit motion's strength times 16 (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). As fei::rekkaken_first_hit. */
void old_fei::rekkaken_first_hit(uint32_t &frame_word, uint32_t &anim_record)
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

/* A Rekkaken hit but the last by its variant (its table, 0x0A6B32 or 0x0A6BEE, leads to the same code): its two
   advances, the wait for the chain, the recovery or the chain. 'frame_word' the frame word the animation advance
   leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third longword
   (the original's D3). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). As fei::rekkaken_hit. */
void old_fei::rekkaken_hit(const uint16_t *table, uint32_t table_address, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t variant = p_player->state_variant;
	set_low_word(frame_word, table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
		frame_word = old_fei(p_player).rekka_advance(p_player->old_fei.rekka_phase_1_frames, 12u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_ADVANCE_2:
		frame_word = old_fei(p_player).rekka_advance(p_player->old_fei.rekka_phase_2_frames, 22u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_CHAIN:
		old_fei(p_player).rekka_chain_wait(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case REKKA_RECOVER:
		rekka_recover_or_chain(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* A Rekkaken advance: applies the friction, counting the distance (rekka_frames); its distance read (the read
   charging read_cycles), then the step. 'frame_word' the slide's start x, then the frame word the animation advance
   leaves (the original's D1). 'anim_loader' the animation loader entry, the projectile launch's object on the way
   (the original's A4). As fei::rekka_advance. */
uint32_t old_fei::rekka_advance(const uint16_t &limit, uint32_t read_cycles, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t frame_word = 0;
	cycles(18);
	frame_word = slide_distance_add(0u);
	const uint16_t distance = limit;
	cycles(read_cycles);
	rekka_advance_step(distance, frame_word, loader_facing, anim_record, anim_loader);
	return frame_word;
}

/* Past distance (rekka_frames), the next variant with the count cleared and the animation's next frame; then the
   air step. As fei::rekka_advance_step. */
void old_fei::rekka_advance_step(uint16_t distance, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
	rekka_air_step(frame_word, loader_facing, anim_record, anim_loader);
}

/* Off the floor: the plain jump's clear; else every fifth frame (timer counting down from 5) launches the projectile
   whose variant alternates 8 and 6 (type). 'frame_word' the frame word, its low word the plain jump's group or kept
   across the launch (the original's D1). 'loader_facing' the low byte the animation's loader leaves, or the variant
   launched (the original's D2). 'anim_loader' the animation loader entry, the projectile launch's object on the way
   (the original's A4). As fei::rekka_air_step with fei::projectile_fire_periodic. */
void old_fei::rekka_air_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t kept_word = (uint16_t)frame_word;
	cycles(20);
	bool on_floor = false;
	pos_y_floor_clamp(on_floor);
	cycles((!on_floor) ? 10 : 12);
	if (!on_floor)
	{
		uint32_t clear_group = 0;
		cycles(12);
		jump_plain_clear_entry(clear_group, loader_facing, anim_record, anim_loader);
		set_low_word(frame_word, clear_group);
		return;
	}
	cycles(10);
	cycles((my.object_launch_timer != 0u) ? 22 : 20);
	if (my.object_launch_timer == 0u)
	{
		my.object_launch_timer = 5u;
		loader_facing = my.object_launch_type;
		my.object_launch_type = 6u;
		cycles((loader_facing == 8u) ? 66 : 64);
		if (loader_facing != 8u)
		{
			my.object_launch_type = 8u;
			cycles(16);
		}
		cycles(12);
		projectile_launch((uint8_t)loader_facing, player, anim_record, anim_loader);
		set_low_word(frame_word, kept_word);
		return;
	}
	my.object_launch_timer--;
	cycles(32);
}

/* The wait for the chain: with no round winner and the chain readied, its next hit; else applies the friction,
   counting the distance, and past the third's the next variant, before it the air step. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). As
   fei::rekka_chain_wait. */
void old_fei::rekka_chain_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner == 0u)
	{
		cycles((my.rekka_chain_ready == 0u) ? 22 : 20);
		if (my.rekka_chain_ready != 0u)
		{
			rekka_next_hit(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		}
	}
	cycles(18);
	frame_word = slide_distance_add(frame_word);
	const uint16_t distance = my.rekka_phase_3_frames;
	cycles((my.rekka_frames < distance) ? 34 : 32);
	if (my.rekka_frames < distance)
	{
		rekka_air_step(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	player->state_variant += 2u;
	cycles(32);
}

/* The chain's next hit: the chain over, its strength the Rekkaken's, the hit counted with its motion, its animation
   (group 0x52, 3 on per hit) and its voice (the first chained hit's 0x174009E, the next's 0x175009F). 'frame_word'
   the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'anim_loader' the animation loader set_animation leaves, the sound request's kept value on the way (the
   original's A4). As fei::rekka_next_hit, without the super meter. */
void old_fei::rekka_next_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->state_variant = 0u;
	my.rekka_chain_step = 0u;
	my.rekka_chain_ready = 0u;
	my.rekkaken_strength = my.rekka_chain_strength;
	my.rekka_hits++;
	const uint8_t hits = my.rekka_hits;
	cycles(130);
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

/* The Rekkaken's recovery: at a frame flag with no round winner and the chain readied, its next hit; else advances
   the animation, and past its end back to neutral. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'frames_left' the sound request's third longword,
   the neutral return's frames left (the original's D3). 'anim_record' the animation record the advance goes on to
   (the original's A0). As fei::rekka_recover_or_chain. */
void old_fei::rekka_recover_or_chain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(((uint8_t)p_player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles((round_winner != 0u) ? 22 : 20);
		if (round_winner == 0u)
		{
			cycles((p_player->old_fei.rekka_chain_ready != 0u) ? 22 : 20);
			if (p_player->old_fei.rekka_chain_ready != 0u)
			{
				old_fei(p_player).rekka_next_hit(frame_word, loader_facing, frames_left, anim_record, anim_loader);
				return;
			}
		}
	}
	const uint8_t end = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)end >= 0 ? 22 : 20);
	if ((int8_t)end >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(12);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Rekkaken's last hit by its variant (0x0A6C02): its four advances and its recovery. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, the sound request's pan on the way (the original's D2). As
   fei::rekkaken_last_hit. */
void old_fei::rekkaken_last_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t variant = p_player->state_variant;
	set_low_word(frame_word, old_fei_rekkaken_sub_8_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case REKKA_ADVANCE_1:
		frame_word = old_fei(p_player).rekka_advance(p_player->old_fei.rekka_phase_1_frames, 12u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_ADVANCE_2:
		frame_word = old_fei(p_player).rekka_advance(p_player->old_fei.rekka_phase_2_frames, 22u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_LAST_ADVANCE_3:
		frame_word = old_fei(p_player).rekka_advance(p_player->old_fei.rekka_phase_3_frames, 22u, loader_facing, anim_record, anim_loader);
		return;
	case REKKA_LAST_ADVANCE_4:
		frame_word = old_fei(p_player).rekka_last_advance(loader_facing, anim_record, anim_loader);
		return;
	case REKKA_LAST_RECOVER:
		rekkaken_last_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_fei_rekkaken_sub_8_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The last hit's fourth advance: applies the friction, counting the distance; past the fourth's the next variant
   with its recovery frames (by the strength, into the high byte of speed_select_timer) and the animation's next
   frame; before it the air step. Hands back the frame word the animation advance leaves (the original's D1).
   'anim_record' the animation record the animation advance leaves (the original's A0). 'anim_loader' the animation
   loader entry, the projectile launch's object on the way (the original's A4). As fei::rekka_last_advance. */
uint32_t old_fei::rekka_last_advance(uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	uint32_t frame_word = slide_distance_add(0u);
	const uint16_t distance = my.rekka_phase_4_frames;
	cycles((my.rekka_frames < distance) ? 34 : 36);
	if (my.rekka_frames < distance)
		rekka_air_step(frame_word, loader_facing, anim_record, anim_loader);
	else
	{
		player->state_variant += 2u;
		const uint16_t strength = my.rekkaken_strength;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((old_fei_rekkaken_sub_8_state_variant_6_data[strength >> 1] & 0xFFu) << 8u);
		player->anim_frames_left = 1u;
		cycles(88);
		anim::advance(player, frame_word, anim_record);
	}
	return frame_word;
}

/* The last hit's recovery (fei::rekka_shinken_recover's code, at its own address with other charges): at each frame
   flag (cleared) counts the recovery's frames down, and at their end back to neutral; else advances the animation.
   'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's
   D1). 'loader_facing' the low byte the animation's loader leaves, cleared on the way back to neutral (the
   original's D2). As fei::rekkaken_last_recover. */
void old_fei::rekkaken_last_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->anim_frame &= 0xFF00u;
		const uint8_t left = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
		cycles((left != 1u) ? 42 : 44);
		if (left == 1u)
		{
			cycles(12);
			loader_facing = 0u;
			p_player = player;
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* Applies the friction and adds how far it moved the player toward its facing to the distance (rekka_frames). Hands
   back D1 (its low word the position before). 'start_x' the position before the slide, in its low word (handed
   back) (the original's D1). As fei::slide_distance_add. */
uint32_t old_fei::slide_distance_add(uint32_t start_x)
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
	my.rekka_frames += distance;
	cycles(32);
	return start_x;
}

/* A Rekkaken hit's motion by the strength and the hit (the tables at 0x0A6D00 on): its velocity toward the facing
   and its four distances, the count cleared. Hands back the strength times 16. As fei::rekka_hit_motion_set. */
uint32_t old_fei::rekka_hit_motion_set(uint16_t hits)
{
	const uint16_t hit_x4 = (uint16_t)((uint32_t)hits << 2);
	const uint16_t row = (uint16_t)(((uint32_t)my.rekkaken_strength << 3) + hit_x4);
	player->vel_x = old_fei_rekka_hit_motion_set_data[row / 2u];
	player->accel_x = old_fei_rekka_hit_motion_set_accel_x[row / 2u];
	cycles((player->facing != FACING_LEFT) ? 116 : 114);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	const uint32_t strength_x16 = (uint16_t)((uint32_t)my.rekkaken_strength << 4);
	const uint16_t distances = (uint16_t)(hit_x4 * 2u + strength_x16);
	my.rekka_phase_1_frames = old_fei_rekka_hit_motion_set_rekka_phase_1_frames[distances / 2u];
	my.rekka_phase_2_frames = old_fei_rekka_hit_motion_set_rekka_phase_2_frames[distances / 2u];
	my.rekka_phase_3_frames = old_fei_rekka_hit_motion_set_rekka_phase_3_frames[distances / 2u];
	my.rekka_phase_4_frames = old_fei_rekka_hit_motion_set_rekka_phase_4_frames[distances / 2u];
	my.rekka_frames = 0u;
	cycles(158);
	return strength_x16;
}

/* The Shien Kyaku by its substate (0x0A6DD8): outside the hit freeze; during it counts the freeze down. 'frame_word'
   the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'throw_reach' the push separation's overlap the return to neutral leaves (the original's D4). As
   fei::shien_kyaku. */
void old_fei::shien_kyaku(uint16_t special_id, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_fei_shien_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHIEN_START:
		old_fei(p_player).shien_kyaku_start(substate, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHIEN_TAKEOFF:
		old_fei(p_player).shien_kyaku_takeoff(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHIEN_RISE:
		old_fei(p_player).shien_kyaku_rise(frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case SHIEN_LAND:
		landing_clamp_air_state_pair_sound(p_player, frame_word, sound_pan, third, anim_record, kept_pointer);    /* (the original has its own copy) */
		return;
	case SHIEN_RECOVER:
		anim::high_byte_advance_or_neutral(frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_fei_shien_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shien Kyaku's start: its motion from the tables by 'substate_word' (its low byte the strength), its animation
   (group 0x50, by the strength) and its voice. 'substate_word' the substate word whose high byte the index keeps
   (the original's D0). 'frame_word' the sound request's id (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader set_animation leaves, the sound request's kept value on the way (the original's A4). As
   fei::shien_kyaku_start. */
void old_fei::shien_kyaku_start(uint16_t substate_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint32_t row = (substate_word & ~0xFFu) | my.shien_kyaku_strength;
	player->vel_x = old_fei_shien_kyaku_start_vel_x[(int16_t)row / 2];
	player->vel_y = old_fei_shien_kyaku_start_vel_y[(int16_t)row / 2];
	player->accel_x = old_fei_shien_kyaku_start_accel_x[(int16_t)row / 2];
	player->accel_y = old_fei_shien_kyaku_start_accel_y[(int16_t)row / 2];
	uint32_t anim_index = row >> 1;
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(146);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x17600A0u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The Shien Kyaku's takeoff: advances the animation with the player's trail; at its flag airborne, with the kick's
   sound. 'frame_word' the value the trail and the sound request keep (the original's D1). 'kept_pointer' the value
   the sound request keeps (the original's A4). As fei::shien_kyaku_takeoff. */
void old_fei::shien_kyaku_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The Shien Kyaku's rise: advances the animation with the player's trail; at the top with the animation's flag, the
   fall's animation (group 0x50, 3 on, by the strength); else no motion back, and the friction toward the facing.
   'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's
   D1). 'anim_record' the animation record the animation advance leaves (the original's A0). 'anim_loader' the
   animation loader set_animation leaves, the trail's kept value on the way (the original's A4). As
   fei::shien_kyaku_rise, without the computer's. */
void old_fei::shien_kyaku_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
			uint32_t anim_index = (uint8_t)((my.shien_kyaku_strength >> 1) + 3u);
			frame_word = 0x50u;
			bool negative = false;
			cycles(42);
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
