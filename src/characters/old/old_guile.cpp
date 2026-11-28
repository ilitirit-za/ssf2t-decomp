/**
 *    Name:        characters/old/old_guile.cpp
 *    Description: Guile as the earlier version (the old roster) has him: his attack picks, the Sonic Boom's
 *                 and Flash Kick's charge commands, reversals and states, his normals' steps, throws and
 *                 the hop kick
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The Sonic Boom's recovery time by his strength (the computer's: half its animation select), from the
   table old_guile_recovery_pick_data into the high byte of speed_select_timer. Hands back the table's
   address (A0). As guile::recovery_pick. */
uint32_t old_guile::recovery_pick(void)
{
	uint16_t strength = my.sonic_boom_strength;
	cycles((player->human_controlled != 0u) ? 38 : 36);
	if (player->human_controlled == 0u)
	{
		strength = player->action_anim_sel >> 1;
		cycles(20);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((old_guile_recovery_pick_data[strength] & 0xFFu) << 8u);
	cycles(46);
	return old_guile_recovery_pick_data_ADDRESS;
}

/* The I bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_STAND
   and picks the standing punch or kick by the action phase (table 0x09B71A). p_zero set where there was no
   edge, else as the pick leaves it. 'picked_strength' the attack edge's picked strength, its low word the
   dispatch's on the way (the original's D1). */
void old_guile::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_STAND;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_guile_input_edge_i_table[action_phase / 2u]);
	cycles(84);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(old_guile_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The J bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_CROUCH
   and picks the crouching punch or kick by the action phase (table 0x09B87A). p_zero set where there was no
   edge, else as the pick leaves it. 'picked_strength' the attack edge's picked strength, its low word the
   dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the
   original's A4). */
void old_guile::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_guile_input_edge_j_table[action_phase / 2u]);
	cycles(88);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(old_guile_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The K bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_JUMP and
   picks the jumping punch or kick by the action phase (table 0x09B922). p_zero set and p_negative clear where
   there was no edge, else as the pick leaves them. 'picked_strength' the attack edge's picked strength, its low
   word the dispatch's on the way (the original's D1). 'third' the sound request's third longword (the original's
   D3). 'throw_reach' the air throw's reach word (the original's D4). */
