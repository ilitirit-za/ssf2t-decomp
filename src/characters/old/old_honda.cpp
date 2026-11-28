/**
 *    Name:        characters/old/old_honda.cpp
 *    Description: E. Honda as the earlier version (the old roster) has him, as the class old_honda on the player
 *                 record: the motions of his special moves and their commits, his reversal, his normals and
 *                 throws, and his special moves (Super Zutsuki, Hundred Hand Slap, Sumo Smash). Mostly the moves
 *                 of characters/honda.cpp with older numbers, without the Oni Muso and the Oicho Throw
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    His special moves' strengths are 0, 1, 2 (light, medium, heavy); an attack's button in action_anim_sel is
 *    STRENGTH_LIGHT, STRENGTH_MEDIUM, STRENGTH_HEAVY (0, 2, 4). The Hundred Hand Slap's fields in his record are
 *    named by its Japanese name, hyakuretsu_harite.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, a standing normal (action mode ACTION_STAND), the
   punch's or the kick's by the action phase, counted in attacks_started; the chain allowance (light_attack)
   cleared. p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked strength, then
   the jump table's offset (the original's D1). */
void old_honda::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_honda_input_edge_i_table[action_phase / 2u]);
	cycles(92);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_honda_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* The J bank's attack start: on an attack button's edge, a crouching normal (action mode ACTION_CROUCH), its
   step the strength halved with its sound, counted in attacks_started. p_zero set where there was no edge, else
   clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1).
   'sound_pan' the normal's sound pan (the original's D2). 'third' the sound's third longword (the original's D3).
   'kept_pointer' kept across the sound request (the original's A4). */
void old_honda::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_honda_input_edge_j_table[action_phase / 2u]);
	cycles(68);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		action_step_from_anim_sel(player, picked_strength, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(old_honda_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* The K bank's attack start: on an attack button's edge, counted in attacks_started, a jumping normal (action
   mode ACTION_JUMP), the punch's or the kick's by the action phase. p_zero set where there was no edge, else
   clear; p_negative cleared. 'picked_strength' the attack's picked strength, then the jump table's offset (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'anim_loader'
   the animation loader entry set_animation leaves (the original's A4). */
void old_honda::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_honda_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_honda_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(28);
	p_negative = false;
	p_zero = false;
}

/* Honda's motions, polled each frame: the reversal latch cleared, then the Super Zutsuki, the Sumo Smash and, by
   its step (the table at 0x099874), the Hundred Hand Slap's mash. 'motion_word' the motion word the last motion
   leaves, handed back (the original's D1). 'pressed_bit' the last punch's bit if newly pressed (the original's
   D2). */
void old_honda::motion_driver(uint32_t &motion_word, uint32_t &pressed_bit)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = headbutt_motion(motion_word);
	cycles(18);
	motion_word = sumo_smash_motion(motion_word);
	cycles(10);
	const uint8_t step = my.hyakuretsu_harite_motion_step;
	set_low_word(motion_word, old_honda_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SLAP_MOTION_START:
		hundred_hand_slap_mash_init();
		break;
	case SLAP_MOTION_MASH:
		pressed_bit = hundred_hand_slap_mash_step(motion_word);
		break;
	default:
		invalid_jump(old_honda_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The strength a special move's buttons pick: 0 with the light one, else 1 with the medium one, else 2. */
uint32_t old_honda::button_strength(uint16_t buttons, uint16_t light, uint16_t medium)
{
	cycles((buttons & light) != 0u ? 24 : 22);
	if ((buttons & light) != 0u)
		return 0u;
	cycles((buttons & medium) != 0u ? 24 : 22);
	if ((buttons & medium) != 0u)
		return 1u;
	cycles(4);
	return 2u;
}

/* A motion that came with its button too early or not held: unless a reversal was already noted this frame,
   notes one where the player has a reversal pending. */
void old_honda::reversal_latch(void)
{
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch != 0u)
		return;
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
}

/* The Sumo Smash's motion (charge down, then up and a kick) by its step (the table at 0x099586). 'motion_word'
   the motion's working word: the step's table entry, then what the step leaves (the original's D1). */
uint32_t old_honda::sumo_smash_motion(uint32_t motion_word)
{
	const uint8_t step = my.sumo_smash_motion_step;
	set_low_word(motion_word, old_honda_sumo_smash_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUMO_MOTION_START:
		sumo_smash_motion_restart();
		return motion_word;
	case SUMO_MOTION_CHARGE:
		sumo_smash_motion_charge();
		return motion_word;
	case SUMO_MOTION_RELEASE:
		sumo_smash_motion_release();
		return motion_word;
	case SUMO_MOTION_UP_KICK:
		return sumo_smash_motion_up_kick(motion_word);
	case SUMO_MOTION_KICK:
		return sumo_smash_motion_kick(motion_word);
	default:
		invalid_jump(old_honda_sumo_smash_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the Sumo Smash's motion again: its charge (SUMO_MOTION_CHARGE), its time from 0x0983B3. */
void old_honda::sumo_smash_motion_restart(void)
{
	my.sumo_smash_motion_step = SUMO_MOTION_CHARGE;
	my.sumo_smash_motion_window = input_step_init_983b3_data;
	cycles(64);
}

/* The Sumo Smash's charge: while down is held, counts it down and steps on at its end; letting go starts again. */
void old_honda::sumo_smash_motion_charge(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		sumo_smash_motion_restart();
		return;
	}
	const uint8_t window = my.sumo_smash_motion_window;
	my.sumo_smash_motion_window = window - 1u;
	cycles((window != 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.sumo_smash_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (0x0995D8). */
void old_honda::sumo_smash_motion_release(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return;
	}
	my.sumo_smash_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.sumo_smash_motion_window = old_honda_sumo_smash_motion_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up steps on with a window of 0xC and, with a kick pressed or released, picks the move's
   strength (sumo_smash_strength_pick); the window out, the motion starts again. 'motion_word' the motion's working
   word: the step's table entry, then the button mask (the original's D1). */
uint32_t old_honda::sumo_smash_motion_up_kick(uint32_t motion_word)
{
	const uint8_t window = my.sumo_smash_motion_window;
	my.sumo_smash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		sumo_smash_motion_restart();
		return motion_word;
	}
	const uint16_t up = player->curr_input_facing & UP;
	cycles((up == 0u) ? 30 : 28);
	if (up == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.sumo_smash_motion_step += 2u;
	my.sumo_smash_motion_window = 0xCu;
	set_low_word(motion_word, KICKS);
	cycles(58);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sumo_smash_strength_pick((uint16_t)buttons);
}

/* The last step: within the window, a kick pressed or released picks the move's strength; the window out, the
   motion starts again. (Its charges differ from the step before's: 28 where that has 24, and 10/8 the other way
   round after the release test, as in the original.) 'motion_word' the motion's working word: the step's table
   entry, then the button mask (the original's D1). */
uint32_t old_honda::sumo_smash_motion_kick(uint32_t motion_word)
{
	const uint8_t window = my.sumo_smash_motion_window;
	my.sumo_smash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		sumo_smash_motion_restart();
		return motion_word;
	}
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sumo_smash_strength_pick((uint16_t)buttons);
}

/* The Sumo Smash's strength, by the kick; while the window left is at least the strength's (0x099694), notes it as
   the reversal (SUMO_SMASH, unless one was noted this frame) and, with the button held, commits it; else a
   reversal is noted (reversal_latch). Hands back the strength times two, then the word the hold test leaves (the
   original's D1). */
uint32_t old_honda::sumo_smash_strength_pick(uint16_t buttons)
{
	uint32_t strength = button_strength(buttons, LIGHT_KICK, MEDIUM_KICK);
	my.sumo_smash_strength_pending = strength;
	strength = (uint16_t)(strength * 2u);
	const uint8_t needed = (uint8_t)old_honda_strength_pick_data[strength / 2u];
	cycles((my.sumo_smash_motion_window < needed) ? 52 : 50);
	if (my.sumo_smash_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SUMO_SMASH;
		player->reversal_strength = my.sumo_smash_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	strength = action_hold_plain(released);
	cycles(released ? 10 : 12);
	if (released)
	{
		sumo_smash_commit();
		return strength;
	}
	reversal_latch();
	cycles(16);
	return strength;
}

/* Commits the Sumo Smash: the special move state, its strength, the substate and variant cleared, its motion's
   step cleared, the attack flag set and the attack counted. */
void old_honda::sumo_smash_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.sumo_smash_strength = my.sumo_smash_strength_pending;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.sumo_smash_motion_step = SUMO_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = SUMO_SMASH;
	attacks_started++;
	cycles(168);
}

/* The Super Zutsuki's motion (charge back, then forward and a punch) by its step (the table at 0x0996D8).
   'motion_word' the motion's working word: the step's table entry, then the button mask (the original's D1). */
uint32_t old_honda::headbutt_motion(uint32_t motion_word)
{
	const uint8_t step = my.headbutt_motion_step;
	set_low_word(motion_word, old_honda_headbutt_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case HEADBUTT_MOTION_START:
		headbutt_motion_arm();
		return motion_word;
	case HEADBUTT_MOTION_CHARGE:
		headbutt_motion_charge();
		return motion_word;
	case HEADBUTT_MOTION_RELEASE:
		headbutt_motion_release();
		return motion_word;
	case HEADBUTT_MOTION_FORWARD_PUNCH:
		return headbutt_motion_forward_punch(motion_word);
	case HEADBUTT_MOTION_PUNCH:
		return headbutt_motion_punch(motion_word);
	default:
		invalid_jump(old_honda_headbutt_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the charge: steps on, its time from 0x0983B2, no window. */
void old_honda::headbutt_motion_arm(void)
{
	my.headbutt_motion_step += 2u;
	my.headbutt_charge_timer = old_honda_headbutt_charge_time;
	my.headbutt_motion_window = 0u;
	cycles(80);
}

/* The charge: while back is held, counts its time down and steps on at its end; letting go starts its time (and
   no window) again. */
void old_honda::headbutt_motion_charge(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		my.headbutt_charge_timer = old_honda_headbutt_charge_time;
		my.headbutt_motion_window = 0u;
		cycles(64);
		return;
	}
	const uint8_t timer = my.headbutt_charge_timer;
	my.headbutt_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.headbutt_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window (0x09972E). The same C as old_blanka::rolling_attack_let_go,
   at its own addresses. */
void old_honda::headbutt_motion_release(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	my.headbutt_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.headbutt_motion_window = old_honda_headbutt_motion_window_seed_headbutt_motion_window[random & 0x1Fu];
	cycles(30);
	cycles(16);
}

/* Within the window, forward (the stick exactly FORWARD) steps on, arms the press timer (8) and the strength
   limit (6) and, with a punch pressed or released, picks the move's strength (headbutt_strength_pick); the window
   out, the motion starts again. 'motion_word' the motion's working word: the step's table entry, then the button
   mask (the original's D1). */
uint32_t old_honda::headbutt_motion_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.headbutt_motion_window;
	my.headbutt_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.headbutt_motion_step = HEADBUTT_MOTION_START;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != FORWARD) ? 38 : 36);
	if (stick != FORWARD)
	{
		cycles(16);
		return motion_word;
	}
	my.headbutt_motion_step += 2u;
	my.headbutt_press_timer = 8u;
	my.headbutt_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
	cycles(74);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return headbutt_strength_pick((uint8_t)buttons);
}

/* The last step: a punch pressed or released picks the move's strength; else the press timer ticks
   (headbutt_press_tick). (The release test's charges are 10/8 the other way round from the step before's, as in
   the original.) 'motion_word' the motion's working word: the step's table entry, then the button mask (the
   original's D1). */
uint32_t old_honda::headbutt_motion_punch(uint32_t motion_word)
{
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			headbutt_press_tick();
			return motion_word;
		}
	}
	return headbutt_strength_pick((uint8_t)buttons);
}

/* The Super Zutsuki's strength, by the punch; while the strength limit allows it (strength x 2 + 2 at most the
   limit), notes it as the reversal (HEADBUTT, whatever was noted this frame) and, with the button held, commits
   it; else, with a reversal pending, notes one. Then the press timer ticks. Hands back the strength x 2 + 2, then
   the word the hold test leaves (the original's D1). */
uint32_t old_honda::headbutt_strength_pick(uint8_t buttons)
{
	uint32_t strength = button_strength(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	my.headbutt_strength_pending = strength;
	strength = (uint8_t)(strength * 2u + 2u);
	const uint8_t limit = my.headbutt_strength_limit;
	cycles((limit < strength) ? 42 : 40);
	if (limit < strength)
	{
		headbutt_press_tick();
		return strength;
	}
	player->reversal_id = HEADBUTT;
	player->reversal_strength = my.headbutt_strength_pending;
	cycles(54);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 12);
	if (released)
	{
		headbutt_commit();
		return strength;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	headbutt_press_tick();
	return strength;
}

/* The press timer's tick: at its end the strength limit comes down by 2 (heavy, then medium, then light no
   more) and the timer restarts at 2; the limit out, the motion starts again. The same C as
   old_blanka::rolling_attack_press_window_step, at its own addresses. */
void old_honda::headbutt_press_tick(void)
{
	const uint8_t press_time = my.headbutt_press_timer;
	my.headbutt_press_timer = press_time - 1u;
	cycles((press_time != 1u) ? 26 : 24);
	if (press_time != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.headbutt_strength_limit;
	my.headbutt_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.headbutt_motion_step = HEADBUTT_MOTION_START;
		cycles(32);
		return;
	}
	my.headbutt_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Super Zutsuki: the special move state, its strength, the special not yet begun, the substate and
   variant cleared, its motion's step cleared, the attack flag set and the attack counted. */
void old_honda::headbutt_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.headbutt_strength = my.headbutt_strength_pending;
	my.hit_landed = 0u;
	my.special_begun = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.headbutt_motion_step = HEADBUTT_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = HEADBUTT;
	attacks_started++;
	cycles(184);
}

/* Honda's reversal (char_dispatch_e_reversal_entry): with a reversal pending and its button held
   (action_hold_plain), commits the special move it names with the reversal's strength. p_zero clear where it
   committed, else set. Returns 1 once the reversal commits, else 0 (the original's D0). 'hold_flag' the word the
   hold test leaves (the original's D1). */
uint32_t old_honda::reversal_entry_e(uint32_t &hold_flag, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	cycles(18);
	hold_flag = action_hold_plain(p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t reversal_id = player->reversal_id;
	my.special_id = reversal_id;
	cycles((reversal_id != HEADBUTT) ? 30 : 28);
	if (reversal_id == HEADBUTT)
	{
		my.headbutt_strength_pending = player->reversal_strength;
		cycles(38);
		headbutt_commit();
	}
	else
	{
		cycles((player->reversal_id == SUMO_SMASH) ? 26 : 24);
		if (player->reversal_id == SUMO_SMASH)
		{
			my.sumo_smash_strength_pending = player->reversal_strength;
			cycles(38);
			sumo_smash_commit();
		}
		else
		{
			const uint8_t strength = player->reversal_strength;
			cycles(30);
			hundred_hand_slap_commit(strength);
		}
	}
	cycles(20);
	p_zero = false;
	return 1u;
}

/* Starts the mash: steps on and arms the three punches' counts. It clears the light punch's presses three
   times, where the medium's and the heavy's would be, as the original does. */
void old_honda::hundred_hand_slap_mash_init(void)
{
	my.hyakuretsu_harite_motion_step += 2u;
	my.hyakuretsu_harite_lp_armed = 1u;
	my.hyakuretsu_harite_lp_presses = 0u;
	my.hyakuretsu_harite_mp_armed = 1u;
	my.hyakuretsu_harite_lp_presses = 0u;
	my.hyakuretsu_harite_hp_armed = 1u;
	my.hyakuretsu_harite_lp_presses = 0u;
	cycles(128);
}

/* Counts each punch's presses (LIGHT_PUNCH, MEDIUM_PUNCH, HEAVY_PUNCH, with windows 0xF, 0xC, 9; the counters at
   the record's bytes 0x99, 0x9B and 0x9D); a punch newly pressed whose count has come to 4 picks the move by its
   strength (the lightest such first), notes it as the reversal (HUNDRED_HAND_SLAP, unless one was noted this
   frame) and, with the button held, commits it; else a reversal is noted. Hands back the last punch's bit if
   newly pressed (the original's D2). 'motion_word' the windows handed to the counts, then the new buttons, then
   the word the hold test leaves (the original's D1). */
uint32_t old_honda::hundred_hand_slap_mash_step(uint32_t &motion_word)
{
	uint32_t pressed_bit = 0;

	my.hyakuretsu_harite_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(motion_word, 0xFu);
	cycles(82);
	button_mash_count(LIGHT_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0x99u);
	set_low_byte(motion_word, 0xCu);
	cycles(42);
	button_mash_count(MEDIUM_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0x9Bu);
	set_low_byte(motion_word, 9u);
	cycles(42);
	pressed_bit = button_mash_count(HEAVY_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0x9Du);
	set_low_word(motion_word, my.hyakuretsu_harite_new_buttons);

	/* the strength (0, 1, 2) of the first new punch whose count has come to 4 (each test as the original
	   makes it: a punch not pressed costs 24 or 22, a count short of 4 24 or 26) */
	uint8_t strength = 0u;
	bool found = false;
	cycles((motion_word & LIGHT_PUNCH) == 0u ? 36 : 34);
	if ((motion_word & LIGHT_PUNCH) != 0u)
	{
		cycles((my.hyakuretsu_harite_lp_presses >= 4u) ? 26 : 24);
		found = my.hyakuretsu_harite_lp_presses >= 4u;
	}
	if (!found)
	{
		strength = 1u;
		cycles((motion_word & MEDIUM_PUNCH) == 0u ? 24 : 22);
		if ((motion_word & MEDIUM_PUNCH) != 0u)
		{
			cycles((my.hyakuretsu_harite_mp_presses >= 4u) ? 26 : 24);
			found = my.hyakuretsu_harite_mp_presses >= 4u;
		}
	}
	if (!found)
	{
		strength = 2u;
		cycles((motion_word & HEAVY_PUNCH) == 0u ? 24 : 22);
		if ((motion_word & HEAVY_PUNCH) == 0u)
		{
			cycles(20);
			return pressed_bit;
		}
		cycles((my.hyakuretsu_harite_hp_presses >= 4u) ? 26 : 24);
		if (my.hyakuretsu_harite_hp_presses < 4u)
		{
			cycles(20);
			return pressed_bit;
		}
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = HUNDRED_HAND_SLAP;
		player->reversal_strength = strength;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	const uint32_t hold_scratch = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		hundred_hand_slap_commit(strength);
		motion_word = hold_scratch;
		return pressed_bit;
	}
	reversal_latch();
	cycles(20);
	motion_word = hold_scratch;
	return pressed_bit;
}

/* Commits the Hundred Hand Slap with its strength: the special move state, the substate and variant cleared, the
   attack flag set. (Unlike the other two commits it does not count the attack.) */
void old_honda::hundred_hand_slap_commit(uint8_t strength)
{
	my.hyakuretsu_harite_strength = strength;
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	my.special_id = HUNDRED_HAND_SLAP;
	cycles(112);
}

/* A punch's count in the mash (a subroutine the original calls three times): its byte at 'counter' + 1 counts
   its presses, its byte at 'counter' the frames left of its window ('window' anew at each press); the window out,
   the count starts again. Hands back D2: its low word the punch's bit if newly pressed. 'pressed_bit' the word
   whose low word comes back as the punch's bit if newly pressed (the original's D2). */
uint32_t old_honda::button_mash_count(uint16_t button, uint8_t window, uint32_t pressed_bit, uint32_t counter)
{
	const uint16_t pressed = my.hyakuretsu_harite_new_buttons & button;
	set_low_word(pressed_bit, pressed);
	cycles((pressed == 0u) ? 26 : 24);
	if (pressed != 0u)
	{
		mem_write8(counter + 1u, mem_read8(counter + 1u) + 1u);
		mem_write8(counter, window);
		cycles(44);
		return pressed_bit;
	}
	const uint8_t frames_left = mem_read8(counter);
	mem_write8(counter, frames_left - 1u);
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left == 1u)
	{
		mem_write8(counter + 1u, 0u);
		mem_write8(counter, window);
		cycles(28);
	}
	cycles(16);
	return pressed_bit;
}

/* A standing punch by its strength (the table at 0x0999B4): the light one, the medium and heavy ones that try a
   throw first. 'sound_id' the jump table's offset, then the sound request's first word (the original's D1). */
void old_honda::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_honda_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light_punch(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_punch_throw_or_normal(curr_input, 0u, STEP_HAND_THROW, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_punch_throw_or_normal(curr_input, 1u, STEP_HEAD_THROW, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_honda_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light punch: action step 0, the chain allowance (light_attack) cleared, and its sound. 'sound_id'
   the sound request's first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept
   across it (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer'
   the caller's pointer kept across the sound request (the original's A4). */
void old_honda::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 0u;
	my.light_attack = 0u;
	cycles(46);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium or heavy punch (the original has the two at their own addresses): with a direction other
   than down held (curr_input & 0xB), tries the throw of kind throw_kind (throw_attempt_grounded): taken, action
   step throw_step; else action step normal_step with that sound variant. */
void old_honda::stand_punch_throw_or_normal(uint8_t curr_input, uint32_t throw_kind, uint8_t throw_step, uint8_t normal_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t direction = curr_input & 0xBu;
	cycles((direction == 0u) ? 18 : 16);
	if (direction != 0u)
	{
		bool missed = false;
		cycles(22);
		throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (!missed)
		{
			player->action_step = throw_step;
			cycles(32);
			return;
		}
	}
	player->action_step = normal_step;
	cycles(30);
	sound_req_variant(normal_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing kick by its strength (the table at 0x099A1C): the shared near or far choices and the throw.
   'sound_id' the jump table's offset, then the sound request's first word (the original's D1). */
void old_honda::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_honda_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		old_honda_stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		old_honda_stand_medium_kick(curr_input, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		old_honda_stand_heavy_kick(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_honda_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping punch (the table at 0x099B04): the chain allowance (light_attack) cleared, its action step by its
   strength (still or moving), and its animation (group 0x48). It hands set_animation A4 zero, as the decompiled
   original did. 'anim_group' the jump table's offset, then the punch's sound word, then the animation group 0x48
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2).
   'anim_loader' the caller's pointer kept across the sound request, then the animation loader entry, zeroed for
   set_animation (the original's A4). */
void old_honda::jump_punch_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	my.light_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_honda_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	case STRENGTH_MEDIUM:
		action_step_1_or_4(anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	case STRENGTH_HEAVY:
		action_step_2_or_5(anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(old_honda_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x48u);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The jumping kick (the table at 0x099B6A): its action step by its strength (still or moving; the medium one
   moving with down held its own), and its animation (group 0x4A). It hands set_animation A4 zero, as the
   decompiled original did. 'anim_group' the jump table's offset, then the kick's sound word, then the animation
   group 0x4A (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's
   D2). 'anim_loader' the caller's pointer kept across the sound request, then the animation loader entry, zeroed
   for set_animation (the original's A4). */
void old_honda::jump_kick_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_honda_jump_kick_pick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	case STRENGTH_MEDIUM:
		honda_jump_medium_kick(curr_input, anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	case STRENGTH_HEAVY:
		action_step_2_or_5(anim_loader, player, anim_group, loader_facing, third);    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(old_honda_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Au);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The normal attack's state (as honda::normal_state, without the jumping normal; table 0x099BDC): while the hit
   freeze lasts, counts it down; otherwise runs the normal by the action mode: standing (normal_stand), crouching
   (normal_crouch). 'char_x4' the word whose high byte the action mode's index keeps (the original's D0).
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_honda_normal_state_table[(int16_t)action_mode / 2]);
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
		invalid_jump(old_honda_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase (table 0x099BEC): the punch (normal_stand_punch) or the kick
   (normal_stand_kick). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way
   (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_honda_normal_stand_table[(int16_t)action_phase / 2]);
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
		invalid_jump(old_honda_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (table 0x099BFE): the plain normals, the hand throw (STEP_HAND_THROW:
   hand_throw) and the head throw (STEP_HEAD_THROW: head_throw). 'frame_word' the animation frame word the advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave
   (the original's D4). */
void old_honda::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_honda_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_HAND_THROW:
		hand_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_HEAD_THROW:
		head_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (table 0x099C14): its animation's start (normal_plain_start), then its run
   (normal_plain_animate). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way
   (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_honda_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_honda(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: steps on and starts its animation, the group by the action mode and phase (0x099C36),
   the index the action step. The same C as the shared action_phase_animation_start, at its own addresses.
   'substate' the substate word, its high byte kept in the group's index (the original's D0). 'group_out' the
   animation group started, in its low word (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t old_honda::normal_plain_start(uint16_t substate, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	uint16_t mode_x2 = (uint16_t)((substate & ~0xFFu) | player->action_mode);
	mode_x2 = (uint16_t)((mode_x2 & ~0xFFu) | (uint8_t)(mode_x2 * 2u));
	uint32_t anim_group = old_honda_normal_anim_group[(int16_t)((mode_x2 & ~0xFFu) | (uint8_t)(mode_x2 + player->action_phase)) / 2];
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's run: its animation out, back to neutral; else it animates, unless a chain is allowed
   (light_attack) at this frame and his attack button comes newly (as written, never: the test reads the same
   input twice) and the stand's checks let it: then the next normal, the near or far one by the gap to the
   opponent; the checks failing, the neutral handler of his pose (neutral_handlers, by the pose). 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->old_honda.light_attack == 0u) ? 22 : 20);
	if (player->old_honda.light_attack == 0u)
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
	const uint16_t pressed = ~player->curr_input & player->curr_input & player->old_honda.attack_button;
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
		player->action_step = player->old_honda.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = (((uint32_t)player->old_honda.near_range_high << 8u) | player->old_honda.near_range_low);
		cycles((near_range <= x_gap) ? 98 : 96);
		if (x_gap < near_range)
		{
			player->action_step = player->old_honda.near_action_step;
			cycles(30);
		}
		/* (the group by the action mode and phase, the gap's high byte kept in the index) */
		const uint16_t group_index = (uint16_t)((x_gap & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
		set_low_word(frame_word, old_honda_normal_anim_group[(int16_t)group_index / 2]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(64);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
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

/* The hand throw (punch STEP_HAND_THROW) by its substate (table 0x099CA6): its start, its hit, the wait for the
   hit to land, and its end. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the
   way (the original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3).
   'throw_reach' the throw reach the throw helpers leave, the hit's damage word on the way (the original's D4). */
void old_honda::hand_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_honda_hand_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HAND_THROW_START:
		anim_loader = old_honda(p_player).hand_throw_start(frame_word, loader_facing);
		return;
	case HAND_THROW_HIT:
		old_honda(p_player).hand_throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case HAND_THROW_HIT_CHECK:
		hand_throw_hit_check(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case HAND_THROW_RECOVER:
		hand_throw_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_hand_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hand throw's start: turns round unless back is held, and its animation (group 0x40). 'group_out' the
   animation group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t old_honda::hand_throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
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
	uint32_t anim_group = 0x40u;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The hand throw's hit: animates; at a frame whose byte is negative, its sound (the frame's flag cleared); at a
   positive one, steps on and the throw's hit on the opponent (reaction 0, 0xB, away from him). 'frame_word' the
   animation frame word, the sound's first word, then the hit's facing (the original's D1). 'hit_class' the sound
   pan, then the hit's class (the original's D2). 'effect_object' the effect object the hit leaves, kept across the
   sound (the original's A4). */
void old_honda::hand_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles((frame & 0x80u) ? 10 : 8);
	if (frame & 0x80u)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x14C0076u;
		cycles(46);
		sound_req_player_saved(player, frame_word, hit_class, third, effect_object);
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	hit_class = 0xBu;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	cycles(62);
	hit_apply(0u, frame_word, hit_class, damage, ignored, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The hand throw's wait for its hit: until its animation's end (frame 0x8000), animates, once the hit has come
   (opponent_hit_cornered) stepping on with two frames off what is left; at the end, the hand throw's step back. */
void old_honda::hand_throw_hit_check(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->anim_frame != 0x8000u) ? 26 : 24);
	if (player->anim_frame == 0x8000u)
	{
		loader_facing = hand_throw_step_back(frame_word, frames_left, throw_reach, anim_loader, p_player);
		return;
	}
	bool zero = false;
	uint32_t ignored = 0;
	cycles(18);
	opponent_hit_cornered(player, ignored, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		player->anim_frames_left -= 2u;
		cycles(56);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The hand throw's end: at its animation's end (frame 0x8000), its step back; else animates. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void old_honda::hand_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->anim_frame != 0x8000u) ? 26 : 24);
	if (player->anim_frame == 0x8000u)
	{
		loader_facing = hand_throw_step_back(frame_word, frames_left, throw_reach, anim_loader, p_player);
		return;
	}
	cycles(10);
	uint32_t ignored = 0;
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The hand throw's step back (the original has it at the end of both its last substates): turns round, steps 0x28
   the way he then faces and goes back to neutral. 'loader_facing' cleared for the neutral return (the original's
   D2). */
uint32_t old_honda::hand_throw_step_back(uint32_t &frame_word, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	p_player->facing ^= 1u;
	uint16_t step = 0x28u;
	cycles((p_player->facing != FACING_LEFT) ? 50 : 48);
	if (p_player->facing == FACING_LEFT)
	{
		step = (uint16_t)(0u - step);
		cycles(4);
	}
	p_player->pos_x += step;
	cycles(26);
	loader_facing = 0u;
	uint32_t ignored = 0;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	return loader_facing;
}

/* The head throw (punch STEP_HEAD_THROW, kick STEP_KICK_THROW) by its substate (table 0x099D76): its start, then
   its mash. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'throw_reach' the throw
   reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void old_honda::head_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_honda_head_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEAD_THROW_START:
		anim_loader = head_throw_start(frame_word, loader_facing, frames_left, throw_reach, p_player);
		return;
	case HEAD_THROW_MASH:
		head_throw_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_head_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The head throw's start: its animation (group 0x40, 0x42 kicked), its time (0x82), the opponent's mash (0x23)
   and his own (0xC, by 6), then its first mash. 'frame_word' the frame word the mash leaves (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). Returns the animation loader entry the mash leaves
   (the original's A4). */
uint32_t old_honda::head_throw_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	uint32_t work = frame_word;
	set_low_word(work, 0x40u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 46 : 44);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(work, 0x42u);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0, ignored_2 = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, work, loader_facing, ignored, ignored_2, negative);
	/* (its time in the high byte of speed_select_timer) */
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x8200u;
	cycles(42);
	player_methods(player).mash_arm_opponent(0x23u);
	/* (6 either way, as written) */
	set_low_word(work, 6u);
	cycles(((uint8_t)player->anim_frame == 2u) ? 42 : 40);
	if ((uint8_t)player->anim_frame != 2u)
	{
		set_low_word(work, 6u);
		cycles(8);
	}
	cycles(18);
	uint32_t anim_loader = 0;
	anim_loader = player_methods(player).mash_timer(0xCu, work);
	frame_word = work;
	p_player = player;
	head_throw_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
	return anim_loader;
}

/* The head throw's mash: its time out or the opponent's mash out, the opponent's reaction and back to neutral;
   his own mash hurries the animation; at its frames, the hits (the second, at frame 2, with its sounds), each by
   hit_apply_ko, back to neutral where one ends it. 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   hit's damage on the way (the original's D2). 'frames_left' the frames-left word, the hit's variant on the way
   (the original's D3). 'throw_reach' the throw reach, then the hit's x offset (the original's D4). 'anim_loader'
   the animation loader entry set_animation leaves (the original's A4). */
void old_honda::head_throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	/* (its time, in the high byte of speed_select_timer) */
	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time == 1u) ? 26 : 24);
	bool ended = time == 1u;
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
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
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
		p_player = player;
		return;
	}
	/* (the hit's damage, variant and x offsets; at frame 2 another x offset, and the sounds first) */
	loader_facing = 0xAu;
	frames_left = 2u;
	set_low_word(throw_reach, 0xFFC7u);
	uint32_t offset_y = 0x40u;
	uint32_t sounds = 0x111004Du;
	cycles(((uint8_t)player->anim_frame != 2u) ? 62 : 60);
	if ((uint8_t)player->anim_frame == 2u)
	{
		set_low_word(throw_reach, 0xFFD8u);
		sounds = 0x14D0077u;
		cycles(54);
		sound_req_save(frame_word, loader_facing, frames_left, 0x4Du, anim_loader);
		frame_word = 0x111004Du;
		cycles(30);
		sound_req_player(player, frame_word, loader_facing, frames_left, offset_y, anim_loader);
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	cycles(18);
	frame_word = player_methods(player).hit_apply_ko((uint16_t)offset_y, sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* A standing kick by its action step (table 0x099E40): the plain ones, and the head throw (STEP_KICK_THROW:
   head_throw). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_honda_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
	case 12:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_KICK_THROW:
		head_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching normal: its action phase checked (table 0x099E5C, both entries lead on to normal_crouch_step).
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_honda_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		break;
	default:
		invalid_jump(old_honda_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_crouch_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A crouching normal by its action step (table 0x099E6E, steps 0 to 2 all plain): a plain normal. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_honda::normal_crouch_step(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_honda_normal_crouch_step_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_honda_normal_crouch_step_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* Honda's special move state (player_arm_special's row 18 of char_dispatch_f_reversal_state): in his hit freeze,
   counts it down (noting it in hit_landed) until its last frame; then, the special begun (its first frame clearing
   hit_landed), runs it by special_id (table 0x099EA4). 'frame_word' the animation frame word the advance leaves,
   the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw
   reach the throw helpers leave (the original's D4). 'anim_record' the animation record the advance leaves (the
   original's A0). */
void old_honda::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		const uint8_t hitfreeze = player->hitfreeze_counter;
		player->hitfreeze_counter = hitfreeze - 1u;
		cycles((hitfreeze == 1u) ? 26 : 24);
		if (hitfreeze != 1u)
		{
			player->old_honda.hit_landed = player->hitfreeze_counter;
			cycles(36);
			return;
		}
	}
	cycles((player->old_honda.special_begun != 0u) ? 22 : 20);
	if (player->old_honda.special_begun == 0u)
	{
		player->old_honda.special_begun = 1u;
		player->old_honda.hit_landed = 0u;
		cycles(32);
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | player->old_honda.special_id);
	set_low_word(frame_word, old_honda_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case SUMO_SMASH:
		sumo_smash(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HEADBUTT:
		headbutt(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HUNDRED_HAND_SLAP:
		hundred_hand_slap(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sumo Smash by its substate (table 0x099EB6): start, takeoff, rise, its animation, landing and the end.
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'loader_facing' the facing byte the animation loader leaves (the original's D2). 'throw_reach' the throw reach
   the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void old_honda::sumo_smash(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_honda_sumo_smash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SUMO_START:
		old_honda(p_player).sumo_smash_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SUMO_TAKEOFF:
		old_honda(p_player).sumo_smash_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUMO_RISE:
		old_honda(p_player).sumo_smash_rise(frame_word, anim_record);
		return;
	case SUMO_ANIMATE:
		old_honda(p_player).sumo_smash_animate(frame_word, anim_record);
		return;
	case SUMO_LAND:
		old_honda(p_player).sumo_smash_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUMO_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_honda_sumo_smash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sumo Smash's start: its animation (group 0x52) by its strength, and its speed, rise and their slowing from
   the strength's row of four words (0x099F02 on), forward the way he faces. 'anim_group' the animation group handed
   to set_animation (the original's D1). */
void old_honda::sumo_smash_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = my.sumo_smash_strength;
	anim_group = 0x52u;
	cycles(54);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	const uint16_t row = (uint16_t)((uint32_t)my.sumo_smash_strength << 3);
	player->vel_x = old_honda_sumo_smash_sub_0_data[row / 2u];
	player->accel_x = old_honda_sumo_smash_start_accel_x[row / 2u];
	player->vel_y = old_honda_sumo_smash_start_vel_y[row / 2u];
	player->accel_y = old_honda_sumo_smash_start_accel_y[row / 2u];
	cycles((player->facing != FACING_LEFT) ? 138 : 136);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The Sumo Smash's takeoff: at a frame of 0, steps on into the air with its sound (0x76, player 2's 0x14C, panned
   by his facing; the sound's registers saved and restored about it); animates. The same C as
   honda::sumo_smash_takeoff, at its own addresses. 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte, saved and restored about the
   sound (the original's D2). 'third' the sound request's third longword, restored after it (the original's D3).
   'kept_pointer' the caller's pointer, saved and restored about the sound (the original's A4). */
void old_honda::sumo_smash_takeoff(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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
	cycles(50);
	sound_req_save(frame_word, loader_facing, third, 0u, kept_pointer);
	uint16_t sound_id = 0x76u;
	cycles((player->index == PLAYER_1) ? 30 : 28);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x14Cu;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	third = 0x3400098u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	uint32_t ignored = 0;
	cycles(18);
	sound_request_restore(frame_word, loader_facing, third, ignored, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Sumo Smash's rise: with friction; at a frame of 0, animates; once its speed across has turned back (against
   the way he faces), its peak: steps on with no speed across, rising 4 pixels a frame and falling 0x4C, and
   animates. The same C as honda::sumo_smash_rise, at its own addresses. 'frame_word' the frame word of the record
   the advance left (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void old_honda::sumo_smash_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	const auto peak = [&] {
		player->substate += 2u;
		player->vel_x = 0;
		player->vel_y = -0x400;
		player->accel_x = 0;
		player->accel_y = 0x4C;
		cycles(90);
		anim::advance(player, frame_word, anim_record);
	};

	cycles(18);
	apply_friction(player);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
			cycles(16);
		else
			peak();
		return;
	}
	cycles((int16_t)player->vel_x >= 0 ? 22 : 20);
	if ((int16_t)player->vel_x >= 0)
	{
		cycles(16);
		return;
	}
	cycles(10);
	peak();
}

/* The Sumo Smash's fall's animation: at a frame not negative, steps on; animates. The same C as
   honda::sumo_smash_animate, at its own addresses. 'frame_word' the frame word of the record the advance left (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void old_honda::sumo_smash_animate(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles((int8_t)(uint8_t)player->anim_frame < 0 ? 22 : 20);
	if ((int8_t)(uint8_t)player->anim_frame >= 0)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Sumo Smash's landing: with friction; onto the floor, steps on, on the ground, with the landing's sounds, and
   animates; else animates while at a frame of 0. The same C as honda::sumo_smash_land, at its own addresses.
   'frame_word' the ground gap floor_clamp leaves, then the animation frame word the advance leaves (the original's
   D1). */
void old_honda::sumo_smash_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	uint32_t clamped = 0;
	uint32_t spare = 0;
	bool above_floor = false;
	cycles(18);
	floor_clamp(player, clamped, frame_word, above_floor);
	cycles(above_floor ? 10 : 8);
	if (above_floor)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Super Zutsuki by its substate (table 0x099FEE): start, launch, flight, its rush, the rebound and the end.
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'loader_facing' the facing byte the animation loader leaves (the original's D2). 'anim_loader' the animation
   loader entry set_animation leaves (the original's A4). */
void old_honda::headbutt(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_honda_headbutt_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = old_honda(p_player).headbutt_start(frame_word, loader_facing, third, anim_record);
		return;
	case HEADBUTT_LAUNCH:
		old_honda(p_player).headbutt_launch(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_FLIGHT:
		old_honda(p_player).headbutt_flight();
		return;
	case HEADBUTT_RUSH:
		frame_word = old_honda(p_player).headbutt_rush(frame_word);
		return;
	case HEADBUTT_REBOUND:
		old_honda(p_player).headbutt_rebound(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_RECOVER:
		headbutt_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_honda_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Super Zutsuki's start: its animation (group 0x50) and speed (0x099FFA) by its strength, forward the way he
   faces; then its launch at once. 'anim_group' the animation group, then the launch's frame word (the original's
   D1). 'third' the sound request's third longword (the original's D3). */
uint32_t old_honda::headbutt_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_index = my.headbutt_strength;
	set_low_word(anim_group, 0x50u);
	cycles(54);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	player->vel_x = old_honda_headbutt_sub_0_data[my.headbutt_strength];
	cycles((player->facing != FACING_LEFT) ? 64 : 62);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	headbutt_launch(anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The launch: a hit landed, the bounce back (headbutt_bounce_back); at frame 1 of its animation, steps on (the
   difficulty's event) into the air (its motion's step cleared, 0xA frames of flight, the byte unread_a7 0x2D, no
   fall) with its sound on his side; animates. 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation
   record, handed to the difficulty's event and the advance (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves (the original's A4). */
void old_honda::headbutt_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((my.hit_landed != 0u) ? 22 : 24);
	if (my.hit_landed != 0u)
	{
		headbutt_bounce_back();
		return;
	}
	cycles(((uint8_t)player->anim_frame != 1u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 1u)
	{
		player->substate += 2u;
		cycles(34);
		uint32_t ignored = 0, ignored_2 = 0;
		difficulty_event(ignored, ignored_2, anim_record);
		my.headbutt_motion_step = HEADBUTT_MOTION_START;
		my.unread_a7 = 0x2Du;
		my.headbutt_timer = 0xAu;
		player->vel_y = 0;
		my.hit_landed = 0u;
		player->air_state = 1u;
		const uint8_t side = player->facing ^ 1u;
		frame_word = 0x14E0078u;
		set_low_word(third, 0xA0u);
		cycles(154);
		sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The flight: a hit landed, steps on; its time out, steps on with the rush's time (0x28, the light one's 9);
   moves. */
void old_honda::headbutt_flight(void)
{
	cycles((my.hit_landed == 0u) ? 22 : 20);
	if (my.hit_landed != 0u)
	{
		player->substate += 2u;
		cycles(32);
		return;
	}
	const uint8_t timer = my.headbutt_timer;
	my.headbutt_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		player->substate += 2u;
		my.headbutt_timer = 0x28u;
		cycles((my.headbutt_strength != 0u) ? 54 : 52);
		if (my.headbutt_strength == 0u)
		{
			my.headbutt_timer = 9u;
			cycles(16);
		}
		my.hit_landed = 0u;
		cycles(16);
	}
	cycles(10);
	apply_velocity(player);
}

/* The rush: a hit landed or a push between the players, the bounce back; at the wall he faces or its time out, on
   to the end (two substates on); moves. Hands back 'wall_flags', the word whose low byte gets the wall's flags (the
   original's D1). */
uint32_t old_honda::headbutt_rush(uint32_t wall_flags)
{
	cycles((my.hit_landed != 0u) ? 22 : 20);
	if (my.hit_landed != 0u)
	{
		headbutt_bounce_back();
		return wall_flags;
	}
	set_low_byte(wall_flags, player->cornered_flag);
	wall_flags |= player->wall_contact;
	const uint8_t at_wall = (player->facing + 1u) & wall_flags;
	cycles((at_wall != 0u) ? 54 : 52);
	if (at_wall != 0u)
	{
		player->substate += 4u;
		cycles(16);
		cycles(10);
		apply_velocity(player);
		return wall_flags;
	}
	cycles((collision_push_flag != 0u) ? 22 : 20);
	if (collision_push_flag != 0u)
	{
		headbutt_bounce_back();
		return wall_flags;
	}
	const uint8_t timer = my.headbutt_timer;
	my.headbutt_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		player->substate += 4u;
		cycles(16);
	}
	cycles(10);
	apply_velocity(player);
	return wall_flags;
}

/* The rebound: with friction, animates until frame 2; then steps on with the landing's sounds. The same C as
   honda::headbutt_rebound, at its own addresses. 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). */
void old_honda::headbutt_rebound(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(26);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* The Super Zutsuki's end, on the floor: its animation out, stops and stands (human_neutral_stand, hit_landed
   cleared); else animates. The original clears air_state twice on the way out. 'frame_word' the animation frame
   word the advance or the neutral stand leaves (the original's D1). 'anim_record' the animation record the advance
   or the neutral stand leaves (the original's A0). */
void old_honda::headbutt_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->air_state = 0u;
	const uint16_t ended = player->anim_frame & 0x8000u;
	cycles((ended != 0u) ? 46 : 44);
	if (ended != 0u)
	{
		player->vel_x = 0;
		player->air_state = 0u;
		player->old_honda.hit_landed = 0u;
		cycles(60);
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	else
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The bounce back off a hit or a push: the rebound (HEADBUTT_REBOUND), back at 4 pixels a frame slowing by 0x20
   (against the way he faces). */
void old_honda::headbutt_bounce_back(void)
{
	player->substate = HEADBUTT_REBOUND;
	player->vel_x = 0x400;
	player->vel_y = 0;
	player->accel_x = -0x20;
	player->accel_y = 0;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(16);
}

/* The Hundred Hand Slap by its substate (table 0x09A148): start, windup, slapping, end. 'frame_word' the animation
   frame word the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach
   the throw helpers leave (the original's D4). */
void old_honda::hundred_hand_slap(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, old_honda_hundred_hand_slap_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case SLAP_START:
		anim_loader = old_honda(p_player).hundred_hand_slap_start(frame_word, loader_facing, third, anim_record);
		return;
	case SLAP_WINDUP:
		old_honda(p_player).hundred_hand_slap_windup(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SLAP_SLAPPING:
		old_honda(p_player).hundred_hand_slap_slapping(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SLAP_END:
		anim::high_byte_zero_advance_or_neutral_b(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_honda_hundred_hand_slap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hundred Hand Slap's start: its animation (group 0x4E) by its strength, then the windup at once. 'anim_group'
   the animation group, then what the windup leaves (the original's D1). Returns the animation loader's address (the
   original's A4). */
uint32_t old_honda::hundred_hand_slap_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_index = my.hyakuretsu_harite_strength;
	set_low_word(anim_group, 0x4Eu);
	cycles(54);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	hundred_hand_slap_windup(anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The windup: animates until its frame's high byte comes; then steps on, counts the difficulty's event, sets the
   slapping's time (0xF) and slaps at once. 'frame_word' the frame word, handed to the difficulty's event and the
   slapping (the original's D1). 'loader_facing' the facing byte the slapping leaves (the original's D2).
   'anim_record' the animation record the advance or the slapping leaves (the original's A0). 'anim_loader' the
   animation loader entry the slapping leaves (the original's A4). */
void old_honda::hundred_hand_slap_windup(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(34);
	uint32_t ignored = 0;
	difficulty_event(ignored, frame_word, anim_record);
	my.hyakuretsu_harite_timer = 0xFu;
	cycles(16);
	hundred_hand_slap_slapping(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The slapping: its sound (0x14B0075) on the last frame of frame 0x7048; the round over (time out or a winner),
   it ends (the next substate, the end's animation 3 + strength); off the floor, the plain jump. A new punch picks
   the strength and, while the time is above the strength's limit (0x09A222), restarts the time (0xF) and, the
   strength changed, switches the animation at the same frame; without one (or with the time at its limit) the time
   runs down, its end ending the move. While slapping the stick shifts him (hundred_hand_slap_stick_shift).
   'frame_word' the frame word: the sound's first word, the new punches, the animation group (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the strength's time limit and the frame's offset on
   the way (the original's D2). 'anim_record' the animation record, at the switch the resolved frame's address (the
   original's A0). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void old_honda::hundred_hand_slap_slapping(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	/* the slaps' end: the next substate and its animation by the strength */
	const auto end = [&] {
		player->substate += 2u;
		set_low_word(frame_word, 0x4Eu);
		uint32_t anim_index = (uint8_t)(3u + my.hyakuretsu_harite_strength);
		cycles(54);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	};
	/* the slaps go on: the stick's shift, and animates */
	const auto slap_on = [&] {
		cycles(18);
		hundred_hand_slap_stick_shift();
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	};
	/* the time runs down; its end ends the move */
	const auto time_tick = [&] {
		const uint8_t time = my.hyakuretsu_harite_timer;
		my.hyakuretsu_harite_timer = time - 1u;
		cycles((time != 1u) ? 26 : 24);
		if (time != 1u)
			slap_on();
		else
			end();
	};

	cycles((player->anim_frame != 0x7048u) ? 26 : 24);
	if (player->anim_frame == 0x7048u)
	{
		cycles((player->anim_frames_left != 1u) ? 26 : 24);
		if (player->anim_frames_left == 1u)
		{
			frame_word = 0x14B0075u;
			cycles(30);
			sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		}
	}
	cycles((round_timer_expired != 0u) ? 22 : 20);
	if (round_timer_expired != 0u)
	{
		end();
		return;
	}
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner != 0u)
	{
		end();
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
	set_low_word(frame_word, my.hyakuretsu_harite_new_buttons & PUNCHES);
	const uint16_t punches = (uint16_t)frame_word;
	cycles((punches == 0u) ? 30 : 28);
	if (punches == 0u)
	{
		time_tick();
		return;
	}
	uint32_t strength = button_strength(punches, LIGHT_PUNCH, MEDIUM_PUNCH);
	set_low_byte(loader_facing, old_honda_hyakuretsu_harite_sub_4_data[strength]);
	cycles((my.hyakuretsu_harite_timer <= (uint8_t)loader_facing) ? 36 : 34);
	if (my.hyakuretsu_harite_timer <= (uint8_t)loader_facing)
	{
		time_tick();
		return;
	}
	my.hyakuretsu_harite_timer = 0xFu;
	cycles((strength == my.hyakuretsu_harite_strength) ? 38 : 36);
	if (strength == my.hyakuretsu_harite_strength)
	{
		slap_on();
		return;
	}
	my.hyakuretsu_harite_strength = strength;
	loader_facing = player->anim_frame & 0x1FFu;
	set_low_word(frame_word, 0x4Eu);
	cycles(62);
	uint32_t ignored = 0;
	set_animation(player, strength, frame_word, loader_facing, ignored, anim_loader, negative);
	anim_record = player->anim_ptr + (int16_t)loader_facing;
	cycles(38);
	anim::install_resolved(rom_pointer(anim_record), player);
}

/* While slapping, the stick moves him: left (curr_input exactly 2; stick_shift 0xFF) takes 1.125 (0x12000) off his
   x, 0.625 (0xA000) facing right; right (exactly 1; stick_shift 1) adds 0.625, 1.125 facing right. */
void old_honda::hundred_hand_slap_stick_shift(void)
{
	my.stick_shift = 0u;
	const uint16_t stick = player->curr_input & 0xFu;
	cycles((stick != 2u) ? 54 : 52);
	if (stick == 2u)
	{
		my.stick_shift = 0xFFu;
		uint32_t shift = 0x12000u;
		cycles((player->facing == FACING_LEFT) ? 50 : 52);
		if (player->facing != FACING_LEFT)
		{
			shift = 0xA000u;
			cycles(12);
		}
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - shift;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(34);
		cycles(16);
		return;
	}
	cycles((stick != 1u) ? 18 : 16);
	if (stick != 1u)
	{
		cycles(16);
		return;
	}
	my.stick_shift = 1u;
	uint32_t shift = 0xA000u;
	cycles((player->facing == FACING_LEFT) ? 50 : 52);
	if (player->facing != FACING_LEFT)
	{
		shift = 0x12000u;
		cycles(12);
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + shift;
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(24);
	cycles(16);
}
