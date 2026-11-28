/**
 *    Name:        characters/old/old_boxer.cpp
 *    Description: the earlier versions' Balrog (the boxer): his attack starts, his special moves' commands (the
 *                 Dash Straight, the Dash Upper, the Buffalo Headbutt and the Turn Punch) and the reversal, his
 *                 normals and throw, and his special moves. Mostly the same moves as characters/boxer.cpp with
 *                 older numbers.
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, counted in attacks_started, a standing normal (action
   mode ACTION_STAND): the punch's (action phase ATTACK_PUNCH) or the kick's, by the strength (its jump table
   0x0A2262, the kick's 0x0A230E). p_zero set where there was no edge, else clear. 'picked_strength' the strength
   the attack button's edge picks, then the jump table's offset (the original's D1). As boxer::input_edge_i. */
void old_boxer::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	player->action_mode = ACTION_STAND;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase != ATTACK_PUNCH) ? 54 : 56);
	const uint16_t strength = (uint16_t)((decoded & ~0xFFu) | player->action_anim_sel);
	if (action_phase != ATTACK_PUNCH)
	{
		set_low_word(picked_strength, old_boxer_attack_check_i_uint16_t_table[strength / 2u]);
		cycles(48);
		switch (strength)
		{
		case STRENGTH_LIGHT:
			stand_light_kick(picked_strength, sound_pan, third, kept_pointer);
			break;
		case STRENGTH_MEDIUM:
			stand_kick_by_reach(3u, 0x1Fu, 1u, 1u, picked_strength, sound_pan, third, kept_pointer);
			break;
		case STRENGTH_HEAVY:
			stand_kick_by_reach(4u, 0x29u, 2u, 2u, picked_strength, sound_pan, third, kept_pointer);
			break;
		default:
			invalid_jump(old_boxer_attack_check_i_uint16_t_table_ADDRESS + (int16_t)picked_strength);
		}
		cycles(20);
		return;
	}
	set_low_word(picked_strength, old_boxer_input_edge_i_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_light_punch(picked_strength, sound_pan, third, kept_pointer);
		break;
	case STRENGTH_MEDIUM:
		stand_punch_or_throw(4u, 0x29u, 2u, 0xBu, 5u, 2u, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case STRENGTH_HEAVY:
		stand_punch_or_throw(3u, 0x1Fu, 1u, 3u, 6u, 1u, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_boxer_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start: on an attack button's edge, counted in attacks_started, a crouching normal (action
   mode ACTION_CROUCH), its step and its sound by the strength; a light punch can be chained (light_attack, anim
   group 0x44, button 0x10). p_zero set where there was no edge, else clear. 'picked_strength' the strength the
   attack button's edge picks, then what the sound request leaves there (the original's D1). 'sound_pan' the sound
   request's pan, as the sound request leaves it (the original's D2). 'third' the sound request's third longword,
   as it leaves it (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). As
   boxer::input_edge_j. */
void old_boxer::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase != ATTACK_PUNCH) ? 54 : 56);
	if (action_phase == ATTACK_PUNCH)
	{
		my.light_attack = 0u;
		const uint8_t strength = player->action_anim_sel;
		cycles((strength != STRENGTH_LIGHT) ? 38 : 36);
		if (strength == STRENGTH_LIGHT)
		{
			my.light_attack = 1u;
			my.normal_anim_group = 0x44u;
			my.attack_button = 0x10u;
			cycles(48);
		}
	}
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(50);
	sound_req_variant(action_step, player, picked_strength, sound_pan, third, kept_pointer);
	cycles(20);
}

/* The K bank's attack start: on an attack button's edge, counted in attacks_started, a jumping normal (action
   mode ACTION_JUMP): the attack's step (3 more when moving), its sound and its animation (group 0x48, the kick's
   0x4A). p_zero set where there was no edge, else clear; p_negative cleared. 'anim_group' the strength the attack
   button's edge picks, then the animation group (the original's D1). 'third' the sound request's third longword,
   as it leaves it (the original's D3). As boxer::input_edge_k without its walk nudge. */
void old_boxer::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.light_attack = 0u;
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(98);
	sound_req_variant(action_step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x48u);
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Au);
		cycles(8);
	}
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 22 : 20);
	if (vel_x != 0u)
	{
		player->action_step += 3u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	cycles(20);
	p_zero = false;
	p_negative = false;
}

/* The special moves' commands, every frame: the Dash Straight's, the Dash Upper's, the Buffalo Headbutt's and
   the Turn Punch's with the punches, then the Turn Punch's with the kicks (its step by the table 0x0A210C).
   'scratch' the command table's entry, then what the command's steps leave there, handed back (the original's
   D1). */
uint32_t old_boxer::motion_driver(uint32_t scratch)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	scratch = charge_command_step(dash_straight_command(), scratch);
	cycles(18);
	scratch = charge_command_step(dash_upper_command(), scratch);
	cycles(18);
	scratch = buffalo_headbutt_motion(scratch);
	cycles(18);
	scratch = turn_punch_motion(scratch);
	cycles(10);
	const uint8_t step = my.turn_punch_kick_motion_step;
	set_low_word(scratch, old_boxer_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case HOLD_START:
		hold_start(KICKS, my.turn_punch_kick_motion_step, my.turn_punch_kick_timer, my.turn_punch_kick_hold);
		return scratch;
	case HOLD_COUNT:
		hold_count(KICKS, my.turn_punch_kick_motion_step, my.turn_punch_kick_hold, my.turn_punch_kick_timer, my.turn_punch_kick_level);
		return scratch;
	case HOLD_RELEASE:
		return turn_punch_kick_release(scratch);
	default:
		invalid_jump(old_boxer_motion_driver_table_ADDRESS + (int16_t)scratch);
	}
}

/* The two dashes' commands: back charged, then forward and a button of a set, each with its own fields of
   the record and its own tables (the original has the steps twice). The Dash Straight's strength pick does not
   read the reversal latch. */