void old_guile::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_guile_input_edge_k_table[action_phase / 2u]);
	cycles(88);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader, p_zero, p_negative);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader, p_zero, p_negative);
		break;
	default:
		invalid_jump(old_guile_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* Clears the reversal latch and steps each special move's command by the input: the Sonic Boom's, and the
   Flash Kick's (by its step, table 0x09B5B6: a down charge, let go, up and a kick). 'motion_word' the motion's
   work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t old_guile::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = sonic_boom_motion(motion_word);
	cycles(10);
	const uint8_t step = my.flash_kick_motion_step;
	set_low_word(motion_word, old_guile_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case FLASH_ARM:
		flash_kick_arm();
		return motion_word;
	case FLASH_CHARGE:
		flash_kick_charge();
		return motion_word;
	case FLASH_LET_GO:
		return flash_kick_let_go(motion_word);
	case FLASH_UP:
		return flash_kick_up(motion_word);
	case FLASH_BUTTON:
		return flash_kick_button(motion_word);
	default:
		invalid_jump(old_guile_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Steps the Sonic Boom's command by its step (table 0x09B412): a back charge, let go, forward and a punch.
   'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t old_guile::sonic_boom_motion(uint32_t motion_word)
{
	const uint8_t step = my.sonic_boom_motion_step;
	set_low_word(motion_word, old_guile_sonic_boom_motion_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case BOOM_ARM:
		sonic_boom_arm();
		return motion_word;
	case BOOM_CHARGE:
		sonic_boom_charge();
		return motion_word;
	case BOOM_LET_GO:
		sonic_boom_let_go();
		return motion_word;
	case BOOM_FORWARD:
		return sonic_boom_forward(motion_word);
	case BOOM_PUNCH:
		return sonic_boom_punch(motion_word);
	default:
		invalid_jump(old_guile_sonic_boom_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Sonic Boom's start: on to the charge, with its time (old_guile_sonic_boom_charge_time), its window, press
   timer and strength limit cleared. */
void old_guile::sonic_boom_arm(void)
{
	my.sonic_boom_motion_step += 2u;
	my.sonic_boom_charge_timer = old_guile_sonic_boom_charge_time;
	my.sonic_boom_motion_window = 0u;
	my.sonic_boom_press_timer = 0u;
	my.sonic_boom_strength_limit = 0u;
	cycles(100);
}

/* Its charge: back held counts the charge time down, and at its end the command moves on; back let go
   restarts it (the window, press timer and strength limit cleared). */
void old_guile::sonic_boom_charge(void)
{
	cycles(((player->curr_input_facing & BACK) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.sonic_boom_charge_timer = old_guile_sonic_boom_charge_time;
		my.sonic_boom_motion_window = 0u;
		my.sonic_boom_press_timer = 0u;
		my.sonic_boom_strength_limit = 0u;
		cycles(80);
		return;
	}
	const uint8_t timer = my.sonic_boom_charge_timer;
	my.sonic_boom_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.sonic_boom_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Letting go of back: the command moves on with a random window (old_guile_sonic_boom_motion_windows). */
void old_guile::sonic_boom_let_go(void)
{
	const uint8_t stick = (uint8_t)(player->curr_input_facing & 0xFu);
	cycles((stick & BACK) != 0u ? 40 : 38);
	if ((stick & BACK) == 0u)
	{
		my.sonic_boom_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.sonic_boom_motion_window = old_guile_sonic_boom_motion_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* Forward (the stick at forward alone) within the window (else the command starts over): the command moves
   on to the punch, its press window opened (8 frames, the strength limit 6), and a punch pressed or let go
   at once picks the strength. 'motion_word' the motion's work word (dispatch entry, tested buttons), handed
   back (the original's D1). */
uint32_t old_guile::sonic_boom_forward(uint32_t motion_word)
{
	const uint8_t window = my.sonic_boom_motion_window;
	my.sonic_boom_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.sonic_boom_motion_step = 0u;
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
	my.sonic_boom_motion_step += 2u;
	my.sonic_boom_press_timer = 8u;
	my.sonic_boom_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sonic_boom_strength_pick((uint8_t)pressed);
}

/* The punch: pressed or let go, it picks the strength; else the press window's step. 'motion_word' the
   motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t old_guile::sonic_boom_punch(uint32_t motion_word)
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
		cycles(zero ? 10 : 12);
		if (zero)
		{
			sonic_boom_press_window_step();
			return motion_word;
		}
	}
	return sonic_boom_strength_pick((uint8_t)pressed);
}

/* Picks the Sonic Boom's strength (0, 1 or 2) by the punches in pressed (LIGHT_PUNCH, MEDIUM_PUNCH, else
   the heavy). A strength the press window no longer allows (its limit below twice the strength plus 2), or
   his projectile still out, only steps the press window; else records it as the reversal's and commits the
   move with the button still held, or latches the reversal with its flag set and steps the press window.
   Hands back D1 (twice the strength plus 2, then action_hold_plain's). */
uint32_t old_guile::sonic_boom_strength_pick(uint8_t pressed)
{
	uint32_t strength_word = 0u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength_word = 1u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength_word = 2u;
			cycles(4);
		}
	}
	my.sonic_boom_strength_pending = strength_word;
	strength_word = (uint8_t)(strength_word * 2u);
	strength_word = (uint8_t)(strength_word + 2u);
	cycles((my.sonic_boom_strength_limit < strength_word) ? 42 : 40);
	if (my.sonic_boom_strength_limit < strength_word)
	{
		sonic_boom_press_window_step();
		return strength_word;
	}
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		sonic_boom_press_window_step();
		return strength_word;
	}
	player->reversal_id = SONIC_BOOM;
	player->reversal_strength = my.sonic_boom_strength_pending;
	cycles(54);
	bool released = false;
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t ignored = 0;
		sonic_boom_commit(strength_word, ignored);
		return strength_word;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	sonic_boom_press_window_step();
	return strength_word;
}

/* The Sonic Boom's press window: counts its timer down; at its end lowers the strength limit by 2, and with
   none left the command starts over, else the timer restarts at 2. A copy of
   blanka::rolling_attack_press_window_step (the same C, at its own addresses). */
void old_guile::sonic_boom_press_window_step(void)
{
	const uint8_t timer = my.sonic_boom_press_timer;
	my.sonic_boom_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.sonic_boom_strength_limit;
	my.sonic_boom_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.sonic_boom_motion_step = 0u;
		cycles(32);
		return;
	}
	my.sonic_boom_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Sonic Boom: the special move state at the strength its button picked, its substate and
   variant cleared, its command over, the attack flag set, its special id, the difficulty event, the attack
   counted. 'scratch' the difficulty event's scratch, low word handed back (the original's D1).
   'strength_table' the difficulty event's strength table pointer (the original's A0). */
void old_guile::sonic_boom_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.sonic_boom_strength = my.sonic_boom_strength_pending;
	player->substate = 0u;
	player->state_variant = 0u;
	my.sonic_boom_motion_step = 0u;
	player->attack_flag = 1u;
	my.special_id = SONIC_BOOM;
	cycles(134);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	cycles(36);
}

/* The reversal (char_dispatch_e_reversal_entry): with the reversal flag set (for the Sonic Boom, his
   projectile not out) and the reversal's button held (action_hold_plain), commits the special move the
   reversal id names at the reversal's strength. Hands back 1 (committed, the original's D0) with p_zero
   clear, else 0 with p_zero set. 'scratch' the hold test's word, then the difficulty event's scratch word (the
   original's D1). 'strength_table' the difficulty event's strength table pointer (the original's A0). */
uint32_t old_guile::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		bool projectile_out = false;
		cycles((player->reversal_id != SONIC_BOOM) ? 22 : 20);
		if (player->reversal_id == SONIC_BOOM)
		{
			cycles((player->owned_object_ptr != 0u) ? 22 : 20);
			projectile_out = player->owned_object_ptr != 0u;
		}
		if (!projectile_out)
		{
			cycles(18);
			scratch = action_hold_plain(p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				const uint8_t move = player->reversal_id;
				my.special_id = move;
				cycles((move != SONIC_BOOM) ? 30 : 28);
				if (move != SONIC_BOOM)
				{
					my.flash_kick_strength_pending = player->reversal_strength;
					cycles(38);
					flash_kick_commit(scratch, strength_table);
				}
				else
				{
					my.sonic_boom_strength_pending = player->reversal_strength;
					cycles(38);
					sonic_boom_commit(scratch, strength_table);
				}
				cycles(20);
				p_zero = false;
				return 1u;
			}
		}
	}
	cycles(20);
	p_zero = true;
	return 0u;
}

/* The Flash Kick's start: on to the charge, with its time (old_guile_flash_kick_charge_time). */
void old_guile::flash_kick_arm(void)
{
	my.flash_kick_motion_step += 2u;
	my.flash_kick_charge_timer = old_guile_flash_kick_charge_time;
	cycles(68);
}

/* Its charge: down held counts the charge time down, and at its end the command moves on; down let go
   restarts it. */
void old_guile::flash_kick_charge(void)
{
	cycles(((player->curr_input & DOWN) == 0u) ? 30 : 28);
	if ((player->curr_input & DOWN) == 0u)
	{
		my.flash_kick_charge_timer = old_guile_flash_kick_charge_time;
		cycles(48);
		return;
	}
	const uint8_t timer = my.flash_kick_charge_timer;
	my.flash_kick_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.flash_kick_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Letting go of down: the command moves on with a random window (old_guile_charge_windows). Hands back D1
   (rng's). 'motion_word' the motion's work word, rng's taps on the way, handed back (the original's D1). */
uint32_t old_guile::flash_kick_let_go(uint32_t motion_word)
{
	cycles(((player->curr_input & DOWN) != 0u) ? 30 : 28);
	if ((player->curr_input & DOWN) == 0u)
	{
		my.flash_kick_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(motion_word, zero);
		my.charge_window = old_guile_charge_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return motion_word;
}

/* Up within the window (else the command starts over): the command moves on to the kick, its press window
   opened (8 frames, the strength limit 6), and a kick pressed or let go at once picks the strength.
   'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t old_guile::flash_kick_up(uint32_t motion_word)
{
	const uint8_t window = my.charge_window;
	my.charge_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.flash_kick_motion_step = 0u;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	cycles(((player->curr_input & UP) == 0u) ? 30 : 28);
	if ((player->curr_input & UP) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.flash_kick_motion_step += 2u;
	my.flash_kick_press_timer = 8u;
	my.flash_kick_strength_limit = 6u;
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
	return flash_kick_strength_pick((uint16_t)pressed);
}

/* The kick: pressed or let go, it picks the strength; else the press window's step. 'motion_word' the
   motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t old_guile::flash_kick_button(uint32_t motion_word)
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
			flash_kick_press_window();
			return motion_word;
		}
	}
	return flash_kick_strength_pick((uint16_t)pressed);
}

/* Picks the Flash Kick's strength (0, 1 or 2) by the kicks in pressed (LIGHT_KICK, MEDIUM_KICK, else the
   heavy). A strength the press window no longer allows only steps the press window; else records it as the
   reversal's unless one is latched, and commits the move with the button still held, or latches the
   reversal with its flag set and steps the press window. Hands back D1 (twice the strength plus 2, then
   action_hold_plain's). */
uint32_t old_guile::flash_kick_strength_pick(uint16_t pressed)
{
	uint32_t strength_word = 0u;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength_word = 1u;
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength_word = 2u;
			cycles(4);
		}
	}
	my.flash_kick_strength_pending = strength_word;
	strength_word = (uint8_t)(strength_word * 2u);
	strength_word = (uint8_t)(strength_word + 2u);
	cycles((my.flash_kick_strength_limit < strength_word) ? 42 : 40);
	if (my.flash_kick_strength_limit < strength_word)
	{
		flash_kick_press_window();
		return strength_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FLASH_KICK;
		player->reversal_strength = my.flash_kick_strength_pending;
		cycles(36);
	}
	cycles(18);
	bool released = false;
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 12);
	if (released)
	{
		uint32_t ignored = 0;
		flash_kick_commit(strength_word, ignored);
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
	flash_kick_press_window();
	return strength_word;
}

/* The Flash Kick's press window: counts its timer down; at its end lowers the strength limit by 2, and with
   none left the command starts over, else the timer restarts at 2. */
void old_guile::flash_kick_press_window(void)
{
	const uint8_t timer = my.flash_kick_press_timer;
	my.flash_kick_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.flash_kick_strength_limit;
	my.flash_kick_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.flash_kick_motion_step = 0u;
		cycles(32);
		return;
	}
	my.flash_kick_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Flash Kick: the special move state at the strength its button picked, its substate and
   variant cleared, its command over, the attack flag set, its special id, the difficulty event, the attack
   counted. 'scratch' the difficulty event's scratch, low word handed back (the original's D1).
   'strength_table' the difficulty event's strength table pointer (the original's A0). */
void old_guile::flash_kick_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.flash_kick_strength = my.flash_kick_strength_pending;
	player->substate = 0u;
	player->state_variant = 0u;
	my.flash_kick_motion_step = 0u;
	player->attack_flag = 1u;
	my.special_id = FLASH_KICK;
	cycles(134);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	cycles(36);
}

