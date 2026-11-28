/**
 *    Name:        characters/honda.cpp
 *    Description: E. Honda's own code, as the class honda on the player record: the motions of his special moves
 *                 and their commits, his normals, his special moves (Super Zutsuki, Hundred Hand Slap, Sumo
 *                 Smash, Oni Muso, Oicho Throw) and his moves as the CPU plays them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (char_dispatch_i_predicate's row 1, whose dc.l $00080b70 sits at 0x07B162, at the
   tail of Ryu's code): on an attack button's edge, a standing normal (action mode ACTION_STAND), the punch's or the
   kick's by the action phase, counted in attacks_started; the chain allowance cleared. p_zero set where there was
   no edge, else clear. 'picked_strength' the attack's picked strength, then the jump table's offset (the original's
   D1). */
void honda::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.chain_allowed = 0u;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, char_dispatch_i_arm_table[action_phase / 2u]);
	cycles(92);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		honda_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		honda_stand_kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(char_dispatch_i_arm_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start (char_dispatch_k_predicate's row 1, dc.l $00080b88 at 0x07B2B2): on an attack
   button's edge, counted in attacks_started, a jumping normal (action mode ACTION_JUMP), the punch's or the kick's
   by the action phase; a kick that took the throw (kick_throw_taken) makes the state a normal attack. p_zero set
   where there was no edge, else clear; p_negative set where the kick took the throw, else clear.
   'picked_strength' the attack's picked strength, then the jump table's offset (the original's D1).
   'loader_facing' the facing byte the animation loader leaves (the original's D2). 'anim_loader' the animation
   loader entry set_animation leaves (the original's A4). */
void honda::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.kick_throw_taken = 0u;
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, char_dispatch_k_arm_table[action_phase / 2u]);
	cycles(112);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		honda_jump_kick_pick(curr_input, player, picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(char_dispatch_k_arm_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles((my.kick_throw_taken == 0u) ? 22 : 20);
	if (my.kick_throw_taken == 0u)
	{
		cycles(28);
		p_negative = false;
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	cycles(44);
	p_negative = true;
}

/* Honda's motions, polled each frame (char_dispatch_h_reaction's row 1, dc.l $00080b94 at 0x07B0B8): the
   Oicho Throw, the Oni Muso, the Super Zutsuki, the Hundred Hand Slap and, by its step, the Sumo Smash.
   'motion_word' the motion word the last motion leaves, handed back (the original's D1). 'throw_reach' the throw
   reach, its low word handed back (the original's D4). */
void honda::motion_driver(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	uint32_t reach = throw_reach;

	player->reversal_commit_latch = 0u;
	cycles(34);
	oicho_throw_motion(saved_pointer, motion_word, sound_pan, third, reach, kept_pointer);
	cycles(18);
	motion_word = oni_muso_motion(motion_word);
	cycles(18);
	motion_word = headbutt_motion(motion_word);
	cycles(18);
	hundred_hand_slap_motion(motion_word, sound_pan);
	cycles(10);
	const uint16_t step = my.sumo_smash_motion_step;
	set_low_word(motion_word, honda_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUMO_MOTION_START:
		sumo_smash_motion_restart();
		break;
	case SUMO_MOTION_CHARGE:
		sumo_smash_motion_charge();
		break;
	case SUMO_MOTION_RELEASE:
		motion_word = sumo_smash_motion_release(motion_word);
		break;
	case SUMO_MOTION_UP_KICK:
		motion_word = sumo_smash_motion_up_kick(motion_word);
		break;
	case SUMO_MOTION_KICK:
		motion_word = sumo_smash_motion_kick(motion_word);
		break;
	default:
		invalid_jump(honda_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
	set_low_word(throw_reach, reach);
}

/* Honda's reversal (char_dispatch_e_reversal_entry's row 1, dc.l $00080bac at 0x078714, the peer of the other
   characters'): with a reversal pending and its button held (the Oni Muso's by action_hold, the others' by
   action_hold_plain; the Oicho Throw's only where the throw takes), commits the special move it names. p_zero
   clear where it committed, else set. 'committed' -1 or 1 once the reversal commits, else 0 (the original's D0).
   'scratch' the hold test's and the commit's scratch word (the original's D1). 'throw_reach' the throw reach, its
   low word handed back (the original's D4). 'strength_table' the difficulty range's scratch pointer (the
   original's A0). */
void honda::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	uint32_t reach = throw_reach;

	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	cycles((player->reversal_id != ONI_MUSO) ? 26 : 24);
	if (player->reversal_id != ONI_MUSO)
	{
		cycles(18);
		scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (!p_zero)
		{
			committed = 0u;
			cycles(20);
			p_zero = true;
			return;
		}
		cycles((player->reversal_id != OICHO_THROW) ? 26 : 24);
		if (player->reversal_id == OICHO_THROW)
		{
			committed = 3u;
			cycles(22);
			throw_attempt_grounded(committed, scratch, sound_pan, third, reach, strength_table, kept_pointer, p_zero);
			cycles(p_zero ? 10 : 8);
			if (p_zero)
			{
				committed = 0u;
				cycles(20);
				set_low_word(throw_reach, reach);
				return;
			}
		}
	}
	else
	{
		cycles(18);
		scratch = action_hold(player, p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (!p_zero)
		{
			committed = 0u;
			cycles(20);
			p_zero = true;
			return;
		}
		cycles(10);
	}
	my.special_id = player->reversal_id;
	const uint16_t special = my.special_id;
	set_low_word(scratch, honda_reversal_entry_e_table[special / 2u]);
	cycles(64);
	switch (special)
	{
	case OICHO_THROW:
		committed = oicho_throw_reversal(scratch, strength_table, p_zero);
		break;
	case ONI_MUSO:
		committed = oni_muso_commit(scratch, strength_table, p_zero);
		break;
	case SUMO_SMASH:
		committed = sumo_smash_reversal(p_zero);
		break;
	case HUNDRED_HAND_SLAP:
		committed = hundred_hand_slap_reversal(scratch, strength_table, p_zero);
		break;
	case HEADBUTT:
		committed = headbutt_reversal(scratch, strength_table, p_zero);
		break;
	default:
		invalid_jump(honda_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
	set_low_word(throw_reach, reach);
}

/* The strength a special move's buttons pick: STRENGTH_LIGHT with the light one, else STRENGTH_MEDIUM with the
   medium one, else STRENGTH_HEAVY. */
uint32_t honda::button_strength(uint16_t buttons, uint16_t light, uint16_t medium)
{
	cycles((buttons & light) != 0u ? 24 : 22);
	if ((buttons & light) != 0u)
		return STRENGTH_LIGHT;
	cycles((buttons & medium) != 0u ? 24 : 22);
	if ((buttons & medium) != 0u)
		return STRENGTH_MEDIUM;
	cycles(4);
	return STRENGTH_HEAVY;
}

/* A motion that came with its button too early (its window still too long) or not held: unless a reversal was
   already noted this frame, notes one where the player has a reversal pending. */
void honda::reversal_latch(void)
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

/* The Oicho Throw's motion (a half circle forward, down, back and a punch), the first of the motions
   motion_driver polls, by its step. 'motion_word' the motion word the step leaves, handed back (the original's D1). */
void honda::oicho_throw_motion(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	const uint16_t step = my.oicho_throw_motion_step;
	set_low_word(motion_word, honda_oicho_throw_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case OICHO_MOTION_FORWARD:
		oicho_throw_motion_direction(FORWARD);
		break;
	case OICHO_MOTION_DOWN_FORWARD:
		oicho_throw_motion_direction(DOWN_FORWARD);
		break;
	case OICHO_MOTION_DOWN:
		oicho_throw_motion_direction(DOWN);
		break;
	case OICHO_MOTION_BACK_PUNCH:
		oicho_throw_motion_back_punch(saved_pointer, motion_word, sound_pan, third, throw_reach, kept_pointer);
		break;
	case OICHO_MOTION_PUNCH:
		oicho_throw_motion_punch(saved_pointer, motion_word, sound_pan, third, throw_reach, kept_pointer);
		break;
	default:
		invalid_jump(honda_oicho_throw_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Oicho Throw's first three steps (FORWARD, DOWN_FORWARD, DOWN: the stick exactly at 'direction'): within
   the window, the direction steps on with a new random window (0x080D30); the window out, the motion starts again.
   The original has the code three times (0x080C12, 0x080C34, 0x080C52). */
void honda::oicho_throw_motion_direction(uint16_t direction)
{
	const uint8_t window = my.oicho_throw_motion_window;
	my.oicho_throw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.oicho_throw_motion_step = OICHO_MOTION_FORWARD;
		if (direction == FORWARD)
		{
			/* (the first step's copy charges it in two) */
			cycles(16);
			cycles(16);
		}
		else
			cycles(32);
		return;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return;
	}
	my.oicho_throw_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.oicho_throw_motion_window = honda_oicho_throw_motion_windows[random & 0x1Fu];
	cycles(46);
}

/* The Oicho Throw's fourth step: within the window, BACK gives a window of 0xC and, with a punch pressed or
   released, picks the strength (oicho_throw_strength_pick). 'motion_word' the motion's working word: the step's
   table entry, then the button mask (the original's D1). */
void honda::oicho_throw_motion_back_punch(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	const uint8_t window = my.oicho_throw_motion_window;
	my.oicho_throw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.oicho_throw_motion_step = OICHO_MOTION_FORWARD;
		cycles(32);
		return;
	}
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		cycles(16);
		return;
	}
	my.oicho_throw_motion_window = 0xCu;
	set_low_word(motion_word, PUNCHES);
	cycles(42);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return;
		}
	}
	motion_word = oicho_throw_strength_pick((uint8_t)buttons, saved_pointer, sound_pan, third, throw_reach, kept_pointer);
}

/* The Oicho Throw's last step: within the window, a punch pressed or released picks the strength. 'motion_word'
   the motion's working word: the step's table entry, then the button mask (the original's D1). */
void honda::oicho_throw_motion_punch(uint32_t saved_pointer, uint32_t &motion_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	const uint8_t window = my.oicho_throw_motion_window;
	my.oicho_throw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.oicho_throw_motion_step = OICHO_MOTION_FORWARD;
		cycles(32);
		return;
	}
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t buttons = 0;
	input_edge((uint16_t)motion_word, buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, buttons, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return;
		}
	}
	motion_word = oicho_throw_strength_pick((uint8_t)buttons, saved_pointer, sound_pan, third, throw_reach, kept_pointer);
}

/* The Oicho Throw's strength, by the punch; once the window has come down to the strength's (0x080D1A), notes it
   as the reversal (OICHO_THROW) and, with the button held and the throw taking, commits it; else a reversal is
   noted (reversal_latch). Hands back the strength picked, then the word the hold test and commit leave (the
   original's D1). */
uint32_t honda::oicho_throw_strength_pick(uint8_t buttons, uint32_t saved_pointer, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	uint32_t picked_strength = button_strength(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	my.oicho_throw_strength_pending = picked_strength;
	const uint8_t needed = (uint8_t)reversal_pick_98_data[picked_strength / 2u];
	cycles((my.oicho_throw_motion_window < needed) ? 48 : 46);
	if (my.oicho_throw_motion_window < needed)
	{
		cycles(16);
		return picked_strength;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = OICHO_THROW;
		player->reversal_strength = my.oicho_throw_strength_pending;
		cycles(36);
	}
	bool zero = false;
	cycles(18);
	picked_strength = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		uint32_t throw_move = 3u;
		cycles(22);
		throw_attempt_grounded(throw_move, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			my.special_id = OICHO_THROW;
			my.oicho_throw_strength = my.oicho_throw_strength_pending;
			cycles(46);
			uint32_t unused_table = 0;
			oicho_throw_commit(picked_strength, unused_table, zero);
			return picked_strength;
		}
	}
	reversal_latch();
	cycles(16);
	return picked_strength;
}

/* The Oicho Throw as the reversal: its strength from the reversal's, and its commit. Hands back -1 (the
   original's D0). 'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the
   difficulty range's scratch pointer (the original's A0). */
uint32_t honda::oicho_throw_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.oicho_throw_strength = player->reversal_strength;
	cycles(20);
	return oicho_throw_commit(scratch, strength_table, p_zero);
}

/* Commits the Oicho Throw: the special move state, its motion's step cleared, throw-immune, the attack counted,
   super meter 0xC and the difficulty's event. Hands back -1 (the original's D0); p_zero clear. 'scratch' the
   difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch pointer
   (the original's A0). */
uint32_t honda::oicho_throw_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.oicho_throw_motion_step = OICHO_MOTION_FORWARD;
	player->throw_immune = 1u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(150);
	super_meter_add(0xCu);
	cycles(18);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 0xFFFFFFFFu;
}

/* The Oni Muso's motion (charge back, let go, forward, back, forward and a punch), the second of the motions
   motion_driver polls, by its step, where reaction_gate lets it. 'motion_word' the motion's working word: the step's
   table entry, then the button mask (the original's D1). */
uint32_t honda::oni_muso_motion(uint32_t motion_word)
{
	cycles(18);
	const bool zero = reaction_gate();
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(16);
		return motion_word;
	}
	const uint16_t step = my.oni_muso_motion_step;
	set_low_word(motion_word, honda_oni_muso_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case ONI_MOTION_START:
		oni_muso_motion_restart();
		return motion_word;
	case ONI_MOTION_CHARGE:
		oni_muso_motion_charge();
		return motion_word;
	case ONI_MOTION_RELEASE:
		oni_muso_motion_release();
		return motion_word;
	case ONI_MOTION_FORWARD:
		oni_muso_motion_direction(FORWARD);
		return motion_word;
	case ONI_MOTION_BACK:
		oni_muso_motion_direction(BACK);
		return motion_word;
	case ONI_MOTION_FORWARD_PUNCH:
		return oni_muso_motion_forward_punch(motion_word);
	case ONI_MOTION_PUNCH:
		return oni_muso_motion_punch(motion_word);
	default:
		invalid_jump(honda_oni_muso_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the Oni Muso's motion again: its charge (ONI_MOTION_CHARGE), its time from 0x0981D8. */
void honda::oni_muso_motion_restart(void)
{
	my.oni_muso_motion_step = ONI_MOTION_CHARGE;
	my.oni_muso_motion_window = input_step_init_981d8_data;
	cycles(64);
}

/* The charge: while back is held, counts the charge down and steps on at its end; letting go starts again. */
void honda::oni_muso_motion_charge(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		oni_muso_motion_restart();
		return;
	}
	const uint8_t window = my.oni_muso_motion_window;
	my.oni_muso_motion_window = window - 1u;
	cycles((window != 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.oni_muso_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window. */
void honda::oni_muso_motion_release(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	oni_muso_motion_step_on();
}

/* Steps the Oni Muso's motion on with a random window (0x080EAE): the release's and the direction steps' end,
   which the original has at each of them. */
void honda::oni_muso_motion_step_on(void)
{
	my.oni_muso_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.oni_muso_motion_window = honda_oni_muso_motion_windows[random & 0x1Fu];
	cycles(46);
}

/* The next steps (FORWARD, then BACK): within the window, the direction steps on with a new random window; the
   window out, the motion starts again. The original has the code twice (0x080DE8, 0x080E02). */
void honda::oni_muso_motion_direction(uint16_t direction)
{
	const uint8_t window = my.oni_muso_motion_window;
	my.oni_muso_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		oni_muso_motion_restart();
		return;
	}
	const uint16_t held = player->curr_input_facing & direction;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		cycles(16);
		return;
	}
	oni_muso_motion_step_on();
}

/* The next step: within the window, forward gives a window of 0x10 and, with a punch pressed or released, readies
   the move (oni_muso_ready). 'motion_word' the motion's working word: the step's table entry, then the button mask
   (the original's D1). */
uint32_t honda::oni_muso_motion_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.oni_muso_motion_window;
	my.oni_muso_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		oni_muso_motion_restart();
		return motion_word;
	}
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 28);
	if (forward == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.oni_muso_motion_window = 0x10u;
	set_low_word(motion_word, PUNCHES);
	cycles(42);
	bool zero = false;
	uint32_t ignored = 0;
	input_edge((uint16_t)motion_word, ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, ignored, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return oni_muso_ready(motion_word);
}

/* The last step: within the window, a punch pressed or released readies the move. 'motion_word' the motion's working
   word: the step's table entry, then the button mask (the original's D1). */
uint32_t honda::oni_muso_motion_punch(uint32_t motion_word)
{
	const uint8_t window = my.oni_muso_motion_window;
	my.oni_muso_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		oni_muso_motion_restart();
		return motion_word;
	}
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t ignored = 0;
	input_edge((uint16_t)motion_word, ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, ignored, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return oni_muso_ready(motion_word);
}

/* The Oni Muso readied: with its window under 2 nothing; else notes it as the reversal (ONI_MUSO) and, with the
   button held (action_hold), commits it; else a reversal is noted (reversal_latch). 'motion_word' the motion word,
   then the word the hold test and commit leave, handed back (the original's D1). */
uint32_t honda::oni_muso_ready(uint32_t motion_word)
{
	cycles((my.oni_muso_motion_window < 2u) ? 30 : 28);
	if (my.oni_muso_motion_window < 2u)
	{
		cycles(16);
		return motion_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ONI_MUSO;
		cycles(16);
	}
	bool zero = false;
	cycles(18);
	motion_word = action_hold(player, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		my.special_id = ONI_MUSO;
		cycles(26);
		uint32_t unused_table = 0;
		oni_muso_commit(motion_word, unused_table, zero);
		return motion_word;
	}
	reversal_latch();
	cycles(16);
	return motion_word;
}

/* Commits the Oni Muso: the special move state, its motion's step cleared, the attack counted and the
   difficulty's event (no super meter). Hands back -1 (the original's D0); p_zero clear. 'scratch' the difficulty
   range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch pointer (the original's
   A0). */
uint32_t honda::oni_muso_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.oni_muso_motion_step = ONI_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = ONI_MUSO;
	attacks_started++;
	cycles(146);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 0xFFFFFFFFu;
}

/* Starts the Sumo Smash's motion again: its charge (SUMO_MOTION_CHARGE), its time from 0x0981D7. */
void honda::sumo_smash_motion_restart(void)
{
	my.sumo_smash_motion_step = SUMO_MOTION_CHARGE;
	my.sumo_smash_motion_window = input_step_init_981d7_data;
	cycles(64);
}

/* The Sumo Smash's charge: while down is held, counts it down and steps on at its end; letting go starts again. */
void honda::sumo_smash_motion_charge(void)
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

/* Once down is let go, steps on with a random window (0x080F5C). 'motion_word' the motion word, the random draw's
   scratch (the original's D1). */
uint32_t honda::sumo_smash_motion_release(uint32_t motion_word)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.sumo_smash_motion_step += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(motion_word, zero);
	my.sumo_smash_motion_window = charge_bit4_release_data[random & 0x1Fu];
	cycles(46);
	return motion_word;
}

/* Within the window, up steps on with a window of 0xC and, with a kick pressed or released, picks the move's
   strength (sumo_smash_strength_pick). 'motion_word' the motion's working word: the step's table entry, then the
   button mask (the original's D1). */
uint32_t honda::sumo_smash_motion_up_kick(uint32_t motion_word)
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

/* The last step: within the window, a kick pressed or released picks the move's strength. 'motion_word' the
   motion's working word: the step's table entry, then the button mask (the original's D1). */
uint32_t honda::sumo_smash_motion_kick(uint32_t motion_word)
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

/* The Sumo Smash's strength, by the kick; once the window has come down to the strength's (0x081024), notes it as
   the reversal (SUMO_SMASH) and, with the button held, commits it; else a reversal is noted (reversal_latch).
   Hands back the strength picked, then the word the hold test leaves (the original's D1). */
uint32_t honda::sumo_smash_strength_pick(uint16_t buttons)
{
	uint32_t picked_strength = button_strength(buttons, LIGHT_KICK, MEDIUM_KICK);
	my.sumo_smash_strength_pending = picked_strength;
	const uint8_t needed = (uint8_t)charge_strength_pick_90_data[picked_strength / 2u];
	cycles((my.sumo_smash_motion_window < needed) ? 48 : 46);
	if (my.sumo_smash_motion_window < needed)
	{
		cycles(16);
		return picked_strength;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SUMO_SMASH;
		player->reversal_strength = my.sumo_smash_strength_pending;
		cycles(36);
	}
	bool zero = false;
	cycles(18);
	picked_strength = action_hold_plain(zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		my.special_id = SUMO_SMASH;
		my.sumo_smash_strength = my.sumo_smash_strength_pending;
		cycles(46);
		sumo_smash_commit(zero);
		return picked_strength;
	}
	reversal_latch();
	cycles(16);
	return picked_strength;
}

/* The Sumo Smash as the reversal: its strength from the reversal's, and its commit. Hands back -1 (the
   original's D0). */
uint32_t honda::sumo_smash_reversal(bool &p_zero)
{
	my.sumo_smash_strength = player->reversal_strength;
	cycles(20);
	return sumo_smash_commit(p_zero);
}

/* Commits the Sumo Smash: the special move state, its motion's step cleared, the attack counted and super
   meter 9. Hands back -1 (the original's D0); p_zero clear. */
uint32_t honda::sumo_smash_commit(bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.sumo_smash_motion_step = SUMO_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = SUMO_SMASH;
	attacks_started++;
	cycles(150);
	super_meter_add(9u);
	cycles(20);
	p_zero = false;
	return 0xFFFFFFFFu;
}

/* The Hundred Hand Slap's motion (punches pressed fast), the fourth of the motions motion_driver polls, by
   its step. 'motion_word' the motion's working word: the step's table entry, then the button mask (the original's
   D1). 'pressed_bit' the last punch's bit if newly pressed (the original's D2). */
void honda::hundred_hand_slap_motion(uint32_t &motion_word, uint32_t &pressed_bit)
{
	const uint16_t step = my.hundred_hand_slap_motion_step;
	set_low_word(motion_word, honda_hundred_hand_slap_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SLAP_MOTION_START:
		hundred_hand_slap_mash_init();
		return;
	case SLAP_MOTION_MASH:
		pressed_bit = hundred_hand_slap_mash_step(motion_word);
		return;
	default:
		invalid_jump(honda_hundred_hand_slap_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the mash: steps on and arms the three punches' counts. It clears the light punch's presses three
   times, where the medium's and the heavy's would be, as the original does. */
void honda::hundred_hand_slap_mash_init(void)
{
	my.hundred_hand_slap_motion_step += 2u;
	my.hundred_hand_slap_lp_armed = 1u;
	my.hundred_hand_slap_lp_presses = 0u;
	my.hundred_hand_slap_mp_armed = 1u;
	my.hundred_hand_slap_lp_presses = 0u;
	my.hundred_hand_slap_hp_armed = 1u;
	my.hundred_hand_slap_lp_presses = 0u;
	cycles(128);
}

/* Counts each punch's presses (LIGHT_PUNCH, MEDIUM_PUNCH, HEAVY_PUNCH, with windows 0xF, 0xC, 9); a punch newly
   pressed whose count has come to 4 picks the move by its strength (the lightest such first), notes it as the
   reversal (HUNDRED_HAND_SLAP) and, with the button held, commits it; else a reversal is noted. Hands back the
   last punch's bit if newly pressed (the original's D2). 'motion_word' the new buttons, then the word the hold
   test and commit leave (the original's D1). */
uint32_t honda::hundred_hand_slap_mash_step(uint32_t &motion_word)
{
	uint32_t pressed_bit = 0;

	my.hundred_hand_slap_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(motion_word, 0xFu);
	cycles(82);
	button_mash_count(LIGHT_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0xC5u);
	set_low_byte(motion_word, 0xCu);
	cycles(42);
	button_mash_count(MEDIUM_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0xC7u);
	set_low_byte(motion_word, 9u);
	cycles(42);
	pressed_bit = button_mash_count(HEAVY_PUNCH, (uint8_t)motion_word, pressed_bit, address_of(player) + 0xC9u);
	set_low_word(motion_word, my.hundred_hand_slap_new_buttons);

	/* the strength (0, 1, 2) of the first new punch whose count has come to 4 (each test as the original
	   makes it: a punch not pressed costs 24 or 22, a count short of 4 24 or 26) */
	uint8_t strength = 0u;
	bool found = false;
	cycles((motion_word & LIGHT_PUNCH) == 0u ? 36 : 34);
	if ((motion_word & LIGHT_PUNCH) != 0u)
	{
		cycles((my.hundred_hand_slap_lp_presses >= 4u) ? 26 : 24);
		found = my.hundred_hand_slap_lp_presses >= 4u;
	}
	if (!found)
	{
		strength = 1u;
		cycles((motion_word & MEDIUM_PUNCH) == 0u ? 24 : 22);
		if ((motion_word & MEDIUM_PUNCH) != 0u)
		{
			cycles((my.hundred_hand_slap_mp_presses >= 4u) ? 26 : 24);
			found = my.hundred_hand_slap_mp_presses >= 4u;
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
		cycles((my.hundred_hand_slap_hp_presses >= 4u) ? 26 : 24);
		if (my.hundred_hand_slap_hp_presses < 4u)
		{
			cycles(20);
			return pressed_bit;
		}
	}
	strength = (uint8_t)(uint16_t)(strength * 2u);
	my.hundred_hand_slap_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 38 : 36);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = HUNDRED_HAND_SLAP;
		player->reversal_strength = strength;
		cycles(28);
	}
	bool zero = false;
	cycles(18);
	uint32_t hold_scratch = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		my.special_id = HUNDRED_HAND_SLAP;
		my.hundred_hand_slap_strength = my.hundred_hand_slap_strength_pending;
		cycles(46);
		uint32_t unused_table = 0;
		hundred_hand_slap_commit(hold_scratch, unused_table, zero);
		motion_word = hold_scratch;
		return pressed_bit;
	}
	reversal_latch();
	cycles(20);
	motion_word = hold_scratch;
	return pressed_bit;
}

/* A punch's count in the mash (a subroutine the original calls three times): its byte at 'counter' + 1
   counts its presses, its byte at 'counter' the frames left of its window ('window' anew at each press);
   the window out, the count starts again. Hands back D2: its low word the punch's bit if newly pressed.
   'pressed_bit' the word whose low word comes back as the punch's bit if newly pressed (the original's D2). */
uint32_t honda::button_mash_count(uint16_t button, uint8_t window, uint32_t pressed_bit, uint32_t counter)
{
	const uint16_t pressed = my.hundred_hand_slap_new_buttons & button;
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

/* The Hundred Hand Slap as the reversal: its strength from the reversal's, and its commit. Hands back 1 (the
   original's D0). 'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the
   difficulty range's scratch pointer (the original's A0). */
uint32_t honda::hundred_hand_slap_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.hundred_hand_slap_strength = player->reversal_strength;
	cycles(20);
	return hundred_hand_slap_commit(scratch, strength_table, p_zero);
}

/* Commits the Hundred Hand Slap: the special move state, the attack counted, the difficulty's event and super
   meter 6. Hands back 1 (the original's D0); p_zero clear. 'scratch' the difficulty range's scratch word (the
   original's D1). 'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t honda::hundred_hand_slap_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(98);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(22);
	super_meter_add(6u);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Super Zutsuki's motion (charge back, then forward and a punch), the third of the motions motion_driver
   polls, by its step. 'motion_word' the motion's working word: the step's table entry, then the button mask (the
   original's D1). */
uint32_t honda::headbutt_motion(uint32_t motion_word)
{
	const uint16_t step = my.headbutt_motion_step;
	set_low_word(motion_word, honda_headbutt_motion_table[step / 2u]);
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
		invalid_jump(honda_headbutt_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Starts the charge: steps on, its time from 0x0981D6. */
void honda::headbutt_motion_arm(void)
{
	my.headbutt_motion_step += 2u;
	my.headbutt_motion_timer = honda_headbutt_motion_data;
	cycles(64);
}

/* The charge: while back is held, counts its time down and steps on at its end; letting go starts its time
   again. */
void honda::headbutt_motion_charge(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		my.headbutt_motion_timer = honda_headbutt_motion_data;
		cycles(48);
		return;
	}
	const uint8_t timer = my.headbutt_motion_timer;
	my.headbutt_motion_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.headbutt_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window (0x0811FA). */
void honda::headbutt_motion_release(void)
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
	my.headbutt_motion_timer = honda_headbutt_motion_windows[random & 0x1Fu];
	cycles(30);
	cycles(16);
}

/* Within the window, forward (the stick exactly FORWARD) steps on with a window of 0xC and, with a punch pressed
   or released, picks the move's strength (headbutt_strength_pick); the window out, the motion starts again.
   'motion_word' the motion's working word: the step's table entry, then the button mask (the original's D1). */
uint32_t honda::headbutt_motion_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.headbutt_motion_timer;
	my.headbutt_motion_timer = window - 1u;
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
	my.headbutt_motion_timer = 0xCu;
	set_low_word(motion_word, PUNCHES);
	cycles(58);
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

/* The last step: within the window, a punch pressed or released picks the move's strength; the window out, the
   motion starts again. 'motion_word' the motion's working word: the step's table entry, then the button mask (the
   original's D1). */
uint32_t honda::headbutt_motion_punch(uint32_t motion_word)
{
	const uint8_t window = my.headbutt_motion_timer;
	my.headbutt_motion_timer = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.headbutt_motion_step = HEADBUTT_MOTION_START;
		cycles(32);
		return motion_word;
	}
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
			cycles(16);
			return motion_word;
		}
	}
	return headbutt_strength_pick((uint8_t)buttons);
}

/* The Super Zutsuki's strength, by the punch; once the window has come down to the strength's (0x0812B6), notes
   it as the reversal (HEADBUTT, whatever was noted this frame) and, with the button held, commits it; else, with
   a reversal pending, notes one. Hands back the strength picked, then the word the hold test and commit leave
   (the original's D1). */
uint32_t honda::headbutt_strength_pick(uint8_t buttons)
{
	uint32_t picked_strength = button_strength(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	my.headbutt_strength_pending = picked_strength;
	const uint8_t needed = reversal_pick_8a_data[picked_strength];
	cycles((my.headbutt_motion_timer < needed) ? 48 : 46);
	if (my.headbutt_motion_timer < needed)
	{
		cycles(16);
		return picked_strength;
	}
	player->reversal_id = HEADBUTT;
	player->reversal_strength = my.headbutt_strength_pending;
	cycles(54);
	bool zero = false;
	picked_strength = action_hold_plain(zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		my.special_id = HEADBUTT;
		my.headbutt_strength = my.headbutt_strength_pending;
		cycles(46);
		uint32_t unused_table = 0;
		headbutt_commit(picked_strength, unused_table, zero);
		return picked_strength;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return picked_strength;
}

/* The Super Zutsuki as the reversal: its strength from the reversal's, and its commit. Hands back 1 (the
   original's D0). 'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the
   difficulty range's scratch pointer (the original's A0). */
uint32_t honda::headbutt_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.headbutt_strength = player->reversal_strength;
	cycles(20);
	return headbutt_commit(scratch, strength_table, p_zero);
}

/* Commits the Super Zutsuki: the special move state, the difficulty's event, the special not yet begun, its
   motion's step cleared, the attack counted and super meter 9. Hands back 1 (the original's D0); p_zero clear.
   'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's
   scratch pointer (the original's A0). */
uint32_t honda::headbutt_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	cycles(34);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	my.hit_landed = 0u;
	my.special_begun = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.headbutt_motion_step = HEADBUTT_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = HEADBUTT;
	attacks_started++;
	cycles(150);
	super_meter_add(9u);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The standing light punch (honda_stand_punch_pick's entry 0, table 0x08132A): the close one (action
   step 5) within 0x20 of the opponent, else action step 0; its sound. 'sound_id' the sound request's first word,
   kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2).
   'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across
   the sound request (the original's A4). */
void honda::action_anim_sel_i_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	player->action_step = 0u;
	cycles((player->x_gap >= 0x20u) ? 58 : 56);
	if (player->x_gap < 0x20u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The jumping punch (table 0x0814BE): its action step by its strength, and its animation (group 0x48). It hands
   set_animation A4 zero, as the decompiled original did. 'anim_group' the jump table's offset, then the punch's
   sound word, then the animation group 0x48 (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves (the original's D2). 'anim_loader' the animation loader entry, zeroed for set_animation (the
   original's A4). */
void honda::jump_punch_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	my.chain_allowed = 0u;
	const uint16_t strength = player->action_anim_sel;
	set_low_word(anim_group, action_anim_sel_dispatch_k_a_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_0_or_3(anim_loader, player, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		action_step_1_or_4(anim_loader, player, anim_group, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		jump_heavy_punch(anim_loader, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump(action_anim_sel_dispatch_k_a_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x48u);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The jumping heavy punch: action step 5, or 2 straight up (no speed across), which takes the kick throw;
   its sound. 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). 'sound_id' the
   sound request's first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across
   it (the original's D2). 'third' the sound request's third longword (the original's D3). */
void honda::jump_heavy_punch(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = 5u;
	cycles((player->vel_x != 0u) ? 38 : 36);
	if (player->vel_x == 0u)
	{
		player->action_step = 2u;
		my.kick_throw_taken = 1u;
		cycles(32);
	}
	cycles(14);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The normal attack's state (char_dispatch_c_action's row 1, dc.l $00081584 at 0x078E18; table 0x08159C; as
   ryu::normal_state): while the hit freeze lasts, counts it down; otherwise runs the normal by the action mode:
   jumping (normal_jump), standing (normal_stand), crouching (honda_normal_crouch). 'char_x4' the word whose
   high byte the action mode's index keeps (the original's D0). 'frame_word' the animation frame word the advance
   leaves, the dispatch entry on the way (the original's D1). */
void honda::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, honda_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_JUMP:
		normal_jump(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		honda_normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jumping normal: falling onto the floor, lands (the landing's sounds, back to neutral); else animates
   and, while the animation runs, drifts 1.5 pixels a frame left (curr_input bit 2) or right (bit 1); friction
   either way. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the drift speed on the way (the
   original's D2). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'anim_loader'
   the animation loader entry set_animation leaves (the original's A4). */
void honda::normal_jump(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool zero = false;
		cycles(18);
		uint32_t ignored = 0, scratch = 0;
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->air_state = 0u;
			player->attack_flag = 0u;
			player->cpu_attack_flag = 0u;
			cycles(66);
			uint32_t ignored_2 = 0, ignored_3 = 0;
			sound_req_pair(player, frame_word, ignored_2, frames_left, anim_loader);
			cycles(12);
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_3, anim_loader, p_player);
			return;
		}
	}
	cycles(18);
	uint32_t ignored = 0;
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	loader_facing = 0x18000u;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 2u) != 0u ? 44 : 42);
	if ((curr_input & 2u) == 0u)
	{
		cycles((curr_input & 1u) == 0u ? 20 : 18);
		if ((curr_input & 1u) == 0u)
		{
			cycles(10);
			apply_friction(player);
			return;
		}
		loader_facing = 0xFFFE8000u;
		cycles(12);
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - loader_facing;
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(24);
	cycles(10);
	apply_friction(player);
}

/* A standing normal by its action phase (table 0x0815FE): the punch (normal_stand_punch) or the kick
   (normal_stand_kick). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way
   (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void honda::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, honda_normal_stand_table[(int16_t)action_phase / 2]);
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
		invalid_jump(honda_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (table 0x081610): the plain normals, the hand throw (STEP_HAND_THROW:
   hand_throw) and the head throw (STEP_HEAD_THROW: head_throw). 'frame_word' the animation frame word the advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave
   (the original's D4). */
void honda::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, honda_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 10:
	case 12:
	case 14:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_HAND_THROW:
		hand_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_HEAD_THROW:
		head_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (table 0x08162C): its animation's start (action_phase_animation_start), then its
   run (normal_plain_animate). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the
   way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void honda::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = action_phase_animation_start(substate, p_player, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's run: its animation out, back to neutral; else it animates, unless a chain is allowed at
   this frame and his attack button comes newly (as written, never: the test reads the same input twice) and
   the stand's checks let it: then the next normal, the near or far one by the gap to the opponent; the checks
   failing, the neutral handler of his pose (neutral_handlers, by the pose). 'frame_word' the animation frame word
   the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw
   helpers leave (the original's D4). */
void honda::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->honda.chain_allowed == 0u) ? 22 : 20);
	if (player->honda.chain_allowed == 0u)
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
	const uint16_t pressed = ~player->curr_input & player->curr_input & player->honda.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool allowed = player_methods(player).player_stand_checks();
	cycles(allowed ? 10 : 8);
	if (allowed)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		player->action_step = player->honda.far_action_step;
		const uint16_t x_gap = player->x_gap;
		cycles((player->honda.near_range <= x_gap) ? 98 : 96);
		if (x_gap < player->honda.near_range)
		{
			player->action_step = player->honda.near_action_step;
			cycles(30);
		}
		/* (the group by the action mode and phase, the gap's high byte kept in the index) */
		const uint16_t group_index = (uint16_t)((x_gap & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
		set_low_word(frame_word, honda_normal_plain_animate_or_neutral_anim_group[(int16_t)group_index / 2]);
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

/* The hand throw (punch STEP_HAND_THROW) by its substate (table 0x0816BE): its start, its hit, and its end
   (twice in the table). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). */
void honda::hand_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_hand_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HAND_THROW_START:
		anim_loader = honda(p_player).hand_throw_start(frame_word, loader_facing);
		return;
	case HAND_THROW_HIT:
		honda(p_player).hand_throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case HAND_THROW_RECOVER:
	case HAND_THROW_RECOVER_2:
		hand_throw_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_hand_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hand throw's start: turns round unless back is held, and its animation (group 0x40). 'group_out' the
   animation group started, in its low word (the original's D1). 'loader_facing' the low byte the animation's loader
   leaves (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t honda::hand_throw_start(uint32_t &group_out, uint32_t &loader_facing)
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

/* The hand throw's hit: animates; at a frame whose byte is negative, its sound (the frame's flag cleared);
   at a positive one, the throw's hit on the opponent (reaction 0, 0xB, away from him). 'frame_word' the animation
   frame word, the sound's first word, then the hit's facing (the original's D1). 'hit_class' the sound pan, then the
   hit's class (the original's D2). 'effect_object' the effect object the hit leaves, kept across the sound (the
   original's A4). */
void honda::hand_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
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

/* The hand throw's end: at its animation's end (frame 0x8000), turns round, steps 0x28 the way he then faces and
   goes back to neutral; else animates. The original has it twice (the table's entries 4 and 6, 0x08171C and
   0x08175E). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). */
void honda::hand_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((player->anim_frame != 0x8000u) ? 26 : 24);
	if (player->anim_frame != 0x8000u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->facing ^= 1u;
	uint16_t step = 0x28u;
	cycles((player->facing != FACING_LEFT) ? 50 : 48);
	if (player->facing == FACING_LEFT)
	{
		step = (uint16_t)(0u - step);
		cycles(4);
	}
	player->pos_x += step;
	cycles(26);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The head throw (punch STEP_HEAD_THROW, kick STEP_KICK_THROW) by its substate (table 0x081790): its start, then
   its mash. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'throw_reach' the throw
   reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void honda::head_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_head_throw_table[(int16_t)substate / 2]);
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
		invalid_jump(honda_head_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The head throw's start: its animation (group 0x40, 0x42 kicked), its time (0x82), the opponent's mash
   (0x23) and his own (0xC, by 6), then its first mash. 'frame_word' the frame word the mash leaves (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). Returns the animation loader entry
   the mash leaves (the original's A4). */
uint32_t honda::head_throw_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, ram_ref<struct player> p_player)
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
	head_throw_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
	return anim_loader;
}

/* The head throw's mash: its time out or the opponent's mash out, the opponent's reaction and back to
   neutral; his own mash hurries the animation; at its frames, the hits (the second, at frame 2, with its
   sounds), each by hit_apply_ko, back to neutral where one ends it. 'frame_word' the animation frame word the
   advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the hit's damage on the way (the original's D2). 'frames_left' the frames-left word, the hit's
   variant on the way (the original's D3). 'throw_reach' the throw reach, then the hit's x offset (the original's
   D4). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void honda::head_throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* A standing kick by its action step (table 0x08185A): the plain ones, and the head throw (STEP_KICK_THROW:
   head_throw). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void honda::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, honda_normal_stand_kick_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(honda_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Honda's special move state (player_arm_special's row 1 of char_dispatch_f_reversal_state): in his hit
   freeze, counts it down (noting it in hit_landed) until its last frame; then, the special begun (its first
   frame clearing hit_landed), runs it (special_move_by_id). 'frame_word' the animation frame word the advance
   leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves (the original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). 'anim_record' the animation record the advance leaves
   (the original's A0). */
void honda::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
			player->honda.hit_landed = player->hitfreeze_counter;
			cycles(36);
			return;
		}
	}
	cycles((player->honda.special_begun != 0u) ? 22 : 20);
	if (player->honda.special_begun == 0u)
	{
		player->honda.special_begun = 1u;
		player->honda.hit_landed = 0u;
		cycles(32);
	}
	special_move_by_id(char_x4, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The special move by special_id (table 0x0818BE). 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). 'anim_record' the animation record the advance leaves (the original's
   A0). */
void honda::special_move_by_id(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->honda.special_id);
	set_low_word(frame_word, honda_special_move_by_id_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case HUNDRED_HAND_SLAP:
		hundred_hand_slap(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case OICHO_THROW:
		oicho_throw(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ONI_MUSO:
		oni_muso(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SUMO_SMASH:
		sumo_smash(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HEADBUTT:
		headbutt(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_special_move_by_id_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hundred Hand Slap by its substate (table 0x0818D4): start, windup, slapping, end. 'frame_word' the animation
   frame word the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach
   the throw helpers leave (the original's D4). */
void honda::hundred_hand_slap(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &presses_table, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_hundred_hand_slap_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLAP_START:
		anim_loader = honda(p_player).hundred_hand_slap_start(frame_word, loader_facing, presses_table);
		return;
	case SLAP_WINDUP:
		honda(p_player).hundred_hand_slap_windup(substate, frame_word, presses_table);
		return;
	case SLAP_SLAPPING:
		honda(p_player).hundred_hand_slap_slapping(frame_word, loader_facing, third, presses_table, anim_loader);
		return;
	case SLAP_END:
		hundred_hand_slap_end(return_to_neutral, frame_word, loader_facing, third, throw_reach, presses_table, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_hundred_hand_slap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hundred Hand Slap's start: no fall, and its animation (group 0x4E) by its strength. 'group_out' the animation
   group started, in its low word (the original's D1). Returns the animation loader's address (the original's
   A4). */
uint32_t honda::hundred_hand_slap_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	player->vel_y = 0;
	player->accel_y = 0;
	uint32_t anim_index = my.hundred_hand_slap_strength >> 1;
	uint32_t anim_group = 0x4Eu;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(86);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The windup: animates until its frame's high byte comes; then, by its strength, its speed and slowing
   (forward the way he faces), the presses each stage needs (the bytes from 0x08196C), the press window and
   the loops of the slaps. 'frame_word' the frame word of the record the advance left (the original's D1).
   'presses_table' the advance's animation record, or the presses' table (the original's A0). 'substate_word' the
   word whose high byte the table index keeps (the original's D0). */
void honda::hundred_hand_slap_windup(uint16_t substate_word, uint32_t &frame_word, uint32_t &presses_table)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, presses_table);
		return;
	}
	player->substate += 2u;
	const uint16_t strength_x2 = (uint16_t)(((substate_word & ~0xFFu) | my.hundred_hand_slap_strength) * 2u);
	player->vel_x = honda_hundred_hand_slap_windup_vel_x[(int16_t)strength_x2 / 2];
	player->accel_x = honda_hundred_hand_slap_windup_accel_x[(int16_t)strength_x2 / 2];
	cycles((player->facing != FACING_LEFT) ? 98 : 96);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	my.hundred_hand_slap_presses = 0u;
	my.hundred_hand_slap_stage = 0u;
	my.hundred_hand_slap_stage_done = 0u;
	presses_table = 0x8196Cu + (int16_t)strength_x2;
	my.hundred_hand_slap_press_table = presses_table;
	my.hundred_hand_slap_presses_needed = DATA8(presses_table);
	const uint16_t strength_half = (uint16_t)((strength_x2 & ~0xFFu) | ((uint8_t)strength_x2 >> 2));
	my.hundred_hand_slap_press_window_length = honda_hundred_hand_slap_windup_hundred_hand_slap_press_window_length[(int16_t)strength_half];
	my.hundred_hand_slap_loops_left = honda_hundred_hand_slap_windup_hundred_hand_slap_loops_left[(int16_t)strength_half];
	my.hundred_hand_slap_loops = my.hundred_hand_slap_loops_left;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((my.hundred_hand_slap_press_window_length & 0xFFu) << 8u);
	cycles(202);
}

/* The slapping: slides; the round over (time out or a winner), it ends. A punch newly pressed within the press
   window counts towards the stage's presses (the window anew). At each loop of the slaps, its sound; its
   loops out, a stage done goes on to the next (the third ending it: its presses, its animation), else with
   the press window out it ends, else one more loop. 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the
   original's D2). 'anim_record' the animation record the advance leaves (the original's A0). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void honda::hundred_hand_slap_slapping(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	/* the slaps' end: the next substate and its animation by the strength (0x081A4A) */
	const auto end = [&] {
		player->substate += 2u;
		uint32_t anim_index = honda_hundred_hand_slap_sub_4_data[my.hundred_hand_slap_strength / 2u];
		set_low_word(frame_word, 0x4Eu);
		cycles(64);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	};

	cycles(18);
	slide_slow_down();
	cycles((round_timer_expired != 0u) ? 22 : 24);
	if (round_timer_expired != 0u)
	{
		end();
		return;
	}
	cycles((round_winner != 0u) ? 22 : 24);
	if (round_winner != 0u)
	{
		end();
		return;
	}
	cycles((my.hundred_hand_slap_stage_done != 0u) ? 22 : 20);
	if (my.hundred_hand_slap_stage_done == 0u)
	{
		cycles(((uint8_t)(player->speed_select_timer >> 8u) == 0u) ? 22 : 20);
		if ((uint8_t)(player->speed_select_timer >> 8u) != 0u)
		{
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)(player->speed_select_timer >> 8u) - 1u & 0xFFu) << 8u);
			const uint16_t pressed = ~player->prev_input & player->curr_input & PUNCHES;
			cycles((pressed == 0u) ? 62 : 60);
			if (pressed != 0u)
			{
				my.hundred_hand_slap_presses++;
				cycles((my.hundred_hand_slap_presses != my.hundred_hand_slap_presses_needed) ? 50 : 48);
				if (my.hundred_hand_slap_presses == my.hundred_hand_slap_presses_needed)
				{
					my.hundred_hand_slap_stage_done = 1u;
					cycles(16);
				}
				player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((my.hundred_hand_slap_press_window_length & 0xFFu) << 8u);
				cycles(20);
			}
		}
	}
	cycles(18);
	bool zero = false;
	anim_advance_check(frame_word, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		frame_word = 0x14B0075u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		const uint8_t loops_left = my.hundred_hand_slap_loops_left;
		my.hundred_hand_slap_loops_left = loops_left - 1u;
		cycles((loops_left != 1u) ? 26 : 28);
		if (loops_left == 1u)
		{
			cycles((my.hundred_hand_slap_stage_done != 0u) ? 22 : 20);
			if (my.hundred_hand_slap_stage_done != 0u)
			{
				my.hundred_hand_slap_stage++;
				cycles((my.hundred_hand_slap_stage == 3u) ? 42 : 40);
				if (my.hundred_hand_slap_stage == 3u)
				{
					end();
					return;
				}
				my.hundred_hand_slap_presses_needed = mem_read8(my.hundred_hand_slap_press_table + my.hundred_hand_slap_stage);
				my.hundred_hand_slap_presses = 0u;
				player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((my.hundred_hand_slap_press_window_length & 0xFFu) << 8u);
				my.hundred_hand_slap_stage_done = 0u;
				my.hundred_hand_slap_loops_left = my.hundred_hand_slap_loops;
				set_low_word(frame_word, 0x4Eu);
				uint32_t anim_index = (uint8_t)(((uint32_t)my.hundred_hand_slap_stage << 3) + my.hundred_hand_slap_strength) >> 1;
				cycles(184);
				set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				return;
			}
			cycles(((uint8_t)(player->speed_select_timer >> 8u) == 0u) ? 22 : 20);
			if ((uint8_t)(player->speed_select_timer >> 8u) == 0u)
			{
				end();
				return;
			}
			my.hundred_hand_slap_loops_left++;
			cycles(26);
		}
	}
	cycles(16);
}

/* Animates; 'p_zero' clear where the animation is at its last frame with its next record's frame negative (its
   loop's end), else set. 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the record the advance left, at the last frame the animation's next record (the original's A0). */
void honda::anim_advance_check(uint32_t &frame_word, uint32_t &anim_record, bool &p_zero)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((player->anim_frames_left != 1u) ? 26 : 24);
	if (player->anim_frames_left != 1u)
	{
		cycles(20);
		p_zero = true;
		return;
	}
	anim_record = player->anim_ptr;
	const uint16_t frame = ANIM_RECORD(anim_record)->frame;
	cycles((int16_t)frame >= 0 ? 38 : 36);
	cycles(20);
	p_zero = (int16_t)frame >= 0;
}

/* Slides: slows the speed across by the slowing towards zero (clearing cpu_slide_flag) and, still moving,
   moves (cpu_slide_flag set); at zero, stops. The original has it twice: for the Hundred Hand Slap and in
   the CPU's. */
void honda::slide_slow_down(void)
{
	my.cpu_slide_flag = 0u;
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 38 : 36);
	if (vel_x == 0u)
	{
		cycles(16);
		return;
	}
	const bool leftward = (int16_t)vel_x < 0;
	cycles((!leftward) ? 10 : 8);
	const uint16_t slowed = vel_x - player->accel_x;
	if (!leftward)
		cycles((int16_t)slowed < 0 ? 22 : 20);
	else
		cycles((int16_t)slowed >= 0 ? 22 : 20);
	if (((int16_t)slowed < 0) == leftward)
	{
		player->vel_x = slowed;
		my.cpu_slide_flag = 1u;
		cycles(38);
		apply_velocity(player);
		return;
	}
	player->vel_x = 0;
	cycles(16);
	cycles(16);
}

/* The Hundred Hand Slap's end: its animation out, the neutral given ('neutral': the player's
   return_to_neutral, the CPU's honda_cpu_neutral_pick); at a frame of its own, its sounds (the frame's flag
   cleared); and animates. The original has it twice (0x081AA8, the CPU's 0x0AA476). 'frame_word' the animation frame
   word the advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves (the original's D2). 'third' the sound request's third longword (the original's D3).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). 'anim_record' the animation record the
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the original's
   A4). */
void honda::hundred_hand_slap_end(neutral_fn neutral, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->anim_frame &= 0xFF00u;
	cycles(34);
	sound_req_pair(p_player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Oicho Throw by its substate (table 0x081AD0): start, the hit, the takeoff, the landing's slam, the leap
   off and the landing. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). */
void honda::oicho_throw(uint16_t special, uint32_t &frame_word, uint32_t &hit_damage, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_oicho_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case OICHO_START:
		honda(p_player).oicho_throw_start(frame_word, hit_damage, effect_variant, anim_record, anim_loader);
		return;
	case OICHO_HIT:
	{
		honda me(p_player);
		me.oicho_throw_hit(substate, me.my.oicho_throw_strength, honda_oicho_throw_hit_data, honda_oicho_throw_hit_damage_variance_row,
		                   honda_oicho_throw_hit_damage_variance_row_hurt, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
		return;
	}
	case OICHO_TAKEOFF:
		honda(p_player).oicho_throw_takeoff(frame_word, anim_record);
		return;
	case OICHO_SLAM:
	{
		honda me(p_player);
		me.oicho_throw_land(me.my.oicho_throw_strength, honda_oicho_throw_sub_6_data, honda_oicho_throw_land_damage_variance_row,
		                    honda_oicho_throw_land_damage_variance_row_hurt, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
		return;
	}
	case OICHO_LEAP:
		anim_loader = honda(p_player).oicho_throw_leap(frame_word, hit_damage, anim_record);
		return;
	case OICHO_LAND:
		oicho_throw_land_recover(player_return_to_neutral, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_oicho_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Oicho Throw's start: its animation (group 0x56, 0) and its sound. 'sound_id' the sound request's first word
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void honda::oicho_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = 0u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x14C0076u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The Oicho Throw's hit: at a frame of its own, steps on and hits the opponent (reaction 0x10) with the
   damage and its variance by 'strength' (from 'damage', 'variance_row' and 'variance_row_hurt'), the throw's
   spark (object 0x36) and a hit freeze of 0xC (written twice, as the original does); else animates. The
   original has it twice: the player's (0x081AF4, his oicho_throw_strength) and the CPU's (0x0AA4D8, its
   action_anim_sel, with its own tables). 'frame_word' the frame word the animation advance leaves, the hit's facing
   on the hit (the original's D1). 'hit_damage' the throw's damage in its low word (the original's D2).
   'effect_variant' the hit effect's variant (2) (the original's D3). 'hit_offset_x' the hit effect's x offset handed
   to the hit helpers (the original's D4). 'anim_record' the animation record the animation advance leaves (the
   original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on
   the way (the original's A4). 'substate_word' the word whose high byte the table index keeps (the original's D0). */
void honda::oicho_throw_hit(uint16_t substate_word, const uint8_t &strength, const uint16_t *damage, const uint8_t *variance_row, const uint8_t *variance_row_hurt, uint32_t &frame_word, uint32_t &hit_damage, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	const uint16_t row = (uint16_t)((substate_word & ~0xFFu) | strength);
	set_low_word(hit_damage, damage[(int16_t)row / 2]);
	player->damage_variance_row = variance_row[(int16_t)row];
	player->damage_variance_row_hurt = variance_row_hurt[(int16_t)row];
	frame_word = player->facing;
	set_low_byte(effect_variant, 2u);
	set_low_word(hit_offset_x, 0xFFA3u);
	cycles((player->facing == FACING_LEFT) ? 144 : 142);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(hit_offset_x, 0u - hit_offset_x);
		cycles(4);
	}
	cycles(38);
	hit_apply_damage_bit6(0x10u, 0xFFF8u, 0x1180050u, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
	cycles(20);
	camera_shake_spawn_8_frames(anim_record, anim_loader);
	player->hitfreeze_counter = 0xCu;
	player->hitfreeze_counter = 0xCu;
	cycles(60);
}

/* The Oicho Throw's takeoff: animates; at frame 2, into the air 0x5D ahead and 0x17 up, with its speed and
   fall. The original has it twice (0x081B60, the CPU's 0x0AA544). 'frame_word' the frame word of the record the
   advance left (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void honda::oicho_throw_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		uint16_t ahead = 0x5Du;
		player->pos_y += 0x17u;
		player->vel_x = 0x240;
		player->vel_y = 0x800;
		player->accel_x = 0;
		player->accel_y = 0x80;
		cycles((player->facing != FACING_LEFT) ? 146 : 144);
		if (player->facing == FACING_LEFT)
		{
			ahead = (uint16_t)(0u - ahead);
			player->vel_x = 0u - player->vel_x;
			cycles(20);
		}
		player->pos_x += ahead;
		cycles(16);
	}
	cycles(16);
}

/* The Oicho Throw's slam: with friction; falling onto the floor, steps on with a hit freeze of 0x12 and hits
   the opponent with the damage and its variance by 'strength' (from 'damage', 'variance_row' and
   'variance_row_hurt'), animates on at once and the spark (object 0x36); else animates until frame 3. The
   original has it twice: the player's (0x081BAA) and the CPU's (0x0AA58E, with its own strength and
   tables). 'frame_word' the ground gap floor_clamp leaves, then the frame word the animation advance leaves (the
   original's D1). 'hit_damage' the landing's damage in its low word (the original's D2). 'effect_variant' the hit
   effect's variant (2) (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the
   original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0). 'anim_loader'
   the animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void honda::oicho_throw_land(const uint8_t &strength, const uint16_t *damage, const uint8_t *variance_row, const uint8_t *variance_row_hurt, uint32_t &frame_word, uint32_t &hit_damage, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool zero = false;
		uint32_t ignored = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->hitfreeze_counter = 0x12u;
			const uint16_t row = strength;
			set_low_word(hit_damage, damage[row / 2u]);
			player->damage_variance_row = variance_row[row];
			player->damage_variance_row_hurt = variance_row_hurt[row];
			set_low_byte(effect_variant, 2u);
			set_low_word(hit_offset_x, 0u);
			cycles(156);
			frame_word = hit_apply_damage_only(0xFFF8u, 0x1180050u, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
			player->anim_frames_left = 1u;
			cycles(34);
			anim::advance(player, frame_word, anim_record);
			cycles(12);
			camera_shake_spawn_8_frames(anim_record, anim_loader);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame == 3u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 3u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The Oicho Throw's leap off the opponent: its speed and fall back (away the way he faces) and its animation
   (group 0x56, 1). The original has it twice (0x081C18, the CPU's 0x0AA5FC). 'group_out' the animation group
   started, in its low word (the original's D1). */
uint32_t honda::oicho_throw_leap(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->vel_x = 0x300;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = 1u;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The Oicho Throw's landing: with friction; falling onto the floor, the neutral given ('neutral': the
   player's player_return_to_neutral, the CPU's cpu_neutral_jump_plain); else animates. The original has it
   twice (0x081C4C, the CPU's 0x0AA630). 'frame_word' the animation frame word the advance leaves, the dispatch entry
   on the way (the original's D1). 'hit_damage' the throw's damage word, cleared for the neutral (the original's D2).
   'effect_variant' the hit effect's variant, handed on to the neutral (the original's D3). 'hit_offset_x' the hit
   effect's x offset, handed on to the neutral (the original's D4). 'anim_record' the animation record the advance
   leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void honda::oicho_throw_land_recover(neutral_fn neutral, uint32_t &frame_word, uint32_t &hit_damage, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	apply_friction(p_player);
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		bool zero = false;
		uint32_t ignored = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(12);
			hit_damage = 0u;
			neutral(frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Oni Muso by its substate (table 0x081C72): start, the grab, the lock's release, the leap, the slide,
   the landing, the second leap and slide, its landing and the end. 'frame_word' the animation frame word the advance
   leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void honda::oni_muso(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_oni_muso_table[(int16_t)substate / 2]);
	cycles(40);
	honda me(p_player);
	switch (substate)
	{
	case ONI_START:
		anim_loader = me.oni_muso_start(frame_word, loader_facing, third, anim_record);
		return;
	case ONI_GRAB:
		me.oni_muso_grab(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ONI_RELEASE_LOCK:
		me.oni_muso_release_lock();
		return;
	case ONI_LEAP:
		me.oni_muso_leap(me.my.hit_landed, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ONI_SLIDE:
		me.oni_muso_slide(me.my.hit_landed, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ONI_LAND:
		me.oni_muso_land(me.my.hit_landed, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ONI_LEAP_2:
		me.oni_muso_leap_b(me.my.hit_landed, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ONI_SLIDE_2:
		me.oni_muso_slide_b(me.my.hit_landed, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ONI_LAND_2:
		me.oni_muso_land_b(frame_word, anim_record);
		return;
	case ONI_RECOVER:
		oni_muso_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_oni_muso_table_ADDRESS + (int16_t)frame_word);
	}
}

/* At frame 2 of its animation, steps on into the super's effect (super_effect_start, A4 zero); else animates.
   The original has it twice (0x081CDE, the CPU's 0x0AA6C2). 'kept_pointer' the pointer the super's effect keeps,
   zeroed for it (the original's A4). 'frame_word' the animation frame word the advance leaves (the original's D1). */
void honda::oni_muso_grab(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(28);
	kept_pointer = 0u;
	super_effect_start(player, frame_word, sound_pan, third, kept_pointer);
}

/* Once the hold gate opens, steps on with the action unlocked and sprite trails on. The original has it twice
   (0x081CF0, the CPU's 0x0AA6D4). */
void honda::oni_muso_release_lock(void)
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

/* At frame 1 of its animation, steps on into the air, clears 'landed' (the player's hit_landed, the byte the
   CPU's code keeps as headbutt_strength_pending) and its sound on his side; animates. The original has it
   twice (0x081D06, the CPU's 0x0AA6EA). 'frame_word' the animation frame word the advance leaves, the dispatch entry
   on the way (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void honda::oni_muso_leap(uint8_t &landed, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 1u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 1u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		landed = 0u;
		const uint8_t side = player->facing ^ 1u;
		frame_word = 0x14E0078u;
		set_low_word(third, 0xA0u);
		cycles(106);
		sound_req_side(side, player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Oni Muso's end of a slide: on to the second landing (ONI_LAND_2) and its animation (group 0x54, 1).
   'group_out' the animation group started, in its low word (the original's D1). */
uint32_t honda::oni_muso_miss(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate = ONI_LAND_2;
	uint32_t anim_index = 1u;
	uint32_t anim_group = 0x54u;
	cycles(38);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The slide, with friction: a hit landed ('landed'), steps on; at the wall he faces, misses (oni_muso_miss).
   The original has it twice (0x081D36, the CPU's 0x0AA71A). 'group_out' the animation group started, in its low word
   (the original's D1). */
void honda::oni_muso_slide(const uint8_t &landed, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((landed != 0u) ? 22 : 20);
	if (landed != 0u)
	{
		player->substate += 2u;
		cycles(32);
		return;
	}
	const uint8_t cornered = (uint8_t)(player->facing + 1u);
	cycles((cornered == player->cornered_flag) ? 38 : 36);
	if (cornered == player->cornered_flag)
	{
		anim_loader = oni_muso_miss(group_out, loader_facing, anim_record);
		return;
	}
	cycles(16);
}

/* At frame 2 of its animation, steps on, on the floor, clearing 'landed', and the landing's sounds; else
   animates. The original has it twice (0x081D54, the CPU's 0x0AA738). 'frame_word' the animation frame word the
   advance leaves, the dispatch entry on the way (the original's D1). */
void honda::oni_muso_land(uint8_t &landed, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	landed = 0u;
	cycles(58);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* At frame 1 of its animation, steps on into the air and its sound on his side, then the second slide at
   once; else animates. The original has it twice (0x081D70, the CPU's 0x0AA754). 'frame_word' the animation frame
   word the advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third
   longword (the original's D3). */
void honda::oni_muso_leap_b(const uint8_t &landed, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 1u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 1u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	const uint8_t side = player->facing ^ 1u;
	frame_word = 0x14E0078u;
	set_low_word(third, 0xA0u);
	cycles(90);
	sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
	oni_muso_slide_b(landed, frame_word, loader_facing, anim_record, anim_loader);
}

/* The second slide, with friction: a hit landed ('landed') or the wall he faces, it ends
   (oni_muso_miss). The original has it twice (0x081D98, the CPU's 0x0AA77C). 'group_out' the animation group
   started, in its low word (the original's D1). */
void honda::oni_muso_slide_b(const uint8_t &landed, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((landed != 0u) ? 22 : 20);
	if (landed != 0u)
	{
		anim_loader = oni_muso_miss(group_out, loader_facing, anim_record);
		return;
	}
	const uint8_t cornered = (uint8_t)(player->facing + 1u);
	cycles((cornered != player->cornered_flag) ? 38 : 36);
	if (cornered != player->cornered_flag)
	{
		cycles(16);
		return;
	}
	anim_loader = oni_muso_miss(group_out, loader_facing, anim_record);
}

/* At frame 2 of its animation, steps on, on the floor; animates. The original has it twice (0x081DC0, the
   CPU's 0x0AA7A4). 'frame_word' the frame word of the record the advance left (the original's D1). 'anim_record' the
   animation record the advance went on to (the original's A0). */
void honda::oni_muso_land_b(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->air_state = 0u;
		cycles(32);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Oni Muso's end: its animation out, back to the neutral stand; else animates. 'frame_word' the animation frame
   word the advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves (the original's D2). 'anim_record' the animation record the advance leaves (the original's
   A0). */
void honda::oni_muso_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Sumo Smash by its substate (table 0x081DEC): start, takeoff, rise, its animation, landing and the
   end. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'loader_facing' the facing byte the animation loader leaves (the original's D2). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void honda::sumo_smash(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_sumo_smash_table[(int16_t)substate / 2]);
	cycles(40);
	honda me(p_player);
	switch (substate)
	{
	case SUMO_START:
		me.sumo_smash_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SUMO_TAKEOFF:
		me.sumo_smash_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUMO_RISE:
		me.sumo_smash_rise(frame_word, anim_record);
		return;
	case SUMO_ANIMATE:
		me.sumo_smash_animate(frame_word, anim_record);
		return;
	case SUMO_LAND:
		me.sumo_smash_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SUMO_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(honda_sumo_smash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sumo Smash's start: its animation (group 0x52) by its strength, and its speed, rise and their slowing
   (0x081E3A on), forward the way he faces. 'anim_group' the animation group handed to set_animation (the original's
   D1). */
void honda::sumo_smash_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = my.sumo_smash_strength >> 1;
	anim_group = 0x52u;
	cycles(62);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.sumo_smash_strength << 2);
	player->vel_x = honda_sumo_smash_start_data[strength_x4 / 2u];
	player->accel_x = honda_sumo_smash_start_accel_x[strength_x4 / 2u];
	player->vel_y = honda_sumo_smash_start_vel_y[strength_x4 / 2u];
	player->accel_y = honda_sumo_smash_start_accel_y[strength_x4 / 2u];
	cycles((player->facing != FACING_LEFT) ? 136 : 134);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The Sumo Smash's takeoff: at a frame of 0, steps on into the air with its sound (0x76, player 2's 0x14C,
   panned by his facing; the sound's registers saved and restored about it); animates. 'frame_word' the animation
   frame word the advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte,
   saved and restored about the sound (the original's D2). 'third' the sound request's third longword, restored after
   it (the original's D3). 'kept_pointer' the caller's pointer, saved and restored about the sound (the original's
   A4). */
void honda::sumo_smash_takeoff(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The Super Zutsuki by its substate (table 0x081F26): start, launch, flight, its rush, the rebound off a wall
   and the end. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void honda::headbutt(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_headbutt_table[(int16_t)substate / 2]);
	cycles(40);
	honda me(p_player);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = me.headbutt_start(frame_word, loader_facing, third, anim_record);
		return;
	case HEADBUTT_LAUNCH:
		me.headbutt_launch(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_FLIGHT:
		me.headbutt_flight(substate);
		return;
	case HEADBUTT_RUSH:
		frame_word = me.headbutt_rush(frame_word);
		return;
	case HEADBUTT_REBOUND:
		me.headbutt_rebound(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_RECOVER:
		headbutt_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Super Zutsuki's start: a reach of 0x48, its animation (group 0x50) and speed by its strength,
   forward the way he faces; then its launch at once. 'anim_group' the animation group, then the launch's frame word
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
uint32_t honda::headbutt_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->reach_override_on = 1u;
	player->reach_override = 0x48u;
	uint32_t anim_index = my.headbutt_strength >> 1;
	set_low_word(anim_group, 0x50u);
	cycles(94);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	player->vel_x = honda_headbutt_start_data[my.headbutt_strength / 2u];
	cycles((player->facing != FACING_LEFT) ? 60 : 58);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	headbutt_launch(anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The launch: a hit landed, the slide back (cpu_normal_slide_start); at frame 1 of its animation, steps
   on into the air (its motion's step cleared, 0xA frames of flight, no fall) with its sound on his side;
   animates. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves (the original's
   A4). */
void honda::headbutt_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((my.hit_landed != 0u) ? 22 : 24);
	if (my.hit_landed != 0u)
	{
		cpu_normal_slide_start(player);    /* (the original has its own copy) */
		return;
	}
	cycles(((uint8_t)player->anim_frame != 1u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 1u)
	{
		player->substate += 2u;
		my.headbutt_motion_step = 0u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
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

/* The flight: a hit landed, steps on; its time out, steps on with the rush's time (0x28, then by its strength); moves.
   'substate_word' the word whose high byte the table index keeps (the original's D0). */
void honda::headbutt_flight(uint16_t substate_word)
{
	cycles((my.hit_landed == 0u) ? 22 : 20);
	if (my.hit_landed != 0u)
	{
		player->substate += 2u;
		cycles(32);
		return;
	}
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		player->substate += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x2800u;
		const uint16_t strength = (uint16_t)((substate_word & ~0xFFu) | my.headbutt_strength);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((honda_headbutt_flight_data[(int16_t)((strength & ~0xFFu) | ((uint8_t)strength >> 1))] & 0xFFu) << 8u);
		my.hit_landed = 0u;
		cycles(90);
	}
	cycles(10);
	apply_velocity(player);
}

/* The rush: a hit landed or a push between the players, the slide back; at the wall he faces or its time out,
   on to the end (two substates on); moves. Hands back 'wall_flags', the word whose low byte gets the wall's flags
   (the original's D1). */
uint32_t honda::headbutt_rush(uint32_t wall_flags)
{
	cycles((my.hit_landed != 0u) ? 22 : 20);
	if (my.hit_landed != 0u)
	{
		cpu_normal_slide_start(player);    /* (the original has its own copy) */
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
		cpu_normal_slide_start(player);    /* (the original has its own copy) */
		return wall_flags;
	}
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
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

/* The rebound: with friction, animates until frame 2; then steps on with the landing's sounds. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::headbutt_rebound(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The Super Zutsuki's end, on the floor: its animation out, stops and goes back to neutral (back_to_neutral);
   else animates. The original clears air_state twice on the way out. 'frame_word' the animation frame word the
   advance leaves (the original's D1). */
void honda::headbutt_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	p_player->air_state = 0u;
	const uint16_t ended = p_player->anim_frame & 0x8000u;
	cycles((ended != 0u) ? 46 : 44);
	if (ended == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->vel_x = 0;
	p_player->air_state = 0u;
	cycles(32);
	loader_facing = back_to_neutral(frame_word, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* Back to the neutral stand, hit_landed cleared; hands back the facing byte the animation loader leaves (the
   original's D2). */
uint32_t honda::back_to_neutral(uint32_t &frame_word, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	p_player->honda.hit_landed = 0u;
	cycles(28);
	human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
	return loader_facing;
}

/* Honda as the CPU plays him (cpu_ai's dispatch): with a special move picked (cpu_move_mode), counts his hit
   freeze down (noting it in the byte the CPU's code keeps as headbutt_strength_pending) until its last frame,
   then the special by its number (table 0x0AA1FA: 0 the Hundred Hand Slap, 2 the Super Zutsuki, 4 the Sumo
   Smash, 6 the Oni Muso, 8 the Oicho Throw); else, his hit freeze out, the normal by the action mode (table
   0x0A9DD8). 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'overlap_flag' the players' overlap flag the CPU's neutral leaves (the
   original's D4). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void honda::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode != 0u)
	{
		cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
		if (p_player->hitfreeze_counter != 0u)
		{
			const uint8_t hitfreeze = p_player->hitfreeze_counter;
			p_player->hitfreeze_counter = hitfreeze - 1u;
			cycles((hitfreeze == 1u) ? 26 : 24);
			if (hitfreeze != 1u)
			{
				p_player->honda.headbutt_strength_pending = p_player->hitfreeze_counter;
				cycles(36);
				return;
			}
		}
		const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
		set_low_word(frame_word, honda_cpu_dispatch_table_2[(int16_t)special / 2]);
		cycles(40);
		switch (special)
		{
		case CPU_SUMO_SMASH:
			honda_cpu_sumo_smash(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_HUNDRED_HAND_SLAP:
			cpu_hundred_hand_slap(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_OICHO_THROW:
			cpu_oicho_throw(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_ONI_MUSO:
			cpu_oni_muso(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_HEADBUTT:
			cpu_headbutt(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(honda_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
		}
	}
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, honda_cpu_dispatch_table[(int16_t)mode / 2]);
	cycles(40);
	switch (mode)
	{
	case ACTION_STAND:
		cpu_stand_normal(mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		cpu_crouch(mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal by the action phase (table 0x0A9DE8): the punch's or the kick's. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_stand_normal(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, honda_cpu_stand_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(phase, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(phase, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (table 0x0A9DF8): the light, medium or heavy one. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, honda_cpu_headbutt_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_punch_light(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_heavy(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch by its substate (table 0x0A9E0A): its start, then its animation. 'frame_word'
   the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = honda(p_player).cpu_punch_light_start(frame_word, loader_facing, frames_left, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The light punch's start: the close one (action step 5) within 0x20 of the opponent, else action step 0; its
   animation (group 0x40) and sound. 'anim_group' the animation group, then the sound's first word (the original's
   D1). 'third' the sound request's third longword (the original's D3). Returns the animation loader entry
   set_animation leaves (the original's A4). */
uint32_t honda::cpu_punch_light_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->action_step = 0u;
	cycles((player->x_gap >= 0x20u) ? 58 : 56);
	if (player->x_gap < 0x20u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x40u);
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(0u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's standing medium punch by its substate (table 0x0A9E44): its start, its animation, and the hand
   throw it may become. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). */
void honda::cpu_punch_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		honda(p_player).cpu_punch_medium_start(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case CPU_THROW:
		cpu_hand_throw(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The medium punch's start: trying a throw (throw_try) where the throw takes (throw_attempt_grounded, 0), the hand
   throw (CPU_THROW, STEP_HAND_THROW, turned from where he faced); else the punch: the close one (action step 6)
   within 0x20 of the opponent, else action step 1, its animation (group 0x40) and sound. 'anim_group' the animation
   group, the throw attempt's scratch on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves (the original's D2). 'throw_reach' the throw reach, its low word handed back (the original's D4).
   'anim_record' the animation record the advance leaves (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves (the original's A4). */
void honda::cpu_punch_medium_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t reach = throw_reach;
	bool negative = false;

	player->substate += 2u;
	cycles((player->throw_try == 0u) ? 38 : 36);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW;
			player->facing = player->facing_saved ^ 1u;
			uint32_t anim_index = STEP_HAND_THROW;
			player->action_step = STEP_HAND_THROW;
			set_low_word(anim_group, 0x40u);
			cycles(82);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			set_low_word(throw_reach, reach);
			return;
		}
	}
	player->action_step = 1u;
	cycles((player->x_gap >= 0x20u) ? 42 : 40);
	if (player->x_gap < 0x20u)
	{
		player->action_step = 6u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x40u);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(throw_reach, reach);
}

/* The computer's hand throw by its variant (table 0x0A9EAE): its hit, its check, its end. 'frame_word' the animation
   frame word the advance leaves, the dispatch entry on the way (the original's D1). 'push_scratch' the push scratch
   word the CPU's neutral leaves (the original's D3). 'overlap_flag' the players' overlap flag the CPU's neutral
   leaves (the original's D4). 'anim_record' the animation record the advance leaves (the original's A0). */
void honda::cpu_hand_throw(uint16_t substate, uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, honda_cpu_hand_throw_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case CPU_HAND_THROW_HIT:
		honda(p_player).cpu_hand_throw_hit(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_HAND_THROW_CHECK:
		cpu_hand_throw_check(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_HAND_THROW_RECOVER:
		cpu_hand_throw_recover(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_hand_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hand throw's hit, as the player's (hand_throw_hit) with its variant and 0xD: animates; at a frame whose
   byte is negative, its sound (the frame's flag cleared); at a positive one, the throw's hit on the
   opponent. 'frame_word' the animation frame word, the sound's first word, then the hit's facing (the original's
   D1). 'hit_class' the sound pan, then the hit's class (the original's D2). 'anim_record' the animation record the
   advance leaves, the stun table on the way (the original's A0). 'effect_object' the effect object the hit leaves,
   kept across the sound (the original's A4). */
void honda::cpu_hand_throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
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
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	hit_class = 0xDu;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	cycles(62);
	hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's end of a move that turns him round: turns round, steps 0x28 the way he now faces, and back to the
   neutral stand, his attack and projectile requests cleared. */
uint32_t honda::cpu_turn_round_to_neutral(uint32_t &push_flags, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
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
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	uint32_t push_amount = 0;
	cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	return push_amount;
}

/* The hand throw's check: at its animation's end (frame 0x8000), turns round to neutral
   (cpu_turn_round_to_neutral); else, a hit taking (opponent_hit_cornered), steps on with two frames off the
   animation's; animates. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way
   (the original's D1). 'anim_record' the animation record the advance leaves (the original's A0). */
void honda::cpu_hand_throw_check(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->anim_frame != 0x8000u) ? 26 : 24);
	if (player->anim_frame == 0x8000u)
	{
		push_amount = cpu_turn_round_to_neutral(frame_word, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	bool zero = false;
	cycles(18);
	opponent_hit_cornered(player, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->state_variant += 2u;
		uint16_t frames_left = (uint16_t)(player->anim_frames_left - 2u);
		cycles((int16_t)frames_left >= 1 ? 50 : 48);
		if ((int16_t)frames_left < 1)
		{
			frames_left = 0u;
			cycles(4);
		}
		player->anim_frames_left = frames_left;
		cycles(12);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The hand throw's end: at its animation's end (frame 0x8000), turns round to neutral; else animates. 'frame_word'
   the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the
   animation record the advance leaves (the original's A0). */
void honda::cpu_hand_throw_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->anim_frame != 0x8000u) ? 26 : 24);
	if (p_player->anim_frame != 0x8000u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	push_amount = cpu_turn_round_to_neutral(frame_word, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's standing heavy punch by its substate (table 0x0A9F58): its start, its animation, and the head
   throw it may become. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). */
void honda::cpu_punch_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		honda(p_player).cpu_punch_heavy_start(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case CPU_THROW:
		cpu_head_throw(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The heavy punch's start: trying a throw where the throw takes (throw_attempt_grounded, 1), the head throw
   (CPU_THROW, STEP_HEAD_THROW); else the punch: the close one (action step 2) within 0x30 of the opponent, else
   action step 7, its animation (group 0x40) and sound. 'anim_group' the animation group, the throw attempt's scratch
   on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2).
   'throw_reach' the throw reach, its low word handed back (the original's D4). 'anim_record' the animation record
   the advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void honda::cpu_punch_heavy_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t reach = throw_reach;

	player->substate += 2u;
	cycles((player->throw_try == 0u) ? 38 : 36);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_move = 1u;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW;
			player->action_step = STEP_HEAD_THROW;
			cycles(48);
			set_low_word(throw_reach, reach);
			return;
		}
	}
	player->action_step = 7u;
	cycles((player->x_gap >= 0x30u) ? 42 : 40);
	if (player->x_gap < 0x30u)
	{
		player->action_step = 2u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x40u);
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(throw_reach, reach);
}

/* The computer's head throw (the heavy punch's and the heavy kick's) by its variant (table 0x0A9FB0): its start,
   then its mash. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry
   set_animation leaves (the original's A4). */
void honda::cpu_head_throw(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, honda_cpu_head_throw_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case CPU_HEAD_THROW_START:
		anim_loader = cpu_head_throw_start(frame_word, loader_facing, frames_left, throw_reach, anim_record, p_player);
		return;
	case CPU_HEAD_THROW_MASH:
		cpu_head_throw_mash(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_head_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The head throw's start, as the player's (head_throw_start) by its variant: its animation (group 0x40,
   0x42 kicked), its time (0x82), the opponent's mash (0x23) and his own (0xC, by 6), then its first mash.
   'frame_word' the animation group, then the frame word the mash leaves (the original's D1). 'frames_left' the
   frames-left word the neutral handlers take (the original's D3). 'throw_reach' the throw reach the throw helpers
   leave (the original's D4). Returns the animation loader entry the mash leaves (the original's A4). */
uint32_t honda::cpu_head_throw_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->state_variant += 2u;
	set_low_word(frame_word, 0x40u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 46 : 44);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(frame_word, 0x42u);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, ignored, negative);
	/* (its time in the high byte of speed_select_timer) */
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x8200u;
	cycles(42);
	player_methods(player).mash_arm_opponent(0x23u);
	/* (6 either way, as written) */
	set_low_word(frame_word, 6u);
	cycles(((uint8_t)player->anim_frame == 2u) ? 42 : 40);
	if ((uint8_t)player->anim_frame != 2u)
	{
		set_low_word(frame_word, 6u);
		cycles(8);
	}
	cycles(18);
	uint32_t anim_loader = 0;
	anim_loader = player_methods(player).mash_timer(0xCu, frame_word);
	cpu_head_throw_mash(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
	return anim_loader;
}

/* The head throw's mash, as the player's (head_throw_mash) with the computer's neutral (his attack and
   projectile requests cleared, cpu_neutral_stand). 'frame_word' the animation frame word the advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   hit's damage on the way (the original's D2). 'frames_left' the frames-left word, the hit's variant on the way (the
   original's D3). 'throw_reach' the throw reach, then the hit's x offset (the original's D4). 'anim_record' the
   animation record the advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation
   leaves (the original's A4). */
void honda::cpu_head_throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;

	const auto to_neutral = [&] {
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
	};

	/* (its time, in the high byte of speed_select_timer) */
	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time == 1u) ? 26 : 24);
	bool ended = time == 1u;
	if (!ended)
	{
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, frames_left, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		ended = !zero;
	}
	if (ended)
	{
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		to_neutral();
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, frames_left, anim_record, anim_loader, zero);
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
		anim::advance(player, frame_word, anim_record);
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
	frame_word = player_methods(player).hit_apply_ko((uint16_t)offset_y, sounds, loader_facing, throw_reach, anim_record, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(10);
	to_neutral();
}

/* The computer's standing kick by its strength (table 0x0AA07A): the light, medium or heavy one. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, honda_cpu_stand_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_kick_light(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light kick by its substate (table 0x0AA08C): its start, then its animation. 'frame_word'
   the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		honda(p_player).cpu_kick_light_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The light kick's start: the close one (action step 0) within 0x39 of the opponent, else action step 3; its sound
   and animation (group 0x42). 'anim_group' the sound's first word, then the animation group (the original's D1).
   'third' the sound request's third longword (the original's D3). */
void honda::cpu_kick_light_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_step = 3u;
	cycles((player->x_gap >= 0x39u) ? 58 : 56);
	if (player->x_gap < 0x39u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	cycles(22);
	sound_req_variant(0u, player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x42u);
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's standing medium kick by its substate (table 0x0AA0C6): its start, then its animation. 'frame_word'
   the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		honda(p_player).cpu_kick_medium_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The medium kick's start: action step 4; within 0x46 of the opponent the close one (1), or 6 when trying a throw
   (throw_try); its sound and animation (group 0x42). 'anim_group' the sound's first word, then the animation group
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
void honda::cpu_kick_medium_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_step = 4u;
	cycles((player->x_gap >= 0x46u) ? 58 : 56);
	if (player->x_gap < 0x46u)
	{
		player->action_step = 1u;
		cycles((player->throw_try == 0u) ? 38 : 36);
		if (player->throw_try != 0u)
		{
			player->action_step = 6u;
			cycles(16);
		}
	}
	cycles(22);
	sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x42u);
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's standing heavy kick by its substate (table 0x0AA10C): its start, its animation, and the throw it
   may become (the head throw's code). 'frame_word' the animation frame word the advance leaves, the dispatch entry
   on the way (the original's D1). 'frames_left' the frames-left word the neutral handlers take (the original's D3). */
void honda::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_THROW:
		cpu_head_throw(substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_START:
		honda(p_player).cpu_kick_heavy_start(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The heavy kick's start: set up as an attack (ai_attack_setup), action step 5; else trying a throw where the throw
   takes (throw_attempt_grounded, 2), the throw (CPU_THROW, STEP_KICK_THROW); else the close one (action step 2)
   within 0x46 of the opponent, else 5. Its sound and animation (group 0x42). 'anim_group' the sound's first word,
   then the animation group (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the
   original's D2). 'anim_record' the animation record the advance leaves (the original's A0). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void honda::cpu_kick_heavy_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	/* the kick's sound and its animation by the action step */
	const auto kick = [&] {
		cycles(22);
		sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x42u);
		bool negative = false;
		cycles(30);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	};

	player->substate += 2u;
	cycles((player->ai_attack_setup == 0u) ? 38 : 36);
	if (player->ai_attack_setup != 0u)
	{
		player->action_step = 5u;
		cycles(26);
		kick();
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool no_throw = false;
		uint32_t throw_move = 2u;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW;
			player->action_step = STEP_KICK_THROW;
			cycles(48);
			return;
		}
	}
	player->action_step = 5u;
	cycles((player->x_gap >= 0x46u) ? 42 : 40);
	if (player->x_gap < 0x46u)
	{
		player->action_step = 2u;
		cycles(16);
	}
	kick();
}

/* The computer's crouching normal by its substate (table 0x0AA172): its start, then its animation. 'frame_word' the
   animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		honda(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching normal's start: the action step by its strength, its sound, and its animation (group 0x44 punched,
   0x46 kicked). 'anim_group' the sound's first word, then the animation group (the original's D1). 'third' the
   sound request's third longword (the original's D3). */
void honda::cpu_crouch_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(66);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x44u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x46u);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's normals' animation: out, the computer's neutral (honda_cpu_neutral_pick); else animates. Like the
   shared player_neutral_anim_step, with Honda's neutral pick and its own charges. 'frame_word' the animation frame
   word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		honda_cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The computer's Sumo Smash's start (SUMO_START in honda_cpu_sumo_smash, table 0x0AA210): super meter 9, its animation
   (group 0x52) by its strength, and its speed, rise and their slowing, forward the way he faces. 'anim_group' the
   animation group handed to set_animation (the original's D1). */
void honda::cpu_sumo_smash_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(9u);
	uint32_t anim_index = player->action_anim_sel >> 1;
	anim_group = 0x52u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = honda_cpu_sumo_smash_start_data[strength_x4 / 2u];
	player->accel_x = honda_cpu_phase_4_start_accel_x[strength_x4 / 2u];
	player->vel_y = honda_cpu_phase_4_start_vel_y[strength_x4 / 2u];
	player->accel_y = honda_cpu_phase_4_start_accel_y[strength_x4 / 2u];
	cycles((player->facing != FACING_LEFT) ? 136 : 134);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The computer's Sumo Smash's takeoff: at a frame of 0, steps on into the air with its sound by his facing;
   animates. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's
   D1). 'third' the sound request's third longword (the original's D3). */
void honda::cpu_sumo_smash_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		frame_word = 0x14C0076u;
		set_low_word(third, 0xA0u);
		cycles(70);
		sound_req_by_facing(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Sumo Smash's rise, the player's and the computer's (the player's Sumo Smash has this code too, 0x081E98):
   with friction; at a frame of 0, animates; once its speed across has turned back (against the way he faces), its
   peak: steps on with no speed across, rising 4 pixels a frame and falling 0x4C, and animates. 'frame_word' the
   frame word of the record the advance left (the original's D1). 'anim_record' the animation record the advance
   went on to (the original's A0). */
void honda::sumo_smash_rise(uint32_t &frame_word, uint32_t &anim_record)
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

/* The Sumo Smash's fall's animation, the player's and the computer's (the player's has this code too, 0x081EDC):
   at a frame not negative, steps on; animates. 'frame_word' the frame word of the record the advance left (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void honda::sumo_smash_animate(uint32_t &frame_word, uint32_t &anim_record)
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

/* The Sumo Smash's landing, the player's and the computer's (the player's has this code too, 0x081EEA): with
   friction; onto the floor, steps on, on the ground, with the landing's sounds, and animates; else animates while
   at a frame of 0. 'frame_word' the ground gap floor_clamp leaves, then the animation frame word the advance leaves
   (the original's D1). */
void honda::sumo_smash_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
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

/* The computer's Sumo Smash's end (SUMO_RECOVER): the shared player_stand_request_check_b, which the original has
   here as a copy (reached from honda_cpu_sumo_smash only). 'frame_word' the animation frame word the advance leaves,
   the dispatch entry on the way (the original's D1). 'push_amount' the push amount the stand check leaves (the
   original's D2). 'anim_record' the animation record the advance leaves (the original's A0). */
void honda::cpu_sumo_smash_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	player_stand_request_check_b(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Hundred Hand Slap by its substate (table 0x0AA32A): start, windup, slapping and end. 'frame_word'
   the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void honda::cpu_hundred_hand_slap(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLAP_START:
		anim_loader = honda(p_player).cpu_hundred_hand_slap_start(frame_word, loader_facing, anim_record);
		return;
	case SLAP_WINDUP:
		honda(p_player).cpu_hundred_hand_slap_windup(frame_word, anim_record);
		return;
	case SLAP_SLAPPING:
		honda(p_player).cpu_hundred_hand_slap_slapping(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SLAP_END:
		hundred_hand_slap_end(honda_cpu_neutral_pick, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Hundred Hand Slap's start: super meter 6, no fall, its stages (the byte the computer's code keeps
   as oni_muso_motion_step: from cpu_move_variant, at most 2) and its animation (group 0x4E) by its strength.
   'group_out' the animation group started, in its low word (the original's D1). Returns the animation loader entry
   set_animation leaves (the original's A4). */
uint32_t honda::cpu_hundred_hand_slap_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->vel_y = 0;
	player->accel_y = 0;
	my.oni_muso_motion_step = player->cpu_move_variant;
	cycles((my.oni_muso_motion_step <= 2u) ? 78 : 76);
	if (my.oni_muso_motion_step > 2u)
	{
		my.oni_muso_motion_step = 2u;
		cycles(16);
	}
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x4Eu;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The computer's Hundred Hand Slap's windup: animates until its frame's high byte comes; then, by its strength, its
   loops (the byte the computer's code keeps as oni_muso_motion_window) and its speed and slowing, forward the way
   he faces. 'frame_word' the frame word of the record the advance left (the original's D1). 'anim_record' the
   animation record the advance went on to (the original's A0). */
void honda::cpu_hundred_hand_slap_windup(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) != 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((int16_t)player->action_anim_sel >> 1);
	my.oni_muso_motion_window = honda_cpu_punch_animate_oni_muso_motion_window[(int16_t)strength];
	const uint16_t strength_x4 = (uint16_t)((uint32_t)strength << 2);
	player->vel_x = honda_cpu_punch_animate_vel_x[(int16_t)strength_x4 / 2];
	player->accel_x = honda_cpu_punch_animate_accel_x[(int16_t)strength_x4 / 2];
	cycles((player->facing != FACING_LEFT) ? 138 : 136);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The computer's Hundred Hand Slap's slapping: slides; the round over (time out or a winner), it ends. At each loop
   of the slaps, its sound; its loops out, the next stage (the third ending it), else one loop fewer; the animation
   by the stage and the strength. 'frame_word' the animation frame word the advance leaves, the dispatch entry on
   the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void honda::cpu_hundred_hand_slap_slapping(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	/* the slaps' end: the next substate and its animation by the strength */
	const auto end = [&] {
		player->substate += 2u;
		uint32_t anim_index = honda_cpu_punch_sub_4_data[player->action_anim_sel / 2u];
		set_low_word(frame_word, 0x4Eu);
		cycles(64);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	};

	cycles(18);
	slide_slow_down();
	cycles((round_timer_expired != 0u) ? 22 : 24);
	if (round_timer_expired != 0u)
	{
		end();
		return;
	}
	cycles((round_winner != 0u) ? 22 : 24);
	if (round_winner != 0u)
	{
		end();
		return;
	}
	bool before_last_frame = false;
	cycles(18);
	cpu_anim_last_frame_check(frame_word, anim_record, before_last_frame);
	cycles(before_last_frame ? 10 : 8);
	if (before_last_frame)
	{
		cycles(16);
		return;
	}
	frame_word = 0x14B0075u;
	cycles(30);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_index = 8u;
	cycles((int8_t)my.oni_muso_motion_window <= 0 ? 22 : 20);
	if ((int8_t)my.oni_muso_motion_window <= 0)
	{
		my.oni_muso_motion_step++;
		cycles((my.oni_muso_motion_step >= 3u) ? 42 : 40);
		if (my.oni_muso_motion_step >= 3u)
		{
			end();
			return;
		}
		anim_index = (uint8_t)((uint32_t)my.oni_muso_motion_step << 3);
		cycles(24);
	}
	else
		cycles(18);
	set_low_word(frame_word, 0x4Eu);
	my.oni_muso_motion_window--;
	anim_index = (uint8_t)(anim_index + player->action_anim_sel) >> 1;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's Oicho Throw by its substate (table 0x0AA49E), as the player's (oicho_throw) with its own
   start, strength and tables, and the computer's neutral. 'frame_word' the animation frame word the advance leaves,
   the dispatch entry on the way (the original's D1). 'hit_damage' the throw's damage word (the original's D2). */
void honda::cpu_oicho_throw(uint16_t special, uint32_t &frame_word, uint32_t &hit_damage, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_oicho_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case OICHO_START:
		cpu_oicho_throw_start(frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case OICHO_HIT:
		honda(p_player).oicho_throw_hit(substate, p_player->action_anim_sel, honda_cpu_phase_8_hit_data, honda_cpu_phase_8_hit_damage_variance_row,
		                                honda_cpu_phase_8_hit_damage_variance_row_hurt, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
		return;
	case OICHO_TAKEOFF:
		honda(p_player).oicho_throw_takeoff(frame_word, anim_record);
		return;
	case OICHO_SLAM:
		honda(p_player).oicho_throw_land(p_player->action_anim_sel, honda_cpu_phase_8_sub_6_data, honda_cpu_phase_8_land_damage_variance_row,
		                                 honda_cpu_phase_8_land_damage_variance_row_hurt, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader);
		return;
	case OICHO_LEAP:
		anim_loader = honda(p_player).oicho_throw_leap(frame_word, hit_damage, anim_record);
		return;
	case OICHO_LAND:
		oicho_throw_land_recover(cpu_neutral_jump_plain, frame_word, hit_damage, effect_variant, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_oicho_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: where the throw does not take (throw_attempt_grounded, 3), the computer's neutral; else steps on,
   throw-immune, super meter 0xC, its animation (group 0x56, 0) and its sound. 'frame_word' the animation frame word
   the advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_record' the animation record the advance leaves (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves (the original's A4). */
void honda::cpu_oicho_throw_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool no_throw = false;
	uint32_t throw_move = 3u;
	cycles(22);
	player_methods(player).throw_attempt_grounded(throw_move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 12);
	if (no_throw)
	{
		honda_cpu_neutral_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	player->substate += 2u;
	player->throw_immune = 1u;
	cycles(54);
	player_methods(player).super_meter_add(0xCu);
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = 0u;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x14C0076u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's Oni Muso by its substate (table 0x0AA656), as the player's (oni_muso) with the byte its code
   keeps as headbutt_strength_pending for the hit landed, and the computer's end. 'frame_word' the animation frame
   word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_oni_muso(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_oni_muso_table[(int16_t)substate / 2]);
	cycles(40);
	honda me(p_player);
	switch (substate)
	{
	case ONI_START:
		kept_pointer = me.oni_muso_start(frame_word, sound_pan, third, anim_record);
		return;
	case ONI_GRAB:
		me.oni_muso_grab(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case ONI_RELEASE_LOCK:
		me.oni_muso_release_lock();
		return;
	case ONI_LEAP:
		me.oni_muso_leap(me.my.headbutt_strength_pending, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case ONI_SLIDE:
		me.oni_muso_slide(me.my.headbutt_strength_pending, frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case ONI_LAND:
		me.oni_muso_land(me.my.headbutt_strength_pending, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case ONI_LEAP_2:
		me.oni_muso_leap_b(me.my.headbutt_strength_pending, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case ONI_SLIDE_2:
		me.oni_muso_slide_b(me.my.headbutt_strength_pending, frame_word, sound_pan, anim_record, kept_pointer);
		return;
	case ONI_LAND_2:
		me.oni_muso_land_b(frame_word, anim_record);
		return;
	case ONI_RECOVER:
		cpu_oni_muso_recover(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(honda_cpu_oni_muso_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Oni Muso's start, the player's and the computer's (the player's has this code too, 0x081C86): its hit
   freezes (6 on the opponent, 0xE his own), the action locked, a reach of 0x48, its time (0x3A) and its dash
   (0xA00 forward the way he faces), its animation (group 0x54, 0); then its grab at once. 'anim_group' the animation
   group, then the grab's frame word (the original's D1). */
uint32_t honda::oni_muso_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	player->hitfreeze_target = 6u;
	player->hitfreeze_self = 0xEu;
	player->action_lock = 1u;
	player->reach_override_on = 1u;
	player->reach_override = 0x48u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3A00u;
	player->vel_x = 0xA00;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 198 : 196);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = 0u;
	set_low_word(anim_group, 0x54u);
	cycles(30);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	oni_muso_grab(anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The computer's Oni Muso's end (ONI_RECOVER): its animation out, back to the neutral stand, its attack and
   projectile requests cleared; else animates. 'frame_word' the animation frame word the advance leaves, the dispatch
   entry on the way (the original's D1). 'push_amount' the push amount, cleared for the neutral (the original's D2).
   'anim_record' the animation record the advance leaves (the original's A0). */
void honda::cpu_oni_muso_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	push_amount = 0u;
	cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Super Zutsuki by its substate (table 0x0AA7CE), named as the player's: start, launch, flight,
   rush, rebound and end. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void honda::cpu_headbutt(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = honda(p_player).cpu_headbutt_start(frame_word, loader_facing, third, anim_record);
		return;
	case HEADBUTT_LAUNCH:
		honda(p_player).cpu_headbutt_launch(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_FLIGHT:
		honda(p_player).cpu_headbutt_flight();
		return;
	case HEADBUTT_RUSH:
		honda(p_player).cpu_headbutt_rush();
		return;
	case HEADBUTT_REBOUND:
		honda(p_player).cpu_headbutt_rebound(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_RECOVER:
		cpu_headbutt_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: super meter 9, a reach of 0x48, the hit landed (the byte the computer's code keeps as
   headbutt_strength_pending) cleared, its speed by its strength forward the way he faces, its animation
   (group 0x50); then its launch at once. 'anim_group' the speed across, then the animation group (the original's
   D1). 'third' the sound request's third longword (the original's D3). */
uint32_t honda::cpu_headbutt_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(9u);
	player->reach_override_on = 1u;
	player->reach_override = 0x48u;
	my.headbutt_strength_pending = 0u;
	set_low_word(anim_group, honda_cpu_headbutt_start_data[player->action_anim_sel / 2u]);
	cycles((player->facing != FACING_LEFT) ? 96 : 94);
	if (player->facing == FACING_LEFT)
	{
		set_low_word(anim_group, 0u - anim_group);
		cycles(4);
	}
	player->vel_x = anim_group;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(anim_group, 0x50u);
	cycles(58);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cpu_headbutt_launch(anim_group, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* Its launch: a hit landed, on to the end (HEADBUTT_RECOVER); else at a frame not 0, steps on into the air, its
   rush's time (0x28, in the byte the computer's code keeps as sumo_smash_strength_pending), no fall, and its sound
   on his side; animates. 'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves
   (the original's A4). */
void honda::cpu_headbutt_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((my.headbutt_strength_pending == 0u) ? 22 : 20);
	if (my.headbutt_strength_pending != 0u)
	{
		player->substate = HEADBUTT_RECOVER;
		my.headbutt_strength_pending = 0u;
		cycles(48);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		my.sumo_smash_strength_pending = 0x28u;
		player->vel_y = 0;
		my.headbutt_strength_pending = 0u;
		player->air_state = 1u;
		const uint8_t side = player->facing ^ 1u;
		frame_word = 0x14E0078u;
		third = 0xA0u;
		cycles(142);
		sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Its flight: a push between the players, the slide back (cpu_normal_slide_start); else its rush. */
void honda::cpu_headbutt_flight(void)
{
	cycles((collision_push_flag != 0u) ? 22 : 24);
	if (collision_push_flag != 0u)
	{
		cpu_normal_slide_start(player);
		return;
	}
	cpu_headbutt_rush();
}

/* Its rush: a hit landed, the slide back; at the wall he faces or its time out, on to the end (HEADBUTT_RECOVER,
   stopped); moves. */
void honda::cpu_headbutt_rush(void)
{
	cycles((my.headbutt_strength_pending != 0u) ? 22 : 20);
	if (my.headbutt_strength_pending != 0u)
	{
		cpu_normal_slide_start(player);
		return;
	}
	const uint8_t cornered = (uint8_t)(player->facing + 1u);
	cycles((cornered == player->cornered_flag) ? 38 : 36);
	bool stop = true;
	if (cornered != player->cornered_flag)
	{
		const uint8_t time_left = my.sumo_smash_strength_pending;
		my.sumo_smash_strength_pending = time_left - 1u;
		cycles((time_left != 1u) ? 26 : 24);
		stop = (time_left == 1u);
	}
	if (stop)
	{
		my.headbutt_strength_pending = 0u;
		player->substate = HEADBUTT_RECOVER;
		player->vel_x = 0;
		cycles(48);
	}
	cycles(10);
	apply_velocity(player);
}

/* Its rebound: with friction; at frame 2 of its animation, steps on with the landing's sounds; animates.
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1). */
void honda::cpu_headbutt_rebound(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Its end, on the floor: its animation out, stops, the hit landed cleared, and back to the neutral stand, its
   attack and projectile requests cleared; else animates. The original clears air_state twice on the way out.
   'frame_word' the animation frame word the advance leaves, the dispatch entry on the way (the original's D1).
   'anim_record' the animation record the advance leaves (the original's A0). */
void honda::cpu_headbutt_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	p_player->air_state = 0u;
	const uint16_t ended = p_player->anim_frame & 0x8000u;
	cycles((ended != 0u) ? 46 : 44);
	if (ended == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->vel_x = 0;
	p_player->air_state = 0u;
	p_player->honda.headbutt_strength_pending = 0u;
	cycles(58);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}
