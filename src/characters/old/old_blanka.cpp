/**
 *    Name:        characters/old/old_blanka.cpp
 *    Description: Blanka as the earlier version (the old roster) has him, as the class old_blanka on the
 *                 player record: his attacks' starts, the commands of his special moves (Rolling Attack,
 *                 Electric Thunder, Vertical Rolling, Backstep Rolling) and their commits, his reversal, his
 *                 normals and throw, and the special moves themselves (in the order of their 68000
 *                 addresses)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The new Blanka (characters/blanka.cpp) is mostly the same moves with newer numbers. The player
 *    record's directions: curr_input_facing's bits BACK, FORWARD (by the side he faces), DOWN, UP. The
 *    buttons: PUNCHES (LIGHT_PUNCH, MEDIUM_PUNCH, HEAVY_PUNCH), KICKS (LIGHT_KICK, MEDIUM_KICK,
 *    HEAVY_KICK); an attack's button in action_anim_sel: LIGHT, MEDIUM, HEAVY (0, 2, 4; his special
 *    moves' strengths are 0, 1, 2).
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, no light attack yet, the standing action mode,
   the normal picked by the punch or kick, counted. p_zero set where there was no edge, else cleared.
   'picked_strength' the strength attack_edge_decode picks, then the dispatch entry and the sound request's id
   (the original's D1). */