/* The standing punch by its strength (the animation select; table 0x09B72A): the light punch (step 0,
   sound 0), the medium punch or its throw, the heavy punch or its throw. 'sound_id' the sound request's id, its
   low word the dispatch's on the way (the original's D1). */
void old_guile::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_guile_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copy) */
		return;
	case MEDIUM:
		stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case HEAVY:
		stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(old_guile_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A normal's far step, or its near one with the gap to the opponent below reach, and its sound (after
   sound_cycles). 'sound_id' the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound
   request keeps (the original's A4). */
void old_guile::far_or_near_step(uint8_t far_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t sound_cycles, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	cycles((player->x_gap >= reach) ? 42 : 40);
	if (player->x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(sound_cycles);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing punch's throw: with a direction other than down held (curr_input & 0xB, the stick as read),
   a throw's try (throw_attempt_grounded, kind throw_kind); caught, the throw's action step (throw_step) and
   true. p_zero as the try leaves it. */
bool old_guile::punch_throw_try(uint8_t curr_input, uint32_t throw_kind, uint8_t throw_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	_Bool p_zero = 0;
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) == 0u)
		return false;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
	cycles(p_zero ? 10 : 8);
	if (p_zero)
		return false;
	player->action_step = throw_step;
	cycles(36);
	return true;
}

/* The standing medium punch: the medium throw's try (punch_throw_try, kind 0); caught, the medium throw (no
   sound). Else the far (step 3) or near (step 2, the gap below 0x28) medium punch, sound 1. p_zero clear. As
   guile::stand_medium_punch. */
void old_guile::stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	if (!punch_throw_try(curr_input, 0u, MEDIUM_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		far_or_near_step(3u, 2u, 0x28u, 1u, 26, sound_id, sound_pan, third, kept_pointer);
		cycles(20);
	}
	p_zero = false;
}

/* The standing heavy punch: the heavy throw's try (punch_throw_try, kind 1); caught, the heavy throw (no
   sound). Else the far (step 5) or near (step 4, the gap below 0x3D, but step 5 with forward held) heavy
   punch; sound 2. p_zero clear. */
void old_guile::stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	if (punch_throw_try(curr_input, 1u, HEAVY_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		p_zero = false;
		return;
	}
	player->action_step = 5u;
	cycles((player->x_gap >= 0x3Du) ? 42 : 40);
	if (player->x_gap < 0x3Du)
	{
		player->action_step = 4u;
		cycles(((player->curr_input_facing & FORWARD) == 0u) ? 46 : 44);
		if ((player->curr_input_facing & FORWARD) != 0u)
		{
			player->action_step = 5u;
			cycles(16);
		}
	}
	cycles(26);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
	p_zero = false;
}

/* The standing kick by its strength (table 0x09B7CE): the light kick (step 0, sound 0), the medium and the
   heavy kick. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void old_guile::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_guile_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copy) */
		return;
	case MEDIUM:
		stand_medium_kick(curr_input, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case HEAVY:
		stand_heavy_kick(curr_input, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(old_guile_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing medium kick: with a direction other than down held, the hop; else the far (step 2) or near
   (step 1, the gap below 0x26) medium kick. Sound 1; p_zero clear. 'sound_id' the sound request's id (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void old_guile::stand_medium_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) == 0u)
		far_or_near_step(2u, 1u, 0x26u, 1u, 26, sound_id, sound_pan, third, kept_pointer);
	else
	{
		player->action_step = KICK_HOP;
		cycles(42);
		sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	}
	cycles(20);
	p_zero = false;
}

/* The standing heavy kick: with a direction other than down held and the gap below 0x47, step 6; else the
   far (step 4) or near (step 3, the gap below 0x28) heavy kick. Sound 2; p_zero clear. 'sound_id' the sound
   request's id (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the
   original's A4). */
void old_guile::stand_heavy_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) != 0u)
	{
		cycles((player->x_gap >= 0x47u) ? 26 : 24);
		if (player->x_gap < 0x47u)
		{
			player->action_step = 6u;
			cycles(42);
			sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
			cycles(20);
			p_zero = false;
			return;
		}
	}
	far_or_near_step(4u, 3u, 0x28u, 2u, 26, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
	p_zero = false;
}

/* The crouching punch by its strength (table 0x09B88A): steps 0, 1 and 2 with sounds 0, 1 and 2. p_zero
   clear. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void old_guile::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_guile_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copies */
		return;
	case MEDIUM:
		guile_medium_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);        /* of these two) */
		return;
	case HEAVY:
		player->action_step = 2u;
		cycles(42);
		sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
		cycles(20);
		p_zero = false;
		return;
	default:
		invalid_jump(old_guile_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching kick by its strength (table 0x09B8D2): steps 0 and 1 with sounds 0 and 1, step 2 with none
   (its steps sound their own). p_zero clear. 'sound_id' the sound request's id, its low word the dispatch's on
   the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the
   original's A4). */
void old_guile::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_guile_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copies */
		return;
	case MEDIUM:
		guile_medium_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);        /* of these two) */
		return;
	case HEAVY:
		player->action_step = 2u;
		p_zero = false;
		cycles(36);
		return;
	default:
		invalid_jump(old_guile_crouch_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping punch by its strength (table 0x09B95E): the light punch, or the medium or heavy punch or the
   air throw. With the air throw the normal attack state (its substate and variant cleared; p_negative
   set); else the jumping punch's animation (group 0x48, by the action step). p_zero clear. 'anim_group' the
   dispatch entry, then the animation group handed to set_animation (the original's D1). 'third' the sound
   request's third longword (the original's D3). 'throw_reach' the air throw's reach word (the original's D4). */
