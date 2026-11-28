/**
 *    Name:        characters/old/old_claw.cpp
 *    Description: the earlier versions' Vega (the Claw, the old roster's, picked with the old characters):
 *                 his normals' starts, his special moves' commands (Rolling Crystal Flash, the back flips,
 *                 Flying Barcelona Attack, Sky High Claw), his normals and throws, and the moves
 *                 themselves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    Mostly the same moves as characters/claw.cpp with older numbers (no Scarlet Terror command, no
 *    Rolling Izuna Drop, no super meter); the names and the states are borrowed from there. The player
 *    record's directions: curr_input's bits 1 right, 2 left, 4 down, 8 up; curr_input_facing's bits 1
 *    back, 2 forward (by the side he faces), 4 down, 8 up. The buttons: 0x70 the punches (0x10 light,
 *    0x20 medium, 0x40 heavy), 0x700 the kicks (0x100, 0x200, 0x400).
 */
#include "game.h"

/* The standing normal's start (the I bank's row, 0x0A28DA): with an attack button's edge, sets the standing
   action mode and picks the normal by the button (action_anim_sel) through the punches' (ATTACK_PUNCH) or the
   kicks' (ATTACK_KICK) table, then counts the attack. p_zero set: no attack. 'picked_strength' the decoded
   strength, then the jump table's word and the sound request's id (the original's D1). */
void old_claw::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_claw_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_claw_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The crouching normal's start (the J bank's row, 0x0A28E6): with an attack button's edge, counts the attack,
   sets the crouching action mode (no chain) and its step by the button, with its sound. p_zero set: no attack.
   'picked_strength' the decoded strength, then the sound request's id (the original's D1). 'sound_pan' the sound
   request's pan (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer'
   the sound request's kept pointer (the original's A4). */
void old_claw::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t decoded = 0;

	cycles(18);
	attack_edge_decode(decoded, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	my.chain_allowed = 0u;
	/* the decoded word's high byte shifts into the step's top bit, as in the original */
	const uint16_t action_step = (uint16_t)((decoded & 0xFF00u) | player->action_anim_sel) >> 1;
	player->action_step = action_step;
	cycles(98);
	sound_req_variant((uint8_t)action_step, player, picked_strength, sound_pan, third, kept_pointer);
	cycles(20);
}

/* The jumping normal's start (the K bank's row, 0x0A28F2): with an attack button's edge, counts the attack and
   sets the jumping action mode. A medium or heavy punch with the stick to a side, high enough in the air,
   tries the air throw (a normal attack of its own, facing the stick's side, animation group 0x54: p_negative
   set); otherwise the step by the button (three on for a jump with motion) with its animation (group 0x4C,
   the kicks' 0x4E) and sound. p_zero set: no attack. 'anim_group' the decoded strength, then the animation group
   (0x54, 0x4C or 0x4E) (the original's D1). 'third' the sound request's third longword (the original's D3).
   'throw_reach' the throw reach word, handed through (the original's D4). */
void old_claw::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t action_step = 0;

	cycles(18);
	attack_edge_decode(action_step, anim_group, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		p_negative = false;
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	cycles((player->action_phase != ATTACK_PUNCH) ? 54 : 56);
	if (player->action_phase == ATTACK_PUNCH)
	{
		const uint8_t strength = player->action_anim_sel;
		set_low_byte(action_step, strength);
		cycles((strength == STRENGTH_LIGHT) ? 22 : 24);
		if (strength != STRENGTH_LIGHT)
		{
			set_low_byte(action_step, (uint8_t)action_step >> 1);
			set_low_byte(action_step, action_step + 3u);
			player->action_step = action_step;
			const uint16_t sides = player->curr_input & SIDES;
			cycles((sides == 0u) ? 54 : 56);
			if (sides != 0u)
			{
				cycles(18);
				action_step = air_height_check(p_zero);
				cycles(p_zero ? 10 : 12);
				if (!p_zero)
				{
					action_step = 1u;
					cycles(22);
					anim_group = throw_attempt_air_ok(action_step, loader_facing, third, throw_reach, anim_record, anim_loader, p_zero, p_negative);
					cycles(p_zero ? 10 : 12);
					if (!p_zero)
					{
						player->state = PLAYER_NORMAL_ATTACK;
						const uint16_t side = player->curr_input & SIDES;
						const uint8_t anim_index = (uint8_t)side;
						cycles((side == 0u) ? 46 : 44);
						if (side != 0u)
						{
							player->facing = FACING_RIGHT;
							cycles((anim_index & RIGHT) != 0u ? 36 : 34);
							if ((anim_index & RIGHT) == 0u)
							{
								player->facing = FACING_LEFT;
								cycles(16);
							}
						}
						set_low_word(anim_group, 0x54u);
						cycles(26);
						anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
						cycles(20);
						p_negative = true;
						return;
					}
				}
			}
		}
	}
	set_low_byte(action_step, player->action_anim_sel);
	action_step = (uint16_t)action_step >> 1;
	player->action_step = action_step;
	cycles((player->vel_x == 0u) ? 54 : 52);
	if (player->vel_x != 0u)
	{
		action_step = (uint8_t)(action_step + 3u);
		cycles(4);
	}
	player->action_step = action_step;
	set_low_word(anim_group, 0x4Cu);
	cycles((player->action_phase == ATTACK_PUNCH) ? 42 : 40);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Eu);
		cycles(8);
	}
	cycles(18);
	set_animation(player, action_step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	const uint8_t sound_variant = player->action_anim_sel >> 1;
	cycles(38);
	sound_req_variant(sound_variant, player, anim_group, loader_facing, third, anim_loader);
	cycles(20);
	p_zero = false;
	p_negative = false;
}

/* The special moves' commands (the H bank's row, 0x0A28FE): clears the reversal's latch and steps each move's
   command, the Flying Barcelona Attack's last (by my.flying_barcelona_attack_motion_step, 0x0A2B3C).
   'motion_word' the working word: each command's jump offset or button mask, handed back (the original's D1). */