old_boxer::charge_command old_boxer::dash_straight_command(void)
{
	return { my.dash_straight_motion_step, my.dash_straight_charge_timer, my.dash_straight_motion_window,
		my.dash_straight_press_timer, my.dash_straight_strength_limit, my.dash_straight_strength_pending,
		my.dash_straight_strength, old_boxer_dash_straight_motion_table, old_boxer_dash_straight_motion_table_ADDRESS,
		old_boxer_charge_data, old_boxer_dash_straight_motion_window_seed_random_data,
		PUNCHES, DASH_STRAIGHT, false, 24u };
}

old_boxer::charge_command old_boxer::dash_upper_command(void)
{
	return { my.dash_upper_motion_step, my.dash_upper_charge_timer, my.dash_upper_motion_window,
		my.dash_upper_press_timer, my.dash_upper_strength_limit, my.dash_upper_strength_pending,
		my.dash_upper_strength, old_boxer_charge_command_step_table, old_boxer_charge_command_step_table_ADDRESS,
		old_boxer_dash_upper_motion_dash_upper_charge_timer, old_boxer_dash_upper_motion_windows,
		KICKS, DASH_UPPER, true, 24u };
}

/* The Buffalo Headbutt's: down charged, then up and a punch. Its steps to the direction are its own
   (buffalo_headbutt_motion); the rest is the dashes'. */
old_boxer::charge_command old_boxer::buffalo_headbutt_command(void)
{
	return { my.buffalo_headbutt_motion_step, my.buffalo_headbutt_charge_timer,
		my.buffalo_headbutt_motion_window, my.buffalo_headbutt_press_timer,
		my.buffalo_headbutt_strength_limit, my.buffalo_headbutt_strength_pending,
		my.buffalo_headbutt_strength, old_boxer_buffalo_headbutt_motion_table,
		old_boxer_buffalo_headbutt_motion_table_ADDRESS, old_boxer_headbutt_charge_start_data,
		old_boxer_move_c0_windows, PUNCHES, BUFFALO_HEADBUTT, true, 28u };
}

/* A dash's command, by its step through its table (0x0A1D5E, 0x0A1EAE). 'scratch' the command table's entry,
   then what the command's steps leave there, handed back (the original's D1). */
uint32_t old_boxer::charge_command_step(const charge_command &command, uint32_t scratch)
{
	const uint8_t step = command.motion_step;
	set_low_word(scratch, command.table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(command);
		return scratch;
	case CHARGE_BACK:
		charge_back(command);
		return scratch;
	case CHARGE_LET_GO:
		charge_let_go(command);
		return scratch;
	case CHARGE_DIRECTION:
		return charge_direction(command, scratch);
	case CHARGE_BUTTON:
		return charge_button(command, scratch);
	default:
		invalid_jump(command.table_address + (int16_t)scratch);
	}
}

/* Starts the charge with its time (0x0983C0, 0x0983C1). */
void old_boxer::charge_start(const charge_command &command)
{
	command.motion_step += 2u;
	command.charge_timer = command.charge_time;
	cycles(64);
}

/* While back is held, counts the charge down and steps on at its end; letting go starts it again. */
void old_boxer::charge_back(const charge_command &command)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		command.charge_timer = command.charge_time;
		cycles(48);
		return;
	}
	const uint8_t timer = command.charge_timer;
	command.charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		command.motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Charged, waits for back to be let go, then steps on with a random window (0x0A1DAE, 0x0A1EFE) for forward. */
void old_boxer::charge_let_go(const charge_command &command)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back == 0u)
	{
		bool zero = false;
		uint32_t ignored = 0;

		command.motion_step += 2u;
		cycles(34);
		const uint32_t random = rng(ignored, zero);
		command.motion_window = command.windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* Within the window, forward (and nothing else of the stick) completes the command; at the window's end it
   starts over. 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t old_boxer::charge_direction(const charge_command &command, uint32_t scratch)
{
	const uint8_t window = command.motion_window;
	command.motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		command.motion_step = CHARGE_START;
		cycles(16);
		cycles(16);
		return scratch;
	}
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		cycles(16);
		return scratch;
	}
	return charge_direction_made(command, scratch);
}

/* The direction made: steps on to the button with a press window of 8 frames and the full count of
   presses (6), and takes a button of the set pressed or released now. 'scratch' the command table's entry, then what
   the command's steps leave there, handed back (the original's D1). */
uint32_t old_boxer::charge_direction_made(const charge_command &command, uint32_t scratch)
{
	bool zero = false;
	uint32_t pressed = 0;

	command.motion_step += 2u;
	command.press_timer = 8u;
	command.strength_limit = 6u;
	set_low_word(scratch, command.buttons);
	cycles(74);
	input_edge((uint16_t)scratch, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)scratch, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return scratch;
		}
	}
	return charge_strength_pick(command, (uint16_t)pressed);
}

/* Waits for a button of the set pressed or released while the press window lasts. 'scratch' the command table's
   entry, then what the command's steps leave there, handed back (the original's D1). */
uint32_t old_boxer::charge_button(const charge_command &command, uint32_t scratch)
{
	bool zero = false;
	uint32_t pressed = 0;

	set_low_word(scratch, command.buttons);
	cycles(26);
	input_edge((uint16_t)scratch, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)scratch, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			charge_press_window(command);
			return scratch;
		}
	}
	return charge_strength_pick(command, (uint16_t)pressed);
}

/* The strength by the button (0 light, 1 medium, else 2 heavy); while the count of presses still allows it,
   it is the reversal's (unless one is latched, where the command reads the latch) and, with the button held, the
   move is committed; otherwise a reversal flag latches it. Hands back what the count was tested with, or what the
   commit leaves there. */