void old_guile::jump_punch_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	my.plain_punch_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_guile_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_normal_step(0u, 3u, 0u, anim_group, loader_facing, third, anim_loader);
		break;
	case MEDIUM:
		jump_normal_or_throw(1u, 4u, 1u, 2u, AIR_PUNCH_THROW, my.plain_punch_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case HEAVY:
		jump_normal_or_throw(2u, 5u, 2u, 2u, AIR_PUNCH_THROW, my.plain_punch_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_guile_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	cycles((my.plain_punch_attack != 0u) ? 22 : 20);
	if (my.plain_punch_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		player->substate = 0u;
		player->state_variant = 0u;
		p_negative = true;
		cycles(68);
	}
	else
	{
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x48u);
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(20);
	}
	p_zero = false;
}

/* A jumping normal's step: moving_step, or still_step with no speed across, and its sound. 'sound_id' the sound
   request's id (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's
   pan (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry, the sound request's kept value (the original's A4). */
void old_guile::jump_normal_step(uint8_t moving_step, uint8_t still_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->action_step = moving_step;
	cycles((player->vel_x != 0u) ? 38 : 36);
	if (player->vel_x == 0u)
	{
		player->action_step = still_step;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, anim_loader);
}

/* A jumping medium or heavy normal: near the ground (player_ground_proximity_test), or with neither left,
   right nor down held (curr_input & 7), or the air throw's try (throw_attempt_air_ok, kind throw_kind)
   missing, the jumping normal (jump_normal_step); the try catching, the air throw's step and its flag. 'sound_id'
   the sound request's id, as the throw's try leaves it (the original's D1). 'loader_facing' the sound request's pan,
   or the facing the throw leaves (the original's D2). 'sound_third' the sound request's third longword (the
   original's D3). 'throw_reach' the air throw's reach word (the original's D4). 'anim_record' the animation record
   handed to the air throw's try (the original's A0). */
void old_guile::jump_normal_or_throw(uint8_t moving_step, uint8_t still_step, uint8_t sound_variant, uint32_t throw_kind, uint8_t throw_step, uint8_t &throw_flag, uint8_t curr_input, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	bool zero = player_ground_proximity_test(player);    /* (the original has its own copy) */
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(((curr_input & 7u) == 0u) ? 18 : 16);
		if ((curr_input & 7u) != 0u)
		{
			uint32_t kind = throw_kind;
			bool negative = false;
			cycles(22);
			sound_id = throw_attempt_air_ok(kind, loader_facing, sound_third, throw_reach, anim_record, kept_pointer, zero, negative);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				player->action_step = throw_step;
				throw_flag = 1u;
				cycles(48);
				return;
			}
		}
	}
	jump_normal_step(moving_step, still_step, sound_variant, sound_id, loader_facing, sound_third, kept_pointer);
}

/* The jumping kick by its strength (table 0x09BA56), as the punch's: the air throw, or the jumping kick's
   animation (group 0x4A). 'anim_group' the dispatch entry, then the animation group handed to set_animation (the
   original's D1). 'third' the sound request's third longword (the original's D3). 'throw_reach' the air throw's
   reach word (the original's D4). */
void old_guile::jump_kick_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	my.plain_kick_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_guile_jump_kick_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_normal_step(2u, 0u, 0u, anim_group, loader_facing, third, anim_loader);
		break;
	case MEDIUM:
		jump_normal_or_throw(3u, 1u, 1u, 3u, AIR_KICK_THROW, my.plain_kick_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case HEAVY:
		jump_normal_or_throw(5u, 4u, 2u, 3u, AIR_KICK_THROW, my.plain_kick_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_guile_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	cycles((my.plain_kick_attack != 0u) ? 22 : 20);
	if (my.plain_kick_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		player->substate = 0u;
		player->state_variant = 0u;
		p_negative = true;
		cycles(76);
	}
	else
	{
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x4Au);
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(20);
	}
	p_zero = false;
}

/* His normals' states (as guile::normal_state): during the hit freeze counts it down; otherwise runs the
   normal by its action mode (table 0x09BB06): standing, crouching, or the air throws. 'state_index' the word whose
   high byte the action mode index keeps (the original's D0). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void old_guile::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_guile_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		air_throw(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase (table 0x09BB18): the punch's or the kick's. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). */
