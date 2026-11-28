/**
 *    Name:        characters/claw.cpp
 *    Description: Vega's (the Claw's) own code: his normals' starts, his special moves' commands (Rolling
 *                 Crystal Flash, Flying Barcelona Attack, Sky High Claw, the back flips, Scarlet Terror,
 *                 the Rolling Izuna Drop), his normals, the moves themselves, and the computer's moves
 *                 when it plays him
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The player record's directions: curr_input's bits 1 right, 2 left, 4 down, 8 up; curr_input_facing's
 *    bits 1 back, 2 forward (by the side he faces), 4 down, 8 up. The buttons: 0x70 the punches (0x10
 *    light, 0x20 medium, 0x40 heavy), 0x700 the kicks (0x100, 0x200, 0x400).
 */
#include "game.h"

/* The standing normal's start (the I bank's row): with an attack button's edge, sets the standing action
   mode and picks the normal by the button (action_anim_sel) through the punches' (action_phase 0) or the
   kicks' (2) table, then counts the attack. p_zero set: no attack. 'picked_strength' the decoded strength, then the
   jump table's word and the sound request's id (the original's D1). */
void claw::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, claw_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(claw_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The crouching normal's start (the J bank's row): with an attack button's edge, counts the attack, sets
   the crouching action mode and its step by the button, with its sound. p_zero set: no attack. 'picked_strength' the
   decoded strength, then the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound
   request's kept pointer (the original's A4). */
void claw::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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

/* The jumping normal's start (the K bank's row): with an attack button's edge, counts the attack and sets
   the jumping action mode. A medium or heavy punch with the stick to a side, high enough in the air, tries
   the air throw (a normal attack of its own, facing the stick's side, animation group 0x54: p_negative
   set); otherwise the step by the button (three on for a jump with motion) with its animation (group
   0x4C, the kicks' 0x4E) and sound. p_zero set: no attack. 'anim_group' the decoded strength, then the animation
   group (0x54, 0x4C or 0x4E) (the original's D1). 'third' the sound request's third longword (the original's D3).
   'throw_reach' the throw reach word, handed through (the original's D4). */
void claw::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
			/* (the stick's right and left bits as read, curr_input) */
			const uint16_t sides = player->curr_input & 3u;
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
						const uint16_t side = player->curr_input & 3u;
						const uint8_t anim_index = (uint8_t)side;
						cycles((side == 0u) ? 46 : 44);
						if (side != 0u)
						{
							/* (right, curr_input's bit 1, faces right; left faces left) */
							player->facing = FACING_RIGHT;
							cycles((anim_index & 1u) != 0u ? 36 : 34);
							if ((anim_index & 1u) == 0u)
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

/* The special moves' commands (the H bank's row): clears the reversal's latch and steps each move's
   command, the Scarlet Terror's last (by my.scarlet_terror_motion_step, 0x090016). 'work' the working word: each
   command's jump offset or button mask, handed back (the original's D1). */
uint32_t claw::motion_driver(uint32_t work)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	work = rolling_izuna_drop_motion(work);
	cycles(18);
	work = sky_high_claw_motion(work);
	cycles(18);
	work = rolling_crystal_flash_motion(work);
	cycles(18);
	work = back_flip_punches_motion(work);
	cycles(18);
	work = back_flip_kicks_motion(work);
	cycles(18);
	work = flying_barcelona_attack_motion(work);
	cycles(10);
	const uint8_t step = my.scarlet_terror_motion_step;
	set_low_word(work, claw_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		scarlet_terror_charge_start();
		return work;
	case CHARGE_HOLD:
		scarlet_terror_charge_hold();
		return work;
	case CHARGE_LET_GO:
		return scarlet_terror_let_go(work);
	case CHARGE_DIRECTION:
		return scarlet_terror_forward_kick(work);
	case CHARGE_BUTTON:
		return scarlet_terror_kick(work);
	default:
		invalid_jump(claw_motion_driver_table_ADDRESS + (int16_t)work);
	}
}

/* With down-back held (and nothing else of the stick), starts the Scarlet Terror's charge with its time
   (0x0981F8). */
void claw::scarlet_terror_charge_start(void)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != DOWN_BACK) ? 38 : 36);
	if (stick == DOWN_BACK)
	{
		my.scarlet_terror_motion_step += 2u;
		my.scarlet_terror_motion_window = claw_scarlet_terror_charge_start_data;
		cycles(48);
	}
	cycles(16);
}

/* While down-back is held counts the charge down and steps on at its end; anything else drops the
   command. */
void claw::scarlet_terror_charge_hold(void)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != DOWN_BACK) ? 38 : 36);
	if (stick != DOWN_BACK)
	{
		my.scarlet_terror_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.scarlet_terror_motion_window;
	my.scarlet_terror_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.scarlet_terror_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a random window (0x09007E). 'rng_taps' the random generator's scratch word,
   handed back (the original's D1). */
uint32_t claw::scarlet_terror_let_go(uint32_t rng_taps)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return rng_taps;
	}
	my.scarlet_terror_motion_step += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	my.scarlet_terror_motion_window = claw_motion_windows[random & 0x1Fu];
	cycles(46);
	return rng_taps;
}

/* Within the window, forward alone steps on to the kick's window (12 frames), and a kick pressed or let
   go already picks the strength; the window's end drops the command. 'button_mask' the buttons' mask for the edge
   tests, handed back (the original's D1). */
uint32_t claw::scarlet_terror_forward_kick(uint32_t button_mask)
{
	const uint8_t window = my.scarlet_terror_motion_window;
	my.scarlet_terror_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.scarlet_terror_motion_step = CHARGE_START;
		cycles(32);
		return button_mask;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != FORWARD) ? 38 : 36);
	if (stick != FORWARD)
	{
		cycles(16);
		return button_mask;
	}
	my.scarlet_terror_motion_step += 2u;
	my.scarlet_terror_motion_window = 0xCu;
	set_low_word(button_mask, KICKS);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(button_mask, KICKS);
		cycles(26);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return scarlet_terror_strength_pick((uint16_t)pressed);
}

/* Within the kick's window, a kick pressed or let go picks the strength; the window's end drops the
   command. 'button_mask' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t claw::scarlet_terror_kick(uint32_t button_mask)
{
	const uint8_t window = my.scarlet_terror_motion_window;
	my.scarlet_terror_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.scarlet_terror_motion_step = CHARGE_START;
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
		set_low_word(button_mask, KICKS);
		cycles(26);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return scarlet_terror_strength_pick((uint16_t)pressed);
}

/* Picks the strength (0, 2 or 4) by the kick (light, medium, else heavy); while the window left is under the
   strength's (claw_strength_pick_data) nothing more. Then notes the reversal (unless latched) and commits on
   the held button, or latches the reversal. Returns the strength, or past the window's test action_hold_plain's
   word (as the commit leaves it). */
uint32_t claw::scarlet_terror_strength_pick(uint16_t pressed)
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
	const uint8_t window_needed = (uint8_t)claw_strength_pick_data[strength / 2u];
	cycles((my.scarlet_terror_motion_window < window_needed) ? 36 : 38);
	if (my.scarlet_terror_motion_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.scarlet_terror_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SCARLET_TERROR;
		player->reversal_strength = my.scarlet_terror_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.scarlet_terror_strength = my.scarlet_terror_strength_pending;
		cycles(30);
		uint32_t ignored = 0, unused_table = 0;
		special_commit(my.scarlet_terror_motion_step, SCARLET_TERROR, ignored, result, unused_table, released);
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

/* The Scarlet Terror as a reversal (the reversal check's entry SCARLET_TERROR): its strength from the
   reversal's, then the commit. Returns 1: the move committed (the original's D0). 'scratch' the difficulty update's
   scratch word (the original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
uint32_t claw::scarlet_terror_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.scarlet_terror_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.scarlet_terror_motion_step, SCARLET_TERROR, committed, scratch, strength_table, p_zero);
	return committed;
}

/* Commits a special move with the attack flag and 0xA of super meter (the original has it twice: the
   Scarlet Terror's and the Rolling Crystal Flash's): the special move state with its substate
   and variant cleared, the command's step and the hit landed cleared, the difficulty event, the attack
   counted, the move's id. 'committed' set to 1 and p_zero clear: committed (the original's D0). 'scratch' the
   difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address
   (the original's A0). */
void claw::special_commit(uint8_t &command_step, uint8_t move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	command_step = CHARGE_START;
	my.special_hit_landed = 0u;
	cycles(98);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	my.special_id = move;
	player->attack_flag = 1u;
	cycles(70);
	super_meter_add(0xAu);
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Rolling Izuna Drop's command (charge down, forward, back, up and a kick), stepped by
   my.rolling_izuna_drop_motion_step (0x090196) when the super gauge's gate is open (reaction_gate). 'work' the
   working word: the command's jump offset or button mask, handed back (the original's D1). */
uint32_t claw::rolling_izuna_drop_motion(uint32_t work)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 8);
	if (!open)
	{
		cycles(16);
		return work;
	}
	const uint8_t step = my.rolling_izuna_drop_motion_step;
	set_low_word(work, claw_rolling_izuna_drop_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUPER_START:
		super_charge_start();
		return work;
	case SUPER_HOLD:
		super_charge_hold();
		return work;
	case SUPER_LET_GO:
		super_let_go();
		return work;
	case SUPER_FORWARD:
		super_direction(FORWARD);
		return work;
	case SUPER_BACK:
		super_direction(BACK);
		return work;
	case SUPER_UP_KICK:
		return super_up_kick(work);
	case SUPER_KICK:
		return super_kick(work);
	default:
		invalid_jump(claw_rolling_izuna_drop_motion_table_ADDRESS + (int16_t)work);
	}
}

/* With down held and not forward, starts the charge with its time (0x0981F7). */
void claw::super_charge_start(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing;
	cycles((stick & FORWARD) != 0u ? 32 : 30);
	if ((stick & FORWARD) == 0u)
	{
		const uint16_t down = stick & DOWN;
		cycles((down == 0u) ? 18 : 16);
		if (down != 0u)
		{
			my.rolling_izuna_drop_motion_step += 2u;
			my.rolling_izuna_drop_motion_window = claw_super_charge_start_data;
			cycles(48);
		}
	}
	cycles(16);
}

/* While down is held without forward counts the charge down and steps on at its end; otherwise drops the
   command. */
void claw::super_charge_hold(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing;
	cycles((stick & FORWARD) != 0u ? 32 : 30);
	if ((stick & FORWARD) != 0u)
	{
		my.rolling_izuna_drop_motion_step = SUPER_START;
		cycles(32);
		return;
	}
	const uint16_t down = stick & DOWN;
	cycles((down == 0u) ? 18 : 16);
	if (down == 0u)
	{
		my.rolling_izuna_drop_motion_step = SUPER_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.rolling_izuna_drop_motion_window;
	my.rolling_izuna_drop_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.rolling_izuna_drop_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once the charge (down without forward) is let go, steps on with a random window (0x090212, 8 more). */
void claw::super_let_go(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing;
	cycles((stick & FORWARD) != 0u ? 32 : 30);
	if ((stick & FORWARD) == 0u)
	{
		const uint16_t down = stick & DOWN;
		cycles((down == 0u) ? 18 : 16);
		if (down != 0u)
		{
			cycles(16);
			return;
		}
	}
	my.rolling_izuna_drop_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.rolling_izuna_drop_motion_window = claw_charge_windows[random & 0x1Fu];
	my.rolling_izuna_drop_motion_window += 8u;
	cycles(62);
}

/* Within the window, the direction (FORWARD or BACK) steps on with a new random window (8 more); the
   window's end drops the command. */
void claw::super_direction(uint16_t direction)
{
	const uint8_t window = my.rolling_izuna_drop_motion_window;
	my.rolling_izuna_drop_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.rolling_izuna_drop_motion_step = SUPER_START;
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
	my.rolling_izuna_drop_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.rolling_izuna_drop_motion_window = claw_charge_windows[random & 0x1Fu];
	my.rolling_izuna_drop_motion_window += 8u;
	cycles(62);
}

/* Within the window, up steps on to the kick's window (16 frames), and a kick pressed or let go already
   picks the strength; the window's end drops the command. 'button_mask' the buttons' mask for the edge tests, handed
   back (the original's D1). */
uint32_t claw::super_up_kick(uint32_t button_mask)
{
	const uint8_t window = my.rolling_izuna_drop_motion_window;
	my.rolling_izuna_drop_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.rolling_izuna_drop_motion_step = SUPER_START;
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
	my.rolling_izuna_drop_motion_step += 2u;
	my.rolling_izuna_drop_motion_window = 0x10u;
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
	return rolling_izuna_drop_strength_pick((uint16_t)pressed);
}

/* Within the kick's window, a kick pressed or let go picks the strength; the window's end drops the
   command. 'button_mask' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t claw::super_kick(uint32_t button_mask)
{
	const uint8_t window = my.rolling_izuna_drop_motion_window;
	my.rolling_izuna_drop_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.rolling_izuna_drop_motion_step = SUPER_START;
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
	return rolling_izuna_drop_strength_pick((uint16_t)pressed);
}

/* Picks the Rolling Izuna Drop's strength (0, 2 or 4) by the kick (light, medium, else heavy), notes the
   reversal (unless latched) and commits on the held button (action_hold), or latches the reversal.
   Returns action_hold's word (as the commit leaves it). */
uint32_t claw::rolling_izuna_drop_strength_pick(uint16_t pressed)
{
	uint8_t strength = STRENGTH_LIGHT;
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
	my.rolling_izuna_drop_strength = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ROLLING_IZUNA_DROP;
		cycles(16);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold(player, released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t unused_table = 0;
		barcelona_commit(ROLLING_IZUNA_DROP, result, unused_table, released);
		return result;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		cycles((player->reversal_flag == 0u) ? 22 : 20);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(26);
		}
	}
	cycles(16);
	return result;
}

/* Commits a move of the Flying Barcelona's family without the attack flag (the original has it twice:
   the Rolling Izuna Drop's and the Flying Barcelona Attack's): the special move state with its substate
   and variant cleared, the Flying Barcelona's command step and the hit landed cleared, the difficulty
   event, the attack counted, the move's id. The Rolling Izuna Drop's clears the Flying Barcelona's
   command step too, not its own: a quirk of the original. Returns 1 with p_zero clear: committed (the
   original's D0). 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). */
uint32_t claw::barcelona_commit(uint8_t move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	my.special_id = move;
	player->attack_flag = 0u;
	cycles(68);
	p_zero = false;
	return 1u;
}

/* The Rolling Crystal Flash's command (charge back, forward and a punch), stepped by
   my.rolling_crystal_flash_motion_step (0x090320). 'work' the working word: the command's jump offset or button
   mask, handed back (the original's D1). */
uint32_t claw::rolling_crystal_flash_motion(uint32_t work)
{
	const uint8_t step = my.rolling_crystal_flash_motion_step;
	set_low_word(work, claw_move_dispatch_88_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		rolling_crystal_flash_charge_start();
		return work;
	case CHARGE_HOLD:
		rolling_crystal_flash_charge_hold();
		return work;
	case CHARGE_LET_GO:
		rolling_crystal_flash_let_go();
		return work;
	case CHARGE_DIRECTION:
		return rolling_crystal_flash_forward_punch(work);
	case CHARGE_BUTTON:
		return rolling_crystal_flash_punch(work);
	default:
		invalid_jump(claw_move_dispatch_88_table_ADDRESS + (int16_t)work);
	}
}

/* With back held, starts the charge with its time (claw_move_88_move_state_88_0_data). */
void claw::rolling_crystal_flash_charge_start(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back != 0u)
	{
		my.rolling_crystal_flash_motion_step += 2u;
		my.rolling_crystal_flash_motion_window = claw_move_88_move_state_88_0_data;
		cycles(48);
	}
	cycles(16);
}

/* While back is held counts the charge down and steps on at its end; letting go drops the command. */
void claw::rolling_crystal_flash_charge_hold(void)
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

/* Once back is let go, steps on with a random window (claw_move_88_move_state_windows). */
void claw::rolling_crystal_flash_let_go(void)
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
	my.rolling_crystal_flash_motion_window = claw_move_88_move_state_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, forward alone steps on to the punch's window (12 frames), and a punch pressed or
   let go already picks the strength; the window's end drops the command. 'button_mask' the buttons' mask for the
   edge tests, handed back (the original's D1). */
uint32_t claw::rolling_crystal_flash_forward_punch(uint32_t button_mask)
{
	const uint8_t window = my.rolling_crystal_flash_motion_window;
	my.rolling_crystal_flash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.rolling_crystal_flash_motion_step = CHARGE_START;
		cycles(32);
		return button_mask;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != FORWARD) ? 38 : 36);
	if (stick != FORWARD)
	{
		cycles(16);
		return button_mask;
	}
	my.rolling_crystal_flash_motion_step += 2u;
	my.rolling_crystal_flash_motion_window = 0xCu;
	set_low_word(button_mask, PUNCHES);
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
	return rolling_crystal_flash_strength_pick((uint8_t)pressed);
}