void old_blanka::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_blanka_input_edge_i_table[action_phase / 2u]);
	cycles(92);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_blanka_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start (0x09A992): on an attack button's edge, sets action mode ACTION_CROUCH, the
   normal's step by the button with its sound, and counts the attack. p_zero set: no edge. 'picked_strength' the
   strength attack_edge_decode picks, then the dispatch entry and the sound request's id (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the sound request's kept value (the original's A4). */
void old_blanka::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_blanka_input_edge_j_table[action_phase / 2u]);
	cycles(68);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		action_step_from_anim_sel(player, picked_strength, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(old_blanka_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_JUMP
   and starts the jumping punch or kick. p_zero set: no edge; p_negative is always cleared (by the attack
   edge decode). 'anim_group' the strength attack_edge_decode picks, then the animation group the jump normal
   leaves (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void old_blanka::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, anim_group, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(anim_group, old_blanka_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_attack_pick(true, anim_group, loader_facing, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_attack_pick(false, anim_group, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_blanka_input_edge_k_table_ADDRESS + (int16_t)anim_group);
	}
	cycles(28);
}

/* His commands, polled each frame: the reversal latch cleared, then the Rolling Attack, the Electric
   Thunder, the Vertical Rolling and, by its step, the Backstep Rolling (the table at 0x09A430).
   'motion_word' scratch word threaded through the motion checks (the original's D1). 'mash_pressed' word the
   Electric Thunder's mash count leaves its pressed buttons in, in its low word (the original's D2). */
void old_blanka::motion_driver(uint32_t &motion_word, uint32_t &mash_pressed)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = rolling_attack_motion(motion_word);
	cycles(18);
	electric_thunder_motion(motion_word, mash_pressed);
	cycles(18);
	motion_word = vertical_rolling_motion(motion_word);
	cycles(10);
	const uint16_t step = my.backstep_rolling_motion_step;
	set_low_word(motion_word, old_blanka_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.backstep_rolling_motion_step, my.backstep_rolling_charge_timer, my.backstep_rolling_motion_window, old_blanka_charge_data);
		break;
	case CHARGE_BACK:
		charge_back(my.backstep_rolling_motion_step, my.backstep_rolling_charge_timer, my.backstep_rolling_motion_window, old_blanka_charge_data);
		break;
	case CHARGE_LET_GO:
		motion_word = backstep_rolling_let_go(motion_word);
		break;
	case CHARGE_DIRECTION:
		motion_word = backstep_rolling_forward_kick(motion_word);
		break;
	case CHARGE_BUTTON:
		motion_word = backstep_rolling_kick(motion_word);
		break;
	default:
		invalid_jump(old_blanka_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal's latch at a command's end: unless it is latched already (when latch_read_again, else
   without that test), latches it while the reversal flag is up. */
void old_blanka::reversal_latch_if_flagged(bool latch_read_again)
{
	if (latch_read_again)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
			return;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
}

/* A charge command's start (the Backstep Rolling's, the Rolling Attack's: the original has it twice):
   steps on with the charge time and no window. */
void old_blanka::charge_start(uint8_t &motion_step, uint8_t &charge_timer, uint8_t &motion_window, uint8_t charge_time)
{
	motion_step += 2u;
	charge_timer = charge_time;
	motion_window = 0u;
	cycles(84);
}

/* A charge command's charge (the same two): while back is held counts the charge down and steps on at its
   end; letting go starts it again. */
void old_blanka::charge_back(uint8_t &motion_step, uint8_t &charge_timer, uint8_t &motion_window, uint8_t charge_time)
{
	cycles(((player->curr_input_facing & BACK) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		charge_timer = charge_time;
		motion_window = 0u;
		cycles(68);
		return;
	}
	const uint8_t timer = charge_timer;
	charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Vertical Rolling's command: down charged, let go, then up with a kick within the window; or a kick
   pressed or let go within the press window (the table at 0x09A2D4). 'motion_word' scratch word threaded
   through the motion checks and returned (the original's D1). */
uint32_t old_blanka::vertical_rolling_motion(uint32_t motion_word)
{
	const uint16_t step = my.vertical_rolling_motion_step;
	set_low_word(motion_word, old_blanka_vertical_rolling_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		vertical_rolling_charge_start();
		return motion_word;
	case CHARGE_BACK:
		vertical_rolling_charge_down();
		return motion_word;
	case CHARGE_LET_GO:
		vertical_rolling_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return vertical_rolling_up_kick(motion_word);
	case CHARGE_BUTTON:
		return vertical_rolling_kick(motion_word);
	default:
		invalid_jump(old_blanka_vertical_rolling_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Vertical Rolling's command: steps on with the charge time (0x0983B5). */
void old_blanka::vertical_rolling_charge_start(void)
{
	my.vertical_rolling_motion_step += 2u;
	my.vertical_rolling_charge_timer = old_blanka_vertical_rolling_motion_data;
	cycles(64);
}

/* The Vertical Rolling's command: while down is held counts the charge down and steps on at its end;
   letting go starts it again. */
void old_blanka::vertical_rolling_charge_down(void)
{
	cycles(((player->curr_input_facing & DOWN) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & DOWN) == 0u)
	{
		my.vertical_rolling_charge_timer = old_blanka_vertical_rolling_motion_data;
		cycles(48);
		return;
	}
	const uint8_t timer = my.vertical_rolling_charge_timer;
	my.vertical_rolling_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.vertical_rolling_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Vertical Rolling's command: once down is let go (curr_input's bit 4), steps on with a random window
   (0x09A32A). */
void old_blanka::vertical_rolling_let_go(void)
{
	cycles(((player->curr_input & 4u) != 0u) ? 30 : 28);
	if ((player->curr_input & 4u) != 0u)
	{
		cycles(16);
		return;
	}
	my.vertical_rolling_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.vertical_rolling_motion_window = old_blanka_vertical_rolling_motion_windows[random & 0x1Fu];
	cycles(46);
}

/* The Vertical Rolling's command: within the window, up (curr_input's bit 8) opens the press window (0xC
   frames) and a kick pressed or let go now picks the strength; at the window's end the command starts
   over. 'motion_word' scratch word threaded through the motion checks and returned (the original's D1). */
uint32_t old_blanka::vertical_rolling_up_kick(uint32_t motion_word)
{
	const uint8_t window = my.vertical_rolling_motion_window;
	my.vertical_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.vertical_rolling_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	cycles(((player->curr_input & 8u) == 0u) ? 30 : 28);
	if ((player->curr_input & 8u) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.vertical_rolling_motion_step += 2u;
	my.vertical_rolling_press_window = 0xCu;
	set_low_word(motion_word, KICKS);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return vertical_rolling_strength_pick((uint16_t)pressed);
}

/* The Vertical Rolling's command: within the press window, a kick pressed or let go picks the strength;
   at the window's end the command starts over. The original charges 26 cycles on the window's last frame
   and 28 on the others (the other windows 24). 'motion_word' scratch word threaded through the motion
   checks and returned (the original's D1). */
uint32_t old_blanka::vertical_rolling_kick(uint32_t motion_word)
{
	const uint8_t window = my.vertical_rolling_press_window;
	my.vertical_rolling_press_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.vertical_rolling_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return vertical_rolling_strength_pick((uint16_t)pressed);
}

/* The Vertical Rolling's strength by the kick (LIGHT_KICK, MEDIUM_KICK, else heavy), if the press window
   still has more frames left than the strength's (old_blanka_strength_pick_2_data); else the command
   starts over. Armed as the reversal unless one is latched; commits on the held button, else latches the
   reversal while its flag is up. Returns the strength where the window ran out, else the held button's
   test's D1. */
uint32_t old_blanka::vertical_rolling_strength_pick(uint16_t pressed)
{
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
	const uint8_t frames = old_blanka_strength_pick_2_data[strength];
	const uint8_t window = my.vertical_rolling_press_window;
	cycles((window <= frames) ? 36 : 38);
	if (window <= frames)
	{
		my.vertical_rolling_motion_step = CHARGE_START;
		cycles(32);
		return strength;
	}
	my.vertical_rolling_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = VERTICAL_ROLLING;
		player->reversal_strength = my.vertical_rolling_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		vertical_rolling_commit();
		return result;
	}
	reversal_latch_if_flagged(true);
	cycles(16);
	return result;
}

/* Commits the Vertical Rolling: the special move's state, its strength, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag, counted. */
void old_blanka::vertical_rolling_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.vertical_rolling_strength = my.vertical_rolling_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.vertical_rolling_motion_step = CHARGE_START;
	player->attack_flag = 1u;
	my.special_id = VERTICAL_ROLLING;
	attacks_started++;
	cycles(204);
}

/* The Backstep Rolling's command: once back is let go, steps on with a random window (0x09A488).
   'motion_word' scratch word handed to the random draw as its taps and returned (the original's D1). */
uint32_t old_blanka::backstep_rolling_let_go(uint32_t motion_word)
{
	cycles(((player->curr_input_facing & BACK) != 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.backstep_rolling_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(motion_word, zero);
		my.backstep_rolling_motion_window = old_blanka_charge_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return motion_word;
}

/* The Backstep Rolling's command: within the window, forward alone opens the press window (8 frames, 6
   presses' worth of strength) and a kick pressed or let go now picks the strength; at the window's end the
   command starts over. 'motion_word' scratch word threaded through the motion checks and returned (the
   original's D1). */
uint32_t old_blanka::backstep_rolling_forward_kick(uint32_t motion_word)
{
	const uint8_t window = my.backstep_rolling_motion_window;
	my.backstep_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.backstep_rolling_motion_step = CHARGE_START;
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
	my.backstep_rolling_motion_step += 2u;
	my.backstep_rolling_press_timer = 8u;
	my.backstep_rolling_strength_limit = 6u;
	set_low_word(motion_word, KICKS);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return backstep_rolling_strength_pick((uint16_t)pressed);
}

/* The Backstep Rolling's command: within the press window, a kick pressed or let go picks the strength,
   else the press window runs (the new Blanka's is blanka_backstep_rolling_button). 'motion_word' scratch word
   threaded through the motion checks and returned (the original's D1). */
uint32_t old_blanka::backstep_rolling_kick(uint32_t motion_word)
{
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			backstep_rolling_press_window_step();
			return motion_word;
		}
	}
	return backstep_rolling_strength_pick((uint16_t)pressed);
}

/* The Backstep Rolling's strength by the kick (LIGHT_KICK, MEDIUM_KICK, else heavy); while the presses'
   limit (backstep_rolling_strength_limit) is under its 2 * strength + 2, only the press window runs.
   Armed as the reversal unless one is latched; commits on the held button, else latches the reversal
   while its flag is up and runs the press window. Returns 2 * strength + 2 where the limit is under it,
   else the held button's test's D1. */
uint32_t old_blanka::backstep_rolling_strength_pick(uint16_t pressed)
{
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
	my.backstep_rolling_strength_pending = strength;
	const uint32_t needed = (uint8_t)(strength * 2u + 2u);
	cycles((my.backstep_rolling_strength_limit < needed) ? 42 : 40);
	if (my.backstep_rolling_strength_limit < needed)
	{
		backstep_rolling_press_window_step();
		return needed;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = BACKSTEP_ROLLING;
		player->reversal_strength = my.backstep_rolling_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		backstep_rolling_commit();
		return result;
	}
	reversal_latch_if_flagged(true);
	backstep_rolling_press_window_step();
	return result;
}

/* The Backstep Rolling's press window: counts it down; at its end lowers the presses' limit by two and
   opens the window again for 2 frames, unless the limit ran out: then the command starts over. */
void old_blanka::backstep_rolling_press_window_step(void)
{
	const uint8_t timer = my.backstep_rolling_press_timer;
	my.backstep_rolling_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.backstep_rolling_strength_limit;
	my.backstep_rolling_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.backstep_rolling_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	my.backstep_rolling_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Backstep Rolling: the special move's state, its strength, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag, counted. */
void old_blanka::backstep_rolling_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.backstep_rolling_strength = my.backstep_rolling_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.backstep_rolling_motion_step = CHARGE_START;
	player->attack_flag = 1u;
	my.special_id = BACKSTEP_ROLLING;
	attacks_started++;
	cycles(204);
}

/* The Rolling Attack's command: back charged, let go, then forward with a punch within the window; or a
   punch pressed or let go within the press window (the table at 0x09A59A). 'motion_word' scratch word
   threaded through the motion checks and returned (the original's D1). */
uint32_t old_blanka::rolling_attack_motion(uint32_t motion_word)
{
	const uint16_t step = my.rolling_attack_motion_step;
	set_low_word(motion_word, old_blanka_rolling_attack_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.rolling_attack_motion_step, my.rolling_attack_charge_timer, my.rolling_attack_motion_window, old_blanka_rolling_attack_charge_time);
		return motion_word;
	case CHARGE_BACK:
		charge_back(my.rolling_attack_motion_step, my.rolling_attack_charge_timer, my.rolling_attack_motion_window, old_blanka_rolling_attack_charge_time);
		return motion_word;
	case CHARGE_LET_GO:
		rolling_attack_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return rolling_attack_forward_punch(motion_word);
	case CHARGE_BUTTON:
		return rolling_attack_punch(motion_word);
	default:
		invalid_jump(old_blanka_rolling_attack_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Rolling Attack's command: once back is let go, steps on with a random window
   (old_blanka_rolling_attack_motion_window_seed_random_data). */
void old_blanka::rolling_attack_let_go(void)
{
	cycles(((player->curr_input_facing & BACK) != 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.rolling_attack_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.rolling_attack_motion_window = old_blanka_rolling_attack_motion_window_seed_random_data[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* The Rolling Attack's command: within the window, forward alone opens the press window (8 frames, 6
   presses' worth of strength) and a punch pressed or let go now picks the strength; at the window's end the
   command starts over. 'motion_word' scratch word threaded through the motion checks and returned (the
   original's D1). */
uint32_t old_blanka::rolling_attack_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.rolling_attack_motion_window;
	my.rolling_attack_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.rolling_attack_motion_step = CHARGE_START;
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
	my.rolling_attack_motion_step += 2u;
	my.rolling_attack_press_timer = 8u;
	my.rolling_attack_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return rolling_attack_strength_pick((uint8_t)pressed);
}

/* The Rolling Attack's command: within the press window, a punch pressed or let go picks the strength,
   else the press window runs (the new Blanka's is blanka_rolling_attack_button). 'motion_word' scratch word
   threaded through the motion checks and returned (the original's D1). */
uint32_t old_blanka::rolling_attack_punch(uint32_t motion_word)
{
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			rolling_attack_press_window_step();
			return motion_word;
		}
	}
	return rolling_attack_strength_pick((uint8_t)pressed);
}

/* The Rolling Attack's strength by the punch (LIGHT_PUNCH, MEDIUM_PUNCH, else heavy); while the presses'
   limit (rolling_attack_strength_limit) is under its 2 * strength + 2, only the press window runs. Armed
   as the reversal (here even when one is latched, unlike the other moves); commits on the held button,
   else latches the reversal while its flag is up (without testing the latch) and runs the press window.
   Returns 2 * strength + 2 where the limit is under it, else the held button's test's D1. */
uint32_t old_blanka::rolling_attack_strength_pick(uint8_t pressed)
{
	uint32_t strength = 0u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = 1u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = 2u;
			cycles(4);
		}
	}
	my.rolling_attack_strength_pending = strength;
	const uint32_t needed = (uint8_t)(strength * 2u + 2u);
	cycles((my.rolling_attack_strength_limit < needed) ? 42 : 40);
	if (my.rolling_attack_strength_limit < needed)
	{
		rolling_attack_press_window_step();
		return needed;
	}
	player->reversal_id = ROLLING_ATTACK;
	player->reversal_strength = my.rolling_attack_strength_pending;
	cycles(54);
	bool released = false;
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		rolling_attack_commit();
		return result;
	}
	reversal_latch_if_flagged(false);
	rolling_attack_press_window_step();
	return result;
}

/* The Rolling Attack's press window: counts it down; at its end lowers the presses' limit by two and
   opens the window again for 2 frames, unless the limit ran out: then the command starts over. */
void old_blanka::rolling_attack_press_window_step(void)
{
	const uint8_t timer = my.rolling_attack_press_timer;
	my.rolling_attack_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.rolling_attack_strength_limit;
	my.rolling_attack_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.rolling_attack_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	my.rolling_attack_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Rolling Attack: the special move's state, its strength, the hit freeze kept for its freeze,
   substate and variant cleared, the attack flag, counted. */
void old_blanka::rolling_attack_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.rolling_attack_strength = my.rolling_attack_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.rolling_attack_motion_step = CHARGE_START;
	player->attack_flag = 1u;
	my.special_id = ROLLING_ATTACK;
	attacks_started++;
	cycles(204);
}

/* His reversal (char_dispatch_e_reversal_entry): with a reversal pending and its button held
   (action_hold_plain), commits the move the reversal id names, with the reversal's strength. p_zero clear
   where a move committed, else set. Hands back 1 when the move was committed, else 0 (the original's D0).
   'hold_flag' the hold test's word (the original's D1). */
uint32_t old_blanka::reversal_entry_e(uint32_t &hold_flag, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	bool released = false;
	cycles(18);
	hold_flag = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	cycles((special_id != ROLLING_ATTACK) ? 30 : 28);
	if (special_id == ROLLING_ATTACK)
	{
		my.rolling_attack_strength_pending = player->reversal_strength;
		cycles(38);
		rolling_attack_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special_id == BACKSTEP_ROLLING) ? 26 : 24);
	if (special_id == BACKSTEP_ROLLING)
	{
		my.backstep_rolling_strength_pending = player->reversal_strength;
		cycles(38);
		backstep_rolling_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special_id != VERTICAL_ROLLING) ? 26 : 24);
	if (special_id == VERTICAL_ROLLING)
	{
		my.vertical_rolling_strength_pending = player->reversal_strength;
		cycles(38);
		vertical_rolling_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	const uint8_t strength = player->reversal_strength;
	cycles(30);
	electric_thunder_commit(strength);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Electric Thunder's command (a punch mashed): starts the punches' counts, then counts their presses
   (the table at 0x09A756). 'work' scratch word threaded through the mash check (the original's D1).
   'mash_pressed' word the mash count leaves its pressed buttons in, in its low word (the original's D2). */
void old_blanka::electric_thunder_motion(uint32_t &work, uint32_t &mash_pressed)
{
	const uint16_t step = my.electric_thunder_mash_step;
	set_low_word(work, old_blanka_electric_thunder_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case MASH_START:
		electric_thunder_mash_start();
		return;
	case MASH_COUNT:
		set_low_word(mash_pressed, electric_thunder_mash_count(work));
		return;
	default:
		invalid_jump(old_blanka_electric_thunder_motion_table_ADDRESS + (int16_t)work);
	}
}

/* MASH_START: steps on and arms the three punches' counts (0x99, 0x9B, 0x9D). The original clears the
   light punch's presses three times (the medium's and the heavy's not here). */
void old_blanka::electric_thunder_mash_start(void)
{
	my.electric_thunder_mash_step += 2u;
	my.electric_thunder_lp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	my.electric_thunder_mp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	my.electric_thunder_hp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	cycles(128);
}

/* MASH_COUNT: counts each punch's presses within its window (light 0xF frames, medium 0xC, heavy 9); a
   punch newly pressed with five presses counted picks the strength (0, 1, 2: the first of them that has its
   five), armed as the reversal unless one is latched; commits on the held button, else latches the
   reversal while its flag is up. 'work' scratch word: mash windows, then the new buttons, left holding the
   hold result (the original's D1). Hands back the word the last count leaves its pressed button in (the
   original's D2). */
uint32_t old_blanka::electric_thunder_mash_count(uint32_t &work)
{
	uint32_t mash_pressed = 0;

	my.electric_thunder_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(work, 0xFu);
	cycles(82);
	button_mash_count(LIGHT_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x99u);
	set_low_byte(work, 0xCu);
	cycles(42);
	button_mash_count(MEDIUM_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x9Bu);
	set_low_byte(work, 9u);
	cycles(42);
	mash_pressed = button_mash_count(HEAVY_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x9Du);
	set_low_word(work, my.electric_thunder_new_buttons);
	uint8_t strength = 0u;
	cycles((work & LIGHT_PUNCH) == 0u ? 36 : 34);
	bool picked = false;
	if ((work & LIGHT_PUNCH) != 0u)
	{
		const uint8_t presses = my.electric_thunder_lp_presses;
		cycles((presses >= 5u) ? 26 : 24);
		picked = presses >= 5u;
	}
	if (!picked)
	{
		strength = 1u;
		cycles((work & MEDIUM_PUNCH) == 0u ? 24 : 22);
		if ((work & MEDIUM_PUNCH) != 0u)
		{
			const uint8_t presses = my.electric_thunder_mp_presses;
			cycles((presses >= 5u) ? 26 : 24);
			picked = presses >= 5u;
		}
	}
	if (!picked)
	{
		strength = 2u;
		cycles((work & HEAVY_PUNCH) == 0u ? 24 : 22);
		if ((work & HEAVY_PUNCH) == 0u)
		{
			cycles(20);
			return mash_pressed;
		}
		const uint8_t presses = my.electric_thunder_hp_presses;
		cycles((presses >= 5u) ? 26 : 24);
		if (presses < 5u)
		{
			cycles(20);
			return mash_pressed;
		}
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ELECTRIC_THUNDER;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	const uint32_t hold = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
		electric_thunder_commit(strength);
	else
	{
		reversal_latch_if_flagged(true);
		cycles(20);
	}
	work = hold;
	return mash_pressed;
}

/* Commits the Electric Thunder at the strength: the special move's state, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag (not counted, unlike the other moves). */
void old_blanka::electric_thunder_commit(uint8_t strength)
{
	my.electric_thunder_strength = strength;
	player->state = PLAYER_SPECIAL_MOVE;
	my.special_freeze = player->hitfreeze_counter;
	player->hitfreeze_counter = 0u;
	player->substate = THUNDER_START;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	my.special_id = ELECTRIC_THUNDER;
	cycles(148);
}

/* A punch's count for the Electric Thunder (its window byte at count, its presses at count + 1): the
   button newly pressed counts a press and opens the window again; else the window counts down, and at its
   end the presses are forgotten. Returns D2 with the button's test in its low word. 'mash_pressed' new buttons
   word, returned holding this button's press bit (the original's D2). */
uint32_t old_blanka::button_mash_count(uint16_t button, uint8_t window, uint32_t mash_pressed, uint32_t count)
{
	set_low_word(mash_pressed, my.electric_thunder_new_buttons);
	const uint16_t pressed = mash_pressed & button;
	set_low_word(mash_pressed, pressed);
	cycles((pressed == 0u) ? 26 : 24);
	if (pressed != 0u)
	{
		mem_write8(count + 1u, mem_read8(count + 1u) + 1u);
		mem_write8(count, window);
		cycles(44);
		return mash_pressed;
	}
	const uint8_t left = mem_read8(count);
	mem_write8(count, left - 1u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		mem_write8(count + 1u, 0u);
		mem_write8(count, window);
		cycles(28);
	}
	cycles(16);
	return mash_pressed;
}

/* The standing punch's step by the button (the table at 0x09A8A0): light and medium by the gap to the
   opponent, the heavy one a throw when it takes. 'sound_id' the dispatch entry, then the sound request's id
   (the original's D1). */
void old_blanka::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t button = player->action_anim_sel;
	set_low_word(sound_id, old_blanka_stand_punch_pick_table[button / 2u]);
	cycles(40);
	switch (button)
	{
	case LIGHT:
		blanka_stand_light_punch(sound_id, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		return;
	case MEDIUM:
		blanka_stand_medium_punch(curr_input, sound_id, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		return;
	case HEAVY:
		blanka_stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_blanka_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing kick's step by the button (the table at 0x09A922): light and medium by the gap to the
   opponent, the heavy one the far step (the new Blanka's is blanka_stand_kick_pick). 'sound_id' the
   dispatch entry, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound
   request's kept value (the original's A4). */
void old_blanka::stand_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t button = player->action_anim_sel;
	set_low_word(sound_id, old_blanka_stand_kick_pick_table[button / 2u]);
	cycles(40);
	switch (button)
	{
	case LIGHT:
		blanka_stand_light_kick(sound_id, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		return;
	case MEDIUM:
		blanka_stand_medium_kick(sound_id, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		return;
	case HEAVY:
		blanka_stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_blanka_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping punch's (punch: no light attack yet, the table at 0x09A9E8, animation group 0x48) or kick's
   (the table at 0x09AA4E, 0x4A) step by the button and the x velocity (action_step_0_or_3 ...: the
   original has its copies of them for each), then its animation. The original hands set_animation a
   cleared A4. 'anim_group' the dispatch entry, then the animation group set_animation is handed (the
   original's D1). 'loader_facing' the sound request's pan, then the loader facing of the animation (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the sound
   request's kept value, then the animation loader entry set_animation leaves (the original's A4). */
void old_blanka::jump_attack_pick(bool punch, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t entry_loader = anim_loader;
	if (punch)
		my.light_attack = 0u;
	const uint16_t button = player->action_anim_sel;
	set_low_word(anim_group, (punch ? old_blanka_jump_attack_pick_table : old_blanka_attack_check_k_kick_table)[button / 2u]);
	cycles(punch ? 64 : 48);
	switch (button)
	{
	case LIGHT:
		action_step_0_or_3(entry_loader, player, anim_group, loader_facing, third);
		break;
	case MEDIUM:
		action_step_1_or_4(entry_loader, player, anim_group, loader_facing, third);
		break;
	case HEAVY:
		action_step_2_or_5(entry_loader, player, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump((punch ? old_blanka_jump_attack_pick_table_ADDRESS : old_blanka_attack_check_k_kick_table_ADDRESS) + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, punch ? 0x48u : 0x4Au);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The normal-attack state (the player state's module): during the hit freeze counts it down; else the
   standing or crouching normal by the action mode (the table at 0x09AAB4; its jumping entry is never
   reached here). 'char_x4' character index times four; only its high byte reaches the mode index (the
   original's D0). 'frame_word' the dispatch table's entry, then the frame word the animation advance leaves (the
   original's D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void old_blanka::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, old_blanka_normal_state_table[(int16_t)action_mode / 2]);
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
			invalid_jump(old_blanka_normal_state_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_player->hitfreeze_counter--;
	cycles(32);
}

/* A standing normal: the punch's by its step, the kick's the shared code's (old_blanka_stand_kick_step;
   the table at 0x09AAC4). 'frame_word' the dispatch table's entry, then the frame word the animation advance
   leaves (the original's D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void old_blanka::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_blanka_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		old_blanka_stand_kick_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its step (the table at 0x09AAD6): steps 0 to 6 the plain normal, STEP_THROW the
   throw. 'frame_word' the dispatch table's entry, then the frame word the animation advance leaves (the original's
   D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void old_blanka::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_blanka_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
	case 2 * STEP_THROW:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (the table at 0x09AAF2): its start, then its run. 'frame_word' the dispatch
   table's entry, then the frame word the animation advance leaves (the original's D1). 'throw_reach' the throw reach
   word handed down (the original's D4). */
void old_blanka::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_blanka_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_blanka(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_RUN:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start (action_phase_animation_start's code, with his table): steps on and starts the
   animation his table (old_blanka_normal_anim_group) holds for the action mode doubled plus the action
   phase, at the action step. 'group_word' the animation group, left in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). 'substate_word' substate word; only its high byte reaches the
   mode index (the original's D0). */
uint32_t old_blanka::normal_plain_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t mode_phase = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = old_blanka_normal_anim_group[(int16_t)mode_phase / 2];
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A plain normal's run: its animation out, back to neutral; else it animates, unless it is a light attack
   past its first frame and his attack button comes newly (as written, never: the test reads the same input
   twice) and the stand's checks let it: then the next normal, the near or far one by the gap to the
   opponent; the checks failing, the neutral handler of his pose (neutral_handlers, by the pose). 'frame_word' frame
   word the animation advance or the neutral leaves (the original's D1). 'throw_reach' throw reach word handed on to
   the neutral (the original's D4). */
void old_blanka::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->old_blanka.light_attack == 0u) ? 22 : 20);
	if (player->old_blanka.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	const uint16_t pressed = ~player->curr_input & player->curr_input & player->old_blanka.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool can_stand = player_methods(player).player_stand_checks();
	cycles((!can_stand) ? 10 : 8);
	if (can_stand)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		player->action_step = player->old_blanka.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = (((uint32_t)player->old_blanka.near_range_high << 8u) | player->old_blanka.near_range_low);
		cycles((near_range <= x_gap) ? 98 : 96);
		if (x_gap < near_range)
		{
			player->action_step = player->old_blanka.near_action_step;
			cycles(30);
		}
		/* (the gap's high byte rides into the index's high byte) */
		const uint16_t mode_phase = (uint16_t)((x_gap & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
		set_low_word(frame_word, old_blanka_normal_anim_group[(int16_t)mode_phase / 2]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(64);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		return;
	}
	cycles(12);
	const uint16_t pose = player->neutral_pose;
	set_low_word(frame_word, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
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
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* His throw (his head bite, the standing punch's STEP_THROW) by its state variant (the table at 0x09AB84):
   the grab, the mash, the landing. 'step_x2' doubled action step; only its high byte reaches the variant index (the
   original's D0). 'frame_word' the dispatch table's entry, then the frame word the animation advance leaves (the
   original's D1). 'frames_left' the frames-left word handed down (the original's D3). 'throw_reach' the throw reach
   word handed down (the original's D4). */
void old_blanka::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, old_blanka_throw_step_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case THROW_GRAB:
		old_blanka(p_player).throw_start((uint8_t)variant, frame_word, loader_facing, anim_loader);
		return;
	case THROW_MASH:
		anim_loader = old_blanka(p_player).throw_mash(frame_word, loader_facing, frames_left, throw_reach);
		return;
	case THROW_LAND:
		throw_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw's grab: steps on, animation group 0x4E at the variant's index (0), the opponent's mash count
   0x23, the mash timer (0xC, damage class 7), the hold timer 0x82 in speed_select_timer's high byte, the
   offsets by the opponent and the player placed by them. 'placed' the mash timer's damage class, then the height
   the placement leaves (the original's D1). 'self_address' this player's address, as the mash timer leaves it (the
   original's A4). */
void old_blanka::throw_start(uint8_t anim_index, uint32_t &placed, uint32_t &loader_facing, uint32_t &self_address)
{
	player->state_variant += 2u;
	uint32_t anim_group = 0x4Eu, ignored = 0;
	cycles(42);
	set_animation_reset(anim_index, player, anim_group, loader_facing, ignored);
	cycles(26);
	mash_arm_opponent(0x23u);
	placed = 7u;
	cycles(30);
	self_address = mash_timer(0xCu, placed);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x8200u;
	cycles(34);
	throw_offsets_by_opponent();
	cycles(10);
	placed = throw_place_by_offsets(placed);
}

/* The throw's let go (the original has it three times): steps on and throws him off backwards (vel_x
   0x180 mirrored by the facing, vel_y 0x600, gravity 0xA0), animation group 0x4E step 1. 'frame_word' the
   word its low word becomes the release animation group in (the original's D1). */
uint32_t old_blanka::throw_release(uint32_t &frame_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	uint32_t anim_record = 0;
	player->state_variant += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0xA0;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	set_low_word(frame_word, 0x4Eu);
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	return anim_loader;
}

/* The throw's mash: at the hold timer's end, or when the opponent's mash breaks it, the reaction applied
   and the let go; else his own mash may speed the animation; past the frame's start the mash effect and
   the throw's damage (hit_apply_ko), and on a KO the let go; else the animation runs with the player
   placed by the offsets. 'frame_word' the frame word the animation advance leaves, or the facing, then the
   animation group (the original's D1). 'loader_facing' the facing the animation loader leaves, the hit class on
   the way (the original's D2). 'third' the sound request's third longword (the original's D3). 'hit_push' the hit's
   push, cleared for the knockout (the original's D4). Hands back the animation loader entry set_animation leaves,
   or the mash effect object (the original's A4). */
uint32_t old_blanka::throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_push)
{
	uint32_t anim_loader = 0;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		loader_facing = 0x20u;
		set_low_byte(frame_word, player->facing);
		cycles(38);
		hit_apply_reaction((uint8_t)frame_word);
		anim_loader = throw_release(frame_word, loader_facing);
		return anim_loader;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, third, ignored, ignored_2, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		loader_facing = 0x20u;
		set_low_byte(frame_word, player->facing);
		cycles(38);
		hit_apply_reaction((uint8_t)frame_word);
		anim_loader = throw_release(frame_word, loader_facing);
		return anim_loader;
	}
	cycles(18);
	mash_tick_self(frame_word, loader_facing, third, ignored, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(20);
		{ uint32_t scratch = 0; spawn_throw_mash_effect((uint16_t)address_of(player), ignored, anim_loader); }
		set_low_word(loader_facing, 0xAu);
		third = 0u;
		hit_push &= ~0xFFFFu;
		cycles(58);
		frame_word = hit_apply_ko(0xFF00u, 0x131005Du, loader_facing, hit_push, ignored, third, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			anim_loader = throw_release(frame_word, loader_facing);
			return anim_loader;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(10);
	frame_word = throw_place_by_offsets(frame_word);
	return anim_loader;
}

/* The throw's landing: the animation runs, the friction; falling onto the floor, back to the neutral (the
   computer's, cpu_neutral_jump_plain, for the computer). 'frame_word' frame word the animation advance leaves (the
   original's D1). 'frames_left' the frames-left word handed down (the original's D3). 'throw_reach' the throw reach
   word handed down (the original's D4). */
void old_blanka::throw_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t anim_record = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 24);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			const uint8_t human = player->human_controlled;
			cycles((human == 0u) ? 22 : 20);
			cycles(12);
			if (human == 0u)
				cpu_neutral_jump_plain(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			else
				player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* Loads the throw's offsets for the opponent's character (the new Blanka's table,
   blanka_throw_offsets_by_opponent_data, by the word at its character byte, +0x391) into throw_offsets (a
   copy of blanka::throw_offsets_by_opponent, at its own addresses). */
void old_blanka::throw_offsets_by_opponent(void)
{
	const uint32_t offsets = blanka_throw_offsets_by_opponent_data;
	my.throw_offsets = offsets + (int16_t)mem_read16(offsets + (int16_t)((int8_t)mem_read8((int16_t)player->opponent + 0x391u) * 2u));
	cycles(118);
}

/* Places the player against the opponent by the offsets for the animation's held pose, x mirrored by the
   facing. 'placed' the word the placement works in, the height it set handed back in its low word (the
   original's D1). */
uint32_t old_blanka::throw_place_by_offsets(uint32_t placed)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint16_t pose_x8 = (uint16_t)((uint32_t)ANIM_RECORD(player->anim_ptr)->held_pose << 3);
	const uint32_t offsets = my.throw_offsets;
	set_low_word(placed, mem_read16(offsets + pose_x8));
	cycles((player->facing == FACING_LEFT) ? 108 : 106);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(placed, 0u - placed);
		cycles(4);
	}
	set_low_word(placed, placed - opponent->pos_x);
	set_low_word(placed, 0u - placed);
	player->pos_x = placed;
	set_low_word(placed, mem_read16(offsets + 2u + pose_x8));
	set_low_word(placed, placed - opponent->pos_y);
	set_low_word(placed, 0u - placed);
	player->pos_y = placed;
	cycles(86);
	return placed;
}

/* A crouching normal: the shared code's (old_blanka_crouch_step), by the action phase (the table at
   0x09ACEA). 'frame_word' the dispatch table's entry, then the frame word the animation advance leaves (the
   original's D1). 'throw_reach' the throw reach word handed down (the original's D4). */
void old_blanka::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_blanka_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
	case ATTACK_KICK:
		break;
	default:
		invalid_jump(old_blanka_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	old_blanka_crouch_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* His special moves (the special move's state, player_arm_special's row 19 of
   char_dispatch_f_reversal_state): while the hit freeze runs, counts it down, keeping its count in
   hit_landed; then the move by its id. 'frame_word' the dispatch table's entry, then the frame word the
   animation advance leaves (the original's D1). */
void old_blanka::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		const uint8_t left = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			p_player->old_blanka.hit_landed = p_player->hitfreeze_counter;
			cycles(36);
			return;
		}
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_blanka.special_id);
	set_low_word(frame_word, old_blanka_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch ((int16_t)special_id)
	{
	case VERTICAL_ROLLING:
		vertical_rolling(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACKSTEP_ROLLING:
		backstep_rolling(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ROLLING_ATTACK:
		rolling_attack(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ELECTRIC_THUNDER:
		electric_thunder(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Vertical Rolling by its substate (the table at 0x09AD36; 'special_id's high byte is clear): its
   start, the rise, the fall, the recovery (old_blanka_landing_to_neutral), the bounce off a hit (without the
   new Blanka's freeze at its head). 'frame_word' the dispatch table's entry, then the frame word the animation
   advance leaves (the original's D1). 'third' the sound request's third longword (the original's D3). */
void old_blanka::vertical_rolling(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	set_low_word(frame_word, old_blanka_vertical_rolling_table[(int16_t)((special_id & ~0xFFu) | p_player->substate) / 2]);
	cycles(40);
	switch (p_player->substate)
	{
	case VERTICAL_START:
		old_blanka(p_player).vertical_rolling_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case VERTICAL_RISE:
		old_blanka(p_player).vertical_rolling_rise(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case VERTICAL_FALL:
		old_blanka(p_player).vertical_rolling_fall(frame_word, anim_record);
		return;
	case VERTICAL_RECOVER:
		old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	case VERTICAL_BOUNCE:
		vertical_rolling_bounce(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_vertical_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Vertical Rolling's start: steps on, no hit yet, animation group 0x56 at the strength, its roll's
   index (8 + 2 * strength), its motion by the strength (the table at 0x09ADD4), in the air; the heavy one
   with his roar (0x7B, the second player's 0x151, panned by the facing) (a copy of the new Blanka's
   vertical_rolling_start, at its own addresses). 'frame_word' frame word, left holding the roll animation group
   (the original's D1). 'loader_facing' loader facing word of the roll animation (the original's D2). 'frames_left'
   word the sound request saves and restores (the original's D3). 'motion_ptr' left pointing at the strength's
   motion data (the original's A0). 'anim_loader' animation loader entry the roll animation leaves (the original's
   A4). */
void old_blanka::vertical_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &motion_ptr, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	my.hit_landed = 0u;
	uint32_t anim_index = my.vertical_rolling_strength;
	set_low_word(frame_word, 0x56u);
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	uint16_t strength_x2 = my.vertical_rolling_strength;
	my.roll_hit_index = 8u;
	strength_x2 = (uint8_t)(strength_x2 * 2u);
	my.roll_hit_index += strength_x2;
	const uint32_t motion = 0x9ADD4u + (uint16_t)((uint32_t)strength_x2 << 2);
	player->vel_x = DATA16(motion);
	player->accel_x = DATA16(motion + 2u);
	player->vel_y = DATA16(motion + 4u);
	player->accel_y = DATA16(motion + 6u);
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 176 : 174);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	const uint8_t strength = my.vertical_rolling_strength;
	cycles((strength != 2u) ? 42 : 40);
	if (strength != 2u)
	{
		cycles(16);
		motion_ptr = motion;
		return;
	}
	cycles(18);
	sound_req_save(frame_word, loader_facing, frames_left, 0u, anim_loader);
	uint16_t sound_id = 0x7Bu;
	const uint8_t index = player->index;
	cycles((index == 0u) ? 30 : 28);
	if (index != 0u)
	{
		sound_id = 0x151u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	const uint8_t facing_2 = player->facing;
	cycles((facing_2 == 0u) ? 34 : 32);
	if (facing_2 != 0u)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	const uint32_t third = 0x3400098u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	cycles(10);
	sound_request_restore(frame_word, loader_facing, frames_left, ignored_2, anim_loader);
	motion_ptr = motion;
}

/* The Vertical Rolling rising: a hit landed bounces him off (the bounce's substate, the roll's index on,
   vel_x 0x200 back, vel_y 0xA00, gravity 0x80, the sub-pixels cleared); else the friction, and once his
   sideways speed has turned against its acceleration steps on to the fall (vel_x 0x380 back, slowing by
   0x18, gravity 0x70) with animation group 0x56 at 3 + strength / 2; until then the animation runs (with
   its sound). 'frame_word' frame word the advance leaves, or the fall animation group (the original's D1). 'third'
   word handed to the frame sound (the original's D3). 'anim_record' animation record the advance or new animation
   leaves (the original's A0). */
void old_blanka::vertical_rolling_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		player->substate = VERTICAL_BOUNCE;
		my.roll_hit_index++;
		player->vel_x = 0x200;
		player->vel_y = 0xA00;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x_frac = 0u;
		player->pos_y_frac = 0u;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 150 : 148);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		cycles(16);
		return;
	}
	cycles(18);
	apply_friction(player);
	bool turned = false;
	const int16_t accel_x = (int16_t)player->accel_x;
	cycles(accel_x >= 0 ? 22 : 20);
	if (accel_x >= 0)
	{
		const int16_t vel_x = (int16_t)player->vel_x;
		cycles(vel_x >= 0 ? 22 : 20);
		turned = vel_x < 0;
	}
	else
	{
		const int16_t vel_x = (int16_t)player->vel_x;
		cycles(vel_x < 0 ? 22 : 20);
		turned = vel_x >= 0;
		if (turned)
			cycles(10);
	}
	if (turned)
	{
		player->substate += 2u;
		player->vel_x = 0x380;
		player->accel_x = 0x18;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 70 : 68);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->vel_y = 0;
		player->accel_y = 0x70;
		uint32_t anim_index = (uint8_t)((my.vertical_rolling_strength >> 1) + 3u);
		set_low_word(frame_word, 0x56u);
		bool negative = false;
		cycles(74);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
}

/* The Vertical Rolling falling: the animation runs until a frame's start; then the friction, his forward
   speed stopped once it turns back, and on the floor steps on to the recovery. 'frame_word' the frame word the
   animation's advance leaves, or the floor gap (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void old_blanka::vertical_rolling_fall(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(18);
	apply_friction(player);
	/* the forward speed (vel_x by the facing), then the floor gap */
	uint32_t work = (uint16_t)player->vel_x;
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 34 : 32);
	if (facing == 0u)
	{
		work = (uint16_t)(0u - work);
		cycles(4);
	}
	cycles((int16_t)work < 0 ? 14 : 12);
	if ((int16_t)work >= 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(32);
	}
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		set_low_word(frame_word, work);
		return;
	}
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0, scratch = 0;
	floor_clamp(player, ignored, work, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		set_low_word(frame_word, work);
		return;
	}
	player->substate += 2u;
	cycles(32);
	set_low_word(frame_word, work);
}

/* The Vertical Rolling's bounce off a hit: the friction; on the floor the recovery's substate and the
   recovery (old_blanka_landing_to_neutral); until then the animation runs (with its sound). 'frame_word' ground gap
   the floor clamp leaves, then the frame word (the original's D1). 'third' word handed to the frame sound (the
   original's D3). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void old_blanka::vertical_rolling_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate = VERTICAL_RECOVER;
		cycles(26);
		p_player = player;
		old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	}
	anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
	p_player = player;
}

/* A roll's landing pose (old_blanka_landing_to_neutral's, character_shared.cpp): the first time, the landing's
   sound, stopped, no hit, on the ground, its length by the roll's index (player_land_recover_start_data) in
   speed_select_timer's high byte and animation group 0x56 step 6; then at the frames' starts the animation
   runs (p_zero clear), else the length counts down, and at its end the state variant is cleared (p_zero
   set). 'frame_word' frame word, also the landing sound word and animation group (the original's D1).
   'loader_facing' loader facing word, also the landing sound's pan (the original's D2). 'anim_record' animation
   record the advance or new animation leaves (the original's A0). 'anim_loader' animation loader entry the landing
   animation leaves (the original's A4). */
void old_blanka::roll_land_pose(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	const uint8_t variant = player->state_variant;
	cycles((variant != 0u) ? 22 : 20);
	if (variant == 0u)
	{
		player->state_variant += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		my.hit_landed = 0u;
		player->air_state = 0u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((player_land_recover_start_data[my.roll_hit_index] & 0xFFu) << 8u);
		set_low_word(frame_word, 0x56u);
		uint32_t anim_index = 6u;
		bool negative = false;
		cycles(168);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame != 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
		p_zero = false;
		cycles(20);
		return;
	}
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	const uint8_t left = timer - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left & 0xFFu) << 8u);
	cycles((timer != 1u) ? 30 : 28);
	if (timer == 1u)
	{
		player->state_variant = 0u;
		cycles(20);
	}
	cycles(16);
	p_zero = timer == 1u;
}

/* The Backstep Rolling by its substate (the table at 0x09AF7A; 'special_id's high byte is clear): its
   start, the hop back and its landing, the roll's takeoff, the roll, the recovery
   (old_blanka_landing_to_neutral), without the new Blanka's freeze at its head. 'frame_word' the dispatch table's
   entry, then the frame word the animation advance leaves (the original's D1). 'third' the sound request's third
   longword (the original's D3). */
void old_blanka::backstep_rolling(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	set_low_word(frame_word, old_blanka_backstep_rolling_table[(int16_t)((special_id & ~0xFFu) | p_player->substate) / 2]);
	cycles(40);
	switch (p_player->substate)
	{
	case BACKSTEP_START:
		anim_loader = old_blanka(p_player).backstep_rolling_start(frame_word, loader_facing, anim_record);
		return;
	case BACKSTEP_HOP:
		old_blanka(p_player).backstep_rolling_hop(frame_word, anim_record);
		return;
	case BACKSTEP_HOP_LAND:
		old_blanka(p_player).backstep_rolling_hop_land(frame_word, anim_record);
		return;
	case BACKSTEP_ROLL:
		old_blanka(p_player).backstep_rolling_takeoff(frame_word, anim_record);
		return;
	case BACKSTEP_ROLL_LAND:
		backstep_rolling_land(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACKSTEP_RECOVER:
		old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(old_blanka_backstep_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Backstep Rolling's start: steps on, no hit yet, its roll's index (0x10 + 2 * strength), the hop's
   motion by the strength (old_blanka_kind_move_state_86_6_sub_0_data, ...) mirrored by the facing,
   animation group 0x58 at the strength (a copy of the new Blanka's backstep_rolling_start, at its own
   addresses). 'frame_word' frame word, left holding the roll animation group (the original's D1). */
uint32_t old_blanka::backstep_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	my.hit_landed = 0u;
	uint16_t strength_x2 = my.backstep_rolling_strength;
	my.roll_hit_index = 0x10u;
	strength_x2 = (uint8_t)(strength_x2 * 2u);
	my.roll_hit_index += strength_x2;
	const uint16_t strength_x8 = (uint16_t)((uint32_t)strength_x2 << 2);
	player->vel_x = old_blanka_kind_move_state_86_6_sub_0_data[strength_x8 / 2u];
	player->accel_x = old_blanka_backstep_rolling_start_accel_x[strength_x8 / 2u];
	player->vel_y = old_blanka_backstep_rolling_start_vel_y[strength_x8 / 2u];
	player->accel_y = old_blanka_backstep_rolling_start_accel_y[strength_x8 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 212 : 210);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x58u;
	uint32_t anim_index = my.backstep_rolling_strength;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Backstep Rolling's hop back: the animation runs; past its first frame steps on, in the air (a copy
   of the new Blanka's backstep_rolling_hop, at its own addresses). 'frame_word' the frame word the animation's
   advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void old_blanka::backstep_rolling_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->anim_frame &= 0xFF00u;
		cycles(48);
	}
	cycles(16);
}

/* The Backstep Rolling's hop landing: on the animation's first frame it runs; then the friction, and
   falling onto the floor steps on, on the ground, to the animation's next frame (a copy of the new
   Blanka's backstep_rolling_hop_land, at its own addresses). 'frame_word' the ground gap, then the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void old_blanka::backstep_rolling_hop_land(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame == 0u)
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
		bool zero = false;
		uint32_t ignored = 0, scratch = 0;
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(58);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The Backstep Rolling's roll takeoff: the animation runs; at a frame's start steps on with the roll's
   motion by the strength (old_blanka_kind_move_state_86_6_sub_6_data, ...) mirrored by the facing, in the
   air (a copy of the new Blanka's backstep_rolling_takeoff, at its own addresses). 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void old_blanka::backstep_rolling_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		const uint16_t strength_x8 = (uint16_t)((uint32_t)my.backstep_rolling_strength << 3);
		player->vel_x = old_blanka_kind_move_state_86_6_sub_6_data[strength_x8 / 2u];
		player->accel_x = old_blanka_backstep_rolling_takeoff_accel_x[strength_x8 / 2u];
		player->vel_y = old_blanka_backstep_rolling_takeoff_vel_y[strength_x8 / 2u];
		player->accel_y = old_blanka_backstep_rolling_takeoff_accel_y[strength_x8 / 2u];
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 162 : 160);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->air_state = 1u;
		player->anim_frame &= 0xFF00u;
		cycles(32);
	}
	cycles(16);
}

/* The Backstep Rolling's roll: a hit landed at a frame with the 0x1000 flag bounces him off (staying in
   this substate, the roll's index on, vel_x 0x200 back, vel_y 0x480, gravity 0x50); another hit is only
   cleared; then the friction, and falling onto the floor steps on to the recovery
   (old_blanka_landing_to_neutral); until then the animation runs (with its sound). 'frame_word' ground gap the
   floor clamp leaves, then the frame word (the original's D1). 'third' word handed to the frame sound (the
   original's D3). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void old_blanka::backstep_rolling_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t hit_landed = player->old_blanka.hit_landed;
	cycles((hit_landed == 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
		cycles((frame_flags & 0x10u) != 0u ? 26 : 24);
		if ((frame_flags & 0x10u) != 0u)
		{
			player->substate = BACKSTEP_ROLL_LAND;
			player->old_blanka.hit_landed = 0u;
			player->old_blanka.roll_hit_index++;
			player->vel_x = 0x200;
			player->vel_y = 0x480;
			player->accel_x = 4;
			player->accel_y = 0x50;
			player->pos_x_frac = 0u;
			player->pos_y_frac = 0u;
			const uint8_t facing = player->facing;
			cycles((facing == 0u) ? 166 : 164);
			if (facing != 0u)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			cycles(16);
			p_player = player;
			return;
		}
		player->old_blanka.hit_landed = 0u;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(26);
			p_player = player;
			old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
			return;
		}
	}
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
	p_player = player;
}

/* A special move's freeze (special_freeze, the hit freeze its commit kept): counts it down. True while it
   ran (the move waits this frame). The original has it at the Rolling Attack's and the Electric Thunder's
   heads. */
bool old_blanka::special_frozen(ram_ref<struct player> p_player)
{
	const uint8_t freeze = p_player->old_blanka.special_freeze;
	cycles((freeze == 0u) ? 22 : 20);
	if (freeze == 0u)
		return false;
	p_player->old_blanka.special_freeze--;
	cycles(32);
	return true;
}

/* The Rolling Attack by its substate (the table at 0x09B124; 'special_id's high byte is clear): its start,
   the takeoff, the roll, the bounce back, the recovery (old_blanka_landing_to_neutral). 'frame_word' the dispatch
   table's entry, then the frame word the animation advance leaves (the original's D1). 'third' the sound request's
   third longword (the original's D3). */
void old_blanka::rolling_attack(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	set_low_word(frame_word, old_blanka_rolling_attack_table[(int16_t)((special_id & ~0xFFu) | p_player->substate) / 2]);
	cycles(40);
	switch (p_player->substate)
	{
	case ROLLING_START:
		anim_loader = old_blanka(p_player).rolling_attack_start(frame_word, loader_facing, third, anim_record);
		return;
	case ROLLING_TAKEOFF:
		old_blanka(p_player).rolling_attack_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_ROLL:
		rolling_attack_roll(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ROLLING_BOUNCE:
		old_blanka(p_player).roll_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(old_blanka_rolling_attack_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rolling Attack's start: steps on, animation group 0x50 at the strength, its roll's index (2 *
   strength), its speed by the strength (old_blanka_rolling_attack_sub_0_data) mirrored by the facing; the
   heavy one with his roar (0x7B, the second player's 0x151, panned by the facing); then the takeoff (the
   new Blanka's also sets a reach). 'frame_word' frame word, first the roll animation group (the original's D1).
   'loader_facing' loader facing word of the roll animation (the original's D2). 'third' third sound word, saved and
   restored around the voice (the original's D3). Hands back the animation loader entry the roll animation leaves
   (the original's A4). */
uint32_t old_blanka::rolling_attack_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = my.rolling_attack_strength;
	set_low_word(frame_word, 0x50u);
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	my.roll_hit_index = 0u;
	const uint16_t strength_x2 = (uint16_t)(my.rolling_attack_strength * 2u);
	my.roll_hit_index += strength_x2;
	player->vel_x = old_blanka_rolling_attack_sub_0_data[strength_x2 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 96 : 94);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	const uint8_t strength = my.rolling_attack_strength;
	cycles((strength != 2u) ? 26 : 24);
	if (strength == 2u)
	{
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
		uint16_t sound_id = 0x7Bu;
		const uint8_t index = player->index;
		cycles((index == 0u) ? 30 : 28);
		if (index != 0u)
		{
			sound_id = 0x151u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		const uint8_t facing_2 = player->facing;
		cycles((facing_2 == 0u) ? 34 : 32);
		if (facing_2 != 0u)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		third = 0x3400098u;
		cycles(30);
		sound_req_post(sound_id, sound_pan, third, anim_loader);
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
	}
	player->pos_y_frac = 0u;
	cycles(16);
	rolling_attack_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The Rolling Attack's takeoff: steps on, in the air, not rising; the difficulty's event; the roll's
   length by the strength (old_blanka_rolling_attack_sub_2_data); a hit landed already bounces him off, else
   the animation runs (with its sound) and he moves. 'loader_facing' loader facing word handed to the frame sound
   (the original's D2). 'third' third sound word handed to the frame sound (the original's D3). 'anim_record'
   strength table the difficulty event leaves, then the animation record the advance leaves (the original's A0).
   'anim_loader' animation loader entry the frame sound keeps (the original's A4). */
void old_blanka::rolling_attack_takeoff(uint32_t &scratch, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->air_state = 1u;
	player->vel_y = 0;
	cycles(66);
	difficulty_event(ignored, scratch, anim_record);
	my.rolling_attack_timer = old_blanka_rolling_attack_sub_2_data[my.rolling_attack_strength];
	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed != 0u) ? 60 : 62);
	if (hit_landed != 0u)
	{
		roll_bounce();
		return;
	}
	cycles(18);
	anim::advance_frame_sound(player, scratch, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
	cycles(10);
	apply_velocity(player);
}

/* The Rolling Attack's roll: a hit landed bounces him off; at a wall (cornered or touching it on the side
   he faces), pushed (collision_push_flag) or at the roll's length's end, the recovery's substate and the
   recovery (old_blanka_landing_to_neutral); else the animation runs (with its sound) and he moves. 'frame_word' frame
   word, briefly the wall contact flags (the original's D1). 'third' word handed to the frame sound (the original's
   D3). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void old_blanka::rolling_attack_roll(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hit_landed = player->old_blanka.hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		old_blanka(player).roll_bounce();
		p_player = player;
		return;
	}
	set_low_byte(frame_word, player->cornered_flag);
	frame_word = frame_word | player->wall_contact;
	const uint8_t at_wall = (player->facing + 1u) & frame_word;
	cycles((at_wall != 0u) ? 54 : 56);
	if (at_wall == 0u)
	{
		const uint16_t pushed = collision_push_flag;
		cycles((pushed != 0u) ? 22 : 20);
		if (pushed == 0u)
		{
			const uint8_t timer = player->old_blanka.rolling_attack_timer;
			player->old_blanka.rolling_attack_timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 24);
			if (timer != 1u)
			{
				cycles(18);
				anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
				cycles(10);
				apply_velocity(player);
				p_player = player;
				return;
			}
		}
	}
	player->substate = ROLLING_RECOVER;
	cycles(26);
	p_player = player;
	old_blanka_landing_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
}

/* The Rolling Attack's bounce off a hit: vel_x 0x200 back, vel_y 0xA00, gravity 0x80, the sub-pixels
   cleared, the bounce's substate, the roll's index on (a copy of the new Blanka's roll_bounce, at its own
   addresses). */
void old_blanka::roll_bounce(void)
{
	player->vel_x = 0x200;
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0x80;
	player->pos_x_frac = 0u;
	player->pos_y_frac = 0u;
	player->substate = ROLLING_BOUNCE;
	my.roll_hit_index++;
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 150 : 148);
	if (facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The Rolling Attack's bounce back to the floor: the friction; on the floor steps on; until then the
   animation runs (with its sound) (a copy of the new Blanka's roll_land, at its own addresses).
   'loader_facing' loader facing word handed to the frame sound (the original's D2). 'third' third sound word handed
   to the frame sound (the original's D3). 'anim_loader' animation loader entry the frame sound keeps (the original's
   A4). */
void old_blanka::roll_land(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 12);
	if (zero)
	{
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, anim_record);    /* (the original has its own copy) */
		return;
	}
	player->substate += 2u;
	cycles(32);
}

/* The Electric Thunder by its substate (the table at 0x09B2B2): its start, the charge, the discharge, the
   recovery (the new Blanka's has an end before it). 'frame_word' the dispatch table's entry, then the frame word
   the animation advance leaves (the original's D1). 'loader_facing' loader facing word handed to the thunder's
   substate (the original's D2). 'anim_loader' animation loader entry handed to the thunder's substate (the
   original's A4). */
void old_blanka::electric_thunder(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_blanka_kind_move_state_86_2_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case THUNDER_START:
		anim_loader = old_blanka(p_player).electric_thunder_start(frame_word, loader_facing, third, anim_record);
		return;
	case THUNDER_CHARGE:
		old_blanka(p_player).electric_thunder_charge(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case THUNDER_DISCHARGE:
		old_blanka(p_player).electric_thunder_discharge(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case THUNDER_RECOVER:
		electric_thunder_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_blanka_kind_move_state_86_2_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Electric Thunder's start: steps on, animation group 0x52 at the strength, then the charge. 'frame_word' frame
   word, first the thunder animation group (the original's D1). */
uint32_t old_blanka::electric_thunder_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.electric_thunder_strength;
	set_low_word(frame_word, 0x52u);
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	electric_thunder_charge(frame_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The Electric Thunder's crackle (the original has it at each of its ends): every eighth frame its sound
   (0x11D0055), then the animation runs. 'frame_word' frame word the advance leaves, also the pulse sound word (the
   original's D1). */
void old_blanka::electric_thunder_pulse(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t timer = my.electric_thunder_pulse_timer;
	my.electric_thunder_pulse_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.electric_thunder_pulse_timer = 8u;
		frame_word = 0x11D0055u;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Electric Thunder's charge: until the animation's frame flags come, the crackle; then steps on with
   the difficulty's event, the discharge's length 0xF and the crackle's timer 8, and the discharge.
   'anim_record' animation record, also the strength table the difficulty event leaves (the original's A0). */
void old_blanka::electric_thunder_charge(uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_flags != 0u) ? 22 : 20);
	if (frame_flags == 0u)
	{
		cycles(10);
		electric_thunder_pulse(scratch, sound_pan, third, anim_record, kept_pointer);
		return;
	}
	player->substate += 2u;
	cycles(34);
	difficulty_event(ignored, scratch, anim_record);
	my.electric_thunder_timer = 0xFu;
	my.electric_thunder_pulse_timer = 8u;
	cycles(32);
	electric_thunder_discharge(scratch, sound_pan, third, anim_record, kept_pointer);
}

/* The Electric Thunder's discharge ending: steps on, no light attack, its length 1. */
void old_blanka::electric_thunder_discharge_end(void)
{
	player->substate += 2u;
	my.light_attack = 0u;
	my.electric_thunder_timer = 1u;
	cycles(58);
}

/* The Electric Thunder's discharge: at the round's end (the timer out, or a winner) it ends; in the air,
   the landing's crackle (0x55, the second player's 0x11D, panned by his x) and the plain jump's state;
   else facing the latched side, while no punch comes the length counts down to the end; a punch picks
   the strength (light, medium, heavy) and, while the length is over the strength's frames
   (old_blanka_kind_move_state_86_2_sub_4_data), sets the length again (0xF) and, at a new strength, its
   animation at the same frame; else the length counts down. Then the crackle. 'frame_word' frame word, also the new
   punch buttons and animation group (the original's D1). 'loader_facing' loader facing word, also the strength's
   timer limit (the original's D2). 'saved_third' third sound word the sound request saves and restores (the
   original's D3). 'anim_record' animation record, set to the resolved frame on a strength change (the original's
   A0). 'anim_loader' animation loader entry the sound and new animation keep (the original's A4). */
void old_blanka::electric_thunder_discharge(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &saved_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;

	const uint8_t expired = round_timer_expired;
	cycles((expired != 0u) ? 22 : 20);
	if (expired != 0u)
		electric_thunder_discharge_end();
	else
	{
		const uint8_t winner = round_winner;
		cycles((winner != 0u) ? 22 : 20);
		if (winner != 0u)
			electric_thunder_discharge_end();
		else
		{
			cycles(20);
			pos_y_floor_clamp(zero);
			cycles((!zero) ? 10 : 8);
			if (!zero)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, saved_third, 0u, anim_loader);
				cycles(22);
				const uint32_t sound_pan = sound_pan_from_x(address_of(player));
				uint16_t sound_id = 0x55u;
				const uint8_t index = player->index;
				cycles((index == 0u) ? 30 : 28);
				if (index != 0u)
				{
					sound_id = 0x11Du;
					cycles(8);
				}
				const uint32_t third = 0u;
				cycles(22);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				cycles(18);
				uint32_t ignored = 0, ignored_2 = 0;
				sound_request_restore(frame_word, loader_facing, saved_third, ignored, ignored_2);
				cycles(12);
				jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
				return;
			}
			cycles(18);
			facing_latch_apply();
			const uint16_t punches = my.electric_thunder_new_buttons & PUNCHES;
			set_low_word(frame_word, punches);
			cycles((punches == 0u) ? 30 : 28);
			bool count_down = true;
			if (punches != 0u)
			{
				uint32_t strength = 0u;
				cycles((punches & LIGHT_PUNCH) != 0u ? 24 : 22);
				if ((punches & LIGHT_PUNCH) == 0u)
				{
					strength = 1u;
					cycles((punches & MEDIUM_PUNCH) != 0u ? 24 : 22);
					if ((punches & MEDIUM_PUNCH) == 0u)
					{
						strength = 2u;
						cycles(4);
					}
				}
				const uint8_t limit = old_blanka_kind_move_state_86_2_sub_4_data[strength];
				set_low_byte(loader_facing, limit);
				const uint8_t timer = my.electric_thunder_timer;
				cycles((timer <= limit) ? 36 : 34);
				if (limit < timer)
				{
					my.electric_thunder_timer = 0xFu;
					const uint8_t current = my.electric_thunder_strength;
					cycles((strength == current) ? 38 : 36);
					if (strength != current)
					{
						my.electric_thunder_strength = strength;
						loader_facing = player->anim_frame & 0x1FFu;
						set_low_word(frame_word, 0x52u);
						cycles(62);
						uint32_t discarded_record = 0;
						set_animation(player, strength, frame_word, loader_facing, discarded_record, anim_loader, negative);
						anim_record = player->anim_ptr + (int16_t)loader_facing;
						cycles(38);
						anim::install_resolved(rom_pointer(anim_record), player);
						return;
					}
					cycles(10);
					count_down = false;
				}
			}
			if (count_down)
			{
				const uint8_t timer = my.electric_thunder_timer;
				my.electric_thunder_timer = timer - 1u;
				cycles((timer == 1u) ? 26 : 24);
				if (timer == 1u)
					electric_thunder_discharge_end();
				else
					cycles(10);
			}
		}
	}
	electric_thunder_pulse(frame_word, loader_facing, saved_third, anim_record, anim_loader);
}

/* The Electric Thunder's recovery: the length counts down, then its sound once more and back to neutral;
   until then the crackle. 'frame_word' frame word the advance or the neutral leaves, also the sound word (the
   original's D1). 'loader_facing' loader facing word, the sound's pan, handed on to the neutral (the original's
   D2). 'third' the sound request's third longword, handed on to the neutral (the original's D3). 'anim_loader'
   animation loader entry the neutral leaves (the original's A4). */
void old_blanka::electric_thunder_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t timer = player->old_blanka.electric_thunder_timer;
	player->old_blanka.electric_thunder_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		frame_word = 0x11D0055u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	old_blanka(player).electric_thunder_pulse(frame_word, loader_facing, third, anim_record, anim_loader);
	p_player = player;
}

/* Turns to the latched facing (the new Blanka's facing_latch_apply's code). */
void old_blanka::facing_latch_apply(void)
{
	const uint8_t facing = player->facing;
	const uint8_t facing_latch = player->facing_latch;
	cycles((facing == facing_latch) ? 34 : 32);
	if (facing != facing_latch)
	{
		player->facing ^= 1u;
		cycles(20);
	}
	cycles(16);
}