uint32_t old_claw::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = rolling_crystal_flash_motion(motion_word);
	cycles(18);
	motion_word = back_flip_punches_motion(motion_word);
	cycles(18);
	motion_word = back_flip_kicks_motion(motion_word);
	cycles(18);
	motion_word = sky_high_claw_motion(motion_word);
	cycles(10);
	const uint8_t step = my.flying_barcelona_attack_motion_step;
	set_low_word(motion_word, old_claw_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		flying_barcelona_attack_charge_start();
		return motion_word;
	case CHARGE_HOLD:
		flying_barcelona_attack_charge_hold();
		return motion_word;
	case CHARGE_LET_GO:
		return flying_barcelona_attack_let_go(motion_word);
	case CHARGE_DIRECTION:
		return flying_barcelona_attack_up_kick(motion_word);
	case CHARGE_BUTTON:
		return flying_barcelona_attack_kick(motion_word);
	default:
		invalid_jump(old_claw_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Rolling Crystal Flash's command (charge back, forward and a punch), stepped by
   my.rolling_crystal_flash_motion_step (0x0A2924). 'motion_word' the working word: the command's jump offset or
   button mask, handed back (the original's D1). */
uint32_t old_claw::rolling_crystal_flash_motion(uint32_t motion_word)
{
	const uint8_t step = my.rolling_crystal_flash_motion_step;
	set_low_word(motion_word, old_claw_move_dispatch_88_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		rolling_crystal_flash_charge_start();
		return motion_word;
	case CHARGE_HOLD:
		rolling_crystal_flash_charge_hold();
		return motion_word;
	case CHARGE_LET_GO:
		rolling_crystal_flash_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return rolling_crystal_flash_forward_punch(motion_word);
	case CHARGE_BUTTON:
		return rolling_crystal_flash_punch(motion_word);
	default:
		invalid_jump(old_claw_move_dispatch_88_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With back held, starts the charge with its time (old_claw_move_88_move_state_88_0_data). */
void old_claw::rolling_crystal_flash_charge_start(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back != 0u)
	{
		my.rolling_crystal_flash_motion_step += 2u;
		my.rolling_crystal_flash_motion_window = old_claw_move_88_move_state_88_0_data;
		cycles(48);
	}
	cycles(16);
}

/* While back is held counts the charge down and steps on at its end; letting go drops the command. */
void old_claw::rolling_crystal_flash_charge_hold(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		my.rolling_crystal_flash_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.rolling_crystal_flash_motion_window;
	my.rolling_crystal_flash_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.rolling_crystal_flash_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window (old_claw_move_88_move_state_windows). */
void old_claw::rolling_crystal_flash_let_go(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	my.rolling_crystal_flash_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.rolling_crystal_flash_motion_window = old_claw_move_88_move_state_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, forward alone steps on to the punch's window (12 frames), and a punch pressed or let
   go already picks the strength; the window's end drops the command. 'motion_word' the buttons' mask for the
   edge tests, handed back (the original's D1). */
uint32_t old_claw::rolling_crystal_flash_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.rolling_crystal_flash_motion_window;
	my.rolling_crystal_flash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.rolling_crystal_flash_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != FORWARD) ? 38 : 36);
	if (stick != FORWARD)
	{
		cycles(16);
		return motion_word;
	}
	my.rolling_crystal_flash_motion_step += 2u;
	my.rolling_crystal_flash_motion_window = 0xCu;
	set_low_word(motion_word, PUNCHES);
	cycles(58);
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
	return rolling_crystal_flash_strength_pick((uint8_t)pressed);
}

/* Within the punch's window, a punch pressed or let go picks the strength; the window's end drops the
   command. 'motion_word' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t old_claw::rolling_crystal_flash_punch(uint32_t motion_word)
{
	const uint8_t window = my.rolling_crystal_flash_motion_window;
	my.rolling_crystal_flash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.rolling_crystal_flash_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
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
			cycles(16);
			return motion_word;
		}
	}
	return rolling_crystal_flash_strength_pick((uint8_t)pressed);
}

/* Picks the strength (0, 2 or 4) by the punch (light, medium, else heavy); while the window left is under
   the strength's (old_claw_strength_pick_data) nothing more. Then notes the reversal (latched or not: unlike
   the other commands') and commits on the held button, or latches the reversal. Returns the strength, or
   past the window's test action_hold_plain's word (as the commit leaves it). */
uint32_t old_claw::rolling_crystal_flash_strength_pick(uint8_t pressed)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(4);
		}
	}
	const uint8_t window_needed = (uint8_t)old_claw_strength_pick_data[strength / 2u];
	cycles((my.rolling_crystal_flash_motion_window < window_needed) ? 36 : 38);
	if (my.rolling_crystal_flash_motion_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.rolling_crystal_flash_strength_pending = strength;
	player->reversal_id = ROLLING_CRYSTAL_FLASH;
	player->reversal_strength = my.rolling_crystal_flash_strength_pending;
	bool released = false;
	cycles(66);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.rolling_crystal_flash_strength = my.rolling_crystal_flash_strength_pending;
		cycles(30);
		uint32_t unused_table = 0;
		rolling_crystal_flash_commit(result, unused_table, released);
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

/* The Rolling Crystal Flash as a reversal (the reversal entry's ROLLING_CRYSTAL_FLASH): its strength from the
   reversal's, then the commit. Returns 1: the move committed (the original's D0). 'scratch' the difficulty
   update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
uint32_t old_claw::rolling_crystal_flash_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.rolling_crystal_flash_strength = player->reversal_strength;
	cycles(20);
	return rolling_crystal_flash_commit(scratch, strength_table, p_zero);
}

/* Commits the Rolling Crystal Flash with the attack flag: the special move state with its substate and
   variant cleared, the command's step and the hit landed cleared, the difficulty event, the attack counted,
   its id. Returns 1 with p_zero clear: committed (the original's D0). 'scratch' the difficulty update's scratch
   word (the original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
uint32_t old_claw::rolling_crystal_flash_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.rolling_crystal_flash_motion_step = CHARGE_START;
	my.special_hit_landed = 0u;
	cycles(98);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	my.special_id = ROLLING_CRYSTAL_FLASH;
	player->attack_flag = 1u;
	cycles(68);
	p_zero = false;
	return 1u;
}

/* The back flip's command: all three punches pressed at once note the reversal (unless latched) and commit
   on the held button, or latch the reversal. Returns the punches' mask, or past the press action_hold_plain's
   word (as the commit leaves it) (the original's D1). */
uint32_t old_claw::back_flip_punches_motion(uint32_t motion_word)
{
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((uint16_t)pressed != (uint16_t)motion_word ? 14 : 12);
	if ((uint16_t)pressed != (uint16_t)motion_word)
	{
		cycles(16);
		return motion_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = BACK_FLIP_PUNCHES;
		player->reversal_strength = 0u;
		cycles(32);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t unused_table = 0;
		back_flip_commit(BACK_FLIP_PUNCHES, result, unused_table, released);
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

/* Commits a back flip, without the attack flag (the original has it twice: the punches' and the kicks'):
   the special move state with its substate and variant cleared, the hit landed cleared, the difficulty
   event, the move's id. Returns 1 with p_zero clear: committed (the original's D0). 'scratch' the difficulty
   update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
uint32_t old_claw::back_flip_commit(uint8_t move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_hit_landed = 0u;
	cycles(82);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	my.special_id = move;
	player->attack_flag = 0u;
	cycles(52);
	p_zero = false;
	return 1u;
}

/* The short back flip's command: all three kicks pressed at once note the reversal (unless latched) and
   commit on the held button, or latch the reversal. Returns the kicks' mask, or past the press
   action_hold_plain's word (as the commit leaves it) (the original's D1). */
uint32_t old_claw::back_flip_kicks_motion(uint32_t motion_word)
{
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((uint16_t)pressed != (uint16_t)motion_word ? 14 : 12);
	if ((uint16_t)pressed != (uint16_t)motion_word)
	{
		cycles(16);
		return motion_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = BACK_FLIP_KICKS;
		player->reversal_strength = 0u;
		cycles(32);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t unused_table = 0;
		back_flip_commit(BACK_FLIP_KICKS, result, unused_table, released);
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

/* CHARGE_START of the Flying Barcelona Attack's command (charge down, up and a kick): with down held, starts
   the charge with its time (old_claw_flying_barcelona_attack_charge_start_data). */
void old_claw::flying_barcelona_attack_charge_start(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.flying_barcelona_attack_motion_step += 2u;
		my.charge_window = old_claw_flying_barcelona_attack_charge_start_data;
		cycles(48);
	}
	cycles(16);
}

/* While down is held (curr_input's) counts the charge down and steps on at its end; letting go drops the
   command. */
void old_claw::flying_barcelona_attack_charge_hold(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.charge_window;
	my.charge_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.flying_barcelona_attack_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (old_claw_charge_windows, 0x0A2B9C). 'motion_word' the
   working word, handed to the rng as its taps and handed back as it leaves it (the original's D1). */
uint32_t old_claw::flying_barcelona_attack_let_go(uint32_t motion_word)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.flying_barcelona_attack_motion_step += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(motion_word, zero);
	my.charge_window = old_claw_charge_windows[random & 0x1Fu];
	cycles(46);
	return motion_word;
}

/* Within the window, up steps on to the kick's window (12 frames), and a kick pressed or let go already
   picks the strength; the window's end drops the command. 'motion_word' the buttons' mask for the edge tests,
   handed back (the original's D1). */
uint32_t old_claw::flying_barcelona_attack_up_kick(uint32_t motion_word)
{
	const uint8_t window = my.charge_window;
	my.charge_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	const uint16_t up = player->curr_input_facing & UP;
	cycles((up == 0u) ? 30 : 28);
	if (up == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.flying_barcelona_attack_motion_step += 2u;
	my.charge_window = 0xCu;
	set_low_word(motion_word, KICKS);
	cycles(58);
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
	return flying_barcelona_attack_kick_pick((uint16_t)pressed);
}

/* Within the kick's window, a kick let go picks the strength; a kick pressed goes on with the buttons' mask
   (KICKS in its low word) for the strength, a quirk of the original. The window's end drops the command.
   'motion_word' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t old_claw::flying_barcelona_attack_kick(uint32_t motion_word)
{
	const uint8_t window = my.charge_window;
	my.charge_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t ignored = 0;
	input_edge((uint16_t)motion_word, ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return flying_barcelona_attack_strength_pick(motion_word);
	cycles(18);
	uint32_t let_go = 0;
	input_newly_released((uint16_t)motion_word, let_go, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return motion_word;
	}
	return flying_barcelona_attack_kick_pick((uint16_t)let_go);
}

/* Picks the Flying Barcelona Attack's strength (0, 2 or 4) by the kick (light, medium, else heavy), then
   flying_barcelona_attack_strength_pick. */
uint32_t old_claw::flying_barcelona_attack_kick_pick(uint16_t pressed)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(4);
		}
	}
	return flying_barcelona_attack_strength_pick(strength);
}

/* While the window left is under the strength's (old_claw_charge_ready_8d_data, 0x0A2C56) nothing more;
   then notes the reversal (unless latched) and commits on the held button, or latches the reversal. Returns
   the strength, or past the window's test action_hold_plain's word (as the commit leaves it). */
uint32_t old_claw::flying_barcelona_attack_strength_pick(uint32_t strength)
{
	const uint8_t window_needed = (uint8_t)old_claw_charge_ready_8d_data[(uint16_t)strength / 2u];
	cycles((my.charge_window < window_needed) ? 36 : 38);
	if (my.charge_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.flying_barcelona_attack_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FLYING_BARCELONA_ATTACK;
		player->reversal_strength = my.flying_barcelona_attack_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.flying_barcelona_attack_strength = my.flying_barcelona_attack_strength_pending;
		cycles(30);
		uint32_t unused_table = 0;
		barcelona_commit(result, unused_table, released);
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

/* The Flying Barcelona Attack as a reversal (the reversal entry's FLYING_BARCELONA_ATTACK): its strength
   from the reversal's, then the commit. Returns 1: the move committed (the original's D0). 'scratch' the
   difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address
   (the original's A0). */
uint32_t old_claw::flying_barcelona_attack_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.flying_barcelona_attack_strength = player->reversal_strength;
	cycles(20);
	return barcelona_commit(scratch, strength_table, p_zero);
}

/* Commits the Flying Barcelona Attack without the attack flag: the special move state with its substate
   and variant cleared, the command's step and the hit landed cleared, the difficulty event, the attack
   counted, its id. Returns 1 with p_zero clear: committed (the original's D0). 'scratch' the difficulty
   update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
uint32_t old_claw::barcelona_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.flying_barcelona_attack_motion_step = CHARGE_START;
	my.special_hit_landed = 0u;
	cycles(98);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	my.special_id = FLYING_BARCELONA_ATTACK;
	player->attack_flag = 0u;
	cycles(68);
	p_zero = false;
	return 1u;
}

/* The Sky High Claw's command (charge down, up and a punch), stepped by my.sky_high_claw_motion_step
   (0x0A2C9E). 'motion_word' the working word: the command's jump offset or button mask, handed back (the
   original's D1). */
uint32_t old_claw::sky_high_claw_motion(uint32_t motion_word)
{
	const uint8_t step = my.sky_high_claw_motion_step;
	set_low_word(motion_word, old_claw_move_dispatch_90_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		sky_high_claw_charge_start();
		return motion_word;
	case CHARGE_HOLD:
		sky_high_claw_charge_hold();
		return motion_word;
	case CHARGE_LET_GO:
		sky_high_claw_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return sky_high_claw_up_punch(motion_word);
	case CHARGE_BUTTON:
		return sky_high_claw_punch(motion_word);
	default:
		invalid_jump(old_claw_move_dispatch_90_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With down held (curr_input's), starts the charge with its time (old_claw_move_90_0_data). */
void old_claw::sky_high_claw_charge_start(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.sky_high_claw_motion_step += 2u;
		my.sky_high_claw_motion_window = old_claw_move_90_0_data;
		cycles(48);
	}
	cycles(16);
}

/* While down is held counts the charge down and steps on at its end; letting go drops the command. */
void old_claw::sky_high_claw_charge_hold(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.sky_high_claw_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.sky_high_claw_motion_window;
	my.sky_high_claw_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.sky_high_claw_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (old_claw_move_windows). */
void old_claw::sky_high_claw_let_go(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return;
	}
	my.sky_high_claw_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.sky_high_claw_motion_window = old_claw_move_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up (curr_input_facing's) steps on to the punch's window (12 frames), and a punch
   pressed or let go already picks the strength; the window's end drops the command. 'motion_word' the buttons'
   mask for the edge tests, handed back (the original's D1). */
uint32_t old_claw::sky_high_claw_up_punch(uint32_t motion_word)
{
	const uint8_t window = my.sky_high_claw_motion_window;
	my.sky_high_claw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.sky_high_claw_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	const uint16_t up = player->curr_input_facing & UP;
	cycles((up == 0u) ? 30 : 28);
	if (up == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.sky_high_claw_motion_step += 2u;
	my.sky_high_claw_motion_window = 0xCu;
	set_low_word(motion_word, PUNCHES);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sky_high_claw_strength_pick((uint8_t)pressed);
}

/* Within the punch's window, a punch pressed or let go picks the strength; the window's end drops the
   command. 'motion_word' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t old_claw::sky_high_claw_punch(uint32_t motion_word)
{
	const uint8_t window = my.sky_high_claw_motion_window;
	my.sky_high_claw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.sky_high_claw_motion_step = CHARGE_START;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, PUNCHES);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sky_high_claw_strength_pick((uint8_t)pressed);
}

/* Picks the strength (0, 2 or 4) by the punch (light, medium, else heavy); while the window left is under
   the strength's (old_claw_strength_pick_3_data) nothing more. Then notes the reversal (unless latched) and
   commits on the held button, or latches the reversal. Returns the strength, or past the window's test
   action_hold_plain's word (as the commit leaves it). */
uint32_t old_claw::sky_high_claw_strength_pick(uint8_t pressed)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(4);
		}
	}
	const uint8_t window_needed = (uint8_t)old_claw_strength_pick_3_data[strength / 2u];
	cycles((my.sky_high_claw_motion_window < window_needed) ? 36 : 38);
	if (my.sky_high_claw_motion_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.sky_high_claw_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SKY_HIGH_CLAW;
		player->reversal_strength = my.sky_high_claw_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.sky_high_claw_strength = my.sky_high_claw_strength_pending;
		cycles(30);
		uint32_t ignored = 0, unused_table = 0;
		sky_high_claw_commit(ignored, result, unused_table, released);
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

/* The Sky High Claw as a reversal (the reversal entry's SKY_HIGH_CLAW): its strength from the reversal's,
   then the commit. 'committed' the difficulty event's word with its low byte 1: committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
void old_claw::sky_high_claw_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.sky_high_claw_strength = player->reversal_strength;
	cycles(20);
	sky_high_claw_commit(committed, scratch, strength_table, p_zero);
}

/* Commits the Sky High Claw: the special move state with its command's step, substate, variant and hit
   landed cleared, the attack counted, its id, the attack flag, the difficulty event. p_zero clear:
   committed. 'committed' the difficulty event's word with its low byte 1: committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
void old_claw::sky_high_claw_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.sky_high_claw_motion_step = CHARGE_START;
	player->substate = 0u;
	player->state_variant = 0u;
	my.special_hit_landed = 0u;
	attacks_started++;
	my.special_id = SKY_HIGH_CLAW;
	player->attack_flag = 1u;
	cycles(146);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	p_zero = false;
}

/* His reversal's start (the E bank's row, 0x0A2DFE): with the reversal flag set and the button held
   (action_hold_plain), commits the noted move (by its reversal id, 0x0A2E1C). Returns 1 when the move was
   committed (for the Sky High Claw the difficulty event's word with its low byte 1), else 0 with p_zero set
   (the original's D0). 'scratch' the hold test's word, the table entry, then the difficulty update's scratch
   (the original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
uint32_t old_claw::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	const uint8_t move = player->reversal_id;
	scratch = old_claw_reversal_entry_e_table[move / 2u];
	cycles(44);
	switch (move)
	{
	case ROLLING_CRYSTAL_FLASH:
		return rolling_crystal_flash_reversal(scratch, strength_table, p_zero);
	case BACK_FLIP_PUNCHES:
		return back_flip_commit(BACK_FLIP_PUNCHES, scratch, strength_table, p_zero);
	case BACK_FLIP_KICKS:
		return back_flip_commit(BACK_FLIP_KICKS, scratch, strength_table, p_zero);
	case FLYING_BARCELONA_ATTACK:
		return flying_barcelona_attack_reversal(scratch, strength_table, p_zero);
	case SKY_HIGH_CLAW:
	{
		uint32_t committed = move;
		sky_high_claw_reversal(committed, scratch, strength_table, p_zero);
		return committed;
	}
	default:
		invalid_jump(old_claw_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* A standing punch by its strength (the I bank's ATTACK_PUNCH, 0x0A2E44; by action_anim_sel, 0x0A2E54): the
   light one by reach, the medium and heavy ones by reach or, with the stick to a side, a throw. 'sound_id' the
   jump table's word, then the sound request's id word (the original's D1). */
void old_claw::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_claw_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		far_or_near_start(1u, 0x2Au, 0u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		punch_or_throw_start(curr_input, 3u, 0x31u, 1u, MEDIUM_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		punch_or_throw_start(curr_input, 5u, 0x35u, 2u, HEAVY_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_claw_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing normal by reach (the original has it four times: the light punch's, the three kicks'): no
   chain, the far step from the reach on, the near one (one less) closer, with the normal's sound. 'sound_id' the
   sound request's id word (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the sound request's kept pointer (the
   original's A4). */
void old_claw::far_or_near_start(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The standing medium or heavy punch (the original has it twice): with the stick to a side (curr_input's) a
   throw try, which taken is action step throw_action_step, facing left with the stick left, else right;
   otherwise (or missed) the far step from the reach on, the near one (one less) closer, with the normal's
   sound. */
void old_claw::punch_or_throw_start(uint8_t curr_input, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	const uint16_t sides = curr_input & SIDES;
	cycles((sides == 0u) ? 34 : 32);
	if (sides != 0u)
	{
		bool zero = false;
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->action_step = throw_action_step;
			player->facing = FACING_LEFT;
			const uint16_t left = player->curr_input & LEFT;
			cycles((left != 0u) ? 62 : 60);
			if (left == 0u)
			{
				player->facing = FACING_RIGHT;
				cycles(16);
			}
			cycles(16);
			return;
		}
	}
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

/* A standing kick by its strength (the I bank's ATTACK_KICK; by action_anim_sel, 0x0A2F18), each by reach.
   'sound_id' the jump table's word, then the sound request's id word (the original's D1). 'sound_pan' the sound
   request's pan (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the sound request's kept pointer (the original's A4). */
void old_claw::stand_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_claw_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		far_or_near_start(1u, 0x29u, 0u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		far_or_near_start(3u, 0x31u, 1u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		far_or_near_start(5u, 0x21u, 2u, sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(old_claw_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Whether he is high enough in the air for the air throw (the same C as claw::air_height_check, at its own
   addresses): his height over 0x28 at least 0x30, rising or falling. Returns 1 with p_zero clear when high
   enough, else 0 with p_zero set (the original's D0). */
uint32_t old_claw::air_height_check(bool &p_zero)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	const bool rising = (int16_t)player->vel_y < 0;
	cycles(rising ? 42 : 40);
	cycles((height < 0x30u) ? 18 : 16);
	if (height < 0x30u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	if (!rising)
		cycles(10);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* His normals' state (player_states' row, 0x0A3060): outside the hit freeze, the normal by its action mode
   (0x0A3078): standing, crouching, the air throw; in the freeze counts it down. 'dispatch_word' the dispatch table's
   word, then what the handler it runs leaves (the original's D1). 'frames_left' the frames left word, handed
   through (the original's D3). */
void old_claw::normal_state(uint32_t char_x4, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint32_t mode = (char_x4 & ~0xFFu) | p_player->action_mode;
	set_low_word(dispatch_word, old_claw_normal_state_table[(int16_t)mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)mode)
	{
	case ACTION_STAND:
		normal_stand(mode, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(mode, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		air_throw((uint16_t)mode, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_normal_state_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The standing normal by its action step (0x0A308C): the six normals, or the two throws. 'dispatch_word' the
   dispatch table's word, then what the handler it runs leaves (the original's D1). 'throw_reach' the throw reach
   word, handed through (the original's D4). */
void old_claw::normal_stand(uint32_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	set_low_word(dispatch_word, old_claw_normal_stand_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * 0:
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
		normal_by_substate(step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * MEDIUM_THROW:
	case 2 * HEAVY_THROW:
		throw_step((uint16_t)step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_normal_stand_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A normal by its substate (0x0A30A8): its start, then its animation. 'dispatch_word' the dispatch table's word,
   then what the handler it runs leaves (the original's D1). 'throw_reach' the throw reach word, handed through (the
   original's D4). */
void old_claw::normal_by_substate(uint32_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t substate = (step_x2 & ~0xFFu) | p_player->substate;

	set_low_word(dispatch_word, old_claw_normal_start_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case NORMAL_START:
		anim_loader = old_claw(p_player).normal_start(dispatch_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_normal_start_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and sets the normal's animation by its action step, in the group of its mode and
   button: standing 0x44 (punches) and 0x46 (kicks), crouching 0x48 and 0x4A. 'group_word' the animation group,
   left in its low word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). Returns the animation loader's address (the original's A4). */
uint32_t old_claw::normal_start(uint32_t &group_word, uint32_t &loader_facing)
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
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A normal's animation: at its end back to neutral; with the chain allowed, on a frame with its mark the
   attack button (my.attack_button_bit) newly pressed chains into the normal again (when the stand checks
   pass: the opponent's last hit cleared, the far or near step by the reach, with its sound and animation),
   or else (for button bit 8 the punches dropped from curr_input first) the neutral pose's handler
   (neutral_handlers) runs; otherwise the animation advances. 'frame_word' the frame word, the button bit, the x gap
   and the animation group in turn (the original's D1). 'throw_reach' the throw reach word, handed through (the
   original's D4). */
void old_claw::normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->old_claw.chain_allowed == 0u) ? 22 : 20);
	if (player->old_claw.chain_allowed == 0u)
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
	const uint32_t newly_pressed = (uint16_t)~(uint32_t)player->prev_input & player->curr_input;
	set_low_byte(frame_word, player->old_claw.attack_button_bit);
	const uint32_t button = shl32(1u, (int)(frame_word & 0x1Fu));
	cycles((newly_pressed & button) == 0u ? 56 : 54);
	if ((newly_pressed & button) == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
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
		uint8_t action_step = player->old_claw.near_action_step;
		set_low_word(frame_word, player->x_gap);
		const uint16_t far_range = (((uint32_t)player->old_claw.far_range_high << 8u) | player->old_claw.far_range_low);
		cycles((uint16_t)frame_word < far_range ? 90 : 88);
		if (far_range <= (uint16_t)frame_word)
		{
			action_step = player->old_claw.far_action_step;
			cycles(12);
		}
		player->action_step = action_step;
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(50);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(frame_word, player->old_claw.normal_anim_group);
		cycles(34);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->old_claw.attack_button_bit != 8u) ? 26 : 24);
	if (player->old_claw.attack_button_bit == 8u)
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

/* The standing throw by its substate (0x0A316E): its start, the slam, its end. 'step_x2' the action step doubled,
   its high byte kept in the substate's index (the original's D0). 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). 'frames_left' the frames left word, handed through (the original's D3). 'throw_reach'
   the throw reach word, handed through (the original's D4). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void old_claw::throw_step(uint16_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, old_claw_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		old_claw(p_player).throw_start(dispatch_word, loader_facing, frames_left, anim_loader);
		return;
	case THROW_HIT:
		old_claw(p_player).throw_hit(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_RECOVER:
	{
		uint32_t anim_record = 0;
		recover_to_neutral(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	}
	default:
		invalid_jump(old_claw_throw_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The standing throw's start: steps the substate on and sets the throw's animation (0x44 by its step), with his
   voice. 'sound_id' the sound request's id word (the original's D1). 'loader_facing' the facing byte the animation
   loader may leave (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void old_claw::throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_group = 0x44u;
	uint32_t anim_index = player->action_step;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The standing throw's slam: until a frame with its mark the animation advances; then the substate steps on
   and the throw's damage lands (reaction 2, 0xB, pushed 0x40 his way) with the camera shake. 'hit_facing' the
   frame word, then his facing for the hit (the original's D1). 'hit_class' the hit's class word (the original's D2).
   'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the hit's x push, toward his
   facing (the original's D4). 'effect_object' the hit effect's object (the original's A4). */
void old_claw::throw_hit(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, hit_facing, ignored);
		return;
	}
	player->substate += 2u;
	hit_facing = player->facing;
	set_low_word(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFC0u);
	cycles((player->facing == FACING_LEFT) ? 78 : 76);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(38);
	hit_apply_damage(2u, 0u, 0x1180050u, hit_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(ignored, effect_object);
}

/* The end of a throw or of an Izuna Drop (the original has it twice): until the frame word's high byte is set
   the animation advances; then the facing is latched and he goes back to neutral. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'loader_facing' the facing byte, cleared for the return to
   neutral (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_claw::recover_to_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((frame_high == 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->facing_latch = p_player->facing;
	cycles(30);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The crouching normal by its action step: the punches' (ATTACK_PUNCH, 0x0A31F2) by their substate; the kicks'
   (0x0A3206) the same but the heavy one, the slide (SLIDE_KICK). 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). */
void old_claw::normal_crouch(uint32_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	cycles((p_player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (p_player->action_phase == ATTACK_PUNCH)
	{
		set_low_word(dispatch_word, old_claw_normal_crouch_table[(int16_t)step_x2 / 2]);
		cycles(44);
		switch ((uint32_t)(int16_t)step_x2)
		{
		case 0:
		case 2:
		case 4:
			break;
		default:
			invalid_jump(old_claw_normal_crouch_table_ADDRESS + (int16_t)dispatch_word);
		}
		normal_by_substate(step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	}
	set_low_word(dispatch_word, old_claw_normal_crouch_table_2[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0:
	case 2:
		normal_by_substate(step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * SLIDE_KICK:
		crouch_slide((uint16_t)step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_normal_crouch_table_2_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The crouching heavy kick, a slide, by its substate (0x0A3218): its start, its animation, the brake, its
   end. 'step_x2' the action step doubled, its high byte kept in the substate's index (the original's D0).
   'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1). */
void old_claw::crouch_slide(uint16_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, old_claw_crouch_slide_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		old_claw(p_player).crouch_slide_start(dispatch_word, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_ANIMATE:
		dispatch_word = old_claw(p_player).crouch_slide_animate(dispatch_word);
		return;
	case SLIDE_BRAKE:
		friction_heading_advance(p_player);    /* (the original has its own copy) */
		return;
	case SLIDE_RECOVER:
	{
		uint32_t anim_record = 0;
		advance_or_return_neutral_copy(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	}
	default:
		invalid_jump(old_claw_crouch_slide_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and slides his way (x 0xE00 slowing by 0x100), with the slide's animation (0x4A by
   its step) and its sound on the opponent's side. 'sound_id' the sound request's id word (the original's D1).
   'third' the sound request's third longword (0xC0 in its low word) (the original's D3). */
void old_claw::crouch_slide_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->vel_y = 0;
	player->accel_y = 0;
	player->vel_x = 0xE00;
	player->accel_x = 0x100;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x4Au;
	uint32_t anim_index = player->action_step;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	const uint8_t side = player->facing ^ 1u;
	sound_id = 0x1A30195u;
	set_low_word(third, 0xC0u);
	cycles(50);
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
}

/* Until a frame with its mark the animation advances; then the substate steps on. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). */
uint32_t old_claw::crouch_slide_animate(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return frame_word;
	}
	player->substate += 2u;
	cycles(32);
	return frame_word;
}

/* The air throw by its substate (0x0A32B4): the hold (the shared C's step at the frame's mark), the slam, the
   landing. 'mode' the action mode, its high byte kept in the substate's index (the original's D0). 'dispatch_word'
   the dispatch table's word, then what the handler it runs leaves (the original's D1). 'loader_facing' the facing
   byte the animation loader may leave (the original's D2). 'throw_reach' the throw reach word, the hit's damage on
   the slam (the original's D4). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void old_claw::air_throw(uint16_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, old_claw_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_HOLD:
		dispatch_word = anim::advance_step_at_frame_zero_keep_frame_word(dispatch_word, p_player);    /* (the original has its own copy) */
		return;
	case AIR_THROW_SLAM:
		old_claw(p_player).air_throw_slam(dispatch_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		air_throw_land(dispatch_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_air_throw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The air throw's slam: on a frame with its mark, or on landing (with the landing's animation, 0x54 1, and
   sound), the substate steps on and the throw's hit lands (reaction 0xC, 0xB); otherwise friction and the
   animation. 'hit_facing' the frame word, the landing's animation group, then his facing for the hit (the original's
   D1). 'hit_class' the facing byte the animation loader may leave, then the hit's class word (the original's D2).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void old_claw::air_throw_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		bool in_air = false;
		cycles(18);
		apply_friction(player);
		cycles(18);
		{ uint32_t scratch = 0, unused = 0; floor_clamp(player, unused, hit_facing, in_air); }
		cycles((!in_air) ? 10 : 8);
		if (in_air)
		{
			cycles(10);
			anim::advance(player, hit_facing, ignored);
			return;
		}
		player->air_state = 0u;
		player->ai_defense_flag = 0u;
		uint32_t anim_index = 1u;
		set_low_word(hit_facing, 0x54u);
		cycles(62);
		bool negative = false;
		set_animation(player, anim_index, hit_facing, hit_class, ignored, anim_loader, negative);
		cycles(18);
		sound_req_pair(player, hit_facing, hit_class, third, anim_loader);
	}
	player->substate += 2u;
	set_low_byte(hit_facing, player->facing);
	set_low_word(hit_class, 0xBu);
	cycles(50);
	hit_apply(0xCu, hit_facing, hit_class, damage, ignored, anim_loader);
}

/* The air throw's landing: friction and the animation until the floor; there (with the landing's sound if still
   in the air) back to neutral. 'frame_word' the floor gap, then the frame word or the sound id, handed on to the
   neutral return (the original's D1). 'loader_facing' the facing byte, cleared for the return to neutral (the
   original's D2). 'third' the sound request's third longword, the neutral return's frames left (the original's
   D3). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void old_claw::air_throw_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool in_air = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
	cycles(in_air ? 10 : 8);
	if (in_air)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored_3);
		p_player = player;
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		cycles(18);
		sound_req_pair(player, frame_word, ignored_2, third, anim_loader);
	}
	player->ai_defense_flag = 0u;
	cycles(28);
	loader_facing = 0u;
	p_player = player;
	player_return_to_neutral(frame_word, loader_facing, third, throw_reach, ignored_3, anim_loader, p_player);
}

/* His special moves (player_states' row of the special move state, 0x0A3326): in the hit freeze notes the hit
   (my.special_hit_landed) and counts the freeze down; otherwise runs the move by my.special_id (0x0A3344).
   'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'anim_loader' the animation loader's address, handed back (the original's
   A4). */
void old_claw::special_move_state(uint16_t char_x4, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->old_claw.special_hit_landed = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter--;
		cycles(52);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_claw.special_id);
	set_low_word(dispatch_word, old_claw_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case ROLLING_CRYSTAL_FLASH:
		rolling_crystal_flash(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLYING_BARCELONA_ATTACK:
		flying_barcelona_attack(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SKY_HIGH_CLAW:
		sky_high_claw(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACK_FLIP_PUNCHES:
		back_flip_punches(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACK_FLIP_KICKS:
		back_flip_kicks(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_special_move_state_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The Rolling Crystal Flash by its substate (0x0A335A): its start, the leap, the landing (rolling on), its end
   (the shared C's animation or neutral by the frame's high byte). 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'third' the sound request's third longword (the original's
   D3). 'throw_reach' the throw reach word, handed through (the original's D4). 'anim_record' the animation record
   the advance goes on to (the original's A0). */
void old_claw::rolling_crystal_flash(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, old_claw_rolling_crystal_flash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ROLL_START:
		old_claw(p_player).rolling_crystal_flash_start(dispatch_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLL_LEAP:
		old_claw(p_player).rolling_crystal_flash_leap(dispatch_word, anim_record);
		return;
	case ROLL_LAND:
		old_claw(p_player).roll_land(dispatch_word, anim_record);
		return;
	case ROLL_RECOVER:
		anim::high_byte_zero_advance_or_neutral_b(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_claw_rolling_crystal_flash_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, the rolls by the strength's half (my.rolls_left) with the animation (0x56 by it),
   then the leap's step at once. 'group_word' the animation group (0x56), then the frame word (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void old_claw::rolling_crystal_flash_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t rolls_left = my.rolling_crystal_flash_strength >> 1;
	my.rolls_left = rolls_left;
	group_word = 0x56u;
	cycles(74);
	set_animation(player, rolls_left, group_word, loader_facing, anim_record, anim_loader, negative);
	rolling_crystal_flash_leap(group_word, anim_record);
}

/* On a frame without the mark the substate steps on and he leaps forward (in the air); the animation
   advances. 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void old_claw::rolling_crystal_flash_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		cycles(34);
		leap_start();
		player->air_state = 1u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A roll's landing (the same C as claw::roll_land, at its own addresses): on a frame with its mark, or on the
   floor after friction, the substate steps on, back to ROLL_LEAP while rolls are left, on the ground; the
   animation advances. 'frame_word' the frame word the animation's advance leaves, or the floor gap (the original's
   D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_claw::roll_land(uint32_t &frame_word, uint32_t &anim_record)
{
	bool step_on = (uint8_t)player->anim_frame != 0u;
	cycles(step_on ? 22 : 20);
	if (!step_on)
	{
		bool in_air = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		apply_friction(player);
		cycles(18);
		floor_clamp(player, ignored, frame_word, in_air);
		cycles(in_air ? 10 : 8);
		step_on = !in_air;
	}
	if (step_on)
	{
		player->substate += 2u;
		const uint8_t rolls_left = my.rolls_left - 1u;
		my.rolls_left = rolls_left;
		cycles((int8_t)rolls_left < 0 ? 42 : 40);
		if ((int8_t)rolls_left >= 0)
		{
			player->substate = ROLL_LEAP;
			cycles(16);
		}
		player->pos_y = stage_ground_y;
		player->air_state = 0u;
		cycles(36);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A leap forward (x 0x500, y 0x800 falling by 0x100) toward his facing (the same C as claw::leap_start, at its
   own addresses). */
void old_claw::leap_start(void)
{
	player->vel_x = 0x500;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x100;
	cycles((player->facing != FACING_LEFT) ? 86 : 84);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The Flying Barcelona Attack by its substate (0x0A3400): the jump to the wall, the flight from it, the
   Izuna Drop. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void old_claw::flying_barcelona_attack(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(dispatch_word, old_claw_flying_barcelona_attack_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case BARCELONA_JUMP:
		barcelona_jump(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BARCELONA_FLIGHT:
		barcelona_flight(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BARCELONA_IZUNA_DROP:
		izuna_drop(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_flying_barcelona_attack_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The jump to the wall by its variant (0x0A3412; the Sky High Claw's too): its start, the jump, reaching
   the wall, clinging to it. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves
   (the original's D1). */
void old_claw::barcelona_jump(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(dispatch_word, old_claw_barcelona_jump_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case JUMP_START:
		anim_loader = old_claw(p_player).barcelona_jump_start(dispatch_word, loader_facing, frames_left, anim_record);
		return;
	case JUMP_TO_WALL:
		old_claw(p_player).barcelona_jump_to_wall(dispatch_word, loader_facing, frames_left, anim_record);
		return;
	case JUMP_WALL:
		barcelona_wall_reach(dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case JUMP_CLING:
		old_claw(p_player).barcelona_cling();
		return;
	default:
		invalid_jump(old_claw_barcelona_jump_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* JUMP_START: steps the variant on with the jump's animation (0x58 0, the Sky High Claw's 7), then the
   jump's step at once. 'frame_word' the animation group (0x58), then the frame word the advance leaves (the
   original's D1).
   'frames_left' the flight's frame count the jump to the wall leaves (the original's D3). */
uint32_t old_claw::barcelona_jump_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	uint32_t anim_index = 0u;
	const uint8_t special_id = my.special_id;
	cycles((special_id != SKY_HIGH_CLAW) ? 46 : 44);
	if (special_id == SKY_HIGH_CLAW)
	{
		anim_index = 7u;
		cycles(4);
	}
	set_low_word(frame_word, 0x58u);
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	barcelona_jump_to_wall(frame_word, loader_facing, frames_left, anim_record);
	return anim_loader;
}

/* JUMP_TO_WALL: until a frame without the mark the animation advances; then the variant steps on and he
   jumps (in the air) toward a wall in 0x14 frames: the stick's side's (left: the screen's left edge,
   right: 0x180 on), without the stick the farther one, up to 0x80 under the screen's top (0x80 more,
   rising, slowing by 0x30), facing his way. 'speed_x' the frame word the animation advance leaves, or the x
   velocity to the wall (the original's D1). 'speed_y' the y speed toward the wall's height, left behind (the
   original's D2). 'frames_left' the flight's frame count, left behind (the original's D3). */
void old_claw::barcelona_jump_to_wall(uint32_t &speed_x, uint32_t &speed_y, uint32_t &frames_left, uint32_t &anim_record)
{
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark != 0u) ? 22 : 24);
	if (frame_mark != 0u)
	{
		cycles(10);
		anim::advance(player, speed_x, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->air_state = 1u;
	const uint16_t side = player->curr_input & SIDES;
	const uint8_t stick = (uint8_t)side;
	cycles((side != 0u) ? 62 : 60);
	if (side != 0u)
	{
		speed_x = screen_x;
		cycles((stick & LEFT) != 0u ? 32 : 30);
		if ((stick & LEFT) == 0u)
		{
			speed_x = (uint16_t)(speed_x + 0x180u);
			cycles(8);
		}
	}
	else
	{
		speed_x = screen_x;
		const uint16_t from_left = (uint16_t)(player->pos_x - speed_x);
		cycles((from_left < 0xC0u) ? 46 : 44);
		if (from_left >= 0xC0u)
		{
			speed_x = (uint16_t)(speed_x + 0x180u);
			cycles(18);
		}
	}
	speed_x = (uint32_t)(int16_t)(speed_x - player->pos_x) << 8;
	cycles(divs_cycles(speed_x, 0x14u));
	speed_x = m68k_divs(speed_x, 0x14u);
	cycles(52);
	player->vel_x = speed_x;
	frames_left = 0x14u;
	speed_y = (uint32_t)(int16_t)(screen_y + 0x80u - player->pos_y) << 8;
	cycles(divs_cycles(speed_y, 0x14u));
	speed_y = m68k_divs(speed_y, 0x14u);
	cycles(84);
	player->vel_y = speed_y;
	player->accel_x = 0;
	player->accel_y = 0x30;
	player->vel_y += 0x80u;
	player->facing = FACING_LEFT;
	const uint16_t vel_x = player->vel_x;
	cycles((int16_t)vel_x < 0 ? 102 : 100);
	if ((int16_t)vel_x >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, speed_x, anim_record);
}

/* JUMP_WALL: falling onto the floor back to neutral; under 0x40 high or off the wall the animation
   advances; at the wall the variant steps on to cling for 4 frames with its animation (0x50 0, the Sky
   High Claw's 1). 'frame_word' the floor gap or the frame word the animation advance leaves, then the animation
   group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_claw::barcelona_wall_reach(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool in_air = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
		cycles(in_air ? 10 : 12);
		if (!in_air)
		{
			cycles(10);
			p_player = player;
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y < 0x40u) ? 26 : 24);
	if (pos_y < 0x40u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	const uint8_t cornered = player->cornered_flag;
	cycles((cornered == 0u) ? 22 : 20);
	if (cornered == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->state_variant += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x400u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 0u;
	const uint8_t special_id = player->old_claw.special_id;
	cycles((special_id != SKY_HIGH_CLAW) ? 70 : 68);
	if (special_id == SKY_HIGH_CLAW)
	{
		anim_index = 1u;
		cycles(8);
	}
	cycles(10);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	p_player = player;
}

/* JUMP_CLING (the same C as claw::barcelona_cling, at its own addresses): counts the frames down
   (speed_select_timer's high byte); at their end the substate steps on to the flight, its variant cleared,
   with the attack flag. */
void old_claw::barcelona_cling(void)
{
	const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((frames - 1u & 0xFFu) << 8u);
	cycles((frames != 1u) ? 26 : 24);
	if (frames == 1u)
	{
		player->substate += 2u;
		player->state_variant = 0u;
		player->attack_flag = 1u;
		cycles(48);
	}
	cycles(16);
}

/* The flight from the wall by its variant (0x0A3530): the aim, the glide (the claw's swipe or the Izuna
   Drop's grab), the fall after the swipe, the bounce off the floor (the shared C's step at the frame's
   mark), the landing. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). 'frames_left' the third register the helpers below leave (the original's D3). */
void old_claw::barcelona_flight(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(dispatch_word, old_claw_barcelona_flight_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case FLIGHT_AIM:
		old_claw(p_player).barcelona_aim(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_GLIDE:
		old_claw(p_player).barcelona_glide(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case FLIGHT_SWIPE:
		old_claw(p_player).barcelona_swipe_fall(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_BOUNCE:
		anim::advance_step_variant_at_frame_zero(p_player, dispatch_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLIGHT_LAND:
		barcelona_land(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_barcelona_flight_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* FLIGHT_AIM: steps the variant on and flies from the wall at the opponent in 0x28 frames (0x8C0 more
   rising, slowing by 0x70), facing his way, with the flight's voice (0x8B, player 2's 0x161, panned by
   his place) and animation (0x58 1). The facing's test has nothing in it but its cycles (the original's).
   'group_word' the word kept across the sound request, then the animation group (the original's D1). 'sound_pan' the
   sound request's pan, then the facing byte the animation loader leaves (the original's D2). 'third' the flight's
   frame count, then the sound request's third longword (the original's D3). */
void old_claw::barcelona_aim(uint32_t &group_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->state_variant += 2u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	uint32_t vel_x = (uint32_t)(int16_t)(opponent->pos_x - player->pos_x) << 8;
	cycles(divs_cycles(vel_x, 0x28u));
	vel_x = m68k_divs(vel_x, 0x28u);
	cycles(92);
	player->vel_x = vel_x;
	third = 0x28u;
	uint32_t vel_y = (uint32_t)(int16_t)(opponent->pos_y - player->pos_y) << 8;
	cycles(divs_cycles(vel_y, 0x28u));
	vel_y = m68k_divs(vel_y, 0x28u);
	cycles(76);
	player->vel_y = vel_y;
	player->accel_x = 0;
	player->accel_y = 0x70;
	player->vel_y += 0x8C0u;
	player->facing = FACING_LEFT;
	const uint16_t vel_x_now = player->vel_x;
	cycles((int16_t)vel_x_now < 0 ? 102 : 100);
	if ((int16_t)vel_x_now >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(18);
	sound_req_save(vel_x, vel_y, third, 0u, address_of(opponent));
	uint16_t sound_id = 0x8Bu;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 34 : 32);
	if (index != PLAYER_1)
	{
		sound_id = 0x161u;
		cycles(8);
	}
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 34 : 32);
	if (facing != FACING_LEFT)
		cycles(12);
	cycles(18);
	sound_pan = sound_pan_from_x(address_of(player));
	sound_pan |= 0x20u;
	third = 0xB00210u;
	cycles(38);
	sound_req_post(sound_id, sound_pan, third, address_of(opponent));
	cycles(18);
	sound_request_restore(group_word, sound_pan, third, ignored, ignored_2);
	set_low_word(group_word, 0x58u);
	uint32_t anim_index = 1u;
	cycles(22);
	set_animation(player, anim_index, group_word, sound_pan, anim_record, anim_loader, negative);
}

/* FLIGHT_GLIDE: without a punch he drifts by the stick, with friction, and on the floor bounces off it
   (FLIGHT_SWIPE, then hop_start steps it on to FLIGHT_BOUNCE); with a punch (0x10 light, 0x20 medium:
   strength 0, 1 or 2) counted, the stick alone, or a missed grab, swipe the claw (the variant on,
   animation 0x58 by the strength, 2 on, facing right when flying left); with the stick, a grab
   (throw_attempt_air_ok) taken is the Izuna Drop (the substate on, its variant cleared), throw immune. 'work' the
   punch mask, the floor gap or the frame word, then the strength handed back (the original's D1). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void old_claw::barcelona_glide(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0, pressed = 0;

	set_low_word(work, PUNCHES);
	cycles(26);
	input_edge((uint16_t)work, pressed, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(18);
		walk_by_stick();
		cycles(18);
		apply_friction(player);
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, zero); }
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			/* hop_start steps it on to the bounce */
			player->state_variant = FLIGHT_SWIPE;
			cycles(26);
			hop_start(work, loader_facing, third, anim_record, anim_loader);
			return;
		}
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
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
	attacks_started++;
	my.flying_barcelona_attack_strength = strength;
	const uint16_t stick = player->curr_input & 0xFu;
	cycles((stick == 0u) ? 58 : 56);
	if (stick != 0u)
	{
		uint32_t throw_move = 2u;
		cycles(22);
		strength = throw_attempt_air_ok(throw_move, loader_facing, third, throw_reach, anim_record, anim_loader, zero, negative);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->throw_immune = 1u;
			player->state_variant = IZUNA_GRAB;
			cycles(64);
			work = strength;
			return;
		}
	}
	player->state_variant += 2u;
	uint32_t anim_index = (uint8_t)(my.flying_barcelona_attack_strength + 2u);
	set_low_word(strength, 0x58u);
	player->facing = FACING_LEFT;
	cycles((int16_t)player->vel_x >= 0 ? 78 : 76);
	if ((int16_t)player->vel_x < 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	set_animation(player, anim_index, strength, loader_facing, anim_record, anim_loader, negative);
	work = strength;
}

/* FLIGHT_SWIPE: after the swipe he drifts by the stick, with friction, and on the floor bounces off it
   (hop_start); otherwise the animation advances. 'frame_word' the floor gap or the frame word the animation advance
   leaves (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way
   (the original's D2). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_claw::barcelona_swipe_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool in_air = false;
	uint32_t ignored = 0;

	cycles(18);
	walk_by_stick();
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
	cycles((!in_air) ? 10 : 8);
	if (!in_air)
	{
		hop_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The bounce off the floor (the same C as claw::hop_start, at its own addresses): the landing's sound, the
   variant on, facing the opponent, a hop away (0x300 across, 0x800 up falling by 0x200) with animation
   0x58 5. 'group_word' the sound request's first word, then the animation group (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void old_claw::hop_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	sound_req_pair(player, group_word, loader_facing, third, anim_loader);
	player->state_variant += 2u;
	const uint16_t opponent_x = mem_read16((int16_t)player->opponent + 6u);
	player->facing = FACING_LEFT;
	const uint16_t own_x = player->pos_x;
	cycles((opponent_x < own_x) ? 78 : 76);
	if (own_x <= opponent_x)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	player->vel_x = 0x300;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x200;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 86 : 84);
	if (facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	set_low_word(group_word, 0x58u);
	cycles(22);
	anim_loader = set_animation_reset(5u, player, group_word, loader_facing, anim_record);
}

/* FLIGHT_LAND (the same C as honda's oicho_throw_land_recover, at its own addresses): friction;
   falling onto the floor back to neutral (player_return_to_neutral, with a D2 of 0); otherwise the
   animation advances. 'frame_word' the floor gap or the frame word the animation advance leaves (the original's D1).
   'loader_facing' the sound pan, cleared for the neutral return (the original's D2). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void old_claw::barcelona_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool in_air = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(p_player);
	const uint16_t vel_y = p_player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, in_air); }
		cycles(in_air ? 10 : 12);
		if (!in_air)
		{
			cycles(12);
			loader_facing = 0u;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* Moves 4 pixels by the stick: left or right (the same C as claw::walk_by_stick, at its own addresses). */
void old_claw::walk_by_stick(void)
{
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & LEFT) != 0u ? 32 : 30);
	if ((curr_input & LEFT) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x40000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(48);
		return;
	}
	cycles((curr_input & RIGHT) != 0u ? 20 : 18);
	if ((curr_input & RIGHT) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x40000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(48);
		return;
	}
	cycles(16);
}

/* The Izuna Drop by its variant (0x0A3718): the grab, the hop off the ground, the rise (the shared C), the
   hang in the air, the slam, its end. 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the
   way (the original's D2). 'frames_left' the third register the helpers below leave (the original's D3). */
void old_claw::izuna_drop(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(dispatch_word, old_claw_izuna_drop_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case IZUNA_GRAB:
		old_claw(p_player).izuna_grab(dispatch_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case IZUNA_HOP:
		old_claw(p_player).izuna_hop(dispatch_word, anim_record);
		return;
	case IZUNA_RISE:
		friction_variant_and_advance(p_player, dispatch_word, anim_record);    /* (the original has its own copy) */
		return;
	case IZUNA_HANG:
		old_claw(p_player).izuna_hang(dispatch_word, anim_record);
		return;
	case IZUNA_SLAM:
		old_claw(p_player).izuna_slam(dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case IZUNA_RECOVER:
		recover_to_neutral(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(old_claw_izuna_drop_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* IZUNA_GRAB: to the hang (IZUNA_HANG) facing by the stick (left, or right), without it by his place
   against the stray word below his record (0xC0 on); under 0x40 high instead on the ground to the hop
   (IZUNA_HOP: 0x10 across his way, 0x600 up falling by 0x80, for 8 frames); its animation (0x58 6) with
   his voice (0x8C). The stray word is read 0x7400 below his record, PLAYER(address_of(player) -
   0x7400u)->stray_x, as the original does (claw.cpp's has it too). 'sound_id' the sound request's first word (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void old_claw::izuna_grab(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->state_variant = IZUNA_HANG;
	player->facing = FACING_LEFT;
	const uint16_t side = player->curr_input & SIDES;
	const uint8_t stick = (uint8_t)side;
	cycles((side != 0u) ? 62 : 60);
	if (side != 0u)
	{
		cycles((stick & LEFT) != 0u ? 20 : 18);
		if ((stick & LEFT) == 0u)
		{
			player->facing = FACING_RIGHT;
			cycles(16);
		}
	}
	else
	{
		const uint16_t from_stray = (uint16_t)(player->pos_x - PLAYER(address_of(player) - 0x7400u)->stray_x);
		cycles((from_stray < 0xC0u) ? 42 : 40);
		if (from_stray >= 0xC0u)
		{
			player->facing = FACING_RIGHT;
			cycles(26);
		}
	}
	player->facing_latch = player->facing;
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y >= 0x40u) ? 46 : 44);
	if (pos_y < 0x40u)
	{
		player->pos_y = stage_ground_y;
		player->state_variant = IZUNA_HOP;
		player->vel_x = 0x10;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
		const uint8_t facing = player->facing;
		cycles((int8_t)facing < 0 ? 138 : 136);
		if ((int8_t)facing >= 0)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	uint32_t anim_group = 0x58u;
	uint32_t anim_index = 6u;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* IZUNA_HOP (as claw::izuna_hop, at its own addresses): counts the frames down (speed_select_timer's high
   byte); at their end the variant steps on to the rise, and its step (the shared C) at once. 'frame_word' the frame
   word of the record the animation left (the original's D1). 'anim_record' the animation record it went on to (the
   original's A0). */
void old_claw::izuna_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((frames - 1u & 0xFFu) << 8u);
	cycles((frames == 1u) ? 26 : 24);
	if (frames == 1u)
	{
		player->state_variant += 2u;
		cycles(16);
		friction_variant_and_advance(player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	}
	cycles(16);
}

/* IZUNA_HANG: still (falling by 0x80); until a frame with its mark the animation advances, then the
   variant steps on. 'frame_word' the frame word of the record the animation left (the original's D1). 'anim_record'
   the animation record it went on to (the original's A0). */
void old_claw::izuna_hang(uint32_t &frame_word, uint32_t &anim_record)
{
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x80;
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark == 0u) ? 86 : 84);
	if (frame_mark == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	cycles(32);
}

/* IZUNA_SLAM (the same C as claw::izuna_slam, at its own addresses): until the floor,
   friction; there the variant steps on, on the ground, and the throw's damage lands (reaction 2, 0x8C,
   pushed 0x40 his way) with the camera shake. 'hit_facing' the floor gap, then his facing for the hit (the
   original's D1). 'hit_class' the hit's class word (the original's D2). 'effect_variant' the hit effect's variant
   byte (the original's D3). 'offset_x' the hit's x push, toward his facing (the original's D4). 'anim_record' what
   the hit helpers leave, handed to the dust spawn (the original's A0). 'anim_loader' the hit effect's object (the
   original's A4). */
void old_claw::izuna_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool in_air = false;
	uint32_t ignored = 0;

	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, hit_facing, in_air); }
	cycles(in_air ? 10 : 8);
	if (in_air)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	player->state_variant += 2u;
	player->pos_y = stage_ground_y;
	hit_facing = player->facing;
	set_low_word(hit_class, 0x8Cu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFC0u);
	cycles((player->facing == FACING_LEFT) ? 118 : 116);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	hit_apply_damage(2u, 0u, 0x1180050u, hit_facing, hit_class, effect_variant, offset_x, anim_record, anim_loader);
	cycles(12);
	camera_shake_spawn_8_frames(anim_record, anim_loader);
}

/* The Sky High Claw by its substate (0x0A3858): the jump to the wall (the Flying Barcelona's), the dive
   from it. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's
   D1). */
void old_claw::sky_high_claw(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(dispatch_word, old_claw_sky_high_claw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case SKY_JUMP:
		barcelona_jump(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SKY_DIVE:
		sky_high_claw_dive(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_claw_sky_high_claw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The dive from the wall by its variant (0x0A3868): the launch, the flight, the landing, its end (the
   shared C's animation or neutral). 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_claw::sky_high_claw_dive(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(dispatch_word, old_claw_sky_high_claw_dive_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)variant)
	{
	case DIVE_LAUNCH:
		anim_loader = old_claw(p_player).sky_high_claw_launch(variant, dispatch_word, loader_facing, anim_record);
		return;
	case DIVE_FLY:
		old_claw(p_player).sky_high_claw_flight(variant, dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DIVE_LAND:
		old_claw(p_player).dive_land(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DIVE_RECOVER:
		anim::advance_or_neutral(dispatch_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_claw_sky_high_claw_dive_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* DIVE_LAUNCH: steps the variant on, the hit landed and the follow-up cleared, turned about 0x20 higher,
   diving by his strength (the tables old_claw_sky_high_claw_sub_2_anim_start_*: speeds and accelerations
   across and up) with animation 0x5A 0. 'group_word' the animation group started, in its low word (the original's
   D1). */
uint32_t old_claw::sky_high_claw_launch(uint16_t variant, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	my.special_hit_landed = 0u;
	player->facing ^= 1u;
	player->pos_y += 0x20u;
	my.follow_up_taken = 0u;
	uint16_t strength_x4 = (uint16_t)((variant & ~0xFFu) | my.sky_high_claw_strength);
	strength_x4 = (uint16_t)((uint32_t)strength_x4 << 2);
	player->vel_x = old_claw_sky_high_claw_sub_2_anim_start_vel_x[(int16_t)strength_x4 / 2];
	player->vel_y = old_claw_sky_high_claw_sub_2_anim_start_vel_y[(int16_t)strength_x4 / 2];
	player->accel_x = old_claw_sky_high_claw_sub_2_anim_start_accel_x[(int16_t)strength_x4 / 2];
	player->accel_y = old_claw_sky_high_claw_sub_2_anim_start_accel_y[(int16_t)strength_x4 / 2];
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x5Au;
	cycles(220);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* DIVE_FLY: level off at the strength's height (old_claw_sky_high_claw_flight_data); the punch
   follow-up; friction (his way); then to the landing (DIVE_LAND, falling by 0x48) on a hit (bouncing back,
   0x100 across, 0x600 up, animation 4), on a push or against the wall (stopped, animation 6), or slowed
   under 0x500 (0x300 across his way, animation 4). 'work' the dive's floor height, the follow-up's word, the wall
   flags, then the animation group (the original's D1). 'third' the sound request's third longword (the original's
   D3). */
void old_claw::sky_high_claw_flight(uint16_t variant, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	work = (work & ~0xFFFFu) | old_claw_sky_high_claw_flight_data[(int16_t)((variant & ~0xFFu) | my.sky_high_claw_strength) / 2];
	const uint16_t pos_y = player->pos_y;
	cycles((int16_t)work < (int16_t)pos_y ? 48 : 46);
	if ((int16_t)pos_y <= (int16_t)work)
	{
		player->vel_y = 0;
		player->accel_y = 0;
		cycles(32);
	}
	cycles(18);
	sky_high_claw_follow_up(work, loader_facing, third, anim_record, anim_loader);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 22 : 20);
	if (facing != FACING_LEFT)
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
	const uint8_t hit_landed = my.special_hit_landed;
	cycles((hit_landed != 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0x100;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		const uint8_t facing_now = player->facing;
		cycles((facing_now == FACING_LEFT) ? 102 : 100);
		if (facing_now != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		set_low_word(work, 0x5Au);
		uint32_t anim_index = 4u;
		cycles(22);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	const uint16_t pushed = collision_push_flag;
	cycles((pushed != 0u) ? 22 : 20);
	if (pushed != 0u)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x48;
		set_low_word(work, 0x5Au);
		uint32_t anim_index = 6u;
		cycles(102);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	work = (work & ~0xFFu) | player->cornered_flag;
	work = work | player->wall_contact;
	const uint8_t at_wall = work & (player->facing + 1u);
	work = (work & ~0xFFu) | at_wall;
	cycles((at_wall != 0u) ? 54 : 52);
	if (at_wall != 0u)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x48;
		set_low_word(work, 0x5Au);
		uint32_t anim_index = 6u;
		cycles(102);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	const uint16_t vel_x = player->vel_x;
	cycles((int16_t)vel_x < 0x500 ? 26 : 24);
	if ((int16_t)vel_x < 0x500)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0x300;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x48;
		const uint8_t facing_now = player->facing;
		cycles((facing_now != FACING_LEFT) ? 102 : 100);
		if (facing_now == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		set_low_word(work, 0x5Au);
		uint32_t anim_index = 4u;
		cycles(22);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(16);
}

/* DIVE_LAND (the same C as claw::dive_land, at its own addresses): friction; on the
   floor the variant steps on to DIVE_RECOVER (on the ground) with animation 0x5A 5, its next frame and the
   landing's sound; otherwise the animation advances. 'frame_word' the floor gap or the frame word, then the
   animation group and the sound request's first word (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void old_claw::dive_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool in_air = false, negative = false;
	uint32_t new_loader = 0, ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
	cycles((!in_air) ? 10 : 12);
	if (in_air)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant = DIVE_RECOVER;
	player->air_state = 0u;
	set_low_word(frame_word, 0x5Au);
	uint32_t anim_index = 5u;
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	anim_loader = new_loader;
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
}

/* The Sky High Claw's follow-up (the same C as claw::sky_high_claw_follow_up, at its own addresses): once
   taken the animation advances; otherwise a punch newly pressed takes it, with its animation (0x5A, by
   the strength's half, 1 on) and voice. 'frame_word' the frame word or the punch mask, then the animation group (the
   original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation record
   the advance goes on to (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void old_claw::sky_high_claw_follow_up(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool none = false, negative = false;
	uint32_t new_loader = 0, ignored = 0;

	const uint8_t taken = my.follow_up_taken;
	cycles((taken != 0u) ? 22 : 20);
	if (taken != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	set_low_word(frame_word, PUNCHES);
	cycles(26);
	input_edge((uint16_t)frame_word, ignored, none);
	cycles(none ? 10 : 8);
	if (none)
	{
		cycles(16);
		return;
	}
	my.follow_up_taken = 1u;
	uint32_t anim_index = (uint16_t)((my.sky_high_claw_strength >> 1) + 1u);
	set_low_word(frame_word, 0x5Au);
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	const uint8_t sound_variant = my.sky_high_claw_strength;
	cycles(22);
	anim_loader = new_loader;
	sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
}

/* The back flip by its substate (0x0A3A40): its start, the takeoff, the flip, the landing, the hop, the
   hop's landing, its end (the shared C's animation or neutral). 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to
   (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_claw::back_flip_punches(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(dispatch_word, old_claw_back_flip_punches_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case BACK_FLIP_START:
		anim_loader = old_claw(p_player).back_flip_punches_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case BACK_FLIP_TAKEOFF:
		old_claw(p_player).back_flip_takeoff(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case BACK_FLIP_AIR:
		old_claw(p_player).back_flip_air(dispatch_word, anim_record);
		return;
	case BACK_FLIP_LAND:
		old_claw(p_player).back_flip_land(dispatch_word, sound_pan, third, anim_loader);
		return;
	case BACK_FLIP_HOP:
		old_claw(p_player).back_flip_hop(dispatch_word, anim_record);
		return;
	case BACK_FLIP_HOP_LAND:
		old_claw(p_player).back_flip_hop_land(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case BACK_FLIP_RECOVER:
		advance_or_return_neutral_copy(dispatch_word, sound_pan, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_claw_back_flip_punches_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* BACK_FLIP_START: steps the substate on and flips back (0x300 across away from his facing, 0xA00 up
   falling by 0xA0) with animation 0x42 0, then the takeoff's step at once. 'group_word' the animation group,
   then the word the takeoff leaves (the original's D1). */
uint32_t old_claw::back_flip_punches_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->vel_x = 0x300;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 54 : 52);
	if (facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0xA0;
	set_low_word(group_word, 0x42u);
	cycles(74);
	anim_loader = set_animation_reset(0u, player, group_word, loader_facing, anim_record);
	back_flip_takeoff(group_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* BACK_FLIP_TAKEOFF: the animation advances; on a frame without the mark the substate steps on with his
   voice (0x8C), then the flip's step at once. 'frame_word' the frame word the animation advance leaves, then the
   sound request's first word (the original's D1). */
void old_claw::back_flip_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark == 0u) ? 22 : 20);
	if (frame_mark == 0u)
	{
		player->substate += 2u;
		frame_word = 0x162008Cu;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		back_flip_air(frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* BACK_FLIP_AIR: the animation advances (its D1 dropped); on a frame with its mark the substate steps on;
   friction and the floor's clamp (ground_gap's low word its gap, the original's D1). */
void old_claw::back_flip_air(uint32_t &ground_gap, uint32_t &anim_record)
{
	bool in_air = false;
	uint32_t gap = 0, dropped_frame = 0, ignored = 0;

	cycles(18);
	anim::advance(player, dropped_frame, anim_record);
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark == 0u) ? 22 : 20);
	if (frame_mark != 0u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, gap, in_air); }
	cycles(16);
	set_low_word(ground_gap, gap);
}

/* BACK_FLIP_LAND: friction; on the floor the substate steps on, stopped up and down, with the landing's
   sound. 'ground_gap' the floor gap, then the sound request's first word kept across it (the original's D1). */
void old_claw::back_flip_land(uint32_t &ground_gap, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool in_air = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, in_air); }
	cycles(in_air ? 10 : 8);
	if (in_air)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0;
	cycles(42);
	sound_req_pair(player, ground_gap, sound_pan, third, kept_pointer);
}

/* BACK_FLIP_HOP (the same C as claw::back_flip_hop, at its own addresses): the animation
   advances; on its frame 2 the substate steps on and he hops (0x500 up) for 10 frames (the frame's mark
   cleared). 'frame_word' the frame word of the record the animation left (the original's D1). 'anim_record' the
   animation record it went on to (the original's A0). */
void old_claw::back_flip_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark != 2u) ? 26 : 24);
	if (frame_mark == 2u)
	{
		player->substate += 2u;
		player->vel_y = 0x500;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
		player->anim_frame &= 0xFF00u;
		cycles(64);
	}
	cycles(16);
}

/* BACK_FLIP_HOP_LAND (the same C as claw::back_flip_hop_land, at its own addresses): counts the
   frames down (speed_select_timer's high byte), friction; on the floor the substate steps on with the
   animation's next frame and the landing's sound; otherwise on a frame without the mark the animation
   advances. 'frame_word' the floor gap or the frame word the animation advance leaves (the original's D1). */
void old_claw::back_flip_hop_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool in_air = false;
	uint32_t ignored = 0;

	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)(player->speed_select_timer >> 8u) - 1u & 0xFFu) << 8u);
	cycles(38);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
	cycles((!in_air) ? 10 : 8);
	if (in_air)
	{
		const uint8_t frame_mark = (uint8_t)player->anim_frame;
		cycles((frame_mark != 0u) ? 22 : 20);
		if (frame_mark != 0u)
		{
			cycles(16);
			return;
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* The short back flip by its substate (0x0A3B2E): its start, the takeoff, the landing, its end (the
   shared C's animation or neutral). 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_claw::back_flip_kicks(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(dispatch_word, old_claw_back_flip_kicks_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORT_FLIP_START:
		kept_pointer = old_claw(p_player).back_flip_kicks_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case SHORT_FLIP_TAKEOFF:
		old_claw(p_player).short_flip_takeoff(dispatch_word, sound_pan, third, kept_pointer, anim_record);
		return;
	case SHORT_FLIP_LAND:
		old_claw(p_player).back_flip_kicks_land(dispatch_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHORT_FLIP_RECOVER:
		advance_or_return_neutral_copy(dispatch_word, sound_pan, third, throw_reach, kept_pointer, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_claw_back_flip_kicks_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* SHORT_FLIP_START: steps the substate on and flips back (0x1C0 across away from his facing, 0x8C0 up
   falling by 0xA0) with animation 0x42 1, then the takeoff's step at once. 'group_word' the animation group, then
   the word the takeoff leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
uint32_t old_claw::back_flip_kicks_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->vel_x = 0x1C0;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 54 : 52);
	if (facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x8C0;
	player->accel_x = 0;
	player->accel_y = 0xA0;
	set_low_word(group_word, 0x42u);
	uint32_t anim_index = 1u;
	cycles(78);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	short_flip_takeoff(group_word, loader_facing, third, anim_loader, anim_record);
	return anim_loader;
}

/* SHORT_FLIP_TAKEOFF (the same C as claw::short_flip_takeoff, at its own addresses): on a frame without the
   mark the substate steps on with the landing's sound; the animation advances. 'frame_word' the sound request's
   first word, then the frame word the animation advance leaves (the original's D1). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void old_claw::short_flip_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, uint32_t &anim_record)
{
	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark != 0u) ? 22 : 20);
	if (frame_mark == 0u)
	{
		player->substate += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* SHORT_FLIP_LAND: on a frame without the mark the animation advances; friction; on the floor the
   substate steps on with the landing's sound and the animation's next frame. 'frame_word' the floor gap or the frame
   word, the sound request's first word on landing (the original's D1). */
void old_claw::back_flip_kicks_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool in_air = false;
	uint32_t ignored = 0;

	const uint8_t frame_mark = (uint8_t)player->anim_frame;
	cycles((frame_mark != 0u) ? 22 : 20);
	if (frame_mark == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, in_air); }
	cycles(in_air ? 10 : 8);
	if (in_air)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	cycles(34);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}