/* Within the punch's window, a punch pressed or let go picks the strength; the window's end drops the
   command. 'button_mask' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t claw::rolling_crystal_flash_punch(uint32_t button_mask)
{
	const uint8_t window = my.rolling_crystal_flash_motion_window;
	my.rolling_crystal_flash_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.rolling_crystal_flash_motion_step = CHARGE_START;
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
		cycles(18);
		input_newly_released((uint16_t)button_mask, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return rolling_crystal_flash_strength_pick((uint8_t)pressed);
}

/* Picks the strength (0, 2 or 4) by the punch (light, medium, else heavy); while the window left is under
   the strength's (claw_strength_pick_3_data) nothing more. Then notes the reversal (unless latched) and
   commits on the held button, or latches the reversal. Returns the strength, or past the window's test
   action_hold_plain's word (as the commit leaves it). */
uint32_t claw::rolling_crystal_flash_strength_pick(uint8_t pressed)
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
	const uint8_t window_needed = (uint8_t)claw_strength_pick_3_data[strength / 2u];
	cycles((my.rolling_crystal_flash_motion_window < window_needed) ? 36 : 38);
	if (my.rolling_crystal_flash_motion_window < window_needed)
	{
		cycles(16);
		return strength;
	}
	my.rolling_crystal_flash_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ROLLING_CRYSTAL_FLASH;
		player->reversal_strength = my.rolling_crystal_flash_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.rolling_crystal_flash_strength = my.rolling_crystal_flash_strength_pending;
		cycles(30);
		uint32_t ignored = 0, unused_table = 0;
		special_commit(my.rolling_crystal_flash_motion_step, ROLLING_CRYSTAL_FLASH, ignored, result, unused_table, released);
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

/* The Rolling Crystal Flash as a reversal (the reversal check's entry ROLLING_CRYSTAL_FLASH): its strength
   from the reversal's, then the commit. Returns 1: the move committed (the original's D0). 'scratch' the
   difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address
   (the original's A0). */