void old_guile::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_guile_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (table 0x09BB2A): the light ones (steps 0 and 1) chain, the medium
   and heavy ones (2 to 5) are plain, and the two throws. 'frame_word' the frame word the animation advance leaves,
   the dispatch entry on the way (the original's D1). */
void old_guile::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_guile_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
	case 2 * 1:
		chain_normal_step(step_x2, stand_light_punch_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
		normal_plain(step_x2, old_guile_crouch_light_kick_chain_table, old_guile_crouch_light_kick_chain_table_ADDRESS, stand_animation_40_set, anim::high_byte_advance_or_neutral_b, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copies of both) */
		return;
	case 2 * MEDIUM_THROW:
		medium_throw(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * HEAVY_THROW:
		heavy_throw(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The chainable light normals (chain_normal): the standing light punch (the chain resets the action
   step), the standing light kick (the punches cleared from the input before the neutral handler), the
   crouching light punch, and the crouching light kick (the chain resets the substate; the punches
   cleared). Their starts are copies of stand_animation_40_set to stand_animation_46_set in the original. */
old_guile::chain_normal old_guile::stand_light_punch_chain(void)
{
	return { old_guile_crouch_light_punch_chain_table, old_guile_crouch_light_punch_chain_table_ADDRESS, stand_animation_40_set, LIGHT_PUNCH, 0x40u, CHAIN_STEP, false };
}

old_guile::chain_normal old_guile::stand_light_kick_chain(void)
{
	return { old_guile_normal_plain_4_copy_b_table, old_guile_normal_plain_4_copy_b_table_ADDRESS, stand_animation_42_set, LIGHT_KICK, 0x42u, CHAIN_KEEP, true };
}

old_guile::chain_normal old_guile::crouch_light_punch_chain(void)
{
	return { old_guile_chain_normal_step_table, old_guile_chain_normal_step_table_ADDRESS, stand_animation_44_set, LIGHT_PUNCH, 0x44u, CHAIN_KEEP, false };
}

old_guile::chain_normal old_guile::crouch_light_kick_chain(void)
{
	return { old_guile_stand_light_punch_chain_table, old_guile_stand_light_punch_chain_table_ADDRESS, stand_animation_46_set, LIGHT_KICK, 0x46u, CHAIN_SUBSTATE, true };
}

/* A chainable light normal by its substate (kind.table): its animation's start, then its run
   (chain_or_neutral). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan on the way
   (the original's D2). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void old_guile::chain_normal_step(uint16_t step_x2, const chain_normal &kind, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, kind.table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		kind.start(p_player, frame_word, loader_facing, anim_loader);
		return;
	case NORMAL_ANIMATE:
		chain_or_neutral(kind, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(kind.table_address + (int16_t)frame_word);
	}
}

/* A chainable light normal's run: its animation out, back to neutral; else it animates, unless this frame
   allows the chain (the frame byte nonzero) and its button comes newly: then with the stand's checks
   passing the normal starts again (the attack counted, the opponent's byte +0x4A cleared, its animation
   by the action step and sound 0); the checks failing, the neutral handler of his pose (neutral_handlers,
   by the pose). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach word handed on to the neutral helpers (the original's D4). */
void old_guile::chain_or_neutral(const chain_normal &kind, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	const uint16_t pressed = ~p_player->prev_input & p_player->curr_input & kind.button;
	cycles((pressed == 0u) ? 46 : 44);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool passed = player_methods(p_player).player_stand_checks();
	cycles(passed ? 10 : 8);
	if (passed)
	{
		attacks_started++;
		if (kind.reset == CHAIN_SUBSTATE)
			p_player->substate = 0u;
		mem_write8(AT32(p_player->opponent, -2) + 0x4Au, 0u);
		if (kind.reset == CHAIN_STEP)
			p_player->action_step = 0u;
		uint32_t anim_index = p_player->action_step;
		set_low_word(frame_word, kind.anim_group);
		cycles((kind.reset != CHAIN_KEEP) ? 102 : 86);
		bool negative = false;
		set_animation(p_player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		cycles(18);
		sound_req_variant(0u, p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	}
	if (kind.mask_punches)
	{
		p_player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(32);
	}
	else
		cycles(12);
	const uint8_t pose = p_player->neutral_pose;
	set_low_word(frame_word, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case 0:
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 10:
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(p_player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 2:
		player_methods(p_player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 4:
		state_decide_chain(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(p_player).stand_crouch_start(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		return;
	case 8:
		player_methods(p_player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (table): its animation's start (start), then its run (run). 'frame_word' the frame
   word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void old_guile::normal_plain(uint16_t step_x2, const uint16_t *table, uint32_t table_address, normal_start start, normal_run run, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		start(p_player, frame_word, loader_facing, anim_loader);
		return;
	case NORMAL_ANIMATE:
		run(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The medium throw by its substate (table 0x09BBEC): its start, its hit, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the throw's reach word, the hit's damage on the way (the original's
   D4). */
void old_guile::medium_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_medium_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		anim_loader = old_guile(p_player).medium_throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		old_guile(p_player).medium_throw_hit(frame_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case THROW_END:
		medium_throw_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_medium_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The medium throw's start: faces left, or right without input bit 0 (curr_input & 1), with its animation
   (group 0x40, by the action step). 'group_out' the animation group started, in its low word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t old_guile::medium_throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	player->facing = FACING_LEFT;
	cycles((player->curr_input & 1u) != 0u ? 64 : 66);
	if ((player->curr_input & 1u) == 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step, anim_group = 0x40u, ignored = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The medium throw's hit: at a frame with its byte set, marked (bit 7) the throw's sound (0x1480072) with the
   mark cleared and the animation advancing; unmarked the next substate and the opponent thrown (hit_apply:
   reaction 0, facing away, 0xB). With the frame byte zero the animation advances. 'frame_word' the frame word the
   advance leaves, the throw's sound id or the side hit from on the way (the original's D1). 'hit_class' the hit's
   class byte, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader entry, the
   sound's kept value, then the hit effect object hit_apply leaves (the original's A4). */
void old_guile::medium_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool marked = frame >> 7;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(marked ? 10 : 8);
	if (marked)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x1480072u;
		cycles(46);
		sound_req_player_saved(player, frame_word, hit_class, third, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	set_low_byte(hit_class, 0xBu);
	cycles(58);
	hit_apply(0u, frame_word, hit_class, damage, ignored, anim_loader);
}

/* The medium throw's end: its animation out, turned round (the facing latch too) and back to neutral;
   else it animates. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte handed to the neutral helpers, cleared at the end (the original's
   D2). */
void old_guile::medium_throw_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->facing ^= 1u;
		player->facing_latch = player->facing;
		cycles(50);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The heavy throw by its substate (table 0x09BC70): its start, its slam, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's
   kept value on the way, the opponent after the slam (the original's A4). */
void old_guile::heavy_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_heavy_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		old_guile(p_player).heavy_throw_start(frame_word, loader_facing, third, anim_loader);
		return;
	case THROW_HIT:
		heavy_throw_slam(p_player, frame_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case THROW_END:
		heavy_throw_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_heavy_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The heavy throw's start: faces left, or right without input bit 1 (curr_input & 2), with its animation
   (group 0x40, by the action step) and the throw's sound (0x1490073). 'sound_id' the throw's sound id the sound
   request takes (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound
   request's pan on the way (the original's D2). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void old_guile::heavy_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->facing = FACING_LEFT;
	cycles((player->curr_input & 2u) != 0u ? 64 : 62);
	if ((player->curr_input & 2u) == 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step, anim_group = 0x40u, ignored = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1490073u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The heavy throw's slam: at a frame with its byte set, both players' hit freeze 0xC, the next substate, and
   the opponent's damage (hit_apply_damage: reaction 2, 0xB, 2, D4 -0x80, negated facing right), then object
   0x36 once; with the frame byte zero the animation advances. p_opponent (A4) is left at the opponent.
   'attacker_facing' the frame word the advance leaves, or the side the opponent is hit from (the original's D1).
   'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the
   original's D3). 'offset_x' the push's x offset (the original's D4). */
void old_guile::heavy_throw_slam(ram_ptr<struct player> thrower, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, ram_ref<struct player> p_opponent)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)thrower->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)thrower->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(thrower, attacker_facing, ignored);
		return;
	}
	thrower->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	thrower->substate += 2u;
	attacker_facing = thrower->facing;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF80u);
	cycles((thrower->facing == 0u) ? 122 : 120);
	if (thrower->facing != 0u)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(38);
	player_methods(thrower).hit_apply_damage(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, ignored, p_opponent.address);
	cycles(12);
	camera_shake_spawn_8_frames(ignored, p_opponent);
}

/* The heavy throw's end: its animation out, the facing latch set and back to neutral; else it animates. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing'
   the facing byte handed to the neutral helpers, cleared at the end (the original's D2). */
void old_guile::heavy_throw_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->facing_latch = p_player->facing;
		cycles(30);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, ignored);
}

/* A standing kick by its action step (table 0x09BD14): the light one (step 0) chains, the hop, the others
   (1 to 4 and 6) are plain. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). */
void old_guile::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_guile_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * KICK_HOP:
		hop(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 0:
		chain_normal_step(step_x2, stand_light_kick_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 6:
		normal_plain(step_x2, old_guile_normal_plain_2_table, old_guile_normal_plain_2_table_ADDRESS, stand_animation_42_set, anim::high_byte_advance_or_neutral_b, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copies of both) */
		return;
	default:
		invalid_jump(old_guile_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hop by its substate (table 0x09BD2E): its start, its landing, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third
   longword (the original's D3). */
void old_guile::hop(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case HOP_START:
		anim_loader = old_guile(p_player).hop_start(frame_word, loader_facing);
		return;
	case HOP_LAND:
		old_guile(p_player).hop_land(frame_word, loader_facing, third, anim_loader);
		return;
	case HOP_END:
		hop_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hop's start: vel 0x400 and 0x600 (across negated facing left), accel_y 0x80, airborne, with its
   animation (group 0x42, by the action step). 'group_out' the animation group started, in its low word (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). */
uint32_t old_guile::hop_start(uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step, anim_group = 0x42u, ignored = 0;
	player->vel_x = 0x400;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0x80;
	cycles((player->facing != FACING_LEFT) ? 122 : 120);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	cycles(26);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The hop in the air: friction; falling and at the floor, landed: on to its end, the attack flags cleared,
   the landing's sound, 7 frames in the high byte of speed_select_timer, and the landing's animation (group
   0xA reset). Else its animation advances. 'frame_word' the frame word the advance leaves, the floor's gap, the
   sound id and the landing group on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void old_guile::hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	bool above = false;
	uint32_t anim_index = 0;    /* (floor_clamp's D0: the landing animation's index) */
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, anim_index, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->attack_flag = 0u;
	player->cpu_attack_flag = 0u;
	cycles(82);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
	set_low_word(frame_word, 0xAu);
	cycles(34);
	anim_loader = set_animation_reset(anim_index, player, frame_word, loader_facing, ignored);
}

/* The hop's end: counts the high byte of the player's speed_select_timer down and, at its end, returns the
   player to neutral. As guile::hop_end. */
void old_guile::hop_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((timer - 1u) & 0xFFu) << 8u);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	uint32_t ignored = 0;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* A crouching normal by its action phase (table 0x09BE64): the punch's or the kick's. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). */
void old_guile::normal_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_guile_normal_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch by its action step (table 0x09BE76): the light one chains, the others are plain. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void old_guile::normal_crouch_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_guile_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
		chain_normal_step(step_x2, crouch_light_punch_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		normal_plain(step_x2, old_guile_stand_light_kick_chain_table, old_guile_stand_light_kick_chain_table_ADDRESS, stand_animation_44_set, advance_or_return_neutral_b_copy, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copies of both) */
		return;
	default:
		invalid_jump(old_guile_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching kick by its action step (table 0x09BF2A): the light one chains, the others are plain (with
   their sounds in their run). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the
   way (the original's D1). */
void old_guile::normal_crouch_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_guile_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
		chain_normal_step(step_x2, crouch_light_kick_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		normal_plain(step_x2, old_guile_normal_plain_table, old_guile_normal_plain_table_ADDRESS, stand_animation_46_set, crouch_kick_animate, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copy of the start) */
		return;
	default:
		invalid_jump(old_guile_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching medium and heavy kick's run: sound 1 at a frame byte of 1, sound 2 at one of 2 to 0x80;
   then its animation, or with it out back to neutral. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's loader leaves,
   the sound request's pan on the way (the original's D2). 'sound_third' the sound request's third longword (the
   original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void old_guile::crouch_kick_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	const uint8_t cue = (uint8_t)player->anim_frame - 1u;
	const bool first = cue == 0u;
	cycles((int8_t)cue < 0 ? 26 : 24);
	if ((int8_t)cue >= 0)
	{
		cycles(first ? 10 : 8);
		if (first)
		{
			cycles(26);
			sound_req_variant(1u, player, frame_word, loader_facing, sound_third, anim_loader);
		}
		else
		{
			cycles(26);
			sound_req_variant(2u, player, frame_word, loader_facing, sound_third, anim_loader);
			cycles(10);
		}
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
	}
	else
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, sound_third, hit_offset_x, ignored, anim_loader, player);
	}
	p_player = player;
}

/* The air throws (action mode ACTION_JUMP, the normal attack state input_edge_k leaves them in) by the
   action step (table 0x09C004): the punch's, the kick's. 'frame_word' the frame word the animation advance leaves,
   the dispatch entry on the way (the original's D1). */
void old_guile::air_throw(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_guile_air_throw_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * AIR_PUNCH_THROW:
		air_punch_throw(step_x2, frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case 2 * AIR_KICK_THROW:
		air_kick_throw(step_x2, frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch's air throw by its substate (table 0x09C014): its start, its hold, the fall after the throw,
   and the landing with the opponent still held. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound request's pan on the way (the original's D2). 'third' the sound request's third longword (the original's
   D3). 'throw_reach' the throw's reach word, the hit's damage on the way (the original's D4). */
void old_guile::air_punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case AIR_THROW_START:
		old_guile(p_player).air_punch_throw_start(frame_word, loader_facing, third, anim_loader);
		return;
	case AIR_THROW_HOLD:
		old_guile(p_player).air_punch_throw_hold(frame_word, loader_facing, throw_reach, anim_loader);
		return;
	case AIR_THROW_FALL:
		air_punch_throw_fall(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case AIR_THROW_LANDED:
		air_punch_throw_landed(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch's air throw's start: turned round with a direction other than down held and not forward, hit
   freeze 0xC, the facing latch, its animation (group 0x52, by the action step), the throw's sound
   (0x1480072); friction, and falling at the floor landed (on to its landing, animation group 0x54
   reset). 'sound_id' the throw's sound id, then the floor's gap and the landing group (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound request's pan on the way (the original's
   D2). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void old_guile::air_punch_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(((player->curr_input_facing & (BACK | FORWARD | UP)) == 0u) ? 46 : 44);
	if ((player->curr_input_facing & (BACK | FORWARD | UP)) != 0u)
	{
		cycles((player->curr_input_facing & FORWARD) != 0u ? 32 : 30);
		if ((player->curr_input_facing & FORWARD) == 0u)
		{
			player->facing ^= 1u;
			cycles(20);
		}
	}
	player->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t anim_index = player->action_step, anim_group = 0x52u;
	bool negative = false;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1480072u;
	cycles(30);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, sound_id, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			set_low_word(sound_id, 0x54u);
			cycles(34);
			anim_loader = set_animation_reset(landing_index, player, sound_id, loader_facing, ignored);
			return;
		}
	}
	cycles(16);
}

/* The punch's air throw's hold: its animation advances, and at its end the throw (on to the fall;
   hit_apply: reaction 8, his facing, 0xC); friction, and falling at the floor landed (on to its landing,
   animation group 0x54 reset). 'frame_word' the frame word the advance leaves, the side hit from, the floor's gap
   and the landing group on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves,
   the hit's class on the way (the original's D2). 'anim_loader' the animation loader entry, the hit effect object
   hit_apply leaves on the way (the original's A4). */
void old_guile::air_punch_throw_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		set_low_byte(frame_word, player->facing);
		set_low_byte(loader_facing, 0xCu);
		cycles(58);
		hit_apply(8u, frame_word, loader_facing, damage, ignored, anim_loader);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			set_low_word(frame_word, 0x54u);
			cycles(34);
			anim_loader = set_animation_reset(landing_index, player, frame_word, loader_facing, ignored);
			return;
		}
	}
	cycles(16);
}

/* The fall after the punch's air throw: falling at the floor, back to neutral (player_return_to_neutral);
   else friction. 'frame_word' the floor's gap, then what the neutral helpers leave (the original's D1).
   'loader_facing' the facing byte handed to the neutral helpers, cleared on landing (the original's D2). */
void old_guile::air_punch_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		bool above = false;
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			cycles(12);
			loader_facing = 0u;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	apply_friction(p_player);
}

/* The punch's air throw landed with the opponent held: its animation advances, and at its end the
   opponent let go (hit_apply: reaction 0, his facing, 0xC) and back to neutral. 'frame_word' the frame word the
   advance leaves, the side hit from on the way (the original's D1). 'loader_facing' the facing byte handed to the
   neutral helpers, the hit's class on the way (the original's D2). 'throw_reach' the throw's reach word, the hit's
   damage on the way (the original's D4). 'anim_loader' the animation loader entry, the hit effect object hit_apply
   leaves on the way (the original's A4). */
void old_guile::air_punch_throw_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	set_low_byte(frame_word, player->facing);
	set_low_byte(loader_facing, 0xCu);
	cycles(42);
	player_methods(player).hit_apply(0u, frame_word, loader_facing, throw_reach, ignored, anim_loader);
	cycles(12);
	p_player = player;
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The kick's air throw by its substate (table 0x09C0EE): its start, the fall, the slam, its end
   (anim::advance_then_neutral_on_sign_b). 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way, the opponent after the slam (the original's A4). */
void old_guile::air_kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case AIR_SLAM_START:
		old_guile(p_player).air_kick_throw_start(frame_word, loader_facing, anim_loader);
		return;
	case AIR_SLAM_FALL:
		old_guile(p_player).air_kick_throw_fall(frame_word, loader_facing, third, anim_loader);
		return;
	case AIR_SLAM_HIT:
		frame_word = air_kick_throw_slam(p_player, loader_facing, third, throw_reach, anim_loader);
		return;
	case AIR_SLAM_END:
		anim::advance_then_neutral_on_sign_b(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_guile_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick's air throw's start: turned round with a direction other than down held and not forward, hit
   freeze 0xC, the facing latch, no speed across and none upward, its animation (group 0x52, by the action
   step), friction. 'anim_group' the animation group started (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void old_guile::air_kick_throw_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(((player->curr_input_facing & (BACK | FORWARD | UP)) == 0u) ? 46 : 44);
	if ((player->curr_input_facing & (BACK | FORWARD | UP)) != 0u)
	{
		cycles((player->curr_input_facing & FORWARD) != 0u ? 32 : 30);
		if ((player->curr_input_facing & FORWARD) == 0u)
		{
			player->facing ^= 1u;
			cycles(20);
		}
	}
	player->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	anim_group = 0x52u;
	uint32_t anim_index = player->action_step, ignored = 0;
	cycles((int16_t)player->vel_y < 0 ? 78 : 76);
	if ((int16_t)player->vel_y >= 0)
	{
		player->vel_y = 0;
		cycles(16);
	}
	player->vel_x = 0;
	cycles(34);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	cycles(10);
	apply_friction(player);
}

/* The kick's air throw's fall: its animation advances, friction; at the floor, on to the slam with its
   animation (group 0x56 reset) and the slam's sound (0x1490073). 'frame_word' the frame word the advance leaves, the
   floor's gap and the slam's sound id on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void old_guile::air_kick_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(18);
	apply_friction(player);
	bool above = false;
	uint32_t landing_index = 0;    /* (floor_clamp's D0) */
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	uint32_t anim_group = 0x56u;
	cycles(42);
	anim_loader = set_animation_reset(landing_index, player, anim_group, loader_facing, ignored);
	frame_word = 0x1490073u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The kick's air throw's slam: on to its end, both players' hit freeze 0xC, and the opponent's damage
   (hit_apply_damage: reaction 0xA, 0x3C, 0xF, 2, D4 -0x10, negated facing right), then object 0x36 once.
   p_opponent (A4) is left at the opponent. Hands back the side the opponent is hit from (the original's D1).
   'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the
   original's D3). 'offset_x' the push's x offset (the original's D4). */
uint32_t old_guile::air_kick_throw_slam(ram_ptr<struct player> thrower, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, ram_ref<struct player> p_opponent)
{
	uint32_t ignored = 0;

	thrower->substate += 2u;
	thrower->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	uint32_t attacker_facing = thrower->facing;
	set_low_byte(hit_class, 0xFu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFF0u);
	cycles((thrower->facing == FACING_LEFT) ? 122 : 120);
	if (thrower->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(38);
	player_methods(thrower).hit_apply_damage(0xAu, 0x3Cu, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, ignored, p_opponent.address);
	cycles(12);
	camera_shake_spawn_8_frames(ignored, p_opponent);
	return attacker_facing;
}

/* His special moves' state (as guile::special_move_state): during the hit freeze counts it down; otherwise
   runs the move by its special id (table 0x09C1CE): the Sonic Boom or the Flash Kick. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void old_guile::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_guile.special_id);
	set_low_word(frame_word, old_guile_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case SONIC_BOOM:
		sonic_boom(move, frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLASH_KICK:
		flash_kick(move, frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sonic Boom by its substate (table 0x09C1DE): the throw, the recovery. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader entry, the projectile the throw leaves on the way (the original's A4). */
void old_guile::sonic_boom(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_sonic_boom_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SONIC_THROW:
		old_guile(p_player).sonic_boom_throw(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SONIC_RECOVER:
		sonic_boom_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_guile_sonic_boom_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sonic Boom's throw: its first frame (state variant 0) starts its animation (group 0x4C, by his
   strength) and its sound (0x71, 0x147 for player 2, panned by his facing), between a save and a restore of
   the sound's registers. Then at a frame with its byte set, spawns the projectile (PROJ_SONIC_BOOM_03, his
   own; its variant twice his strength) when one is free, moves on and picks the recovery time
   (recovery_pick); its animation advances. 'frame_word' the animation group, then the frame word the advance
   leaves (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan
   on the way (the original's D2). 'anim_record' the recovery table's address, then the animation record the advance
   goes on to (the original's A0). 'p_object' the projectile register the restore and obj4_alloc leave (the
   original's A4). */
void old_guile::sonic_boom_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> projectile = p_object;

	cycles((player->state_variant != 0u) ? 22 : 20);
	if (player->state_variant == 0u)
	{
		uint32_t new_loader = 0;    /* (the A4 set_animation leaves, for the sound) */
		bool negative = false;
		player->state_variant += 2u;
		uint32_t anim_index = my.sonic_boom_strength;
		set_low_word(frame_word, 0x4Cu);
		cycles(54);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, new_loader);
		uint16_t sound_id = 0x71u;
		cycles((player->index == PLAYER_1) ? 34 : 32);
		if (player->index != PLAYER_1)
		{
			sound_id = 0x147u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		cycles((player->facing == FACING_LEFT) ? 34 : 32);
		if (player->facing != FACING_LEFT)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		cycles(30);
		sound_req_post(sound_id, sound_pan, 0x14000B0u, new_loader);
		cycles(18);
		uint32_t ignored = 0;
		sound_request_restore(frame_word, loader_facing, third, ignored, projectile.address);
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		bool none_free = false;
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(18);
		ignored = obj4_alloc(ignored_2, projectile.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			projectile->active = 1u;
			projectile->obj_type = PROJ_SONIC_BOOM_03;
			projectile->pos_x = player->pos_x;
			projectile->pos_y = player->pos_y;
			projectile->facing = player->facing;
			projectile->variant = my.sonic_boom_strength * 2u;
			projectile->owner = address_of(player);
			player->owned_object_ptr = address_of(projectile);
			cycles(144);
		}
		player->substate += 2u;
		cycles(36);
		anim_record = recovery_pick();
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = projectile;
}

/* The Sonic Boom's recovery: counts the high byte of speed_select_timer down; past zero, back to neutral,
   else its animation advances. As guile::sonic_boom_recover. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte handed to the neutral
   helpers, cleared at the end (the original's D2). */
void old_guile::sonic_boom_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u) - 1u;
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((timer & 0xFFu) << 8u);
	cycles((int8_t)timer >= 0 ? 26 : 24);
	if ((int8_t)timer >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Flash Kick by its substate (table 0x09C294): its start, the rise, the fall, the landing, its end. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound request's pan on the way (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
void old_guile::flash_kick(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_guile_flash_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case FLASH_START:
		anim_loader = old_guile(p_player).flash_kick_start(frame_word, loader_facing, third, anim_record);
		return;
	case FLASH_RISE:
		anim::advance_step_at_frame_nonzero(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLASH_FALL:
		old_guile(p_player).flash_kick_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLASH_LANDED:
		anim::high_byte_substate_step(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLASH_END:
		flash_kick_end(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(old_guile_flash_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Flash Kick's start: its speed and accelerations by his strength (old_guile_flash_kick_start_*; vel_x
   negated facing left), airborne, its animation (group 0x4E, by the strength), sound 2 and the animation's
   first step. As guile::flash_kick_start. 'anim_group' the animation group, then the frame word the advance leaves
   (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation
   record the animation advance goes on to (the original's A0). */
uint32_t old_guile::flash_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	const uint16_t strength_x2 = (uint16_t)((int8_t)my.flash_kick_strength * 2u);
	player->vel_x = old_guile_flash_kick_start_vel_x[(int16_t)strength_x2 / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 96 : 94);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = old_guile_flash_kick_start_vel_y[(int16_t)strength_x2 / 2];
	player->accel_y = old_guile_flash_kick_start_accel_y[(int16_t)strength_x2 / 2];
	player->air_state = 1u;
	uint32_t anim_index = my.flash_kick_strength;
	set_low_word(anim_group, 0x4Eu);
	cycles(98);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(26);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, anim_group, anim_record);
	return anim_loader;
}

/* The Flash Kick's fall: friction; falling and at the floor, landed (on, out of the air, the landing's
   sound); still above, the animation advances while the frame byte is zero. As guile::flash_kick_land.
   'frame_word' the frame word the advance leaves, the floor's gap and the landing's sound id on the way (the
   original's D1). */
void old_guile::flash_kick_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 8);
	if (above)
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			cycles(16);
			return;
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Flash Kick's end: back to neutral. */
void old_guile::flash_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}