uint32_t old_boxer::charge_strength_pick(const charge_command &command, uint16_t pressed)
{
	bool zero = false;
	uint32_t ignored = 0;
	const uint16_t light = command.buttons & 0x110u, medium = command.buttons & 0x220u;

	uint32_t strength = 0u;
	cycles((pressed & light) != 0u ? 24 : 22);
	if ((pressed & light) == 0u)
	{
		strength = 1u;
		cycles((pressed & medium) != 0u ? 24 : 22);
		if ((pressed & medium) == 0u)
		{
			strength = 2u;
			cycles(4);
		}
	}
	command.strength_pending = strength;
	uint32_t needed = (uint8_t)(strength * 2u + 2u);
	const uint8_t limit = command.strength_limit;
	cycles((limit < needed) ? 42 : 40);
	if (limit < needed)
	{
		charge_press_window(command);
		return needed;
	}
	if (command.latch_read)
	{
		const uint8_t latch = player->reversal_commit_latch;
		cycles((latch != 0u) ? 22 : 20);
		if (latch == 0u)
		{
			player->reversal_id = command.move;
			player->reversal_strength = command.strength_pending;
			cycles(36);
		}
		cycles(18);
	}
	else
	{
		player->reversal_id = command.move;
		player->reversal_strength = command.strength_pending;
		cycles(54);
	}
	needed = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		command.strength = command.strength_pending;
		cycles(30);
		special_commit(command.motion_step, command.move, needed, ignored);
		return needed;
	}
	if (command.latch_read)
	{
		const uint8_t latch_now = player->reversal_commit_latch;
		cycles((latch_now != 0u) ? 22 : 20);
		if (latch_now != 0u)
		{
			charge_press_window(command);
			return needed;
		}
	}
	const uint8_t reversal_flag = player->reversal_flag;
	cycles((reversal_flag == 0u) ? 22 : 20);
	if (reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	charge_press_window(command);
	return needed;
}

/* Counts the press window down; at its end the count of presses drops by two and the window starts
   again (2 frames), and with no presses left the command starts over. */
void old_boxer::charge_press_window(const charge_command &command)
{
	const uint8_t timer = command.press_timer;
	command.press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = command.strength_limit;
	command.strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : command.presses_left_cycles);
	if (limit == 2u)
	{
		command.motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	command.press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits a charge move: the special move state from its start, the command over, the difficulty's event,
   the attack counted and flagged. 'scratch' the difficulty update's scratch word (the original's D1).
   'strength_table' the difficulty update's scratch address (the original's A0). As boxer::special_commit without
   the meter. */
void old_boxer::special_commit(uint8_t &motion_step, uint8_t move, uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	motion_step = CHARGE_START;
	cycles(82);
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	my.special_id = move;
	player->attack_flag = 1u;
	cycles(68);
}

/* The Buffalo Headbutt's command, by its step through the table 0x0A1BF6: its charge down and its up are
   its own, its button the dashes'. 'scratch' the command table's entry, then what the command's steps leave there,
   handed back (the original's D1). */
uint32_t old_boxer::buffalo_headbutt_motion(uint32_t scratch)
{
	const uint8_t step = my.buffalo_headbutt_motion_step;
	set_low_word(scratch, old_boxer_buffalo_headbutt_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		headbutt_charge_start();
		return scratch;
	case CHARGE_BACK:
		headbutt_charge_down();
		return scratch;
	case CHARGE_LET_GO:
		headbutt_let_go();
		return scratch;
	case CHARGE_DIRECTION:
		return headbutt_up(scratch);
	case CHARGE_BUTTON:
		return charge_button(buffalo_headbutt_command(), scratch);
	default:
		invalid_jump(old_boxer_buffalo_headbutt_motion_table_ADDRESS + (int16_t)scratch);
	}
}

/* With down held, starts the charge with its time (0x0983C2). */
void old_boxer::headbutt_charge_start(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.buffalo_headbutt_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	my.buffalo_headbutt_motion_step += 2u;
	my.buffalo_headbutt_charge_timer = old_boxer_headbutt_charge_start_data;
	cycles(64);
}

/* While down is held, counts the charge down and steps on at its end; letting go starts over. */
void old_boxer::headbutt_charge_down(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down == 0u) ? 30 : 28);
	if (down == 0u)
	{
		my.buffalo_headbutt_motion_step = CHARGE_START;
		cycles(32);
		return;
	}
	const uint8_t timer = my.buffalo_headbutt_charge_timer;
	my.buffalo_headbutt_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.buffalo_headbutt_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Charged, waits for down to be let go, then steps on with a random window (0x0A1C56) for up. */