uint32_t claw::rolling_crystal_flash_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.rolling_crystal_flash_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.rolling_crystal_flash_motion_step, ROLLING_CRYSTAL_FLASH, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The back flip's command: all three punches pressed at once note the reversal (unless latched) and commit
   on the held button, or latch the reversal. Returns the punches' mask, or past the press action_hold_plain's
   word (as the commit leaves it) (the original's D1). */
uint32_t claw::back_flip_punches_motion(uint32_t button_mask)
{
	set_low_word(button_mask, PUNCHES);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((uint16_t)pressed != (uint16_t)button_mask ? 14 : 12);
	if ((uint16_t)pressed != (uint16_t)button_mask)
	{
		cycles(16);
		return button_mask;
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
   event, the move's id and 5 of super meter. Returns 1 with p_zero clear: committed (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
uint32_t claw::back_flip_commit(uint8_t move, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	cycles(54);
	super_meter_add(5u);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The short back flip's command: all three kicks pressed at once note the reversal (unless latched) and
   commit on the held button, or latch the reversal. Returns the kicks' mask, or past the press
   action_hold_plain's word (as the commit leaves it) (the original's D1). */
uint32_t claw::back_flip_kicks_motion(uint32_t button_mask)
{
	set_low_word(button_mask, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)button_mask, pressed, zero);
	cycles((uint16_t)pressed != (uint16_t)button_mask ? 14 : 12);
	if ((uint16_t)pressed != (uint16_t)button_mask)
	{
		cycles(16);
		return button_mask;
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

/* The Flying Barcelona Attack's command (charge down, up and a kick), stepped by
   my.flying_barcelona_attack_motion_step (0x090550). 'work' the working word: the command's jump offset or button
   mask, handed back (the original's D1). */
uint32_t claw::flying_barcelona_attack_motion(uint32_t work)
{
	const uint8_t step = my.flying_barcelona_attack_motion_step;
	set_low_word(work, claw_move_dispatch_8c_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		flying_barcelona_attack_charge_start();
		return work;
	case CHARGE_HOLD:
		flying_barcelona_attack_charge_hold();
		return work;
	case CHARGE_LET_GO:
		flying_barcelona_attack_let_go();
		return work;
	case CHARGE_DIRECTION:
		return flying_barcelona_attack_up_kick(work);
	case CHARGE_BUTTON:
		return flying_barcelona_attack_kick(work);
	default:
		invalid_jump(claw_move_dispatch_8c_table_ADDRESS + (int16_t)work);
	}
}

/* With down held, starts the charge with its time (claw_flying_barcelona_attack_charge_start_..._window).
   The same C as old_claw::flying_barcelona_attack_charge_start, at its own addresses. */
void claw::flying_barcelona_attack_charge_start(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.flying_barcelona_attack_motion_step += 2u;
		my.flying_barcelona_attack_motion_window = claw_flying_barcelona_attack_charge_start_flying_barcelona_attack_motion_window;
		cycles(48);
	}
	cycles(16);
}

/* While down is held (curr_input's) counts the charge down and steps on at its end; letting go drops the
   command. The same C as old_claw::flying_barcelona_attack_charge_hold, at its own addresses. */
void claw::flying_barcelona_attack_charge_hold(void)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t left = my.flying_barcelona_attack_motion_window;
	my.flying_barcelona_attack_motion_window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.flying_barcelona_attack_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once down is let go, steps on with a random window (claw_move_8c_windows). */
void claw::flying_barcelona_attack_let_go(void)
{
	const uint16_t down = player->curr_input_facing & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return;
	}
	my.flying_barcelona_attack_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.flying_barcelona_attack_motion_window = claw_move_8c_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up steps on to the kick's window (12 frames), and a kick pressed or let go already
   picks the strength (0, 2 or 4: light, medium, else heavy); the window's end drops the command. 'button_mask'
   the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t claw::flying_barcelona_attack_up_kick(uint32_t button_mask)
{
	const uint8_t window = my.flying_barcelona_attack_motion_window;
	my.flying_barcelona_attack_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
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
	my.flying_barcelona_attack_motion_step += 2u;
	my.flying_barcelona_attack_motion_window = 0xCu;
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

/* Within the kick's window, a kick let go picks the strength (light, medium, else heavy); a kick pressed
   goes on with the buttons' mask (KICKS in its low word) for the strength, a quirk of the original. The
   window's end drops the command. 'button_mask' the buttons' mask for the edge tests, handed back (the
   original's D1). */
uint32_t claw::flying_barcelona_attack_kick(uint32_t button_mask)
{
	const uint8_t window = my.flying_barcelona_attack_motion_window;
	my.flying_barcelona_attack_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.flying_barcelona_attack_motion_step = CHARGE_START;
		cycles(32);
		return button_mask;
	}
	set_low_word(button_mask, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t ignored = 0;
	input_edge((uint16_t)button_mask, ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return flying_barcelona_attack_strength_pick(button_mask);
	cycles(18);
	uint32_t let_go = 0;
	input_newly_released((uint16_t)button_mask, let_go, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return button_mask;
	}
	uint32_t strength = STRENGTH_LIGHT;
	cycles((let_go & LIGHT_KICK) != 0u ? 24 : 22);
	if ((let_go & LIGHT_KICK) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((let_go & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((let_go & MEDIUM_KICK) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(4);
		}
	}
	return flying_barcelona_attack_strength_pick(strength);
}

/* While the window left is under the strength's (claw_charge_ready_8d_data, 0x09066A) nothing more; then
   notes the reversal (unless latched) and commits on the held button, or latches the reversal. Returns
   the strength, or past the window's test action_hold_plain's word (as the commit leaves it). */
uint32_t claw::flying_barcelona_attack_strength_pick(uint32_t strength)
{
	const uint8_t window_needed = (uint8_t)claw_charge_ready_8d_data[(uint16_t)strength / 2u];
	cycles((my.flying_barcelona_attack_motion_window < window_needed) ? 36 : 38);
	if (my.flying_barcelona_attack_motion_window < window_needed)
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
		barcelona_commit(FLYING_BARCELONA_ATTACK, result, unused_table, released);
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
uint32_t claw::flying_barcelona_attack_reversal(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	my.flying_barcelona_attack_strength = player->reversal_strength;
	cycles(20);
	return barcelona_commit(FLYING_BARCELONA_ATTACK, scratch, strength_table, p_zero);
}

/* The Sky High Claw's command (charge down, up and a punch), stepped by my.sky_high_claw_motion_step
   (0x0906B2). 'work' the working word: the command's jump offset or button mask, handed back (the original's D1). */
uint32_t claw::sky_high_claw_motion(uint32_t work)
{
	const uint8_t step = my.sky_high_claw_motion_step;
	set_low_word(work, claw_move_dispatch_90_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		sky_high_claw_charge_start();
		return work;
	case CHARGE_HOLD:
		sky_high_claw_charge_hold();
		return work;
	case CHARGE_LET_GO:
		sky_high_claw_let_go();
		return work;
	case CHARGE_DIRECTION:
		return sky_high_claw_up_punch(work);
	case CHARGE_BUTTON:
		return sky_high_claw_punch(work);
	default:
		invalid_jump(claw_move_dispatch_90_table_ADDRESS + (int16_t)work);
	}
}

/* With down held (curr_input's), starts the charge with its time (claw_move_90_0_data). */
void claw::sky_high_claw_charge_start(void)
{
	const uint16_t down = player->curr_input & 4u;
	cycles((down == 0u) ? 30 : 28);
	if (down != 0u)
	{
		my.sky_high_claw_motion_step += 2u;
		my.sky_high_claw_motion_window = claw_move_90_0_data;
		cycles(48);
	}
	cycles(16);
}

/* While down is held counts the charge down and steps on at its end; letting go drops the command. */
void claw::sky_high_claw_charge_hold(void)
{
	const uint16_t down = player->curr_input & 4u;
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

/* Once down is let go, steps on with a random window (claw_move_windows). */
void claw::sky_high_claw_let_go(void)
{
	const uint16_t down = player->curr_input & 4u;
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
	my.sky_high_claw_motion_window = claw_move_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up steps on to the punch's window (12 frames), and a punch pressed or let go
   already picks the strength; the window's end drops the command. 'button_mask' the buttons' mask for the edge
   tests, handed back (the original's D1). */
uint32_t claw::sky_high_claw_up_punch(uint32_t button_mask)
{
	const uint8_t window = my.sky_high_claw_motion_window;
	my.sky_high_claw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.sky_high_claw_motion_step = CHARGE_START;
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
	my.sky_high_claw_motion_step += 2u;
	my.sky_high_claw_motion_window = 0xCu;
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
	return sky_high_claw_strength_pick((uint8_t)pressed);
}

/* Within the punch's window, a punch pressed or let go picks the strength; the window's end drops the
   command. 'button_mask' the buttons' mask for the edge tests, handed back (the original's D1). */
uint32_t claw::sky_high_claw_punch(uint32_t button_mask)
{
	const uint8_t window = my.sky_high_claw_motion_window;
	my.sky_high_claw_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.sky_high_claw_motion_step = CHARGE_START;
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
		cycles(zero ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return button_mask;
		}
	}
	return sky_high_claw_strength_pick((uint8_t)pressed);
}

/* Picks the strength (0, 2 or 4) by the punch (light, medium, else heavy); while the window left is under
   the strength's (claw_strength_pick_4_data) nothing more. Then notes the reversal (unless latched) and
   commits on the held button, or latches the reversal. Returns the strength, or past the window's test
   action_hold_plain's word (as the commit leaves it). */
uint32_t claw::sky_high_claw_strength_pick(uint8_t pressed)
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
	const uint8_t window_needed = (uint8_t)claw_strength_pick_4_data[strength / 2u];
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
void claw::sky_high_claw_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
void claw::sky_high_claw_commit(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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

/* His reversal's start (the E bank's row): with the reversal flag set and the button held (the Rolling
   Izuna Drop's by action_hold, the others' by action_hold_plain), commits the noted move (by its reversal
   id, 0x090840). Returns 1 when the move was committed (for the Sky High Claw the difficulty event's word
   with its low byte 1), else 0 with p_zero set (the original's D0). 'scratch' the hold test's word, the table
   entry, then the difficulty update's scratch (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
uint32_t claw::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	cycles((player->reversal_id != ROLLING_IZUNA_DROP) ? 26 : 24);
	if (player->reversal_id != ROLLING_IZUNA_DROP)
	{
		cycles(18);
		scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 8);
	}
	else
	{
		cycles(18);
		scratch = action_hold(player, p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero)
			cycles(10);
	}
	if (!p_zero)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t move = player->reversal_id;
	scratch = claw_reversal_entry_e_table[move / 2u];
	cycles(44);
	switch (move)
	{
	case SCARLET_TERROR:
		return scarlet_terror_reversal(scratch, strength_table, p_zero);
	case ROLLING_IZUNA_DROP:
		return barcelona_commit(ROLLING_IZUNA_DROP, scratch, strength_table, p_zero);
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
		invalid_jump(claw_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* A standing punch by its strength (action_anim_sel, 0x09087C): the light one by reach, the medium and
   heavy ones by reach or, with the stick to a side, a throw. 'sound_id' the jump table's word, then the sound
   request's id word (the original's D1). */
void claw::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, claw_stand_punch_pick_table[strength / 2u]);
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
		invalid_jump(claw_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing normal by reach (the original has it four times: the light punch's, the three kicks'):
   no chain, the far step from the reach on, the near one (one less) closer, with the normal's sound.
   'sound_id' the sound request's id word (the original's D1). 'sound_pan' the sound request's pan (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the sound request's kept
   pointer (the original's A4). */
void claw::far_or_near_start(uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The standing medium or heavy punch (the original has it twice): with left or right held (curr_input & 3,
   the stick as read) a throw try, which taken is action step throw_action_step, facing left with left held,
   else right; otherwise (or missed) the far step from the reach on, the near one (one less) closer, with the
   normal's sound. */
void claw::punch_or_throw_start(uint8_t curr_input, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	const uint16_t sides = curr_input & 3u;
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
			const uint16_t left = player->curr_input & 2u;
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

/* A standing kick by its strength (action_anim_sel, 0x090940), each by reach. 'sound_id' the jump table's word, then
   the sound request's id word (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the sound request's kept pointer (the
   original's A4). */
void claw::stand_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, claw_stand_kick_pick_table[strength / 2u]);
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
		invalid_jump(claw_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Whether he is high enough in the air for the air throw: his height over 0x28 at least 0x30, rising or
   falling. Returns 1 with p_zero clear when high enough, else 0 with p_zero set (the original's D0). */
uint32_t claw::air_height_check(bool &p_zero)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	const bool rising = player->vel_y < 0;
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

/* His normals' state (player_states' row): outside the hit freeze, the normal by its action mode (0x090AA0):
   standing, crouching, the air throw; in the freeze counts it down. 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'frames_left' the frames left word, handed through (the
   original's D3). */
void claw::normal_state(uint32_t char_x4, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint32_t mode = (char_x4 & ~0xFFu) | p_player->action_mode;
	set_low_word(dispatch_word, claw_normal_state_table[(int16_t)mode / 2]);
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
		invalid_jump(claw_normal_state_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The standing normal by its action step (0x090AB4): the six normals, or the two throws. 'dispatch_word'
   the dispatch table's word, then what the handler it runs leaves (the original's D1). 'throw_reach' the throw reach
   word, handed through (the original's D4). */
void claw::normal_stand(uint32_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	set_low_word(dispatch_word, claw_normal_stand_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(claw_normal_stand_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A normal by its substate (0x090AD0): its start, then its animation. 'dispatch_word' the dispatch table's word,
   then what the handler it runs leaves (the original's D1). 'throw_reach' the throw reach word, handed through (the
   original's D4). */
void claw::normal_by_substate(uint32_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t substate = (step_x2 & ~0xFFu) | p_player->substate;

	set_low_word(dispatch_word, claw_normal_start_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case NORMAL_START:
		anim_loader = claw(p_player).normal_start(dispatch_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_normal_start_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and sets the normal's animation by its action step, in the group of its mode and
   button: standing 0x44 (punches) and 0x46 (kicks), crouching 0x48 and 0x4A. 'group_word' the animation group,
   left in its low word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). Returns the animation loader's address (the original's A4). */
uint32_t claw::normal_start(uint32_t &group_word, uint32_t &loader_facing)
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
   attack button (my.attack_button_bit) newly pressed chains into the normal again (standing: the far or
   near step by the reach, with its sound and animation), or else (for button bit 8 the punches dropped from
   curr_input first) the neutral pose's handler (neutral_handlers) runs; otherwise the animation advances.
   'frame_word' the frame word, the button bit, the x gap and the animation group in turn (the original's D1).
   'throw_reach' the throw reach word, handed through (the original's D4). */
void claw::normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->claw.chain_allowed == 0u) ? 22 : 20);
	if (player->claw.chain_allowed == 0u)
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
	const uint32_t newly_pressed = (uint16_t)~(uint32_t)player->prev_input & player->curr_input;
	set_low_byte(frame_word, player->claw.attack_button_bit);
	const uint32_t button = shl32(1u, (int)(frame_word & 0x1Fu));
	cycles((newly_pressed & button) == 0u ? 56 : 54);
	if ((newly_pressed & button) == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool zero = player_methods(player).player_stand_checks();
	cycles(zero ? 10 : 8);
	if (zero)
	{
		attacks_started++;
		player->hit_id_last = 0u;
		uint8_t action_step = player->claw.near_action_step;
		set_low_word(frame_word, player->x_gap);
		const uint16_t far_range = (((uint32_t)player->claw.far_range_high << 8u) | player->claw.far_range_low);
		cycles((uint16_t)frame_word < far_range ? 90 : 88);
		if (far_range <= (uint16_t)frame_word)
		{
			action_step = player->claw.far_action_step;
			cycles(12);
		}
		player->action_step = action_step;
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(50);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(frame_word, player->claw.normal_anim_group);
		cycles(34);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		return;
	}
	cycles((player->claw.attack_button_bit != 8u) ? 26 : 24);
	if (player->claw.attack_button_bit == 8u)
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
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 10:
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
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
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing throw by its substate (0x090B96): its start, the slam, its end. 'step_x2' the action step doubled,
   its high byte kept in the substate's index (the original's D0). 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). 'frames_left' the frames left word, handed through (the original's D3). 'throw_reach'
   the throw reach word, handed through (the original's D4). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void claw::throw_step(uint16_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		claw(p_player).throw_start(dispatch_word, loader_facing, frames_left, anim_loader);
		return;
	case THROW_HIT:
	{
		uint32_t slam_record = 0;
		claw(p_player).throw_hit(dispatch_word, loader_facing, frames_left, throw_reach, slam_record, anim_loader);
		return;
	}
	case THROW_RECOVER:
	{
		uint32_t anim_record = 0;
		recover_to_neutral(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	}
	default:
		invalid_jump(claw_throw_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The standing throw's start: steps the substate on and sets the throw's animation (0x44 by its step), with his
   voice. 'sound_id' the sound request's id word (the original's D1). 'loader_facing' the facing byte the animation
   loader may leave (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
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

/* A throw's slam (the original has it twice: the standing throw's, the computer's): until a frame with
   its mark the animation advances; then the substate steps on and the throw's damage lands (reaction 2,
   0xB, pushed 0x40 his way) with the camera shake. 'hit_facing' the frame word, then his facing for the hit (the
   original's D1). 'hit_class' the hit's class word (the original's D2). 'effect_variant' the hit effect's variant
   byte (the original's D3). 'offset_x' the hit's x push, toward his facing (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void claw::throw_hit(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, hit_facing, anim_record);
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
	hit_apply_damage(2u, 0u, 0x1180050u, hit_facing, hit_class, effect_variant, offset_x, anim_record, anim_loader);
	cycles(12);
	camera_shake_spawn_8_frames(anim_record, anim_loader);
}

/* The end of a throw or of an Izuna Drop (the original has it three times): until the frame word's high
   byte is set the animation advances; then the facing is latched and he goes back to neutral. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'loader_facing' the facing byte, cleared for the return
   to neutral (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::recover_to_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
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

/* The crouching normal by its action step: the punches' (action_phase 0) by their substate; the kicks'
   (0x090C2E) the same but the heavy one, the slide. 'dispatch_word' the dispatch table's word, then what the handler
   it runs leaves (the original's D1). */
void claw::normal_crouch(uint32_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint32_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);

	cycles((p_player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (p_player->action_phase == ATTACK_PUNCH)
	{
		set_low_word(dispatch_word, claw_normal_crouch_table[(int16_t)step_x2 / 2]);
		cycles(44);
		switch ((uint32_t)(int16_t)step_x2)
		{
		case 0:
		case 2:
		case 4:
			break;
		default:
			invalid_jump(claw_normal_crouch_table_ADDRESS + (int16_t)dispatch_word);
		}
		normal_by_substate(step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	}
	set_low_word(dispatch_word, claw_normal_crouch_table_2[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0:
	case 2:
		normal_by_substate(step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 4:
		crouch_slide((uint16_t)step_x2, dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_normal_crouch_table_2_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The crouching heavy kick, a slide, by its substate (0x090C40): its start, its animation, the brake, its
   end. 'step_x2' the action step doubled, its high byte kept in the substate's index (the original's D0).
   'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1). */
void claw::crouch_slide(uint16_t step_x2, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_crouch_slide_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SLIDE_START:
		claw(p_player).crouch_slide_start(dispatch_word, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_ANIMATE:
		dispatch_word = claw(p_player).crouch_slide_animate(dispatch_word);
		return;
	case SLIDE_BRAKE:
		/* the shared C, the original's copy of it at its own addresses */
		friction_heading_advance(p_player);
		return;
	case SLIDE_RECOVER:
	{
		/* the shared C, the original's copy of it at its own addresses */
		uint32_t spare_record = 0, anim_record = 0;
		advance_or_return_neutral_copy(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	}
	default:
		invalid_jump(claw_crouch_slide_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and slides his way (x 0xE00 slowing by 0x100), with the slide's animation (0x4A
   by its step) and its sound on the opponent's side. 'sound_id' the sound request's id word (the original's D1).
   'third' the sound request's third longword (0xC0 in its low word) (the original's D3). */
void claw::crouch_slide_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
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
uint32_t claw::crouch_slide_animate(uint32_t frame_word)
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

/* The air throw by its substate (0x090CDC): the hold (the shared C's step at the frame's mark), the slam,
   the landing. 'mode' the action mode, its high byte kept in the substate's index (the original's D0).
   'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'throw_reach' the throw reach
   word, handed through (the original's D4). 'anim_loader' the animation loader's address, handed back (the
   original's A4). */
void claw::air_throw(uint16_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case AIR_THROW_HOLD:
		dispatch_word = anim::advance_step_at_frame_zero_keep_frame_word(dispatch_word, p_player);    /* (the original has its own copy) */
		return;
	case AIR_THROW_SLAM:
		claw(p_player).air_throw_slam(dispatch_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		air_throw_land(dispatch_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_air_throw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The air throw's slam: on a frame with its mark, or on landing (with the landing's animation, 0x54 1, and
   sound), the substate steps on and the throw's hit lands (reaction 0xC, 0xB); otherwise friction and the
   animation. 'hit_facing' the frame word, the landing's animation group, then his facing for the hit (the original's
   D1). 'hit_class' the facing byte the animation loader may leave, then the hit's class word (the original's D2).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::air_throw_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		apply_friction(player);
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, hit_facing, zero); }
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(10);
			anim::advance(player, hit_facing, ignored_2);
			return;
		}
		player->air_state = 0u;
		player->ai_defense_flag = 0u;
		uint32_t anim_index = 1u;
		set_low_word(hit_facing, 0x54u);
		cycles(62);
		set_animation(player, anim_index, hit_facing, hit_class, ignored_2, anim_loader, negative);
		cycles(18);
		sound_req_pair(player, hit_facing, hit_class, third, anim_loader);
	}
	player->substate += 2u;
	set_low_byte(hit_facing, player->facing);
	set_low_word(hit_class, 0xBu);
	cycles(50);
	hit_apply(0xCu, hit_facing, hit_class, damage, ignored_2, anim_loader);
}

/* The air throw's landing: friction and the animation until the floor; there (with the landing's sound if
   still in the air) back to neutral. 'frame_word' the frame word the animation's advance leaves (the original's D1).
   'loader_facing' the facing byte, cleared for the return to neutral (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'anim_loader' the animation loader's address, handed back (the
   original's A4). */
void claw::air_throw_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored_3);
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
	player_return_to_neutral(frame_word, loader_facing, third, throw_reach, ignored_3, anim_loader, p_player);
}

/* His special moves (player_states' row of the special move state): in the hit freeze notes the hit
   (my.special_hit_landed) and counts the freeze down; otherwise runs the move by my.special_id
   (0x090D6C), the Rolling Izuna Drop by the Flying Barcelona's code. 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void claw::special_move_state(uint16_t char_x4, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->claw.special_hit_landed = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter--;
		cycles(52);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->claw.special_id);
	set_low_word(dispatch_word, claw_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case SCARLET_TERROR:
		scarlet_terror(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ROLLING_CRYSTAL_FLASH:
		rolling_crystal_flash(move, dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLYING_BARCELONA_ATTACK:
	case ROLLING_IZUNA_DROP:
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
		invalid_jump(claw_special_move_state_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The Scarlet Terror by its substate (0x090D86): its start, the takeoff, the landing, its end (the shared
   C's animation or neutral). 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'throw_reach'
   the throw reach word, handed through (the original's D4). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void claw::scarlet_terror(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_scarlet_terror_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case TERROR_START:
		anim_loader = claw(p_player).terror_start(p_player->claw.scarlet_terror_strength, dispatch_word, loader_facing, anim_record);
		return;
	case TERROR_TAKEOFF:
		claw(p_player).scarlet_terror_takeoff(substate, dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TERROR_LAND:
		claw(p_player).terror_land(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TERROR_RECOVER:
		anim::advance_or_neutral(dispatch_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(claw_scarlet_terror_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The Scarlet Terror's start (the original has it twice: the player's, by his strength, and the
   computer's, by its action_anim_sel): steps the substate on and sets its animation (0x5C, by the
   strength's half). 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t claw::terror_start(uint8_t strength, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x5Cu;
	uint32_t anim_index = strength >> 1;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* After the animation's step, on a frame without the mark the substate steps on and he takes off in the
   air by his strength (the tables at 0x090DEC: x velocity and its change, y velocity and its change),
   toward his facing, with his voice. 'substate_word' the substate word, its high byte kept in the strength's index
   (the original's D0). 'frame_word' the frame word, then the voice's sound id (the original's D1). */
void claw::scarlet_terror_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	const uint16_t strength_x4 = (uint16_t)(((substate_word & ~0xFFu) | my.scarlet_terror_strength) << 2);
	player->vel_x = claw_scarlet_terror_takeoff_vel_x[(int16_t)strength_x4 / 2];
	player->accel_x = claw_scarlet_terror_takeoff_accel_x[(int16_t)strength_x4 / 2];
	player->vel_y = claw_scarlet_terror_takeoff_vel_y[(int16_t)strength_x4 / 2];
	player->accel_y = claw_scarlet_terror_takeoff_accel_y[(int16_t)strength_x4 / 2];
	cycles((player->facing != FACING_LEFT) ? 164 : 162);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	frame_word = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* The Scarlet Terror's landing (the original has it twice: the player's, the computer's): friction; when
   falling onto the floor the substate steps on, on the ground, with the landing's sound and the
   animation's next frame; otherwise the animation advances until a frame with its mark. 'frame_word' the floor's
   gap, then the frame word (the original's D1). */
void claw::terror_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->vel_y = 0;
			player->accel_y = 0;
			cycles(82);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
			player->anim_frames_left = 1u;
			cycles(26);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Rolling Crystal Flash by its substate (0x090E50): its start, the leap, the landing (rolling on),
   its end (the shared C's animation or neutral by the frame's high byte). 'dispatch_word' the dispatch table's word,
   then what the handler it runs leaves (the original's D1). 'third' the sound request's third longword (the
   original's D3). 'throw_reach' the throw reach word, handed through (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void claw::rolling_crystal_flash(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_rolling_crystal_flash_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case ROLL_START:
		claw(p_player).rolling_crystal_flash_start(dispatch_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLL_LEAP:
		claw(p_player).rolling_crystal_flash_leap(dispatch_word, anim_record);
		return;
	case ROLL_LAND:
		claw(p_player).roll_land(dispatch_word, anim_record);
		return;
	case ROLL_RECOVER:
		anim::high_byte_zero_advance_or_neutral_b(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(claw_rolling_crystal_flash_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, the rolls by the strength's half (my.rolls_left) with the animation (0x56 by
   it), then the leap's step at once. 'group_word' the animation group (0x56), then the frame word (the original's
   D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::rolling_crystal_flash_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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
void claw::rolling_crystal_flash_leap(uint32_t &frame_word, uint32_t &anim_record)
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

/* A roll's landing (the original has it twice: the player's, the computer's): on a frame with its mark,
   or on the floor after friction, the substate steps on, back to the leap (substate 2) while rolls are
   left, on the ground; the animation advances. 'frame_word' the frame word the animation's advance leaves, or the
   floor gap (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::roll_land(uint32_t &frame_word, uint32_t &anim_record)
{
	bool step_on = (uint8_t)player->anim_frame != 0u;
	cycles(step_on ? 22 : 20);
	if (!step_on)
	{
		bool zero = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		apply_friction(player);
		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		step_on = !zero;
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

/* A leap forward (x 0x500, y 0x800 falling by 0x100) toward his facing. */
void claw::leap_start(void)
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

/* The Flying Barcelona Attack and the Rolling Izuna Drop by their substate (0x090EF6): the jump to the
   wall, the flight from it, the Izuna Drop, the Rolling Izuna Drop. 'dispatch_word' the dispatch table's word, then
   what the handler it runs leaves (the original's D1). */
void claw::flying_barcelona_attack(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_flying_barcelona_attack_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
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
	case BARCELONA_ROLLING_IZUNA_DROP:
		rolling_izuna_drop(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_flying_barcelona_attack_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The jump to the wall by its variant (0x090F0A; the Sky High Claw's too): its start, the jump, reaching
   the wall, clinging to it. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void claw::barcelona_jump(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_cpu_barcelona_jump_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case JUMP_START:
		anim_loader = claw(p_player).barcelona_jump_start(dispatch_word, loader_facing, frames_left, anim_record);
		return;
	case JUMP_TO_WALL:
		claw(p_player).barcelona_jump_to_wall(dispatch_word, loader_facing, frames_left, anim_record);
		return;
	case JUMP_WALL:
		barcelona_wall_reach(dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case JUMP_CLING:
		claw(p_player).barcelona_cling();
		return;
	default:
		invalid_jump(claw_cpu_barcelona_jump_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on with the jump's animation (0x58 0, the Sky High Claw's 7), then the jump's step at
   once. 'frame_word' the animation group (0x58), then the frame word (the original's D1). 'frames_left' the flight's
   frames (0x14) (the original's D3). */
uint32_t claw::barcelona_jump_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	uint32_t anim_index = 0u;
	cycles((my.special_id != SKY_HIGH_CLAW) ? 46 : 44);
	if (my.special_id == SKY_HIGH_CLAW)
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

/* Until a frame without the mark the animation advances; then the variant steps on and he jumps (in the
   air) toward a wall in 0x14 frames: the stick's side's (left: the screen's left edge, right: 0x180 on),
   without the stick the farther one, up to 0x80 under the screen's top (0x80 more, rising, slowing by
   0x30), facing his way. 'speed_x' the frame word, or the x velocity to the wall (the original's D1). 'speed_y' the
   y velocity to the wall's height (the original's D2). 'frames_left' the flight's frames (0x14) (the original's D3). */
void claw::barcelona_jump_to_wall(uint32_t &speed_x, uint32_t &speed_y, uint32_t &frames_left, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, speed_x, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->air_state = 1u;
	const uint16_t sides = player->curr_input & 3u;
	cycles((sides != 0u) ? 62 : 60);
	if (sides != 0u)
	{
		speed_x = screen_x;
		cycles((sides & 2u) != 0u ? 32 : 30);
		if ((sides & 2u) == 0u)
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
	cycles(player->vel_x < 0 ? 102 : 100);
	if (player->vel_x >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, speed_x, anim_record);
}

/* The jump: falling onto the floor back to neutral; under 0x40 high or off the wall the animation
   advances; at the wall the variant steps on to cling for 4 frames with its animation (0x50 0, the Sky
   High Claw's 1). 'frame_word' the floor's gap, the frame word, or the cling's animation group (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::barcelona_wall_reach(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			cycles(10);
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(((uint16_t)player->pos_y < 0x40u) ? 26 : 24);
	if ((uint16_t)player->pos_y < 0x40u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x400u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 0u;
	cycles((player->claw.special_id != SKY_HIGH_CLAW) ? 70 : 68);
	if (player->claw.special_id == SKY_HIGH_CLAW)
	{
		anim_index = 1u;
		cycles(8);
	}
	cycles(10);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* Clinging to the wall (the original has it twice: the player's, the computer's): counts the frames
   down (speed_select_timer's high byte); at their end the substate steps on to the flight, its variant
   cleared, with the attack flag. */
void claw::barcelona_cling(void)
{
	const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((frames - 1u) & 0xFFu) << 8u);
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

/* The flight from the wall by its variant (0x091028): the aim, the glide (the claw's swipe or the Izuna
   Drop's grab), the fall after the swipe, the bounce off the floor (the shared C's step at the frame's
   mark), the landing. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). 'third' the sound request's third longword (the original's D3). */
void claw::barcelona_flight(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_barcelona_flight_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case FLIGHT_AIM:
		claw(p_player).barcelona_aim(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_GLIDE:
		claw(p_player).barcelona_glide(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case FLIGHT_SWIPE:
		claw(p_player).barcelona_swipe_fall(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_BOUNCE:
		anim::advance_step_variant_at_frame_zero(p_player, dispatch_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLIGHT_LAND:
		barcelona_land(dispatch_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_barcelona_flight_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on and flies from the wall at the opponent in 0x28 frames (0x8C0 more rising,
   slowing by 0x70), facing his way, with the flight's voice (0x8B, player 2's 0x161) and animation
   (0x58 1). 'group_word' the sound request's saved word, then the animation group (0x58) (the original's D1).
   'sound_pan' the voice's pan, then the facing byte the animation loader may leave (the original's D2). 'third' the
   flight's frames, then the sound request's third longword (the original's D3). */
void claw::barcelona_aim(uint32_t &group_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	cycles(player->vel_x < 0 ? 102 : 100);
	if (player->vel_x >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(18);
	sound_req_save(vel_x, vel_y, third, 0u, address_of(opponent));
	uint16_t sound_id = 0x8Bu;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x161u;
		cycles(8);
	}
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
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

/* The glide: without a punch he drifts by the stick, with friction, and on the floor bounces off it
   (variant 4, then hop_start); with a punch (0x10 light, 0x20 medium: strength 0, 1 or 2) counted, the
   stick alone, or a missed grab, swipe the claw (8 of super meter, the variant on, animation 0x58 by the
   strength, 2 on, facing right when flying left); with the stick, a grab (throw_attempt_air_ok) taken is the
   Izuna Drop (substate 4; the Rolling Izuna Drop's substate 6, its phase cleared), throw immune. 'work' the punches'
   mask, the floor's gap or frame word, then the strength handed back (the original's D1). 'throw_reach' the throw
   reach word, handed through (the original's D4). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void claw::barcelona_glide(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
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
		/* the throw's D0 is 2 either way */
		uint32_t throw_move = 2u;
		cycles((my.special_id != ROLLING_IZUNA_DROP) ? 30 : 28);
		if (my.special_id == ROLLING_IZUNA_DROP)
		{
			throw_move = 2u;
			cycles(4);
		}
		cycles(18);
		strength = throw_attempt_air_ok(throw_move, loader_facing, third, throw_reach, anim_record, anim_loader, zero, negative);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->throw_immune = 1u;
			cycles((my.special_id != ROLLING_IZUNA_DROP) ? 58 : 56);
			if (my.special_id == ROLLING_IZUNA_DROP)
			{
				player->substate = BARCELONA_ROLLING_IZUNA_DROP;
				my.rolling_izuna_drop_super_phase = 0u;
				cycles(32);
			}
			player->state_variant = 0u;
			cycles(32);
			work = strength;
			return;
		}
	}
	player->state_variant += 2u;
	cycles(38);
	super_meter_add(8u);
	uint32_t anim_index = (uint8_t)(my.flying_barcelona_attack_strength + 2u);
	set_low_word(strength, 0x58u);
	player->facing = FACING_LEFT;
	cycles(player->vel_x >= 0 ? 62 : 60);
	if (player->vel_x < 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	set_animation(player, anim_index, strength, loader_facing, anim_record, anim_loader, negative);
	work = strength;
}

/* After the swipe: he drifts by the stick, with friction, and on the floor bounces off it (hop_start);
   otherwise the animation advances. 'frame_word' the floor's gap, then the frame word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
void claw::barcelona_swipe_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	walk_by_stick();
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		hop_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The bounce off the floor (the original has it three times: the player's flight's, twice the
   computer's): the landing's sound, the variant on, facing the opponent, a hop away (x 0x300, y 0x800
   falling by 0x200) with animation 0x58 5. 'group_word' the sound request's id, then the hop's animation group
   (0x58) (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::hop_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	set_low_word(group_word, 0x58u);
	cycles(22);
	anim_loader = set_animation_reset(5u, player, group_word, loader_facing, anim_record);
}

/* The flight's landing: friction; falling onto the floor back to neutral (player_return_to_neutral);
   otherwise the animation advances. The same C as honda's oicho_throw_land_recover, at its own
   addresses. 'frame_word' the floor's gap, then the frame word (the original's D1). 'loader_facing' the facing byte,
   cleared for the return to neutral (the original's D2). 'anim_record' the animation record the advance goes on to
   (the original's A0). */
void claw::barcelona_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(p_player);
	cycles(p_player->vel_y >= 0 ? 22 : 20);
	if (p_player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 12);
		if (!zero)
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

/* Moves 4 pixels by the stick: left or right. */
void claw::walk_by_stick(void)
{
	const uint8_t stick = (uint8_t)player->curr_input;
	cycles((stick & 2u) != 0u ? 32 : 30);
	if ((stick & 2u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x40000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(48);
		return;
	}
	cycles((stick & 1u) != 0u ? 20 : 18);
	if ((stick & 1u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x40000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(48);
		return;
	}
	cycles(16);
}

/* The Izuna Drop by its variant (0x091232): the grab, the hop off the ground, the rise (the shared C), the
   hang in the air, the slam, its end. 'dispatch_word' the dispatch table's word, then what the handler it runs
   leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'frames_left' the frames left word, handed through (the original's D3). 'anim_record' the animation record the
   advance goes on to (the original's A0). */
void claw::izuna_drop(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_izuna_drop_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case IZUNA_GRAB:
		claw(p_player).izuna_grab(6u, dispatch_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case IZUNA_HOP:
		claw(p_player).izuna_hop(dispatch_word, anim_record);
		return;
	case IZUNA_RISE:
		friction_variant_and_advance(p_player, dispatch_word, anim_record);
		return;
	case IZUNA_HANG:
		claw(p_player).izuna_hang(dispatch_word, anim_record);
		return;
	case IZUNA_SLAM:
		claw(p_player).izuna_slam(dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case IZUNA_RECOVER:
		recover_to_neutral(dispatch_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(claw_izuna_drop_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* An Izuna Drop's grab (the original has it twice: the Izuna Drop's, animation 6, and the Rolling Izuna
   Drop's, 8): to the hang (variant 6) facing by the stick (left, or right), without it by his place
   against the stray word below his record (the screen's left, 0xC0 on); under 0x40 high instead on the
   ground to the hop (variant 2: x 0x10 his way, y 0x600 falling by 0x80, for 8 frames); its animation
   (0x58) with his voice. 'sound_id' the voice's sound id (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'anim_loader' the animation loader's address, handed back (the
   original's A4). */
void claw::izuna_grab(uint32_t anim_index, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->state_variant = IZUNA_HANG;
	player->facing = FACING_LEFT;
	const uint16_t sides = player->curr_input & 3u;
	cycles((sides != 0u) ? 62 : 60);
	if (sides != 0u)
	{
		cycles((sides & 2u) != 0u ? 20 : 18);
		if ((sides & 2u) == 0u)
		{
			player->facing = FACING_RIGHT;
			cycles(16);
		}
	}
	else
	{
		/* PLAYER(A6 - 0x7400)->stray_x: a negative displacement off his record, a quirk of the original */
		const uint16_t from_left = (uint16_t)(player->pos_x - PLAYER(address_of(player) - 0x7400u)->stray_x);
		cycles((from_left < 0xC0u) ? 42 : 40);
		if (from_left >= 0xC0u)
		{
			player->facing = FACING_RIGHT;
			cycles(26);
		}
	}
	player->facing_latch = player->facing;
	cycles(((uint16_t)player->pos_y >= 0x40u) ? 46 : 44);
	if ((uint16_t)player->pos_y < 0x40u)
	{
		player->pos_y = stage_ground_y;
		player->state_variant = IZUNA_HOP;
		player->vel_x = 0x10;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
		cycles((int8_t)player->facing < 0 ? 138 : 136);
		if ((int8_t)player->facing >= 0)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	uint32_t anim_group = 0x58u;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The hop off the ground (the original has it twice: the player's, the computer's; a counterpart of
   old_claw's, its C but for a few statements): counts the frames down (speed_select_timer's high byte);
   at their end the variant steps on to the rise, and its step (the shared C) at once. 'frame_word' the frame word
   the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void claw::izuna_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((frames - 1u & 0xFFu) << 8u);
	cycles((frames == 1u) ? 26 : 24);
	if (frames == 1u)
	{
		player->state_variant += 2u;
		cycles(16);
		friction_variant_and_advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The hang in the air: still (falling by 0x80); until a frame with its mark the animation advances, then
   the variant steps on. 'frame_word' the frame word the animation's advance leaves (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::izuna_hang(uint32_t &frame_word, uint32_t &anim_record)
{
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x80;
	cycles(((uint8_t)player->anim_frame == 0u) ? 86 : 84);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	cycles(32);
}

/* The Izuna Drop's slam (the original has it twice: the player's, the computer's): until the floor,
   friction; there the variant steps on, on the ground, and the throw's damage lands (reaction 2, 0x8C,
   pushed 0x40 his way) with the camera shake. 'hit_facing' the frame word, then his facing for the hit (the
   original's D1). 'hit_class' the hit's class word (the original's D2). 'effect_variant' the hit effect's variant
   byte (the original's D3). 'offset_x' the hit's x push, toward his facing (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void claw::izuna_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, hit_facing, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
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

/* The Rolling Izuna Drop by its variant (0x091372): the grab, the hop off the ground, the rise (the shared
   C), the hang, then three slams: the first (with a hold at the opponent's frame and a bounce after it),
   the second (the same), the last; its end. 'dispatch_word' the dispatch table's word, then what the handler it runs
   leaves (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void claw::rolling_izuna_drop(uint16_t substate, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_flying_barcelona_izuna_drop_phase_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case SUPER_DROP_GRAB:
		claw(p_player).izuna_grab(8u, dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SUPER_DROP_HOP:
		claw(p_player).super_drop_hop(p_player->claw.rolling_izuna_drop_super_phase, dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SUPER_DROP_RISE:
		friction_variant_and_advance(p_player, dispatch_word, anim_record);    /* (the original has its own copy) */
		return;
	case SUPER_DROP_HANG:
		claw(p_player).super_drop_hang(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SUPER_DROP_FIRST_SLAM:
		claw(p_player).super_drop_first_slam(0x84u, dispatch_word, sound_pan, third, throw_reach, anim_record, anim_loader);
		return;
	case SUPER_DROP_FIRST_HOLD:
		claw(p_player).super_drop_hold(dispatch_word, anim_record);
		return;
	case SUPER_DROP_FIRST_BOUNCE:
		claw(p_player).super_drop_first_bounce(dispatch_word, anim_record);
		return;
	case SUPER_DROP_SECOND_SLAM:
		claw(p_player).super_drop_second_slam(0x84u, dispatch_word, sound_pan, third, throw_reach, anim_record, anim_loader);
		return;
	case SUPER_DROP_SECOND_HOLD:
		claw(p_player).super_drop_hold(dispatch_word, anim_record);
		return;
	case SUPER_DROP_SECOND_BOUNCE:
		claw(p_player).super_drop_second_bounce(dispatch_word, anim_record);
		return;
	case SUPER_DROP_LAST_SLAM:
		claw(p_player).super_drop_last_slam(dispatch_word, sound_pan, third, throw_reach, anim_record, anim_loader);
		return;
	case SUPER_DROP_RECOVER:
		recover_to_neutral(dispatch_word, sound_pan, third, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(claw_flying_barcelona_izuna_drop_phase_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The Rolling Izuna Drop's hop off the ground (the original has it twice: the player's, with
   my.rolling_izuna_drop_super_phase, and the computer's, with my.cpu_super_phase): first the super's
   flash (phase 2, his actions locked); while the flash holds (hold_gate) nothing; then (phase 0xFF,
   unlocked) both players' sprite trails on, A0 the opponent; then counts the frames down
   (speed_select_timer's high byte) and at their end the variant steps on to the rise, and its step (the
   shared C) at once. 'anim_record' the animation record the advance goes on to, the opponent's record once the flash
   ends (the original's A0). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::super_drop_hop(uint8_t &phase, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t now = phase;
	const bool flash_over = now >> 7;
	cycles((now != 0u) ? 22 : 20);
	if (now == 0u)
	{
		phase = 2u;
		player->action_lock = 1u;
		cycles(44);
		super_effect_start(player, frame_word, sound_pan, third, anim_loader);
		return;
	}
	cycles(flash_over ? 10 : 8);
	if (flash_over)
	{
		const uint8_t frames = (uint8_t)(player->speed_select_timer >> 8u);
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((frames - 1u & 0xFFu) << 8u);
		cycles((frames == 1u) ? 26 : 24);
		if (frames == 1u)
		{
			player->state_variant += 2u;
			cycles(16);
			friction_variant_and_advance(player, frame_word, anim_record);
			return;
		}
		cycles(16);
		return;
	}
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		phase = 0xFFu;
		player->action_lock = 0u;
		ram_ref<struct player> opponent = anim_record;
		opponent = pointer_to((int16_t)player->opponent);
		opponent->sprite_trails = 1u;
		player->sprite_trails = 1u;
		cycles(76);
	}
	cycles(16);
}

/* The Rolling Izuna Drop's hang: first the super's flash (my.rolling_izuna_drop_super_phase 2, his
   actions locked); while the flash holds (hold_gate) nothing; then (phase 0xFF, unlocked) both players'
   sprite trails on, A0 the opponent; then still in the air (falling by 0x80) until a frame with its
   mark, the animation advancing, and the variant steps on (the frame's mark cleared). 'anim_record' the animation
   record the advance goes on to, the opponent's record once the flash ends (the original's A0). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void claw::super_drop_hang(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t phase = my.rolling_izuna_drop_super_phase;
	const bool flash_over = phase >> 7;
	cycles((phase != 0u) ? 22 : 20);
	if (phase == 0u)
	{
		my.rolling_izuna_drop_super_phase = 2u;
		player->action_lock = 1u;
		cycles(44);
		super_effect_start(player, frame_word, sound_pan, third, anim_loader);
		return;
	}
	cycles(flash_over ? 10 : 8);
	if (flash_over)
	{
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x80;
		cycles(((uint8_t)player->anim_frame == 0u) ? 86 : 84);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		player->state_variant += 2u;
		player->anim_frame &= 0xFF00u;
		cycles(48);
		return;
	}
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		my.rolling_izuna_drop_super_phase = 0xFFu;
		player->action_lock = 0u;
		ram_ref<struct player> opponent = anim_record;
		opponent = pointer_to((int16_t)player->opponent);
		opponent->sprite_trails = 1u;
		player->sprite_trails = 1u;
		cycles(76);
	}
	cycles(16);
}

/* The Rolling Izuna Drop's first slam (the original has it twice: the player's, effect 0x84, and the
   computer's, 4): until the floor, friction; there the variant steps on, on the ground, and the slam's
   effect lands (pushed 0x20 his way, 8 up) with 6 frames of hit freeze. 'hit_class' the slam's effect class (the
   original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the hit's x push,
   toward his facing (the original's D4). 'anim_loader' the animation loader's address, handed back (the original's
   A4). */
void claw::super_drop_first_slam(uint32_t effect, uint32_t &ground_gap, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	player->state_variant += 2u;
	player->pos_y = stage_ground_y;
	player->pending_damage_class = 0xFFu;
	hit_class = effect;
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFE0u);
	cycles((player->facing == FACING_LEFT) ? 122 : 120);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	ground_gap = hit_apply_effect(0xFFF8u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, anim_loader);
	player->hitfreeze_counter = 6u;
	cycles(32);
}

/* The hold after a slam (the original has it four times: the player's two, the computer's two): the
   animation advances; until a frame with its mark he is placed by the opponent's frame (the shared C),
   then the variant steps on, on the ground (the mark cleared). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void claw::super_drop_hold(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
		claw_player_place_from_opponent_frame(player, frame_slot, anim_record);
	else
	{
		player->state_variant += 2u;
		player->pos_y = stage_ground_y;
		player->anim_frame &= 0xFF00u;
		cycles(68);
	}
}

/* The bounce after the first slam (the original has it twice: the player's, the computer's): the
   animation advances; on a frame with its mark the variant steps on (the mark cleared) and he bounces
   (x 0x200 his way slowing by 8, y 0x800 falling by 0x80). 'frame_word' the frame word the animation's advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::super_drop_first_bounce(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->state_variant += 2u;
		player->anim_frame &= 0xFF00u;
		player->vel_x = 0x200;
		player->vel_y = 0x800;
		player->accel_x = 8;
		player->accel_y = 0x80;
		cycles((player->facing != FACING_LEFT) ? 118 : 116);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Rolling Izuna Drop's second slam (the original has it twice: the player's, effect 0x84, and the
   computer's, 4): the animation advances on a frame without the mark; friction; when falling onto the
   floor the variant steps on (the mark cleared), on the ground, and the slam's effect lands (pushed 0x20
   his way, 8 up) with 6 frames of hit freeze. 'frame_word' the frame word, then the floor's gap for the slam (the
   original's D1). 'hit_class' the slam's effect class (the original's D2). 'effect_variant' the hit effect's variant
   byte (the original's D3). 'offset_x' the hit's x push, toward his facing (the original's D4). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void claw::super_drop_second_slam(uint32_t effect, uint32_t &frame_word, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->state_variant += 2u;
			player->anim_frame &= 0xFF00u;
			player->pos_y = stage_ground_y;
			player->pending_damage_class = 0xFFu;
			hit_class = effect;
			set_low_byte(effect_variant, 2u);
			set_low_word(offset_x, 0xFFE0u);
			cycles((player->facing == FACING_LEFT) ? 138 : 136);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(18);
			frame_word = hit_apply_effect(0xFFF8u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, anim_loader);
			player->hitfreeze_counter = 6u;
			cycles(16);
		}
	}
	cycles(16);
}

/* The bounce after the second slam (the original has it twice: the player's, the computer's): the
   animation advances; on a frame with its mark the variant steps on (the mark cleared) and he bounces
   (x 0x200 his way slowing by 0x10, y 0x800 falling by 0x80). 'frame_word' the frame word the animation's advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::super_drop_second_bounce(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->state_variant += 2u;
		player->anim_frame &= 0xFF00u;
		player->vel_x = 0x200;
		player->vel_y = 0x800;
		player->accel_x = 0x10;
		player->accel_y = 0x80;
		cycles((player->facing != FACING_LEFT) ? 118 : 116);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Rolling Izuna Drop's last slam (the original has it twice: the player's, the computer's): the
   animation advances on a frame without the mark; friction; when falling onto the floor the variant
   steps on, on the ground (the mark cleared), and the throw's damage lands (reaction 2, 0xCC, pushed
   0x20 his way, 8 up, damage rows 1); the opponent's sprite trails off (A0 the opponent) and the
   camera shake. 'hit_facing' the frame word, then his facing for the hit (the original's D1). 'hit_class' the hit's
   class word (the original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the
   hit's x push, toward his facing (the original's D4). 'anim_record' the animation record the advance goes on to
   (the original's A0). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::super_drop_last_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, hit_facing, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, hit_facing, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->state_variant += 2u;
			player->pos_y = stage_ground_y;
			player->anim_frame &= 0xFF00u;
			hit_facing = player->facing;
			set_low_word(hit_class, 0xCCu);
			set_low_byte(effect_variant, 2u);
			player->damage_variance_row = 1u;
			player->damage_variance_row_hurt = 1u;
			set_low_word(offset_x, 0xFFE0u);
			cycles((player->facing == FACING_LEFT) ? 166 : 164);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(18);
			hit_apply_damage_bit6(2u, 0xFFF8u, 0x1180050u, hit_facing, hit_class, effect_variant, offset_x, ignored_2, anim_loader);
			ram_ref<struct player> opponent = anim_record;
			opponent = pointer_to((int16_t)player->opponent);
			opponent->sprite_trails = 0u;
			cycles(40);
			camera_shake_spawn_8_frames(anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* The Sky High Claw by its substate (0x0916FE): the jump to the wall (the Flying Barcelona's), the dive
   from it. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1). */
void claw::sky_high_claw(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_sky_high_claw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SKY_JUMP:
		barcelona_jump(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SKY_DIVE:
		sky_high_claw_dive(substate, dispatch_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_sky_high_claw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The dive from the wall by its variant (0x09170E): the launch, the flight, the landing, its end (the
   shared C's animation or neutral). 'dispatch_word' the dispatch table's word, then what the handler it runs leaves
   (the original's D1). 'throw_reach' the throw reach word, handed through (the original's D4). */
void claw::sky_high_claw_dive(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_cpu_sky_high_claw_dive_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case DIVE_LAUNCH:
		anim_loader = claw(p_player).sky_high_claw_launch(dispatch_word, loader_facing, anim_record);
		return;
	case DIVE_FLY:
		claw(p_player).sky_high_claw_flight(variant, dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DIVE_LAND:
		claw(p_player).dive_land(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DIVE_RECOVER:
		/* the shared C, the original's copy of it at its own addresses */
		anim::advance_or_neutral(dispatch_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(claw_cpu_sky_high_claw_dive_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on, 8 of super meter, the hit landed and the follow-up cleared, turned about 0x20
   higher, diving by his strength (the tables at 0x09175C: x and y velocity and their changes) with
   animation 0x5A 0. 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t claw::sky_high_claw_launch(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	cycles(38);
	super_meter_add(8u);
	my.special_hit_landed = 0u;
	player->facing ^= 1u;
	player->pos_y += 0x20u;
	my.follow_up_taken = 0u;
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.sky_high_claw_strength << 2);
	player->vel_x = claw_sky_high_claw_sub_2_state_variant_0_data[strength_x4 / 2u];
	player->vel_y = claw_sky_high_claw_launch_vel_y[strength_x4 / 2u];
	player->accel_x = claw_sky_high_claw_launch_accel_x[strength_x4 / 2u];
	player->accel_y = claw_sky_high_claw_launch_accel_y[strength_x4 / 2u];
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x5Au;
	cycles(204);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The dive: level off at the strength's height (claw_sky_high_claw_flight_data); the punch follow-up;
   friction (his way); then to the landing (variant 4, falling by 0x48) on a hit (bouncing back, x 0x100
   y 0x600, animation 4), on a push or against the wall (stopped, animation 6), or slowed under 0x500
   (x 0x300 his way, animation 4). 'work' the level-off height, the wall flags, then the landing's animation group
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
void claw::sky_high_claw_flight(uint16_t variant, uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	set_low_word(work, claw_sky_high_claw_flight_data[(int16_t)((variant & ~0xFFu) | my.sky_high_claw_strength) / 2]);
	cycles((int16_t)work < player->pos_y ? 48 : 46);
	if (player->pos_y <= (int16_t)work)
	{
		player->vel_y = 0;
		player->accel_y = 0;
		cycles(32);
	}
	cycles(18);
	sky_high_claw_follow_up(work, loader_facing, third, anim_record, anim_loader);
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
	cycles((my.special_hit_landed != 0u) ? 22 : 20);
	if (my.special_hit_landed != 0u)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0x100;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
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
	cycles((collision_push_flag != 0u) ? 22 : 20);
	if (collision_push_flag != 0u)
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
	set_low_byte(work, player->cornered_flag);
	work |= player->wall_contact;
	const uint8_t at_wall = work & (player->facing + 1u);
	set_low_byte(work, at_wall);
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
	cycles(player->vel_x < 0x500 ? 26 : 24);
	if (player->vel_x < 0x500)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0x300;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x48;
		cycles((player->facing != FACING_LEFT) ? 102 : 100);
		if (player->facing == FACING_LEFT)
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

/* The dive's landing (the original has it twice: the player's, the computer's): friction; on the floor
   the variant steps on to the end (on the ground) with animation 0x5A 5, its next frame and the landing's
   sound; otherwise the animation advances. 'frame_word' the floor's gap, the frame word, then the sound request's id
   (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
void claw::dive_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t new_loader = 0, ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 12);
	if (zero)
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

/* The Sky High Claw's follow-up: once taken the animation advances; otherwise a punch newly pressed takes
   it, with its animation (0x5A, by the strength's half, 1 on) and voice. 'frame_word' the frame word, the punches'
   mask, then the animation group (the original's D1). 'third' the sound request's third longword (the original's
   D3). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
void claw::sky_high_claw_follow_up(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t new_loader = 0, ignored = 0;

	cycles((my.follow_up_taken != 0u) ? 22 : 20);
	if (my.follow_up_taken != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	set_low_word(frame_word, 0x70u);
	cycles(26);
	input_edge((uint16_t)frame_word, ignored, zero);
	cycles(zero ? 10 : 8);
	if (zero)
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

/* The back flip by its substate (0x0918EC): its start, the takeoff, the flip, the landing, the hop, the
   hop's landing, its end (the shared C's animation or neutral). 'dispatch_word' the dispatch table's word, then what
   the handler it runs leaves (the original's D1). 'sound_pan' the sound request's pan (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
void claw::back_flip_punches(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_back_flip_punches_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case BACK_FLIP_START:
		anim_loader = claw(p_player).back_flip_punches_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case BACK_FLIP_TAKEOFF:
		claw(p_player).back_flip_takeoff(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case BACK_FLIP_AIR:
		claw(p_player).back_flip_air(dispatch_word, anim_record);
		return;
	case BACK_FLIP_LAND:
		claw(p_player).back_flip_land(dispatch_word, sound_pan, third, anim_loader);
		return;
	case BACK_FLIP_HOP:
		claw(p_player).back_flip_hop(dispatch_word, anim_record);
		return;
	case BACK_FLIP_HOP_LAND:
		claw(p_player).back_flip_hop_land(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case BACK_FLIP_RECOVER:
		advance_or_return_neutral_copy(dispatch_word, sound_pan, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(claw_back_flip_punches_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and flips back (x 0x300 away from his facing, y 0xA00 falling by 0xA0) with
   animation 0x42 0, then the takeoff's step at once. 'group_word' the animation group (0x42), then the frame word
   (the original's D1). */
uint32_t claw::back_flip_punches_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->vel_x = 0x300;
	cycles((player->facing == FACING_LEFT) ? 54 : 52);
	if (player->facing != FACING_LEFT)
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

/* The takeoff: the animation advances; on a frame without the mark the substate steps on with his voice,
   then the flip's step at once. 'frame_word' the frame word, then the voice's sound id (the original's D1). */
void claw::back_flip_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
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

/* The flip: the animation advances (its frame word dropped); on a frame with its mark the substate steps on;
   friction and the floor's clamp (ground_gap's low word its gap, the original's D1). */
void claw::back_flip_air(uint32_t &ground_gap, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t gap = 0, dropped_frame = 0, ignored = 0;

	cycles(18);
	anim::advance(player, dropped_frame, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, gap, zero); }
	cycles(16);
	set_low_word(ground_gap, gap);
}

/* The landing: friction; on the floor the substate steps on, stopped, with the landing's sound. 'ground_gap' the
   floor's gap, then the sound request's id (the original's D1). */
void claw::back_flip_land(uint32_t &ground_gap, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->vel_y = 0;
	cycles(42);
	sound_req_pair(player, ground_gap, sound_pan, third, kept_pointer);
}

/* The hop after the back flip (the original has it twice: the player's, the computer's): the animation
   advances; on its frame 2 the substate steps on and he hops (y 0x500) for 10 frames (the frame's mark
   cleared). 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void claw::back_flip_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->vel_y = 0x500;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
		player->anim_frame &= 0xFF00u;
		cycles(64);
	}
	cycles(16);
}

/* The hop's landing (the original has it twice: the player's, the computer's): counts the frames down
   (speed_select_timer's high byte), friction; on the floor the substate steps on with the animation's
   next frame and the landing's sound; otherwise on a frame without the mark the animation advances. 'frame_word' the
   floor's gap, then the frame word (the original's D1). */
void claw::back_flip_hop_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)(player->speed_select_timer >> 8u) - 1u & 0xFFu) << 8u);
	cycles(38);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 8);
	if (zero)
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
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* The short back flip by its substate (0x0919DA): its start, the takeoff, the landing, its end (the
   shared C's animation or neutral). 'dispatch_word' the dispatch table's word, then what the handler it runs leaves
   (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::back_flip_kicks(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_back_flip_kicks_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SHORT_FLIP_START:
		kept_pointer = claw(p_player).back_flip_kicks_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case SHORT_FLIP_TAKEOFF:
		claw(p_player).short_flip_takeoff(dispatch_word, sound_pan, third, kept_pointer, anim_record);
		return;
	case SHORT_FLIP_LAND:
		claw(p_player).back_flip_kicks_land(dispatch_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHORT_FLIP_RECOVER:
		advance_or_return_neutral_copy(dispatch_word, sound_pan, third, throw_reach, kept_pointer, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(claw_back_flip_kicks_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on and flips back (x 0x1C0 away from his facing, y 0x8C0 falling by 0xA0) with
   animation 0x42 1, then the takeoff's step at once. 'group_word' the animation group (0x42), then the frame word
   (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
uint32_t claw::back_flip_kicks_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->vel_x = 0x1C0;
	cycles((player->facing == FACING_LEFT) ? 54 : 52);
	if (player->facing != FACING_LEFT)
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

/* The short flip's takeoff (the original has it twice: the player's, the computer's): on a frame without
   the mark the substate steps on with the landing's sound; the animation advances. 'frame_word' the sound request's
   id, then the frame word (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void claw::short_flip_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The short flip's landing: on a frame without the mark the animation advances; friction; on the floor
   the substate steps on with the landing's sound and the animation's next frame. 'frame_word' the frame word, the
   floor's gap, then the sound request's id (the original's D1). */
void claw::back_flip_kicks_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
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

/* The computer's play of him (cpu_ai's row): outside the hit freeze, with cpu_move_mode set its special
   move by the action phase (0x0B2F70), otherwise its normal by the action mode; in the freeze counts it
   down. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_dispatch(uint16_t char_x4, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode != 0u)
	{
		cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
		if (p_player->hitfreeze_counter == 0u)
		{
			const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
			set_low_word(dispatch_word, claw_cpu_dispatch_table[(int16_t)move / 2]);
			cycles(40);
			switch ((int16_t)move)
			{
			case CPU_SCARLET_TERROR:
				cpu_scarlet_terror(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case CPU_ROLLING_CRYSTAL_FLASH:
				cpu_rolling_crystal_flash(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case CPU_IZUNA_DROP:
			case CPU_FLYING_BARCELONA_ATTACK:
			case CPU_ROLLING_IZUNA_DROP:
				cpu_flying_barcelona(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case CPU_SKY_HIGH_CLAW:
				cpu_sky_high_claw(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case CPU_BACK_FLIP_PUNCHES:
				cpu_back_flip_punches(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case CPU_BACK_FLIP_KICKS:
				cpu_back_flip_kicks(move, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			default:
				invalid_jump(claw_cpu_dispatch_table_ADDRESS + (int16_t)dispatch_word);
			}
		}
		cpu_hit_freeze(p_player);
	}
	else
	{
		cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
		if (p_player->hitfreeze_counter == 0u)
		{
			const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
			set_low_word(dispatch_word, claw_cpu_table[(int16_t)mode / 2]);
			cycles(40);
			switch ((int16_t)mode)
			{
			case ACTION_STAND:
				cpu_stand_normal(mode, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case ACTION_CROUCH:
				cpu_crouch_normal(mode, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			case ACTION_JUMP:
				cpu_air_throw(mode, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
				return;
			default:
				invalid_jump(claw_cpu_table_ADDRESS + (int16_t)dispatch_word);
			}
		}
		cpu_hit_freeze(p_player);
	}
}

/* Counts the computer's hit freeze down (cpu_dispatch has it twice); not at its end the count left is
   noted as its hit landed (in the byte of the player's my.scarlet_terror_strength). */
void claw::cpu_hit_freeze(ram_ref<struct player> p_player)
{
	const uint8_t left = p_player->hitfreeze_counter;
	p_player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		p_player->claw.scarlet_terror_strength = p_player->hitfreeze_counter;
		cycles(20);
	}
	cycles(16);
}

/* The computer's standing normal by its phase (0x0B2ACE): the punches, the kicks. 'dispatch_word' the dispatch
   table's word, then what the handler it runs leaves (the original's D1). */
void claw::cpu_stand_normal(uint16_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);

	set_low_word(dispatch_word, claw_cpu_stand_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(phase, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(phase, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_stand_normal_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The computer's standing punch by its strength (0x0B2ADE): the light one by reach, the medium and heavy
   ones with their throw. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void claw::cpu_punch(uint16_t phase, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);

	set_low_word(dispatch_word, claw_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch ((int16_t)strength)
	{
	case STRENGTH_LIGHT:
		cpu_far_or_near_normal(strength, claw_cpu_crouch_punch_table, claw_cpu_crouch_punch_table_ADDRESS, 1u, 0x2Au, 0x44u, 0u, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_or_throw(strength, false, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_or_throw(strength, true, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_punch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A computer's normal by reach, by its substate (the original has it four times, each with its table:
   the standing light punch's at 0x0B2AF0, the standing kicks' at 0x0B2CBA, 0x0B2CF4 and 0x0B2D2E): its
   start (cpu_far_or_near_start), then its animation (cpu_normal_animate). 'frame_word' the frame word the animation
   advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing
   set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers
   (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void claw::cpu_far_or_near_normal(uint16_t strength, const uint16_t *table, uint32_t table_address, uint8_t far_step, uint16_t reach, uint16_t anim_group, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_NORMAL_START:
		anim_loader = claw(p_player).cpu_far_or_near_start(far_step, reach, anim_group, sound_variant, frame_word, loader_facing, sound_third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* A computer's standing normal's start by reach: the substate on, the far step, the near one (one less)
   closer than the reach, with its animation (the group by its step) and sound. 'group_word' the animation group,
   then the sound request's id (the original's D1). 'sound_third' the sound request's third longword (the original's
   D3). */
uint32_t claw::cpu_far_or_near_start(uint8_t far_step, uint16_t reach, uint16_t anim_group, uint8_t sound_variant, uint32_t &group_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->action_step = far_step;
	cycles((player->x_gap >= reach) ? 58 : 56);
	if (player->x_gap < reach)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, anim_group);
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(sound_variant, player, group_word, loader_facing, sound_third, anim_loader);
	return anim_loader;
}

/* A computer's normal's animation (by the action table at 0x0B2ABC): at its end the CPU's neutral pick;
   on a frame with its mark, when the AI's projectile gate lets it and the stand checks pass, the normal
   again from its start (by the action mode, cpu_move_mode clear), or else the neutral pose's handler;
   otherwise the animation advances. 'frame_word' the frame word, then the dispatch table's word (the original's D1).
   'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   advance goes on to (the original's A0). */
void claw::cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		claw_cpu_neutral_pick(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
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
	cycles(36);
	player_methods(p_player).cpu_stand_checks(ignored, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	const uint16_t mode = p_player->action_mode;
	set_low_word(frame_word, claw_cpu_table[mode / 2u]);
	cycles(40);
	switch (mode)
	{
	case ACTION_STAND:
		cpu_stand_normal(mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		cpu_crouch_normal(mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		cpu_air_throw(mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium or heavy punch by its substate (the medium's table at 0x0B2B5A, the
   heavy's at 0x0B2C2C): its start (a throw try), its animation, the throw's start, its slam, its end.
   'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers
   (the original's D4). */
void claw::cpu_punch_or_throw(uint16_t strength, bool heavy, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t *const table = heavy ? claw_cpu_punch_or_throw_table : claw_cpu_far_or_near_normal_table;
	const uint32_t table_address = heavy ? claw_cpu_punch_or_throw_table_ADDRESS : claw_cpu_far_or_near_normal_table_ADDRESS;
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_NORMAL_START:
		if (heavy)
			anim_loader = claw(p_player).cpu_heavy_punch_start(dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record);
		else
			claw(p_player).cpu_medium_punch_start(dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		anim_loader = claw(p_player).cpu_throw_start(dispatch_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		claw(p_player).throw_hit(dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_THROW_RECOVER:
		cpu_throw_recover(dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)dispatch_word);
	}
}

/* The computer's standing medium punch's start: the substate on; without the throw try (or missing the
   throw) step 3, 2 closer than 0x1D, with its animation (0x44) and sound; the throw taken is step 6 with
   its animation, turned from the saved facing, the substate the throw's slam (4). 'group_word' the throw try's
   scratch, then the animation group (0x44) and the sound request's id (the original's D1). 'loader_facing' the
   facing byte the animation loader may leave (the original's D2). 'anim_record' the animation record the advance
   goes on to (the original's A0). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_medium_punch_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;

	player->substate += 2u;
	cycles((player->throw_try == 0u) ? 38 : 36);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, group_word, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_THROW_START;
			player->facing = player->facing_saved;
			player->facing ^= 1u;
			player->action_step = 6u;
			uint32_t anim_index = player->action_step;
			set_low_word(group_word, 0x44u);
			cycles(102);
			set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	player->action_step = 3u;
	cycles((player->x_gap >= 0x1Du) ? 42 : 40);
	if (player->x_gap < 0x1Du)
	{
		player->action_step = 2u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, 0x44u);
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, group_word, loader_facing, third, anim_loader);
}

/* Steps the substate on with the throw's animation (0x44 by its step). 'group_word' the animation group, left in its
   low word (the original's D1). */
uint32_t claw::cpu_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x44u;
	uint32_t anim_index = player->action_step;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's throw's end: until the frame word's high byte is set the animation advances; then the
   facing is latched, the AI's attack and projectile request cleared, and the CPU's neutral stand. 'frame_word' the
   frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void claw::cpu_throw_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	const uint8_t frame_high = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_high == 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		player->facing_latch = player->facing;
		cycles(30);
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The computer's standing heavy punch's start: the substate on; without the throw try (or missing the
   throw) step 5, 4 closer than 0x35, with its animation (0x44) and sound; the throw taken is step 7 with
   its animation and his voice, turned from the saved facing, the substate the throw's slam (4). 'group_word' the
   throw try's scratch, then the animation group (0x44) and the sound request's id (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_record' the animation
   record the advance goes on to (the original's A0). 'anim_loader' the animation loader's address, handed back (the
   original's A4). */
uint32_t claw::cpu_heavy_punch_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles((player->throw_try == 0u) ? 38 : 36);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, group_word, loader_facing, third, throw_reach, anim_record, ignored, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_THROW_START;
			player->facing = player->facing_saved;
			player->facing ^= 1u;
			player->action_step = 7u;
			uint32_t anim_index = player->action_step;
			uint32_t anim_group = 0x44u;
			cycles(110);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			group_word = 0x162008Cu;
			cycles(22);
			sound_req_player_saved(player, group_word, loader_facing, third, anim_loader);
			return anim_loader;
		}
	}
	player->action_step = 5u;
	cycles((player->x_gap >= 0x35u) ? 42 : 40);
	if (player->x_gap < 0x35u)
	{
		player->action_step = 4u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, 0x44u);
	cycles(38);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(2u, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's standing kick by its strength (0x0B2CA8), each by reach (animation group 0x46). 'dispatch_word' the
   dispatch table's word, then what the handler it runs leaves (the original's D1). */
void claw::cpu_kick(uint16_t phase, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((phase & ~0xFFu) | p_player->action_anim_sel);

	set_low_word(dispatch_word, claw_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch ((int16_t)strength)
	{
	case STRENGTH_LIGHT:
		cpu_far_or_near_normal(strength, claw_cpu_phase_j1_kick_light_table, claw_cpu_phase_j1_kick_light_table_ADDRESS, 1u, 0x18u, 0x46u, 0u, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_far_or_near_normal(strength, claw_cpu_phase_j1_kick_medium_table, claw_cpu_phase_j1_kick_medium_table_ADDRESS, 3u, 0x1Du, 0x46u, 1u, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_far_or_near_normal(strength, claw_cpu_phase_j1_kick_heavy_table, claw_cpu_phase_j1_kick_heavy_table_ADDRESS, 5u, 0x35u, 0x46u, 2u, dispatch_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_kick_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The computer's crouching normal by its phase (0x0B2D68): the punches, the kicks. 'dispatch_word' the dispatch
   table's word, then what the handler it runs leaves (the original's D1). */
void claw::cpu_crouch_normal(uint16_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);

	set_low_word(dispatch_word, claw_cpu_crouch_normal_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case ATTACK_PUNCH:
		cpu_crouch_punch(phase, dispatch_word, loader_facing, push_scratch, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_crouch_kick(phase, dispatch_word, loader_facing, push_scratch, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_crouch_normal_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The computer's crouching punch by its substate (0x0B2D78): its start, its animation. 'dispatch_word' the dispatch
   table's word, then what the handler it runs leaves (the original's D1). 'push_scratch' the push helpers' scratch
   word, handed through (the original's D3). */
void claw::cpu_crouch_punch(uint16_t phase, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_normal_by_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_NORMAL_START:
		anim_loader = claw(p_player).cpu_crouch_punch_start(dispatch_word, loader_facing, push_scratch, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(dispatch_word, loader_facing, push_scratch, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_normal_by_substate_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The substate on, the step by the strength's half with its animation (0x48) and sound. 'group_word' the animation
   group (0x48), then the sound request's id (the original's D1). 'third' the sound request's third longword (the
   original's D3). */
uint32_t claw::cpu_crouch_punch_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	set_low_word(group_word, 0x48u);
	cycles(74);
	set_animation(player, action_step, group_word, loader_facing, anim_record, anim_loader, negative);
	const uint8_t sound_variant = player->action_step;
	cycles(22);
	sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's crouching kick by its substate (0x0B2DA6): its start, its animation, the slide's start,
   the slide, the brake (the shared C), the slide's end. 'dispatch_word' the dispatch table's word, then what the
   handler it runs leaves (the original's D1). */
void claw::cpu_crouch_kick(uint16_t phase, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_crouch_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CROUCH_START:
		anim_loader = claw(p_player).cpu_crouch_kick_start(dispatch_word, loader_facing, push_scratch, anim_record);
		return;
	case CROUCH_ANIMATE:
		cpu_normal_animate(dispatch_word, loader_facing, push_scratch, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CROUCH_SLIDE_START:
		claw(p_player).cpu_crouch_slide_start(dispatch_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CROUCH_SLIDE:
		claw(p_player).cpu_crouch_slide_animate(dispatch_word, anim_record);
		return;
	case CROUCH_SLIDE_BRAKE:
		/* the shared C, the original's copy of it at its own addresses */
		friction_heading_advance(p_player);
		return;
	case CROUCH_SLIDE_RECOVER:
		cpu_crouch_slide_recover(dispatch_word, loader_facing, push_scratch, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_crouch_kick_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The substate on, the step by the strength's half with its animation (0x4A) and sound; the heavy one
   (step 2), the slide, steps on once more to the slide's start, with its sound on the opponent's
   side. 'group_word' the animation group (0x4A), then the sound request's id (the original's D1). 'third' the sound
   request's third longword (the original's D3). */
uint32_t claw::cpu_crouch_kick_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	set_low_word(group_word, 0x4Au);
	cycles(74);
	set_animation(player, action_step, group_word, loader_facing, anim_record, anim_loader, negative);
	const uint8_t step = player->action_step;
	cycles((step != 2u) ? 30 : 28);
	if (step != 2u)
	{
		cycles(10);
		sound_req_variant(step, player, group_word, loader_facing, third, anim_loader);
		return anim_loader;
	}
	player->substate += 2u;
	const uint8_t side = player->facing ^ 1u;
	group_word = 0x1A30195u;
	set_low_word(third, 0xC0u);
	cycles(66);
	sound_req_side(side, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* Steps the substate on and slides his way (x 0xE00 slowing by 0x100), with the slide's animation (0x4A
   by its step) and its sound by his facing. 'sound_id' the sound request's id word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound request's
   third longword (0xC0 in its low word) (the original's D3). 'anim_loader' the animation loader's address, handed
   back (the original's A4). */
void claw::cpu_crouch_slide_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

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
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x1A30195u;
	set_low_word(third, 0xC0u);
	cycles(30);
	sound_req_by_facing(player, sound_id, loader_facing, third, anim_loader);
}

/* Until a frame with its mark the animation advances; then the substate steps on. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void claw::cpu_crouch_slide_animate(uint32_t &frame_word, uint32_t &anim_record)
{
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

/* At the animation's end the CPU's neutral pick, otherwise the animation advances. The same C as
   player_neutral_anim_step, at its own addresses, but with his own neutral pick. 'frame_word' the frame word the
   advance or the neutral pick leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). */
void claw::cpu_crouch_slide_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		claw_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The computer's air throw by its substate (0x0B2E7A): its start, the hold to the frame's mark, the slam,
   the landing. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'overlap_flag' the overlap flag, handed through (the original's D4). */
void claw::cpu_air_throw(uint16_t mode, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((mode & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_AIR_THROW_START:
		anim_loader = claw(p_player).cpu_air_throw_start(dispatch_word, loader_facing, anim_record);
		return;
	case CPU_AIR_THROW_HOLD:
		claw(p_player).cpu_anim_advance_step_at_frame_zero(dispatch_word, anim_record);
		return;
	case CPU_AIR_THROW_SLAM:
		claw(p_player).cpu_air_throw_slam(dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_AIR_THROW_LAND:
		cpu_air_throw_land(dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_air_throw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, the computer's special active, facing the saved way (latched), with the throw's
   animation (0x54 0). 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t claw::cpu_air_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	player->cpu_special_active = 1u;
	const uint8_t facing = player->facing_saved;
	player->facing_latch = facing;
	player->facing = facing;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x54u;
	cycles(90);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* On a frame without the mark the substate steps on; the animation advances. The same C as
   anim_advance_step_at_frame_zero (of which character_shared has hawk's copy), at its own addresses. 'frame_word'
   the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void claw::cpu_anim_advance_step_at_frame_zero(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's air throw's slam: on a frame with its mark, or on landing (with the landing's animation,
   0x54 1, and sound), the substate steps on and the throw's hit lands (reaction 0xC, 0xB); otherwise
   friction and the animation. 'hit_facing' the frame word, the landing's animation group, then its facing for the
   hit (the original's D1). 'hit_class' the facing byte the animation loader may leave, then the hit's class word
   (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader'
   the animation loader's address, handed back (the original's A4). */
void claw::cpu_air_throw_slam(uint32_t &hit_facing, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		set_low_byte(hit_facing, player->facing);
		set_low_word(hit_class, 0xBu);
		cycles(50);
		hit_apply(0xCu, hit_facing, hit_class, damage, anim_record, anim_loader);
		return;
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, hit_facing, zero); }
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, hit_facing, anim_record);
		return;
	}
	player->ai_defense_flag = 0u;
	player->air_state = 0u;
	uint32_t anim_index = 1u;
	set_low_word(hit_facing, 0x54u);
	cycles(62);
	set_animation(player, anim_index, hit_facing, hit_class, anim_record, anim_loader, negative);
	cycles(18);
	sound_req_pair(player, hit_facing, hit_class, third, anim_loader);
	player->substate += 2u;
	set_low_byte(hit_facing, player->facing);
	set_low_word(hit_class, 0xBu);
	cycles(50);
	hit_apply(0xCu, hit_facing, hit_class, damage, anim_record, anim_loader);
}

/* The computer's air throw's landing: friction and the animation until the floor; there (with the
   landing's sound if still in the air) the special and the AI's attack and projectile request cleared,
   and the CPU's neutral stand. 'frame_word' the floor's gap, then the frame word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_air_throw_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		cycles(18);
		sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	}
	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(42);
	player->ai_attack_active = 0u;
	player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Scarlet Terror by its substate (0x0B2F8C): its start (by its action_anim_sel), the
   takeoff, the landing, its end (the CPU's neutral pick). 'dispatch_word' the dispatch table's word, then what the
   handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the
   original's D2). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_scarlet_terror(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_rolling_crystal_flash_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case TERROR_START:
		anim_loader = claw(p_player).terror_start(p_player->action_anim_sel, dispatch_word, loader_facing, anim_record);
		return;
	case TERROR_TAKEOFF:
		claw(p_player).cpu_scarlet_terror_takeoff(substate, dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TERROR_LAND:
		claw(p_player).terror_land(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TERROR_RECOVER:
		cpu_advance_or_pick(dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_rolling_crystal_flash_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* After the animation's step, on a frame without the mark the substate steps on and it takes off in the
   air by its action_anim_sel (the tables at 0x0B2FF2: x velocity and its change, y velocity and its
   change), toward its facing, with its voice. 'substate_word' the substate word, its high byte kept in the
   strength's index (the original's D0). 'frame_word' the frame word, then the voice's sound id (the original's D1). */
void claw::cpu_scarlet_terror_takeoff(uint16_t substate_word, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x4 = (uint16_t)((uint32_t)(uint16_t)((substate_word & ~0xFFu) | player->action_anim_sel) << 2);
		player->vel_x = claw_cpu_phase_e_takeoff_vel_x[(int16_t)strength_x4 / 2];
		player->accel_x = claw_cpu_phase_e_takeoff_accel_x[(int16_t)strength_x4 / 2];
		player->vel_y = claw_cpu_phase_e_takeoff_vel_y[(int16_t)strength_x4 / 2];
		player->accel_y = claw_cpu_phase_e_takeoff_accel_y[(int16_t)strength_x4 / 2];
		cycles((player->facing != FACING_LEFT) ? 164 : 162);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		frame_word = 0x162008Cu;
		cycles(22);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		return;
	}
	cycles(16);
}

/* The end of a computer's special move (the original has it twice: the Scarlet Terror's, the Sky High
   Claw's): until the animation's end it advances; then the CPU's neutral pick. The same C as
   anim_advance_or_cpu_pick, at its own addresses, but with his own neutral pick. 'frame_word' the frame word the
   advance or the neutral pick leaves (the original's D1). 'loader_facing' the facing byte, cleared for the neutral
   pick (the original's D2). */
void claw::cpu_advance_or_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	claw_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Rolling Crystal Flash by its substate (0x0B3056): its start, the leap, the landing
   (rolling on), its end. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void claw::cpu_rolling_crystal_flash(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_sky_high_claw_dive_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case ROLL_START:
		claw(p_player).cpu_rolling_crystal_flash_start(dispatch_word, loader_facing, anim_record, anim_loader);
		return;
	case ROLL_LEAP:
		claw(p_player).cpu_rolling_crystal_flash_leap(dispatch_word, anim_record);
		return;
	case ROLL_LAND:
		claw(p_player).roll_land(dispatch_word, anim_record);
		return;
	case ROLL_RECOVER:
		cpu_roll_recover(dispatch_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_sky_high_claw_dive_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, 0xA of super meter, the rolls by the strength's half (my.rolls_left) with the
   animation (0x56 by it), then the leap's step at once. 'group_word' the animation group (0x56), then the frame word
   (the original's D1). */
void claw::cpu_rolling_crystal_flash_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(0xAu);
	uint32_t rolls_left = player->action_anim_sel >> 1;
	my.rolls_left = rolls_left;
	group_word = 0x56u;
	cycles(58);
	set_animation(player, rolls_left, group_word, loader_facing, anim_record, anim_loader, negative);
	cpu_rolling_crystal_flash_leap(group_word, anim_record);
}

/* Until a frame without the mark the animation advances; then the substate steps on and it leaps forward
   (x 0x500, y 0x800 falling by 0x100, toward its facing, in the air), the animation advancing. 'frame_word' the
   frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void claw::cpu_rolling_crystal_flash_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_x = 0x500;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x100;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's Rolling Crystal Flash's end: until the frame word's high byte is set the animation
   advances; then the AI's attack and projectile request cleared, and the CPU's neutral stand. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'loader_facing' the facing byte, cleared for the neutral
   stand (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_roll_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((frame_high == 0u) ? 22 : 20);
	if (frame_high == 0u)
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
	cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Flying Barcelona moves by their substate (0x0B30FC): the jump to the wall, the flight
   from it, the Izuna Drop, the Rolling Izuna Drop. 'dispatch_word' the dispatch table's word, then what the handler
   it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). */
void claw::cpu_flying_barcelona(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_flying_barcelona_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case BARCELONA_JUMP:
		cpu_barcelona_jump(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case BARCELONA_FLIGHT:
		cpu_barcelona_flight(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case BARCELONA_IZUNA_DROP:
		cpu_izuna_drop(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case BARCELONA_ROLLING_IZUNA_DROP:
		cpu_rolling_izuna_drop(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_flying_barcelona_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The computer's jump to the wall by its variant (0x0B3110; the Sky High Claw's too): its start, the
   jump, reaching the wall, clinging to it. 'dispatch_word' the dispatch table's word, then what the handler it runs
   leaves (the original's D1). */
void claw::cpu_barcelona_jump(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_barcelona_jump_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case JUMP_START:
		anim_loader = claw(p_player).cpu_barcelona_jump_start(dispatch_word, loader_facing, push_scratch, anim_record);
		return;
	case JUMP_TO_WALL:
		claw(p_player).cpu_barcelona_jump_to_wall(dispatch_word, loader_facing, push_scratch, anim_record);
		return;
	case JUMP_WALL:
		cpu_barcelona_wall_reach(dispatch_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case JUMP_CLING:
		claw(p_player).barcelona_cling();
		return;
	default:
		invalid_jump(claw_barcelona_jump_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on with the jump's animation (0x58 0, the Sky High Claw's 7), then the jump's step at
   once. 'frame_word' the animation group (0x58), then the frame word (the original's D1). 'frames_left' the flight's
   frames (0x14) (the original's D3). */
uint32_t claw::cpu_barcelona_jump_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	uint32_t anim_index = 0u;
	cycles((player->action_phase != CPU_SKY_HIGH_CLAW) ? 46 : 44);
	if (player->action_phase == CPU_SKY_HIGH_CLAW)
	{
		anim_index = 7u;
		cycles(4);
	}
	set_low_word(frame_word, 0x58u);
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	cpu_barcelona_jump_to_wall(frame_word, loader_facing, frames_left, anim_record);
	return anim_loader;
}

/* Until a frame without the mark the animation advances; then the variant steps on and it jumps (in the
   air) toward the farther wall (the screen's left edge, or 0x180 on) in 0x14 frames, up to 0x90 under
   the screen's top (0x80 more, rising, slowing by 0x30), facing its way. 'speed_x' the frame word, or the x velocity
   to the wall (the original's D1). 'speed_y' the y velocity to the wall's height (the original's D2). 'frames_left'
   the flight's frames (0x14) (the original's D3). */
void claw::cpu_barcelona_jump_to_wall(uint32_t &speed_x, uint32_t &speed_y, uint32_t &frames_left, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, speed_x, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->air_state = 1u;
	speed_x = screen_x;
	const uint16_t from_left = (uint16_t)(player->pos_x - speed_x);
	cycles((from_left < 0xC0u) ? 78 : 76);
	if (from_left >= 0xC0u)
	{
		speed_x = (uint16_t)(speed_x + 0x180u);
		cycles(8);
	}
	speed_x = (uint32_t)(int16_t)(speed_x - player->pos_x) << 8;
	cycles(divs_cycles(speed_x, 0x14u));
	speed_x = m68k_divs(speed_x, 0x14u);
	cycles(52);
	player->vel_x = speed_x;
	frames_left = 0x14u;
	speed_y = (uint32_t)(int16_t)(screen_y + 0x90u - player->pos_y) << 8;
	cycles(divs_cycles(speed_y, 0x14u));
	speed_y = m68k_divs(speed_y, 0x14u);
	cycles(84);
	player->vel_y = speed_y;
	player->accel_x = 0;
	player->accel_y = 0x30;
	player->vel_y += 0x80u;
	player->facing = FACING_LEFT;
	cycles(player->vel_x < 0 ? 102 : 100);
	if (player->vel_x >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, speed_x, anim_record);
}

/* The computer's jump: falling onto the floor the CPU's neutral pick; under 0x40 high or off the wall the
   animation advances; at the wall the variant steps on to cling for 4 frames with its animation (0x50 0;
   1 when the word at action_phase, the phase and action_anim_sel, is 0xA: a word compare where the
   player's tests a byte, a quirk of the original). 'frame_word' the floor's gap, the frame word, or the cling's
   animation group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void claw::cpu_barcelona_wall_reach(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			claw_cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(((uint16_t)player->pos_y < 0x40u) ? 26 : 24);
	if ((uint16_t)player->pos_y < 0x40u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->cornered_flag == 0u) ? 22 : 20);
	if (player->cornered_flag == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x400u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 0u;
	const uint16_t phase_word = (((uint32_t)player->action_phase << 8u) | player->action_anim_sel);
	cycles((phase_word != 0xAu) ? 70 : 68);
	if (phase_word == 0xAu)
	{
		anim_index = 1u;
		cycles(8);
	}
	cycles(10);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's flight from the wall: the Rolling Izuna Drop (action phase 8) and the Izuna Drop (2) go
   to their grab at once; the Flying Barcelona Attack by its variant (0x0B3224): the aim, the glide, the
   fall, the bounce off the floor (the shared C's step at the frame's mark), the landing. 'dispatch_word' the
   dispatch table's word, then what the handler it runs leaves (the original's D1). 'third' the sound request's third
   longword (the original's D3). */
void claw::cpu_barcelona_flight(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->action_phase == CPU_ROLLING_IZUNA_DROP) ? 26 : 28);
	if (p_player->action_phase == CPU_ROLLING_IZUNA_DROP)
	{
		cpu_rolling_izuna_drop(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles((p_player->action_phase == CPU_IZUNA_DROP) ? 26 : 28);
	if (p_player->action_phase == CPU_IZUNA_DROP)
	{
		cpu_izuna_drop(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);
	set_low_word(dispatch_word, claw_cpu_barcelona_flight_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case FLIGHT_AIM:
		claw(p_player).cpu_barcelona_aim(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_GLIDE:
		claw(p_player).cpu_barcelona_glide(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_SWIPE:
		claw(p_player).cpu_barcelona_swipe_fall(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_BOUNCE:
		/* the shared C, the original's copy of it at its own addresses */
		anim::advance_step_variant_at_frame_zero(p_player, dispatch_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLIGHT_LAND:
		cpu_barcelona_land(dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_barcelona_flight_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on and flies from the wall at the opponent in 0x28 frames (0x8C0 more rising,
   slowing by 0x70), facing its way, with the flight's voice (0x8B, player 2's 0x161) and animation
   (0x58 1). 'group_word' the voice's sound id, then the animation group (0x58) (the original's D1). 'loader_facing'
   the y velocity left as the facing byte the animation loader may leave (the original's D2). 'third' the flight's
   frames, the sound request's third longword (the original's D3). */
void claw::cpu_barcelona_aim(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->state_variant += 2u;
	ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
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
	cycles(player->vel_x < 0 ? 102 : 100);
	if (player->vel_x >= 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	group_word = 0x161008Bu;
	cycles(30);
	sound_req_player_saved(player, group_word, vel_y, third, opponent.address);
	set_low_word(group_word, 0x58u);
	uint32_t anim_index = 1u;
	cycles(22);
	loader_facing = vel_y;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's glide (A0 the opponent): 0x40 or more apart across, or 0x80 or more up and down, it
   drifts with friction and on the floor bounces off it (variant 4, then hop_start), else the animation
   advances; closer it swipes the claw (8 of super meter, the variant on, animation 0x58 by the byte of
   the player's Sky High Claw command step, 2 on, facing right when flying left). 'frame_word' the floor's gap, the
   frame word, or the swipe's animation group (the original's D1). 'anim_record' the opponent's record, then the
   animation record the advance goes on to (the original's A0). */
void claw::cpu_barcelona_glide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	/* apart: friction, and on the floor the bounce off it (variant FLIGHT_SWIPE, then hop_start), else the
	   animation advances */
	const auto drift_or_bounce = [&]()
	{
		cycles(18);
		apply_friction(player);
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->state_variant = FLIGHT_SWIPE;
			cycles(26);
			hop_start(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	};

	ram_ref<struct player> opponent = anim_record;
	opponent = pointer_to((int16_t)player->opponent);
	const uint16_t across = player->pos_x - opponent->pos_x;
	uint16_t distance = across;
	cycles((int16_t)across >= 0 ? 46 : 44);
	if ((int16_t)across < 0)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	cycles((distance >= 0x40u) ? 18 : 16);
	if (distance >= 0x40u)
	{
		drift_or_bounce();
		return;
	}
	const uint16_t up_down = player->pos_y - opponent->pos_y;
	distance = up_down;
	cycles((int16_t)up_down >= 0 ? 34 : 32);
	if ((int16_t)up_down < 0)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	cycles((distance >= 0x80u) ? 18 : 16);
	if (distance >= 0x80u)
	{
		drift_or_bounce();
		return;
	}
	player->state_variant += 2u;
	cycles(38);
	super_meter_add(8u);
	uint32_t anim_index = (uint8_t)(my.sky_high_claw_motion_step + 2u);
	set_low_word(frame_word, 0x58u);
	player->facing = FACING_LEFT;
	cycles(player->vel_x >= 0 ? 82 : 80);
	if (player->vel_x < 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(10);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* After the swipe: friction, and on the floor it bounces off it (hop_start); otherwise the animation
   advances. 'frame_word' the floor's gap, then the frame word (the original's D1). 'loader_facing' the facing byte
   the animation loader may leave (the original's D2). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_barcelona_swipe_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		hop_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's flight's landing: friction; falling onto the floor the AI's attack and projectile request
   cleared, and the CPU's neutral after a plain jump; otherwise the animation advances. 'frame_word' the floor's gap,
   then the frame word (the original's D1). 'loader_facing' the facing byte, cleared for the neutral jump (the
   original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_barcelona_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles((!zero) ? 10 : 12);
		if (!zero)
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

/* The computer's Izuna Drop by its variant (0x0B33B4): the aim (with the throw try), the grab, the hop
   off the ground, the rise (the shared C), the hang, the slam, its end. 'dispatch_word' the dispatch table's word,
   then what the handler it runs leaves (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). */
void claw::cpu_izuna_drop(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_cpu_izuna_drop_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case CPU_IZUNA_AIM:
		claw(p_player).cpu_izuna_aim(dispatch_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_IZUNA_GRAB:
		cpu_izuna_grab(dispatch_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_IZUNA_HOP:
		claw(p_player).izuna_hop(dispatch_word, anim_record);
		return;
	case CPU_IZUNA_RISE:
		/* the shared C, the original's copy of it at its own addresses */
		friction_variant_and_advance(p_player, dispatch_word, anim_record);
		return;
	case CPU_IZUNA_HANG:
		claw(p_player).cpu_izuna_hang(dispatch_word, anim_record);
		return;
	case CPU_IZUNA_SLAM:
		claw(p_player).izuna_slam(dispatch_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_IZUNA_RECOVER:
		cpu_izuna_recover(dispatch_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_izuna_drop_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The throw try with the medium strength, then the aim at once. 'group_word' the aim's sound id, then its animation
   group (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'third' the sound request's third longword (the original's D3). */
void claw::cpu_izuna_aim(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->throw_try = 1u;
	player->action_anim_sel = STRENGTH_MEDIUM;
	cycles(42);
	cpu_barcelona_aim(group_word, loader_facing, third, anim_record, anim_loader);
}

/* The computer's Izuna Drop's grab: falling onto the floor the AI's attack and projectile request
   cleared, and the CPU's neutral after a plain jump; on a frame with its mark, or with the grab missed,
   the animation advances; the grab taken (throw immune) is the hang (variant 8), turned from the saved
   facing (latched), or under 0x40 high on the ground the hop (variant 4: x 0x10 its way, y 0x600 falling
   by 0x80, for 8 frames); its animation (0x58 6) with its voice. 'frame_word' the floor's gap, then the frame word
   (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'overlap_flag' the overlap flag, handed through (the
   original's D4). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader's address, handed back (the original's A4). */
void claw::cpu_izuna_grab(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_jump_plain(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	uint32_t throw_move = 2u;
	cycles(22);
	frame_word = player_methods(player).throw_attempt_air_ok(throw_move, loader_facing, third, overlap_flag, anim_record, anim_loader, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant = CPU_IZUNA_HANG;
	player->throw_immune = 1u;
	const uint8_t facing = player->facing_saved ^ 1u;
	player->facing_latch = facing;
	player->facing = facing;
	cycles(((uint16_t)player->pos_y >= 0x40u) ? 102 : 100);
	if ((uint16_t)player->pos_y < 0x40u)
	{
		player->pos_y = stage_ground_y;
		player->state_variant = CPU_IZUNA_HOP;
		player->vel_x = 0x10;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
		cycles((int8_t)player->facing < 0 ? 138 : 136);
		if ((int8_t)player->facing >= 0)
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
	frame_word = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's hang in the air: still (its fall unchanged); until a frame with its mark the animation
   advances, then the variant steps on. 'frame_word' the frame word the animation's advance leaves (the original's
   D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_izuna_hang(uint32_t &frame_word, uint32_t &anim_record)
{
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	cycles(((uint8_t)player->anim_frame == 0u) ? 70 : 68);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	cycles(32);
}

/* The end of the computer's Izuna Drop or Rolling Izuna Drop (the original has it twice): until the frame
   word's high byte is set the animation advances; then the facing is latched and the CPU's neutral
   pick. 'loader_facing' the facing byte, cleared for the neutral pick (the original's D2). */
void claw::cpu_izuna_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((frame_high == 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->facing_latch = p_player->facing;
	cycles(30);
	loader_facing = 0u;
	claw_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Rolling Izuna Drop by its variant (0x0B34FA): the aim (with the throw try), the grab, its
   start, the hop off the ground, the rise (the shared C), the hang, then the three slams (as the
   player's), its end. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void claw::cpu_rolling_izuna_drop(uint16_t substate, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_cpu_rolling_izuna_drop_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case CPU_SUPER_DROP_AIM:
		claw(p_player).cpu_super_drop_aim(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_GRAB:
		cpu_super_drop_grab(dispatch_word, sound_pan, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_SUPER_DROP_START:
		claw(p_player).cpu_super_drop_start(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_HOP:
		claw(p_player).super_drop_hop(p_player->claw.cpu_super_phase, dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_RISE:
		/* the shared C, the original's copy of it at its own addresses */
		friction_variant_and_advance(p_player, dispatch_word, anim_record);
		return;
	case CPU_SUPER_DROP_HANG:
		claw(p_player).cpu_super_drop_hang(dispatch_word, sound_pan, third, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_FIRST_SLAM:
		claw(p_player).super_drop_first_slam(4u, dispatch_word, sound_pan, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_FIRST_HOLD:
		claw(p_player).super_drop_hold(dispatch_word, anim_record);
		return;
	case CPU_SUPER_DROP_FIRST_BOUNCE:
		claw(p_player).super_drop_first_bounce(dispatch_word, anim_record);
		return;
	case CPU_SUPER_DROP_SECOND_SLAM:
		claw(p_player).super_drop_second_slam(4u, dispatch_word, sound_pan, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_SECOND_HOLD:
		claw(p_player).super_drop_hold(dispatch_word, anim_record);
		return;
	case CPU_SUPER_DROP_SECOND_BOUNCE:
		claw(p_player).super_drop_second_bounce(dispatch_word, anim_record);
		return;
	case CPU_SUPER_DROP_LAST_SLAM:
		claw(p_player).super_drop_last_slam(dispatch_word, sound_pan, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_SUPER_DROP_RECOVER:
		cpu_izuna_recover(dispatch_word, sound_pan, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_rolling_izuna_drop_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The throw try, then the aim at once. 'group_word' the aim's sound id, then its animation group (the original's
   D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void claw::cpu_super_drop_aim(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->throw_try = 1u;
	cycles(26);
	cpu_barcelona_aim(group_word, loader_facing, third, anim_record, anim_loader);
}

/* The computer's Rolling Izuna Drop's grab: falling onto the floor the AI's attack and projectile request
   cleared, and the CPU's neutral after a plain jump; on a frame without the mark the grab try, taken the
   variant on (throw immune, its super's phase cleared); the animation advances. 'frame_word' the floor's gap, then
   the frame word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'overlap_flag' the overlap flag, handed
   through (the original's D4). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_super_drop_grab(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_jump_plain(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		uint32_t throw_move = 2u;
		cycles(22);
		frame_word = player_methods(player).throw_attempt_air_ok(throw_move, loader_facing, third, overlap_flag, anim_record, anim_loader, zero, negative);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			player->state_variant += 2u;
			player->throw_immune = 1u;
			player->claw.cpu_super_phase = 0u;
			cycles(48);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's Rolling Izuna Drop's start: to the hang (variant 0xA), turned from the saved facing
   (latched); under 0x40 high instead (the opponent's byte +0x2B5 set, its sprite trails on) on the ground
   the first slam's variant (0xC: x 0x10 its way, y 0x600 falling by 0x80, 8 frames); its animation (0x58
   8) with its voice. 'sound_id' the voice's sound id (the original's D1). 'loader_facing' the facing byte the
   animation loader may leave (the original's D2). 'anim_loader' the animation loader's address, handed back (the
   original's A4). */
void claw::cpu_super_drop_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->state_variant = CPU_SUPER_DROP_HANG;
	const uint8_t facing = player->facing_saved ^ 1u;
	player->facing_latch = facing;
	player->facing = facing;
	cycles(((uint16_t)player->pos_y >= 0x40u) ? 86 : 84);
	if ((uint16_t)player->pos_y < 0x40u)
	{
		player->state_variant += 2u;
		mem_write8((int16_t)player->opponent + 0x2B5u, 1u);
		player->sprite_trails = 1u;
		player->pos_y = stage_ground_y;
		player->vel_x = 0x10;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x800u;
		cycles((int8_t)player->facing < 0 ? 182 : 180);
		if ((int8_t)player->facing >= 0)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	uint32_t anim_group = 0x58u;
	uint32_t anim_index = 8u;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x162008Cu;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The computer's Rolling Izuna Drop's hang: first the super's flash (my.cpu_super_phase 2, its actions
   locked); while the flash holds (hold_gate) nothing; then (phase 0xFF, unlocked); then still in the air
   (falling by 0x80) until a frame with its mark, the animation advancing, and the variant steps on (the
   frame's mark cleared). 'anim_loader' the animation loader's address, handed back (the original's A4). */
void claw::cpu_super_drop_hang(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t phase = my.cpu_super_phase;
	const bool flash_over = phase >> 7;
	cycles((phase != 0u) ? 22 : 20);
	if (phase == 0u)
	{
		my.cpu_super_phase = 2u;
		player->action_lock = 1u;
		cycles(44);
		super_effect_start(player, frame_slot, sound_pan, third, anim_loader);
		return;
	}
	cycles(flash_over ? 10 : 8);
	if (flash_over)
	{
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x80;
		cycles(((uint8_t)player->anim_frame == 0u) ? 86 : 84);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			anim::advance(player, frame_slot, anim_record);
			return;
		}
		player->state_variant += 2u;
		player->anim_frame &= 0xFF00u;
		cycles(48);
		return;
	}
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		my.cpu_super_phase = 0xFFu;
		player->action_lock = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The computer's Sky High Claw by its substate (0x0B3898): the jump to the wall (the Flying Barcelona's),
   the dive from it. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's
   D1). */
void claw::cpu_sky_high_claw(uint16_t move, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_sky_high_claw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SKY_JUMP:
		cpu_barcelona_jump(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case SKY_DIVE:
		cpu_sky_high_claw_dive(substate, dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_sky_high_claw_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The computer's dive from the wall by its variant (0x0B38A8): the launch, the flight, the landing, its
   end (the CPU's neutral pick). 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the
   original's D1). */
void claw::cpu_sky_high_claw_dive(uint16_t substate, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((substate & ~0xFFu) | p_player->state_variant);

	set_low_word(dispatch_word, claw_cpu_scarlet_terror_table[(int16_t)variant / 2]);
	cycles(40);
	switch ((int16_t)variant)
	{
	case DIVE_LAUNCH:
		anim_loader = claw(p_player).cpu_sky_high_claw_launch(variant, dispatch_word, loader_facing, anim_record);
		return;
	case DIVE_FLY:
		claw(p_player).cpu_sky_high_claw_flight(variant, dispatch_word, loader_facing, anim_record, anim_loader);
		return;
	case DIVE_LAND:
		claw(p_player).dive_land(dispatch_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DIVE_RECOVER:
		cpu_advance_or_pick(dispatch_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(claw_cpu_scarlet_terror_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the variant on, 8 of super meter, its hit landed (the byte of the player's
   my.scarlet_terror_strength) and the follow-up cleared, turned about 0x20 higher, diving by its
   action_anim_sel (the tables at 0x0B38F8: x and y velocity and their changes; D0's high byte in the
   index, as in the original) with animation 0x5A 0. 'variant_word' the variant word, its low byte the super meter's
   8 and its high byte kept in the strength's index (the original's D0). 'group_word' the animation group, left in
   its low word (the original's D1). */
uint32_t claw::cpu_sky_high_claw_launch(uint16_t variant_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	variant_word = (uint16_t)((variant_word & ~0xFFu) | 8u);
	cycles(42);
	super_meter_add((uint8_t)variant_word);
	my.scarlet_terror_strength = 0u;
	player->facing ^= 1u;
	player->pos_y += 0x20u;
	my.follow_up_taken = 0u;
	uint16_t strength_x4 = (uint16_t)((variant_word & ~0xFFu) | player->action_anim_sel);
	strength_x4 = (uint16_t)((uint32_t)strength_x4 << 2);
	player->vel_x = claw_cpu_phase_a_sub_2_anim_start_vel_x[(int16_t)strength_x4 / 2];
	player->vel_y = claw_cpu_phase_a_sub_2_anim_start_vel_y[(int16_t)strength_x4 / 2];
	player->accel_x = claw_cpu_phase_a_sub_2_anim_start_accel_x[(int16_t)strength_x4 / 2];
	player->accel_y = claw_cpu_phase_a_sub_2_anim_start_accel_y[(int16_t)strength_x4 / 2];
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x5Au;
	cycles(204);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's dive: level off at its strength's height (claw_cpu_scarlet_terror_slide_start_pos_y);
   no follow-up (cpu_no_follow_up); friction (its way); then to the landing (variant 4, falling by 0x48) on a hit
   (its hit landed: bouncing back, x 0x100 y 0x600, animation 4), on a push or against the wall (stopped,
   animation 6), or slowed under 0x500 (x 0x300 its way, animation 4). 'group_word' the landing's animation group,
   left in its low word (the original's D1). */
void claw::cpu_sky_high_claw_flight(uint16_t variant, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t anim_index = 0;

	uint32_t work = claw_cpu_scarlet_terror_slide_start_pos_y[(int16_t)((variant & ~0xFFu) | player->action_anim_sel) / 2];
	cycles((int16_t)work < player->pos_y ? 48 : 46);
	if (player->pos_y <= (int16_t)work)
	{
		player->vel_y = 0;
		player->accel_y = 0;
		cycles(32);
	}
	cycles(18);
	cpu_no_follow_up();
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
	cycles((my.scarlet_terror_strength != 0u) ? 22 : 20);
	if (my.scarlet_terror_strength != 0u)
	{
		player->state_variant = DIVE_LAND;
		player->vel_x = 0x100;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		work = 0x5Au;
		anim_index = 4u;
		cycles(22);
		set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
	}
	else
	{
		cycles((collision_push_flag != 0u) ? 22 : 20);
		if (collision_push_flag != 0u)
		{
			player->state_variant = DIVE_LAND;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0x48;
			work = 0x5Au;
			anim_index = 6u;
			cycles(102);
			set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
		}
		else
		{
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
				work = 0x5Au;
				anim_index = 6u;
				cycles(102);
				set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
			}
			else
			{
				cycles(player->vel_x < 0x500 ? 26 : 24);
				if (player->vel_x < 0x500)
				{
					player->state_variant = DIVE_LAND;
					player->vel_x = 0x300;
					player->vel_y = 0;
					player->accel_x = 0;
					player->accel_y = 0x48;
					cycles((player->facing != FACING_LEFT) ? 102 : 100);
					if (player->facing == FACING_LEFT)
					{
						player->vel_x = 0u - player->vel_x;
						player->accel_x = 0u - player->accel_x;
						cycles(32);
					}
					work = 0x5Au;
					anim_index = 4u;
					cycles(22);
					set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
				}
				else
					cycles(16);
			}
		}
	}
	set_low_word(group_word, work);
}

/* Does nothing: where the player's dive has its follow-up (sky_high_claw_follow_up). */
void claw::cpu_no_follow_up(void)
{
	cycles(16);
}

/* The computer's back flip by its substate (0x0B3A54): its start, the takeoff, the flip, the landing, the
   hop, the hop's landing, its end. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves
   (the original's D1). */
void claw::cpu_back_flip_punches(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_back_flip_punches_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case BACK_FLIP_START:
		kept_pointer = claw(p_player).cpu_back_flip_punches_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case BACK_FLIP_TAKEOFF:
		claw(p_player).cpu_back_flip_takeoff(dispatch_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BACK_FLIP_AIR:
		claw(p_player).cpu_back_flip_air(dispatch_word, anim_record);
		return;
	case BACK_FLIP_LAND:
		claw(p_player).cpu_back_flip_land(dispatch_word, sound_pan, third, kept_pointer);
		return;
	case BACK_FLIP_HOP:
		claw(p_player).back_flip_hop(dispatch_word, anim_record);
		return;
	case BACK_FLIP_HOP_LAND:
		claw(p_player).back_flip_hop_land(dispatch_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BACK_FLIP_RECOVER:
		cpu_back_flip_punches_recover(dispatch_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(claw_cpu_back_flip_punches_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, 5 of super meter, and flips back (x 0x300 away from its facing, y 0xA00 falling
   by 0xA0) with animation 0x42 5 (the meter's 5 kept for the index, as in the original), then the
   takeoff's step at once. 'group_word' the animation group (0x42), then the frame word (the original's D1). */
uint32_t claw::cpu_back_flip_punches_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	const uint8_t meter_and_anim = 5u;
	cycles(38);
	super_meter_add(meter_and_anim);
	player->vel_x = 0x300;
	cycles((player->facing == FACING_LEFT) ? 38 : 36);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0xA0;
	set_low_word(group_word, 0x42u);
	cycles(74);
	uint32_t anim_loader = set_animation_reset(meter_and_anim, player, group_word, loader_facing, anim_record);
	cpu_back_flip_takeoff(group_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The takeoff: the animation advances; on a frame without the mark the substate steps on with its voice,
   then the flip's step at once. 'frame_word' the frame word, then the voice's sound id (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_back_flip_takeoff(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		frame_word = 0x162008Cu;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		cpu_back_flip_air(frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The flip: the animation advances; on a frame with its mark the substate steps on; friction. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to
   (the original's A0). */
void claw::cpu_back_flip_air(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(10);
	apply_friction(player);
}

/* The landing: friction; on the floor the substate steps on, on the ground and stopped, with the
   landing's sound. 'ground_gap' the floor's gap, then the sound request's id (the original's D1). */
void claw::cpu_back_flip_land(uint32_t &ground_gap, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->pos_y = stage_ground_y;
	player->vel_y = 0;
	cycles(62);
	sound_req_pair(player, ground_gap, sound_pan, third, kept_pointer);
}

/* The computer's back flip's end: until the animation's end it advances; then the AI's attack and
   projectile request cleared, and the CPU's neutral stand. Like player_stand_request_check_b, at its own
   addresses, but with other charges (the original's). 'frame_word' the frame word the animation's advance leaves
   (the original's D1). 'loader_facing' the facing byte, cleared for the neutral stand (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_back_flip_punches_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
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
	cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's short back flip by its substate (0x0B3B4A): its start, the takeoff, the landing, its
   end. 'dispatch_word' the dispatch table's word, then what the handler it runs leaves (the original's D1).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void claw::cpu_back_flip_kicks(uint16_t move, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);

	set_low_word(dispatch_word, claw_cpu_back_flip_kicks_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SHORT_FLIP_START:
		kept_pointer = claw(p_player).cpu_back_flip_kicks_start(dispatch_word, sound_pan, third, anim_record);
		return;
	case SHORT_FLIP_TAKEOFF:
		claw(p_player).short_flip_takeoff(dispatch_word, sound_pan, third, kept_pointer, anim_record);
		return;
	case SHORT_FLIP_LAND:
		claw(p_player).cpu_back_flip_kicks_land(dispatch_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SHORT_FLIP_RECOVER:
		cpu_back_flip_kicks_recover(dispatch_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(claw_cpu_back_flip_kicks_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps the substate on, 5 of super meter, and flips back (x 0x1C0 away from its facing, y 0x8C0 falling
   by 0xA0) with animation 0x42 1, then the takeoff's step at once. 'group_word' the animation group (0x42), then the
   frame word (the original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's
   D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
uint32_t claw::cpu_back_flip_kicks_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	player->vel_x = 0x1C0;
	cycles((player->facing == FACING_LEFT) ? 38 : 36);
	if (player->facing != FACING_LEFT)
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

/* The computer's short flip's landing: on a frame without the mark the animation advances; friction; on
   the floor the substate steps on with the landing's sound. 'frame_word' the frame word, the floor's gap, then the
   sound request's id (the original's D1). */
void claw::cpu_back_flip_kicks_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	cycles(26);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* At the animation's end the CPU's neutral pick, otherwise the animation advances. The same C as
   player_neutral_anim_step, at its own addresses, but with his own neutral pick and other charges. 'loader_facing'
   the facing byte the neutral pick may leave (the original's D2). */
void claw::cpu_back_flip_kicks_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
		claw_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	else
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	}
}