void old_boxer::headbutt_let_go(void)
{
	const uint16_t down = player->curr_input & DOWN;
	cycles((down != 0u) ? 30 : 28);
	if (down != 0u)
	{
		cycles(16);
		return;
	}
	bool zero = false;
	uint32_t ignored = 0;

	my.buffalo_headbutt_motion_step += 2u;
	cycles(34);
	const uint32_t random = rng(ignored, zero);
	my.buffalo_headbutt_motion_window = old_boxer_move_c0_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up completes the command (as a dash's direction does); at the window's end it
   starts over. 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t old_boxer::headbutt_up(uint32_t scratch)
{
	const uint8_t window = my.buffalo_headbutt_motion_window;
	my.buffalo_headbutt_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.buffalo_headbutt_motion_step = CHARGE_START;
		cycles(32);
		return scratch;
	}
	const uint16_t up = player->curr_input & UP;
	cycles((up == 0u) ? 38 : 36);
	if (up == 0u)
	{
		cycles(16);
		return scratch;
	}
	return charge_direction_made(buffalo_headbutt_command(), scratch);
}

/* The Turn Punch's command with the punches, by its step through the table 0x0A200A: the three held, and
   at their release the move with the hold's level. 'scratch' the command table's entry, then what the command's
   steps leave there, handed back (the original's D1). */
uint32_t old_boxer::turn_punch_motion(uint32_t scratch)
{
	const uint8_t step = my.turn_punch_motion_step;
	set_low_word(scratch, old_boxer_turn_punch_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case HOLD_START:
		hold_start(PUNCHES, my.turn_punch_motion_step, my.turn_punch_timer, my.turn_punch_hold);
		return scratch;
	case HOLD_COUNT:
		hold_count(PUNCHES, my.turn_punch_motion_step, my.turn_punch_hold, my.turn_punch_timer, my.turn_punch_level);
		return scratch;
	case HOLD_RELEASE:
		return turn_punch_release(scratch);
	default:
		invalid_jump(old_boxer_turn_punch_motion_table_ADDRESS + (int16_t)scratch);
	}
}

/* With all three buttons of the set held (PUNCHES or KICKS), starts the hold: steps on with 0x1E frames and
   its count cleared. */
void old_boxer::hold_start(uint16_t buttons, uint8_t &step, uint8_t &timer, uint16_t &hold)
{
	const uint16_t held = player->curr_input & buttons;
	cycles((held != buttons) ? 38 : 36);
	if (held == buttons)
	{
		step += 2u;
		timer = 0x1Eu;
		hold = 0u;
		cycles(48);
	}
	cycles(16);
}

/* While the three are held, counts the hold and steps on after its 0x1E frames with level 0; letting go
   starts over. */
void old_boxer::hold_count(uint16_t buttons, uint8_t &step, uint16_t &hold, uint8_t &timer, uint8_t &level)
{
	const uint16_t held = player->curr_input & buttons;
	cycles((held != buttons) ? 38 : 36);
	if (held != buttons)
	{
		step = HOLD_START;
		cycles(32);
		return;
	}
	hold++;
	const uint8_t frames = timer;
	timer = frames - 1u;
	cycles((frames != 1u) ? 42 : 40);
	if (frames != 1u)
	{
		cycles(16);
		return;
	}
	step += 2u;
	level = 0u;
	cycles(48);
}

/* While the punches are held, counts the hold (up to 0x7FFF); at their release the hold's level is the
   reversal's (reversal id TURN_PUNCH, unless one is latched) and, with the button held, the Turn Punch is
   committed with it; otherwise a reversal flag latches it. The command starts over either way. Hands back what
   the hold check leaves, or what the commit leaves there (not the command table's entry). 'scratch' the command
   table's entry, handed back while the punches are held (the original's D1). */
uint32_t old_boxer::turn_punch_release(uint32_t scratch)
{
	const uint16_t held = player->curr_input & PUNCHES;
	cycles((held == PUNCHES) ? 38 : 36);
	if (held == PUNCHES)
	{
		my.turn_punch_hold++;
		const uint16_t hold = my.turn_punch_hold;
		cycles((hold < 0x8000u) ? 42 : 40);
		if (hold >= 0x8000u)
		{
			my.turn_punch_hold = 0x7FFFu;
			cycles(16);
		}
		cycles(16);
		return scratch;
	}
	cycles(18);
	const uint16_t hold = my.turn_punch_hold;
	cycles(22);
	my.turn_punch_level = hold_level(hold);
	const uint8_t latch = player->reversal_commit_latch;
	cycles((latch != 0u) ? 34 : 32);
	if (latch == 0u)
	{
		player->reversal_id = TURN_PUNCH;
		player->reversal_strength = my.turn_punch_level;
		cycles(36);
	}
	bool zero = false;

	cycles(18);
	uint32_t held_word = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		const uint8_t latch_now = player->reversal_commit_latch;
		cycles((latch_now != 0u) ? 22 : 20);
		if (latch_now == 0u)
		{
			const uint8_t reversal_flag = player->reversal_flag;
			cycles((reversal_flag == 0u) ? 22 : 20);
			if (reversal_flag != 0u)
			{
				player->reversal_commit_latch = 1u;
				cycles(26);
			}
		}
		my.turn_punch_motion_step = HOLD_START;
		cycles(32);
		return held_word;
	}
	my.turn_punch_motion_step = HOLD_START;
	cycles(26);
	my.turn_punch_strength = my.turn_punch_level;
	cycles(30);
	uint32_t ignored = 0;
	turn_punch_commit(held_word, ignored);
	return held_word;
}

/* The level (0 to 7) of a hold's count: past 0x78, 0xF0, 0x1E0, 0x3C0, 0x5A0, 0x780 and 0x960 frames. */
uint32_t old_boxer::hold_level(uint16_t hold)
{
	static const uint16_t past[7] = { 0x79u, 0xF1u, 0x1E1u, 0x3C1u, 0x5A1u, 0x781u, 0x961u };

	uint32_t level = 0u;
	while (level < 7u)
	{
		const bool below = hold < past[level];
		cycles(below ? 22 : 20);
		if (below)
			break;
		level++;
	}
	if (level == 7u)
		cycles(4);
	cycles(16);
	return level;
}

/* The Turn Punch's release with the kicks: turn_punch_release's (the same code with its own fields and
   charges: its hold check's cycles are 10 or 12, where the punches' are 10 or 8, and the commit's charge 20
   where theirs is 30). 'scratch' the command table's entry, handed back while the kicks are held (the original's
   D1). */
uint32_t old_boxer::turn_punch_kick_release(uint32_t scratch)
{
	const uint16_t held = player->curr_input & KICKS;
	cycles((held == KICKS) ? 38 : 36);
	if (held == KICKS)
	{
		my.turn_punch_kick_hold++;
		const uint16_t hold = my.turn_punch_kick_hold;
		cycles((hold < 0x8000u) ? 42 : 40);
		if (hold >= 0x8000u)
		{
			my.turn_punch_kick_hold = 0x7FFFu;
			cycles(16);
		}
		cycles(16);
		return scratch;
	}
	cycles(18);
	const uint16_t hold = my.turn_punch_kick_hold;
	cycles(12);
	my.turn_punch_kick_level = hold_level(hold);
	const uint8_t latch = player->reversal_commit_latch;
	cycles((latch != 0u) ? 34 : 32);
	if (latch == 0u)
	{
		player->reversal_id = TURN_PUNCH;
		player->reversal_strength = my.turn_punch_kick_level;
		cycles(36);
	}
	bool zero = false;

	cycles(18);
	uint32_t held_word = action_hold_plain(zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		const uint8_t latch_now = player->reversal_commit_latch;
		cycles((latch_now != 0u) ? 22 : 20);
		if (latch_now == 0u)
		{
			const uint8_t reversal_flag = player->reversal_flag;
			cycles((reversal_flag == 0u) ? 22 : 20);
			if (reversal_flag != 0u)
			{
				player->reversal_commit_latch = 1u;
				cycles(26);
			}
		}
		my.turn_punch_kick_motion_step = HOLD_START;
		cycles(32);
		return held_word;
	}
	my.turn_punch_kick_motion_step = HOLD_START;
	cycles(26);
	my.turn_punch_strength = my.turn_punch_kick_level;
	cycles(20);
	uint32_t ignored = 0;
	turn_punch_commit(held_word, ignored);
	return held_word;
}

/* Commits the Turn Punch: the special move state from its start, the difficulty's event, the attack
   counted and flagged (no command step reset here: the releases reset theirs before). 'scratch' the difficulty
   update's scratch word (the original's D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
void old_boxer::turn_punch_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(66);
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	my.special_id = TURN_PUNCH;
	player->attack_flag = 1u;
	cycles(68);
}

/* The reversal check (char_dispatch_e_reversal_entry): with a reversal latched and its button held, commits
   the latched move with the reversal's strength (its commit by the table 0x0A2212). D0 1 and the zero flag clear
   when it did. 'committed' 1 when the move was committed, else 0 (the original's D0). 'scratch' the hold test's
   flag, the table entry, then the difficulty update's scratch (the original's D1). 'strength_table' the difficulty
   update's scratch address (the original's A0). */
void old_boxer::reversal_check(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	bool zero = p_zero;

	const uint8_t latch = player->reversal_commit_latch;
	cycles((latch == 0u) ? 22 : 20);
	if (latch == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	cycles(18);
	scratch = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	const uint8_t move = player->reversal_id;
	scratch = old_boxer_reversal_check_table[move / 2u];
	cycles(52);
	switch (move)
	{
	case DASH_STRAIGHT:
		reversal_commit(my.dash_straight_strength, my.dash_straight_motion_step, DASH_STRAIGHT, scratch, strength_table);
		break;
	case DASH_UPPER:
		reversal_commit(my.dash_upper_strength, my.dash_upper_motion_step, DASH_UPPER, scratch, strength_table);
		break;
	case TURN_PUNCH:
		my.turn_punch_strength = player->reversal_strength;
		cycles(30);
		turn_punch_commit(scratch, strength_table);
		break;
	case BUFFALO_HEADBUTT:
		reversal_commit(my.buffalo_headbutt_strength, my.buffalo_headbutt_motion_step, BUFFALO_HEADBUTT, scratch, strength_table);
		break;
	default:
		invalid_jump(old_boxer_reversal_check_table_ADDRESS + (int16_t)scratch);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* A reversal's commit of a charge move (the table 0x0A2212's entries): its strength the reversal's, then the
   move's commit. 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). */
void old_boxer::reversal_commit(uint8_t &strength, uint8_t &motion_step, uint8_t move, uint32_t &scratch, uint32_t &strength_table)
{
	strength = player->reversal_strength;
	cycles(30);
	special_commit(motion_step, move, scratch, strength_table);
}

/* The standing light punch: chained by another light punch (light_attack, anim group 0x40, button 0x10),
   step 0 and its sound. 'sound_id' the sound request's id word, as the sound request leaves it (the original's D1).
   'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third' the sound
   request's third longword, as it leaves it (the original's D3). 'kept_pointer' the value the sound request keeps
   (the original's A4). */
void old_boxer::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.normal_anim_group = 0x40u;
	my.attack_button = 0x10u;
	player->action_step = 0u;
	cycles(78);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium and heavy punches: the far step, or within reach the near one, where with the stick
   (curr_input & directions) a throw is tried (throw_step when it throws, and no sound). */
void old_boxer::stand_punch_or_throw(uint8_t far_step, uint16_t reach, uint8_t near_step, uint16_t directions, uint8_t throw_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 58 : 56);
	if (x_gap < reach)
	{
		player->action_step = near_step;
		const uint16_t stick = player->curr_input & directions;
		cycles((stick == 0u) ? 46 : 44);
		if (stick != 0u)
		{
			bool zero = false;
			uint32_t throw_move = 0u;

			cycles(22);
			throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				player->action_step = throw_step;
				cycles(32);
				return;
			}
		}
	}
	cycles(18);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* The kick button's standing light punch: step 0 (anim group 0x40) and its sound. 'sound_id' the sound request's id
   word, as the sound request leaves it (the original's D1). 'sound_pan' the sound request's pan, as the sound
   request leaves it (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's
   D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void old_boxer::stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.normal_anim_group = 0x40u;
	player->action_step = 0u;
	cycles(62);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The kick buttons' standing medium and heavy punches: the far step, or within reach the near one, and
   the sound. 'sound_id' the sound request's id word, as the sound request leaves it (the original's D1). 'sound_pan'
   the sound request's pan, as the sound request leaves it (the original's D2). 'third' the sound request's third
   longword, as it leaves it (the original's D3). 'kept_pointer' the value the sound request keeps (the original's
   A4). */
void old_boxer::stand_kick_by_reach(uint8_t far_step, uint16_t reach, uint8_t near_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 58 : 56);
	if (x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* The normal attack state: during the hit freeze counts it down; otherwise the attack by its step (the table
   0x0A240C: steps 0 to 4 a plain one, 5 and 6 the throw). As boxer::normal_step_alt without its jump arm.
   'step_word' the word whose high byte the step index keeps (the original's D0). 'frame_word' the dispatch table's
   entry, then the frame word the animation's advance leaves (the original's D1). 'throw_reach' the throw's reach
   word the neutral handlers take on (the original's D4). */
void old_boxer::normal_step_alt(uint16_t step_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t step_x2 = (uint16_t)((uint16_t)((step_word & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_boxer_normal_step_alt_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 10:
	case 12:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_normal_step_alt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal (steps 0 to 4): its start, then its animation, by the substate through the table
   0x0A2426. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'throw_reach' the throw's reach word the neutral handlers take on (the original's D4). */
void old_boxer::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_boxer_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_boxer(p_player).normal_start(frame_word, loader_facing);
		return;
	case NORMAL_RUN:
		normal_run(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts a plain normal: its animation by the step, in the group by the action mode and phase (0x40, 0x42
   the kick button's, 0x44 and 0x46 not standing). 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2).
   'anim_loader' the animation loader's address, handed back (the original's A4). */
uint32_t old_boxer::normal_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	uint32_t anim_group = 0x40u;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase == ATTACK_PUNCH) ? 46 : 44);
	if (action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x42u;
		cycles(8);
	}
	const uint8_t action_mode = player->action_mode;
	cycles((action_mode == ACTION_STAND) ? 22 : 20);
	if (action_mode != ACTION_STAND)
	{
		anim_group = 0x44u;
		const uint8_t action_phase_now = player->action_phase;
		cycles((action_phase_now == ATTACK_PUNCH) ? 30 : 28);
		if (action_phase_now != ATTACK_PUNCH)
		{
			anim_group = 0x46u;
			cycles(8);
		}
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end, back to neutral. At a frame's start of a chainable light attack,
   the attack button newly pressed chains it again when the player may stand (the opponent's byte 0x4A cleared,
   the sound and the animation again); when not, the player's neutral pose takes over (by the table
   neutral_handlers), the kicks' buttons dropped for the kick button's chain (button 0x100). 'frame_word' the
   dispatch table's entry, then the frame word the animation's advance leaves (the original's D1). 'throw_reach' the
   throw's reach word the neutral handlers take on (the original's D4). */
void old_boxer::normal_run(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const auto advance = [&] {
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
	};

	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 24);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	const uint8_t frame_start = (uint8_t)p_player->anim_frame;
	cycles((frame_start == 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		advance();
		return;
	}
	const uint8_t light_attack = p_player->old_boxer.light_attack;
	cycles((light_attack == 0u) ? 22 : 20);
	if (light_attack == 0u)
	{
		advance();
		return;
	}
	const uint16_t pressed = ~p_player->prev_input & p_player->curr_input & p_player->old_boxer.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		advance();
		return;
	}
	cycles(20);
	const bool checks_pass = player_methods(p_player).player_stand_checks();
	cycles(checks_pass ? 10 : 8);
	if (checks_pass)
	{
		bool negative = false;

		attacks_started++;
		mem_write8((int16_t)p_player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = p_player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, p_player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, p_player->old_boxer.normal_anim_group);
		uint32_t anim_index = p_player->action_step;
		cycles(34);
		set_animation(p_player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		return;
	}
	const uint16_t attack_button = p_player->old_boxer.attack_button;
	cycles((attack_button != 0x100u) ? 26 : 24);
	if (attack_button == 0x100u)
	{
		p_player->curr_input &= 0x70Fu;
		cycles(30);
	}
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

/* The throw (steps 5 and 6): its start, then the mashing, by the substate through the table 0x0A24D0. 'frame_word'
   the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1). 'third' the
   sound request's third longword, as it leaves it (the original's D3). 'throw_reach' the throw's reach word the
   neutral handlers take on (the original's D4). */
void old_boxer::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_boxer_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = old_boxer(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_MASH:
		throw_mash(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the throw: the opponent's mashing (0x23) and the player's (0xC, damage class 8), 0x12C frames
   of it, and its animation by the step (group 0x40). 'group_word' the animation group, left in its low word (the
   original's D1). */
uint32_t old_boxer::throw_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	cycles(42);
	mash_arm_opponent(0x23u);
	uint32_t damage_class = 8u;
	uint32_t ignored = 0;
	cycles(34);
	ignored = mash_timer(0xCu, damage_class);
	my.normal_timer = 0x12Cu;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	uint32_t anim_loader = 0, ignored_2 = 0;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, ignored_2, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The throw's mashing: at its time's end or the opponent's escape, the opponent's reaction and back to
   neutral; otherwise the player's mashing hastens the animation and at each frame's start a hit (0x54,
   0x111004D, its push toward the facing) lands, which when it does not knock out ends the throw too; else the
   throw's sound (0x15F0089). 'frame_word' the dispatch table's entry, then the frame word the animation's advance
   leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3).
   'hit_push' the hit's push toward the facing, then what the neutral leaves (the original's D4). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void old_boxer::throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_push, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	const auto to_neutral = [&] {
		player->facing_latch = player->facing;
		cycles(30);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, third, hit_push, ignored, anim_loader, p_player);
	};
	/* the opponent's reaction, then neutral */
	const auto release = [&] {
		set_low_byte(frame_word, player->facing);
		player->facing_latch = player->facing;
		cycles(50);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		to_neutral();
	};

	const uint16_t timer = player->old_boxer.normal_timer;
	player->old_boxer.normal_timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		release();
		return;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, third, ignored, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		release();
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, third, ignored, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start == 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	set_low_word(loader_facing, 0xAu);
	third = player->action_anim_sel >> 1;
	set_low_word(hit_push, 0xFFE9u);
	const uint16_t offset_y = 0x54u;
	const uint32_t sounds = 0x111004Du;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 94 : 92);
	if (facing != FACING_LEFT)
	{
		set_low_word(hit_push, 0u - hit_push);
		cycles(4);
	}
	cycles(18);
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, hit_push, ignored, third, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		to_neutral();
		return;
	}
	frame_word = 0x15F0089u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	p_player = player;
}

/* The special move state (player_arm_special's row 27 of char_dispatch_f_reversal_state): during the hit
   freeze counts it down; otherwise the move by its id through the table 0x0A2586 (both dashes share their code).
   'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1).
   'third' the sound request's third longword, as it leaves it (the original's D3). */
void old_boxer::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_boxer.special_id);
	set_low_word(frame_word, old_boxer_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case BUFFALO_HEADBUTT:
		buffalo_headbutt(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case DASH_STRAIGHT:
	case DASH_UPPER:
		dash(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TURN_PUNCH:
		turn_punch(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Buffalo Headbutt: its start, takeoff, rise, fall to the landing and the landing's end, by the
   substate through the table 0x0A259A. 'frame_word' the dispatch table's entry, then the frame word the animation's
   advance leaves (the original's D1). 'throw_reach' the throw's reach word the neutral handlers take on (the
   original's D4). */
void old_boxer::buffalo_headbutt(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_boxer_buffalo_headbutt_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = old_boxer(p_player).buffalo_headbutt_start(substate, frame_word, loader_facing, anim_record);
		return;
	case HEADBUTT_TAKEOFF:
		old_boxer(p_player).buffalo_headbutt_takeoff(frame_word, anim_record);
		return;
	case HEADBUTT_RISE:
		old_boxer(p_player).headbutt_rise(frame_word, anim_record);
		return;
	case HEADBUTT_FALL:
		landing_clamp_air_state_advance_pair_sound(p_player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case HEADBUTT_LAND:
		anim::advance_or_return_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_boxer_buffalo_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the Buffalo Headbutt: its speeds and accelerations by its strength (4 words each from 0x0A25E0),
   toward the facing, and its animation (group 0x54). 'index_word' the word whose high byte the strength index keeps
   (the original's D0). 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t old_boxer::buffalo_headbutt_start(uint16_t index_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	const uint16_t strength_x8 = (uint16_t)((uint32_t)(uint16_t)((index_word & ~0xFFu) | my.buffalo_headbutt_strength) << 3);
	player->vel_x = old_boxer_buffalo_headbutt_start_vel_x[(int16_t)strength_x8 / 2];
	player->vel_y = old_boxer_buffalo_headbutt_start_vel_y[(int16_t)strength_x8 / 2];
	player->accel_x = old_boxer_buffalo_headbutt_start_accel_x[(int16_t)strength_x8 / 2];
	player->accel_y = old_boxer_buffalo_headbutt_start_accel_y[(int16_t)strength_x8 / 2];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 150 : 148);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = my.buffalo_headbutt_strength;
	uint32_t anim_group = 0x54u;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The takeoff: animates, and at a frame's start goes up (in the air). 'frame_word' the frame word the animation's
   advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_boxer::buffalo_headbutt_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start == 0u) ? 22 : 20);
	if (frame_start != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(16);
}

/* The Buffalo Headbutt's rise: animates until the animation holds, and at the rise's top falls straight down
   (accel_y 0x70) on the animation's next frame. 'frame_word' the frame word the animation's advance leaves (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_boxer::headbutt_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((int8_t)frame_start < 0 ? 22 : 20);
	if ((int8_t)frame_start >= 0)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		player->substate += 2u;
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0x70;
		player->anim_frames_left = 1u;
		cycles(114);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(16);
}

/* The Dash Straight and Dash Upper: their start, the dash and the brake, by the substate through the table
   0x0A2698. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'third' the sound request's third longword, as it leaves it (the original's D3). 'throw_reach' the
   throw's reach word the neutral handlers take on (the original's D4). */
void old_boxer::dash(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_boxer_dash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DASH_START:
		old_boxer(p_player).dash_start(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DASH_RUN:
		old_boxer(p_player).dash_run(frame_word, anim_record, anim_loader);
		return;
	case DASH_BRAKE:
		brake(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_dash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts a dash by its strength (the Upper's, any other special id, its own): its speed toward the facing
   (from 0x0A2714) and its range (0x0A271A), where it starts, its animation (group 0x4E, the Upper's 0x50) and
   its sounds (the dash's 0x160008A on the side behind). 'index_word' the word whose high byte the strength index
   keeps (the original's D0). 'sound_id' the dash's sound id, as the sound request leaves it (the original's D1).
   'third' the sound request's third longword, as it leaves it (the original's D3). */
void old_boxer::dash_start(uint16_t index_word, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t strength = (index_word & ~0xFFu) | my.dash_straight_strength;
	const uint8_t move = my.special_id;
	cycles((move == DASH_STRAIGHT) ? 50 : 48);
	if (move != DASH_STRAIGHT)
	{
		strength = (strength & ~0xFFu) | my.dash_upper_strength;
		cycles(12);
	}
	strength = (uint16_t)(strength * 2u);
	player->vel_x = old_boxer_dash_straight_start_vel_x[(int16_t)strength / 2];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 48 : 46);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	my.effect_timer = 0u;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	my.dash_straight_range = old_boxer_dash_straight_start_dash_straight_range[(int16_t)strength / 2];
	my.dash_straight_start_x = player->pos_x;
	strength = strength >> 1;
	uint32_t anim_group = 0x4Eu;
	cycles((move == DASH_STRAIGHT) ? 144 : 142);
	if (move != DASH_STRAIGHT)
	{
		anim_group = 0x50u;
		cycles(8);
	}
	cycles(18);
	set_animation(player, strength, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(26);
	sound_req_variant(2u, player, ignored, loader_facing, third, anim_loader);
	const uint8_t side = player->facing ^ 1u;
	sound_id = 0x160008Au;
	set_low_word(third, 0x80u);
	cycles(58);
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
	cycles(10);
	apply_friction(player);
}

/* The dash: until cornered (on either side), its range or the opponent's reach (0x50), animates at frame
   starts and leaves its trail; then brakes (substate DASH_BRAKE) by its strength against the facing (from
   0x0A2784). 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_loader' the
   animation loader entry, or the effect object the trail's spawn leaves (the original's A4). */
void old_boxer::dash_run(uint32_t &frame_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t cornered = player->cornered_flag;
	cycles((cornered != 0u) ? 22 : 20);
	if (cornered == 0u)
	{
		uint16_t gone = (uint16_t)(player->pos_x - my.dash_straight_start_x);
		const uint8_t facing = player->facing;
		cycles((facing != FACING_LEFT) ? 46 : 44);
		if (facing == FACING_LEFT)
		{
			gone = (uint16_t)(0u - gone);
			cycles(4);
		}
		const uint16_t range = my.dash_straight_range;
		cycles((range <= gone) ? 22 : 20);
		if (gone < range)
		{
			const uint16_t x_gap = player->x_gap;
			cycles((x_gap <= 0x50u) ? 26 : 24);
			if (x_gap > 0x50u)
			{
				const uint8_t frame_start = (uint8_t)player->anim_frame;
				cycles((frame_start != 0u) ? 22 : 20);
				if (frame_start == 0u)
				{
					cycles(18);
					anim::advance(player, frame_word, anim_record);
				}
				cycles(18);
				spawn_trail(anim_record, anim_loader);
				cycles(10);
				apply_friction(player);
				return;
			}
		}
	}
	player->substate += 2u;
	uint8_t strength = my.dash_straight_strength;
	const uint8_t move = my.special_id;
	cycles((move == DASH_STRAIGHT) ? 50 : 48);
	if (move != DASH_STRAIGHT)
	{
		strength = my.dash_upper_strength;
		cycles(12);
	}
	player->accel_x = old_boxer_dash_straight_dash_accel_x[(int16_t)((int8_t)strength * 2u) / 2];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 52 : 50);
	if (facing == FACING_LEFT)
	{
		player->accel_x = 0u - player->accel_x;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A dash's brake: slows by friction while still moving forward, then at the animation's end back to neutral
   (handed a cleared D2). As boxer::brake with return_to_neutral. 'frame_slot' the frame word the animation's
   advance leaves (the original's D1). 'loader_facing' the cleared word handed to the neutral, as the neutral leaves
   it (the original's D2). */
void old_boxer::brake(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const auto end_or_advance = [&] {
		const uint16_t anim_frame = p_player->anim_frame;
		cycles((int16_t)anim_frame < 0 ? 22 : 20);
		if ((int16_t)anim_frame < 0)
		{
			cycles(10);
			loader_facing = 0u;
			return_to_neutral(frame_slot, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	};

	const uint8_t facing = p_player->facing;
	cycles((facing == FACING_LEFT) ? 22 : 20);
	if (facing == FACING_LEFT)
	{
		const uint16_t vel_x = p_player->vel_x;
		cycles((int16_t)vel_x >= 0 ? 22 : 20);
		if ((int16_t)vel_x >= 0)
		{
			end_or_advance();
			return;
		}
	}
	else
	{
		const uint16_t vel_x = p_player->vel_x;
		cycles((int16_t)vel_x < 0 ? 22 : 20);
		if ((int16_t)vel_x < 0)
		{
			end_or_advance();
			return;
		}
		cycles(10);
	}
	cycles(18);
	apply_friction(p_player);
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The Turn Punch: its start, the wind-up's wait and the swing, by the substate through the table
   0x0A27C0. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). */
void old_boxer::turn_punch(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_boxer_turn_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TURN_START:
		old_boxer(p_player).turn_punch_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TURN_WAIT:
		old_boxer(p_player).turn_punch_wait(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TURN_SWING:
		turn_punch_swing(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_boxer_turn_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the Turn Punch: a random wait (0x0A2814, in the high byte of speed_select_timer), its animation
   by its strength (group 0x4C) and its voice (the strongest's own, 0x1FC00BE; the others' 0x1F301E9 with the
   strength added, in the high word for player 2). 'sound_id' the voice's sound id, as the sound request leaves it
   (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way
   (the original's D2). 'anim_record' the animation record the animation's advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void old_boxer::turn_punch_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.effect_timer = 0u;
	cycles(50);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((old_boxer_turn_punch_sub_windows[random & 0x1Fu] & 0xFFu) << 8u);
	uint32_t anim_index = my.turn_punch_strength;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(68);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(18);
	anim::advance(player, ignored, anim_record);
	sound_id = 0x1FC00BEu;
	const uint8_t strength = my.turn_punch_strength;
	cycles((strength == 7u) ? 38 : 36);
	if (strength == 7u)
	{
		cycles(10);
		sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
		return;
	}
	sound_id = 0x1F301E9u;
	uint32_t voice = my.turn_punch_strength;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 50 : 48);
	if (index != PLAYER_1)
	{
		voice = (voice << 16) | (voice >> 16);
		cycles(4);
	}
	sound_id += voice;
	cycles(8);
	cycles(10);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The wind-up: at a frame's start counts the wait down, then swings: its speed and slowing by its
   strength (from 0x0A288E) toward the facing, which it notes, and its sound. 'sound_pan' the sound request's pan,
   as the sound request leaves it (the original's D2). 'third' the sound request's third longword, as it leaves it
   (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept
   value on the way (the original's A4). */
void old_boxer::turn_punch_wait(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start != 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	cycles((wait == 0u) ? 22 : 20);
	if (wait != 0u)
	{
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((wait - 1u) & 0xFFu) << 8u);
		cycles(32);
		return;
	}
	player->substate += 2u;
	const uint16_t strength_x4 = (uint16_t)((uint32_t)(int8_t)my.turn_punch_strength << 2);
	player->vel_x = old_boxer_turn_punch_hold_vel_x[(int16_t)strength_x4 / 2];
	player->accel_x = old_boxer_turn_punch_hold_accel_x[(int16_t)strength_x4 / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	my.turn_punch_facing_right = 1u;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 156 : 154);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		my.turn_punch_facing_right = 0u;
		cycles(48);
	}
	cycles(26);
	sound_req_variant(2u, player, frame_word, sound_pan, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The swing: leaves its trail with friction until the animation ends, then back to neutral (handed a cleared
   D2). 'frame_word' the frame word the animation's advance leaves (the original's D1). 'loader_facing' the cleared
   word handed to the neutral, as the neutral leaves it (the original's D2). */
void old_boxer::turn_punch_swing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	old_boxer(p_player).spawn_trail(anim_record, anim_loader);
	cycles(18);
	apply_friction(p_player);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* Spawns the trail's object (player_follower_4f's 0x4D) every fourth call, counting in effect_timer. 'anim_loader'
   the animation loader entry, or the effect object the spawn leaves (the original's A4). */
void old_boxer::spawn_trail(uint32_t &new_free_sp, uint32_t &anim_loader)
{
	const uint8_t count = my.effect_timer;
	cycles((count != 0u) ? 22 : 20);
	if (count == 0u)
	{
		cycles(20);
		player_follower_4f::spawn_object_4d(address_of(player), new_free_sp, anim_loader);
		my.effect_timer = 4u;
		cycles(16);
	}
	my.effect_timer--;
	cycles(32);
}
