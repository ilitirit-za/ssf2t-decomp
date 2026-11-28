/**
 *    Name:        characters/boxer.cpp
 *    Description: Balrog's (the boxer's) own code: his attack starts, his special moves' commands (the four
 *                 dashes, the Buffalo Headbutt, the Turn Punch and the Crazy Buffalo) and the reversal, his
 *                 normals and throw, his special moves, the computer's play of them all, and his win pose
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, counted in attacks_started, a standing normal (action
   mode ACTION_STAND): the punch's (action phase ATTACK_PUNCH) or the kick's, by the strength (its jump table
   0x08F47E, the kick's 0x08F52A). p_zero set where there was no edge, else clear. 'picked_strength' the strength
   the attack button's edge picks, then the jump table's offset (the original's D1). */
void boxer::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
		set_low_word(picked_strength, boxer_attack_check_i_anim_sel_table[strength / 2u]);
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
			invalid_jump(boxer_attack_check_i_anim_sel_table_ADDRESS + (int16_t)picked_strength);
		}
		cycles(20);
		return;
	}
	set_low_word(picked_strength, boxer_input_edge_i_table[strength / 2u]);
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
		invalid_jump(boxer_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start: on an attack button's edge, counted in attacks_started, a crouching normal (action
   mode ACTION_CROUCH), its step and its sound by the strength; a light punch can be chained (light_attack, anim
   group 0x44, button 0x10). p_zero set where there was no edge, else clear. 'picked_strength' the strength the
   attack button's edge picks, then what the sound request leaves there (the original's D1). 'sound_pan' the sound
   request's pan, as the sound request leaves it (the original's D2). 'third' the sound request's third longword,
   as it leaves it (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void boxer::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
   mode ACTION_JUMP) and, unless the walk nudge takes it, the attack's step (3 more when moving), its sound and its
   animation (group 0x48, the kick's 0x4A). p_zero set where there was no edge, else as the walk nudge leaves it or
   clear; p_negative set where the walk nudge took it, else clear. 'anim_group' the strength the attack button's
   edge picks, then the animation group (the original's D1). 'third' the sound request's third longword, as it
   leaves it (the original's D3). */
void boxer::input_edge_k(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, anim_group, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	my.light_attack = 0u;
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	cycles(66);
	walk_nudge(anim_group, loader_facing, anim_record, anim_loader, p_zero, p_negative);
	cycles(p_negative ? 10 : 8);
	if (p_negative)
	{
		cycles(16);
		return;
	}
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(50);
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
	p_negative = false;
	p_zero = false;
	cycles(4);
	cycles(16);
}

/* The special moves' commands, every frame: the Crazy Buffalo's, the four dashes', the Buffalo Headbutt's
   and the Turn Punch's with the punches, then the Turn Punch's with the kicks (its step by the table
   0x08F2DC). 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t boxer::motion_driver(uint32_t scratch)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	scratch = crazy_buffalo_motion(scratch);
	cycles(18);
	scratch = charge_command_step(dash_straight_command(), scratch);
	cycles(18);
	scratch = charge_command_step(dash_upper_command(), scratch);
	cycles(18);
	scratch = charge_command_step(dash_ground_straight_command(), scratch);
	cycles(18);
	scratch = charge_command_step(dash_ground_upper_command(), scratch);
	cycles(18);
	scratch = buffalo_headbutt_motion(scratch);
	cycles(18);
	scratch = turn_punch_motion(scratch);
	cycles(10);
	const uint8_t step = my.turn_punch_kick_motion_step;
	set_low_word(scratch, boxer_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case HOLD_START:
		hold_start(0x700u, my.turn_punch_kick_motion_step, my.turn_punch_kick_timer, my.turn_punch_kick_hold);
		return scratch;
	case HOLD_COUNT:
		hold_count(0x700u, my.turn_punch_kick_motion_step, my.turn_punch_kick_hold, my.turn_punch_kick_timer, my.turn_punch_kick_level);
		return scratch;
	case HOLD_RELEASE:
		return turn_punch_kick_release(scratch);
	default:
		invalid_jump(boxer_motion_driver_table_ADDRESS + (int16_t)scratch);
	}
}

/* The four dashes' commands: back charged, then a direction and a button of a set, each with its own
   fields of the record and its own tables (the original has the steps four times). */
boxer::charge_command boxer::dash_straight_command(void)
{
	return { my.dash_straight_motion_step, my.dash_straight_charge_timer, my.dash_straight_motion_window,
		my.dash_straight_press_timer, my.dash_straight_strength_limit, my.dash_straight_strength_pending,
		my.dash_straight_strength, boxer_dash_straight_motion_table, boxer_dash_straight_motion_table_ADDRESS,
		boxer_dash_straight_charge_time, boxer_dash_straight_motion_window_seed_random_data,
		2u, 0x70u, DASH_STRAIGHT, false, 6u, 24u };
}

boxer::charge_command boxer::dash_upper_command(void)
{
	return { my.dash_upper_motion_step, my.dash_upper_charge_timer, my.dash_upper_motion_window,
		my.dash_upper_press_timer, my.dash_upper_strength_limit, my.dash_upper_strength_pending,
		my.dash_upper_strength, boxer_charge_command_step_table, boxer_charge_command_step_table_ADDRESS,
		boxer_dash_upper_motion_dash_upper_charge_timer, boxer_dash_upper_motion_windows,
		2u, 0x700u, DASH_UPPER, true, 5u, 24u };
}

boxer::charge_command boxer::dash_ground_straight_command(void)
{
	return { my.dash_ground_straight_motion_step, my.dash_ground_straight_charge_timer,
		my.dash_ground_straight_motion_window, my.dash_ground_straight_press_timer,
		my.dash_ground_straight_strength_limit, my.dash_ground_straight_strength_pending,
		my.dash_ground_straight_strength, boxer_dash_ground_straight_motion_table,
		boxer_dash_ground_straight_motion_table_ADDRESS, boxer_move_d6_data, boxer_move_d6_windows,
		6u, 0x70u, DASH_GROUND_STRAIGHT, true, 6u, 24u };
}

boxer::charge_command boxer::dash_ground_upper_command(void)
{
	return { my.dash_ground_upper_motion_step, my.dash_ground_upper_charge_timer,
		my.dash_ground_upper_motion_window, my.dash_ground_upper_press_timer,
		my.dash_ground_upper_strength_limit, my.dash_ground_upper_strength_pending,
		my.dash_ground_upper_strength, boxer_dash_ground_upper_motion_table,
		boxer_dash_ground_upper_motion_table_ADDRESS, boxer_dash_ground_upper_charge_time,
		boxer_dash_ground_upper_motion_windows, 6u, 0x700u, DASH_GROUND_UPPER, false, 5u, 24u };
}

/* The Buffalo Headbutt's: down charged, then up and a punch. Its steps to the direction are its own
   (buffalo_headbutt_motion); the rest is the dashes'. */
boxer::charge_command boxer::buffalo_headbutt_command(void)
{
	return { my.buffalo_headbutt_motion_step, my.buffalo_headbutt_charge_timer,
		my.buffalo_headbutt_motion_window, my.buffalo_headbutt_press_timer,
		my.buffalo_headbutt_strength_limit, my.buffalo_headbutt_strength_pending,
		my.buffalo_headbutt_strength, boxer_buffalo_headbutt_motion_table,
		boxer_buffalo_headbutt_motion_table_ADDRESS, boxer_headbutt_charge_start_data, boxer_move_c0_windows,
		8u, 0x70u, BUFFALO_HEADBUTT, true, 5u, 28u };
}

/* A dash's command, by its step through its table (0x08EF1C, 0x08F078, 0x08EADC, 0x08E980). 'scratch' the command
   table's entry, then what the command's steps leave there, handed back (the original's D1). */
uint32_t boxer::charge_command_step(const charge_command &command, uint32_t scratch)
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

/* Starts the charge with its time. */
void boxer::charge_start(const charge_command &command)
{
	command.motion_step += 2u;
	command.charge_timer = command.charge_time;
	cycles(64);
}

/* While back is held, counts the charge down and steps on at its end; letting go starts it again. */
void boxer::charge_back(const charge_command &command)
{
	const uint16_t back = player->curr_input_facing & 1u;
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

/* Charged, waits for back to be let go, then steps on with a random window for the direction. */
void boxer::charge_let_go(const charge_command &command)
{
	const uint16_t back = player->curr_input_facing & 1u;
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

/* Within the window, the command's direction (and nothing else of the stick) completes it; at the
   window's end it starts over. 'scratch' the command table's entry, then what the command's steps leave there,
   handed back (the original's D1). */
uint32_t boxer::charge_direction(const charge_command &command, uint32_t scratch)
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
	cycles((direction != command.direction) ? 38 : 36);
	if (direction != command.direction)
	{
		cycles(16);
		return scratch;
	}
	return charge_direction_made(command, scratch);
}

/* The direction made: steps on to the button with a press window of 8 frames and the full count of
   presses (6), and takes a button of the set pressed or released now. 'scratch' the command table's entry, then what
   the command's steps leave there, handed back (the original's D1). */
uint32_t boxer::charge_direction_made(const charge_command &command, uint32_t scratch)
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
uint32_t boxer::charge_button(const charge_command &command, uint32_t scratch)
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

/* The strength by the button (light, medium, else heavy); while the count of presses still allows it,
   it is the reversal's (unless one is latched) and, with the button held, the move is committed;
   otherwise a reversal flag latches it. Hands back what the count was tested with, or what the commit
   leaves there. */
uint32_t boxer::charge_strength_pick(const charge_command &command, uint16_t pressed)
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
	const uint8_t latch = player->reversal_commit_latch;
	cycles((latch != 0u) ? 22 : 20);
	if (latch == 0u)
	{
		player->reversal_id = command.move;
		player->reversal_strength = command.strength_pending;
		cycles(36);
	}
	cycles(18);
	needed = action_hold_plain(zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		command.strength = command.strength_pending;
		cycles(30);
		special_commit(command.motion_step, command.move, command.meter, needed, ignored);
		return needed;
	}
	if (command.latch_read_again)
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
void boxer::charge_press_window(const charge_command &command)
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

/* Commits a special move: the special move state from its start, the command over, the difficulty's
   event, the attack counted and flagged, and the move's meter. 'scratch' the difficulty update's scratch word (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
void boxer::special_commit(uint8_t &motion_step, uint8_t move, uint8_t meter, uint32_t &scratch, uint32_t &strength_table)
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
	cycles(70);
	super_meter_add(meter);
	cycles(20);
}

/* The Crazy Buffalo's command (unless a reaction holds the player): back charged, forward, back, then
   forward and a button, by its step through the table 0x08EC46. 'scratch' the command table's entry, then what the
   command's steps leave there, handed back (the original's D1). */
uint32_t boxer::crazy_buffalo_motion(uint32_t scratch)
{
	cycles(18);
	const bool zero = reaction_gate();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(16);
		return scratch;
	}
	const uint8_t step = my.crazy_buffalo_motion_step;
	set_low_word(scratch, boxer_crazy_buffalo_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUPER_START:
		super_charge_start();
		return scratch;
	case SUPER_BACK:
		super_charge_back();
		return scratch;
	case SUPER_LET_GO:
		super_let_go();
		return scratch;
	case SUPER_FORWARD:
		super_direction(FORWARD);
		return scratch;
	case SUPER_BACK_AGAIN:
		super_direction(BACK);
		return scratch;
	case SUPER_FORWARD_BUTTON:
		return super_forward_button(scratch);
	case SUPER_BUTTON:
		return super_button(scratch);
	default:
		invalid_jump(boxer_crazy_buffalo_motion_table_ADDRESS + (int16_t)scratch);
	}
}

/* Starts the charge with its time (0x0981F1). */
void boxer::super_charge_start(void)
{
	my.crazy_buffalo_motion_step += 2u;
	my.crazy_buffalo_motion_window = boxer_charge_data;
	cycles(64);
}

/* While back is held, counts the charge down and steps on at its end; letting go starts it again. */
void boxer::super_charge_back(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back == 0u) ? 30 : 28);
	if (back == 0u)
	{
		my.crazy_buffalo_motion_window = boxer_charge_data;
		cycles(48);
		return;
	}
	const uint8_t timer = my.crazy_buffalo_motion_window;
	my.crazy_buffalo_motion_window = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.crazy_buffalo_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Once back is let go, steps on with a new window. */
void boxer::super_let_go(void)
{
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 30 : 28);
	if (back != 0u)
	{
		cycles(16);
		return;
	}
	super_next_window();
}

/* Within the window, the direction (FORWARD or BACK) steps on with a new window; at its end the command
   starts over. */
void boxer::super_direction(uint16_t direction)
{
	if (motion_window_out(my.crazy_buffalo_motion_step, my.crazy_buffalo_motion_window))
		return;
	const uint16_t held = player->curr_input_facing & direction;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	super_next_window();
}

/* Steps the Crazy Buffalo's command on with a random window (0x08ECA2) and 8 frames more. */
void boxer::super_next_window(void)
{
	bool zero = false;
	uint32_t ignored = 0;

	my.crazy_buffalo_motion_step += 2u;
	cycles(26);
	cycles(18);
	const uint32_t random = rng(ignored, zero);
	my.crazy_buffalo_motion_window = boxer_charge_windows[random & 0x1Fu];
	my.crazy_buffalo_motion_window += 8u;
	cycles(62);
}

/* A command's window, counted down at its steps after the charge: where it runs out (it was 1) the command
   starts over (its step 0). Hands back true then. */
bool boxer::motion_window_out(uint8_t &step, uint8_t &window)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		step = 0u;
		cycles(32);
		return true;
	}
	return false;
}

/* Within the window, forward steps on to the button with 0xC frames, and takes a punch or kick pressed or
   released now. 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t boxer::super_forward_button(uint32_t scratch)
{
	if (motion_window_out(my.crazy_buffalo_motion_step, my.crazy_buffalo_motion_window))
		return scratch;
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 32);
	if (forward == 0u)
	{
		cycles(16);
		return scratch;
	}
	bool zero = false;
	uint32_t pressed = 0;

	my.crazy_buffalo_motion_step += 2u;
	my.crazy_buffalo_motion_window = 0xCu;
	set_low_word(scratch, BUTTONS);
	cycles(58);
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
	return crazy_buffalo_strength_pick((uint8_t)pressed);
}

/* Within its window, a punch or kick pressed or released. 'scratch' the command table's entry, then what the
   command's steps leave there, handed back (the original's D1). */
uint32_t boxer::super_button(uint32_t scratch)
{
	if (motion_window_out(my.crazy_buffalo_motion_step, my.crazy_buffalo_motion_window))
		return scratch;
	bool zero = false;
	uint32_t pressed = 0;

	set_low_word(scratch, BUTTONS);
	cycles(26);
	input_edge((uint16_t)scratch, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)scratch, pressed, zero);
		cycles(zero ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return scratch;
		}
	}
	return crazy_buffalo_strength_pick((uint8_t)pressed);
}

/* The Crazy Buffalo's strength (0 with a punch, 1 with a kick) is the reversal's (reversal id
   CRAZY_BUFFALO, unless one is latched); with the button held the move is committed, otherwise a reversal
   flag latches it. */
uint32_t boxer::crazy_buffalo_strength_pick(uint8_t pressed)
{
	my.crazy_buffalo_strength = 0u;
	const uint16_t punch = pressed & PUNCHES;
	cycles((punch != 0u) ? 34 : 32);
	if (punch == 0u)
	{
		my.crazy_buffalo_strength = 1u;
		cycles(16);
	}
	const uint8_t latch = player->reversal_commit_latch;
	cycles((latch != 0u) ? 22 : 20);
	if (latch == 0u)
	{
		player->reversal_id = CRAZY_BUFFALO;
		player->reversal_strength = my.crazy_buffalo_strength;
		cycles(36);
	}
	bool zero = false;

	cycles(18);
	uint32_t result = action_hold(player, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		uint32_t ignored = 0;
		crazy_buffalo_commit(result, ignored);
		return result;
	}
	const uint8_t latch_now = player->reversal_commit_latch;
	cycles((latch_now != 0u) ? 22 : 20);
	if (latch_now == 0u)
	{
		const uint8_t reversal_flag = player->reversal_flag;
		cycles((reversal_flag == 0u) ? 22 : 20);
		if (reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return result;
}

/* Commits the Crazy Buffalo: the special move state from its start, the command over, the difficulty's
   event, its strength kept, the attack counted and flagged. 'scratch' the difficulty update's scratch word (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
void boxer::crazy_buffalo_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.crazy_buffalo_motion_step = SUPER_START;
	cycles(82);
	difficulty_event(ignored, scratch, strength_table);
	my.crazy_buffalo_strength_committed = my.crazy_buffalo_strength;
	attacks_started++;
	my.special_id = CRAZY_BUFFALO;
	player->attack_flag = 1u;
	cycles(88);
}

/* The Buffalo Headbutt's command, by its step through the table 0x08EDAE: its charge down and its up are
   its own, its button the dashes'. 'scratch' the command table's entry, then what the command's steps leave there,
   handed back (the original's D1). */
uint32_t boxer::buffalo_headbutt_motion(uint32_t scratch)
{
	const uint8_t step = my.buffalo_headbutt_motion_step;
	set_low_word(scratch, boxer_buffalo_headbutt_motion_table[step / 2u]);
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
		invalid_jump(boxer_buffalo_headbutt_motion_table_ADDRESS + (int16_t)scratch);
	}
}

/* With down held, starts the charge with its time (0x0981F0). */
void boxer::headbutt_charge_start(void)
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
	my.buffalo_headbutt_charge_timer = boxer_headbutt_charge_start_data;
	cycles(64);
}

/* While down is held, counts the charge down and steps on at its end; letting go starts over. */
void boxer::headbutt_charge_down(void)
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

/* Charged, waits for down to be let go, then steps on with a random window (0x08EE0E) for up. */
void boxer::headbutt_let_go(void)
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
	my.buffalo_headbutt_motion_window = boxer_move_c0_windows[random & 0x1Fu];
	cycles(46);
}

/* Within the window, up completes the command (as a dash's direction does); at the window's end it
   starts over. 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t boxer::headbutt_up(uint32_t scratch)
{
	if (motion_window_out(my.buffalo_headbutt_motion_step, my.buffalo_headbutt_motion_window))
		return scratch;
	const uint16_t up = player->curr_input & UP;
	cycles((up == 0u) ? 38 : 36);
	if (up == 0u)
	{
		cycles(16);
		return scratch;
	}
	return charge_direction_made(buffalo_headbutt_command(), scratch);
}

/* The Turn Punch's command with the punches, by its step through the table 0x08F1DA: the three held, and
   at their release the move with the hold's level. 'scratch' the command table's entry, then what the command's
   steps leave there, handed back (the original's D1). */
uint32_t boxer::turn_punch_motion(uint32_t scratch)
{
	const uint8_t step = my.turn_punch_motion_step;
	set_low_word(scratch, boxer_turn_punch_motion_table[step / 2u]);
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
		invalid_jump(boxer_turn_punch_motion_table_ADDRESS + (int16_t)scratch);
	}
}

/* With all three buttons of the set held (PUNCHES or KICKS), starts the hold: steps on with 0x1E frames and
   its count cleared. */
void boxer::hold_start(uint16_t buttons, uint8_t &step, uint8_t &timer, uint16_t &hold)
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
void boxer::hold_count(uint16_t buttons, uint8_t &step, uint16_t &hold, uint8_t &timer, uint8_t &level)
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
   committed with it; otherwise a reversal flag latches it. 'scratch' the command table's entry, then what the
   command's steps leave there, handed back (the original's D1). */
uint32_t boxer::turn_punch_release(uint32_t scratch)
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
	const uint32_t held_word = action_hold_plain(zero);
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
	return turn_punch_commit(ignored);
}

/* The level (0 to 7) of a hold's count: past 0x78, 0xF0, 0x1E0, 0x3C0, 0x5A0, 0x780 and 0x960 frames. */
uint32_t boxer::hold_level(uint16_t hold)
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
   charges). 'scratch' the command table's entry, then what the command's steps leave there, handed back (the
   original's D1). */
uint32_t boxer::turn_punch_kick_release(uint32_t scratch)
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
	const uint32_t held_word = action_hold_plain(zero);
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
	return turn_punch_commit(ignored);
}

/* Commits the Turn Punch: the special move state from its start, the difficulty's event, the attack
   counted and flagged, and its meter by its strength (0x08F3CE). Hands back the Turn Punch's strength (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
uint32_t boxer::turn_punch_commit(uint32_t &strength_table)
{
	uint32_t ignored = 0, ignored_2 = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(66);
	difficulty_event(ignored, ignored_2, strength_table);
	attacks_started++;
	my.special_id = TURN_PUNCH;
	player->attack_flag = 1u;
	const uint32_t turn_strength = my.turn_punch_strength;
	const uint8_t meter = boxer_special_commit_87_2_data[turn_strength];
	cycles(96);
	super_meter_add(meter);
	cycles(20);
	return turn_strength;
}

/* The reversal check (char_dispatch_e_reversal_entry): with a reversal latched and its button held (the
   Crazy Buffalo's by action_hold), commits the latched move with the reversal's strength (its commit by
   the table 0x08F408). D0 1 and the zero flag clear when it did. 'committed' 1 when the move was committed, else 0
   (the original's D0). 'scratch' the hold test's flag, the table entry, then the difficulty update's scratch (the
   original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
void boxer::reversal_check(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	const uint8_t latched_move = player->reversal_id;
	cycles((latched_move != CRAZY_BUFFALO) ? 26 : 24);
	cycles(18);
	if (latched_move != CRAZY_BUFFALO)
		scratch = action_hold_plain(zero);
	else
		scratch = action_hold(player, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	if (latched_move == CRAZY_BUFFALO)
		cycles(10);

	const uint8_t move = player->reversal_id;
	scratch = boxer_reversal_check_table[move / 2u];
	cycles(52);
	switch (move)
	{
	case DASH_STRAIGHT:
		reversal_commit(my.dash_straight_strength, my.dash_straight_motion_step, DASH_STRAIGHT, 6u, scratch, strength_table);
		break;
	case DASH_UPPER:
		reversal_commit(my.dash_upper_strength, my.dash_upper_motion_step, DASH_UPPER, 5u, scratch, strength_table);
		break;
	case TURN_PUNCH:
		my.turn_punch_strength = player->reversal_strength;
		cycles(30);
		scratch = turn_punch_commit(strength_table);
		break;
	case BUFFALO_HEADBUTT:
		reversal_commit(my.buffalo_headbutt_strength, my.buffalo_headbutt_motion_step, BUFFALO_HEADBUTT, 5u, scratch, strength_table);
		break;
	case CRAZY_BUFFALO:
		my.crazy_buffalo_strength = player->reversal_strength;
		cycles(30);
		crazy_buffalo_commit(scratch, strength_table);
		break;
	case DASH_GROUND_STRAIGHT:
		reversal_commit(my.dash_ground_straight_strength, my.dash_ground_straight_motion_step, DASH_GROUND_STRAIGHT, 6u, scratch, strength_table);
		break;
	case DASH_GROUND_UPPER:
		reversal_commit(my.dash_ground_upper_strength, my.dash_ground_upper_motion_step, DASH_GROUND_UPPER, 5u, scratch, strength_table);
		break;
	default:
		invalid_jump(boxer_reversal_check_table_ADDRESS + (int16_t)scratch);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* A reversal's commit of a charge move (the table 0x08F408's entries): its strength the reversal's, then
   the move's commit. 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). */
void boxer::reversal_commit(uint8_t &strength, uint8_t &motion_step, uint8_t move, uint8_t meter, uint32_t &scratch, uint32_t &strength_table)
{
	strength = player->reversal_strength;
	cycles(30);
	special_commit(motion_step, move, meter, scratch, strength_table);
}

/* The standing light punch: chained by another light punch (light_attack, anim group 0x40, button 0x10),
   step 0 and its sound. 'sound_id' the sound request's id word, as the sound request leaves it (the original's D1).
   'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third' the sound
   request's third longword, as it leaves it (the original's D3). 'kept_pointer' the value the sound request keeps
   (the original's A4). */
void boxer::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
void boxer::stand_punch_or_throw(uint8_t far_step, uint16_t reach, uint8_t near_step, uint16_t directions, uint8_t throw_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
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
void boxer::stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
void boxer::stand_kick_by_reach(uint8_t far_step, uint16_t reach, uint8_t near_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* Before a jumping attack: with no speed, a heavy punch (action phase ATTACK_PUNCH) is the normal attack
   state with animation 2 of group 0x48, the negative flag set; otherwise the zero flag set. 'anim_group' the
   animation group (0x48) when the nudge starts the attack (the original's D1). */
void boxer::walk_nudge(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool negative = p_negative;
	bool hop = false;

	const uint16_t vel_x = player->vel_x;
	cycles((vel_x != 0u) ? 22 : 20);
	if (vel_x == 0u)
	{
		const uint8_t action_phase = player->action_phase;
		cycles((action_phase != ATTACK_PUNCH) ? 22 : 20);
		if (action_phase == ATTACK_PUNCH)
		{
			const uint8_t strength = player->action_anim_sel;
			cycles((strength != STRENGTH_HEAVY) ? 26 : 24);
			hop = strength == STRENGTH_HEAVY;
		}
	}
	if (hop)
	{
		uint32_t anim_index = 2u;

		anim_group = 0x48u;
		cycles(34);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		player->state = PLAYER_NORMAL_ATTACK;
		negative = true;
		cycles(36);
	}
	else
	{
		negative = false;
		cycles(20);
	}
	p_zero = !hop;
	p_negative = negative;
}

/* The normal attack state (old_boxer::normal_step_alt's code, the original's copy with a jump arm):
   during the hit freeze counts it down; otherwise the attack by its step (the table 0x08F666: steps 0 to 4 a plain one, 5 and 6 the
   throw), or in the air (action mode ACTION_JUMP) its fall to the landing, drifting by the stick. 'step_word' the
   word whose high byte the step index keeps (the original's D0). 'frame_word' the dispatch table's entry, then the
   frame word the animation's advance leaves (the original's D1). 'frames_left' the sound request's third longword,
   the neutral's frame count on the way (the original's D3). 'anim_loader' the animation loader entry set_animation
   leaves, the sound request's kept value on the way (the original's A4). */
void boxer::normal_step_alt(uint16_t step_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	const uint8_t hitfreeze = player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint8_t action_mode = player->action_mode;
	cycles((action_mode != ACTION_JUMP) ? 26 : 24);
	if (action_mode != ACTION_JUMP)
	{
		const uint16_t step_x2 = (uint16_t)((uint16_t)((step_word & ~0xFFu) | player->action_step) * 2u);
		set_low_word(frame_word, boxer_normal_step_alt_table[(int16_t)step_x2 / 2]);
		cycles(44);
		switch (step_x2)
		{
		case 0:
		case 2:
		case 4:
		case 6:
		case 8:
			p_player = player;
			normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case 10:
		case 12:
			p_player = player;
			throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		default:
			invalid_jump(boxer_normal_step_alt_table_ADDRESS + (int16_t)frame_word);
		}
	}
	cycles(10);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		bool zero = false;
		uint32_t scratch = 0;

		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->air_state = 0u;
			player->attack_flag = 0u;
			player->cpu_attack_flag = 0u;
			cycles(66);
			sound_req_pair(player, frame_word, ignored_2, frames_left, anim_loader);
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_3, anim_loader, p_player);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, ignored_3);
	const uint16_t anim_frame = player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 20);
	if ((int16_t)anim_frame >= 0)
	{
		const uint8_t stick = (uint8_t)player->curr_input;
		cycles((stick & 2u) != 0u ? 32 : 30);
		if ((stick & 2u) != 0u)
		{
			const uint32_t pos_x = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x18000u;
			player->pos_x = (uint16_t)(pos_x >> 16u);
			player->pos_x_frac = (uint16_t)pos_x;
			cycles(42);
		}
		else
		{
			cycles((stick & 1u) != 0u ? 20 : 18);
			if ((stick & 1u) != 0u)
			{
				const uint32_t pos_x = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x18000u;
				player->pos_x = (uint16_t)(pos_x >> 16u);
				player->pos_x_frac = (uint16_t)pos_x;
				cycles(42);
			}
		}
	}
	cycles(10);
	apply_friction(player);
	p_player = player;
}

/* A plain normal (steps 0 to 4): its start, then its animation, by the substate through the table
   0x08F6D4. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'throw_reach' the throw's reach word the neutral handlers take on (the original's D4). */
void boxer::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = boxer(p_player).normal_start(frame_word, loader_facing);
		return;
	case NORMAL_RUN:
		normal_run(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts a plain normal (old_boxer::normal_start's code, the original's copy): its
   animation by the step, in the group by the action mode and phase (0x40, 0x42 the kick button's, 0x44
   and 0x46 not standing). 'group_word' the animation group, left in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
uint32_t boxer::normal_start(uint32_t &group_word, uint32_t &loader_facing)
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

/* A plain normal's animation (old_boxer::normal_run's code, the original's copy): at
   its end, back to neutral. At a frame's start of a chainable light attack, the attack button newly
   pressed chains it again when the player may stand (the opponent's byte 0x4A cleared, the sound and the
   animation again); when not, the player's neutral pose takes over (by the table neutral_handlers), the
   kicks' buttons dropped for the kick button's chain (button 0x100). 'frame_word' the dispatch table's entry, then
   the frame word the animation's advance leaves (the original's D1). 'throw_reach' the throw's reach word the
   neutral handlers take on (the original's D4). */
void boxer::normal_run(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	const uint8_t light_attack = p_player->boxer.light_attack;
	cycles((light_attack == 0u) ? 22 : 20);
	if (light_attack == 0u)
	{
		advance();
		return;
	}
	const uint16_t pressed = ~p_player->prev_input & p_player->curr_input & p_player->boxer.attack_button;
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
		set_low_word(frame_word, p_player->boxer.normal_anim_group);
		uint32_t anim_index = p_player->action_step;
		cycles(34);
		set_animation(p_player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		return;
	}
	const uint16_t attack_button = p_player->boxer.attack_button;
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
	case 10:
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(p_player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw (steps 5 and 6): its start, then the mashing, by the substate through the table 0x08F77E. 'frame_word'
   the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1). 'third' the
   sound request's third longword, as it leaves it (the original's D3). 'throw_reach' the throw's reach word the
   neutral handlers take on (the original's D4). */
void boxer::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = boxer(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_MASH:
		throw_mash(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the throw: the opponent's mashing (0x23) and the player's (0xC, damage class 8), 0xD2 frames
   of it, and its animation by the step (group 0x40). 'group_word' the animation group, left in its low word (the
   original's D1). */
uint32_t boxer::throw_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	cycles(42);
	mash_arm_opponent(0x23u);
	uint32_t damage_class = 8u;
	uint32_t ignored = 0;
	cycles(34);
	ignored = mash_timer(0xCu, damage_class);
	my.normal_timer = 0xD2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	uint32_t anim_loader = 0, ignored_2 = 0;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, ignored_2, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The throw's mashing (old_boxer::throw_mash's code, the original's copy): at its
   time's end or the opponent's escape, the opponent's reaction and back to neutral; otherwise the
   player's mashing hastens the animation and at each frame's start a hit (0x54, 0x111004D, its push
   toward the facing) lands, which when it does not knock out ends the throw too. 'frame_word' the dispatch table's
   entry, then the frame word the animation's advance leaves (the original's D1). 'loader_facing' the facing
   set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's
   third longword, as it leaves it (the original's D3). 'hit_push' the hit's push toward the facing, then what the
   neutral leaves (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_push, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

	const uint16_t timer = player->boxer.normal_timer;
	player->boxer.normal_timer = timer - 1u;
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

/* The special move state (player_arm_special's row 10 of char_dispatch_f_reversal_state): during the hit
   freeze counts it down; otherwise the move by its id through the table 0x08F834. 'frame_word' the dispatch table's
   entry, then the frame word the animation's advance leaves (the original's D1). */
void boxer::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->boxer.special_id);
	set_low_word(frame_word, boxer_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case DASH_GROUND_STRAIGHT:
	case DASH_GROUND_UPPER:
		dash_ground(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CRAZY_BUFFALO:
		crazy_buffalo(move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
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
		invalid_jump(boxer_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Dash Ground Straight and Dash Ground Upper: their start, the dash, the slide past their distance and
   the brake, by the substate through the table 0x08F84E. 'frame_word' the dispatch table's entry, then the frame
   word the animation's advance leaves (the original's D1). 'third' the sound request's third longword, as it leaves
   it (the original's D3). 'throw_reach' the throw's reach word the neutral handlers take on (the original's D4). */
void boxer::dash_ground(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_dash_ground_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DASH_START:
		boxer(p_player).dash_ground_start(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DASH_RUN:
		boxer(p_player).dash_ground_run(frame_word, anim_record, anim_loader);
		return;
	case GROUND_SLIDE:
		boxer(p_player).dash_ground_slide(frame_word, anim_record, anim_loader);
		return;
	case GROUND_BRAKE:
		brake(return_to_neutral, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_dash_ground_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts a ground dash by its strength (the Upper's, special id bit 2, its own): its speed toward the
   facing, its range and distance, where it starts, its animation (group
   0x58, the Upper's 0x5A) and its sounds. 'index_word' the word whose high byte the strength index keeps (the
   original's D0). 'sound_id' the dash's sound id, as the sound request leaves it (the original's D1). 'third' the
   sound request's third longword, as it leaves it (the original's D3). */
void boxer::dash_ground_start(uint16_t index_word, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t strength = (index_word & ~0xFFu) | my.dash_ground_straight_strength;
	const uint8_t move = my.special_id;
	cycles((move & 4u) == 0u ? 54 : 52);
	if ((move & 4u) != 0u)
	{
		set_low_byte(strength, my.dash_ground_upper_strength);
		cycles(12);
	}
	strength = (uint16_t)(strength * 2u);
	player->vel_x = boxer_dash_ground_straight_start_vel_x[(int16_t)strength / 2];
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
	my.dash_ground_range = boxer_dash_ground_straight_start_dash_ground_range[(int16_t)strength / 2];
	my.dash_ground_start_x = boxer_dash_ground_straight_start_dash_ground_start_x[(int16_t)strength / 2];
	my.dash_straight_start_x = player->pos_x;
	strength = strength >> 1;
	uint32_t anim_group = 0x58u;
	const uint8_t move_now = my.special_id;
	cycles((move_now & 4u) == 0u ? 170 : 168);
	if ((move_now & 4u) != 0u)
	{
		anim_group = 0x5Au;
		cycles(8);
	}
	bool negative = false;
	cycles(18);
	set_animation(player, strength, anim_group, loader_facing, anim_record, anim_loader, negative);
	uint32_t ignored = 0;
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

/* The ground dash: against the wall ahead or past its range (or near the opponent) it brakes; past its
   distance it slides on (substate GROUND_SLIDE); leaving its trail. 'reached' 1 when the dash went far enough, else
   0, then the frame word the advance leaves (the original's D1). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::dash_ground_run(uint32_t &reached, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (dash_ground_brake_check(reached, anim_record))
		return;
	bool zero = false;

	cycles(18);
	reached = dash_ground_distance_check(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		/* short of its distance: the animation on at each frame's start */
		const uint8_t frame_start = (uint8_t)player->anim_frame;
		cycles((frame_start != 0u) ? 22 : 20);
		if (frame_start == 0u)
		{
			cycles(18);
			anim::advance(player, reached, anim_record);
		}
	}
	else
	{
		/* past it: the slide */
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(50);
		anim::advance(player, reached, anim_record);
		cycles(10);
	}
	cycles(18);
	spawn_trail(anim_record, anim_loader);
	cycles(10);
	apply_friction(player);
}

/* Past its distance: against the wall ahead or past its range (or near the opponent) it brakes; leaving
   its trail. 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the
   way (the original's A4). */
void boxer::dash_ground_slide(uint32_t &reached, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (dash_ground_brake_check(reached, anim_record))
		return;
	cycles(18);
	spawn_trail(anim_record, anim_loader);
	cycles(10);
	apply_friction(player);
}

/* dash_ground_run's and dash_ground_slide's start (the original has it in each): against the wall ahead or past
   its range (or near the opponent) the brake starts, and true is handed back. 'reached' 1 when the dash went far
   enough, else 0, then the frame word the advance leaves (the original's D1). */
bool boxer::dash_ground_brake_check(uint32_t &reached, uint32_t &anim_record)
{
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead == cornered) ? 38 : 36);
	if (wall_ahead == cornered)
	{
		dash_ground_brake_start(reached, anim_record);
		return true;
	}
	bool zero = false;

	cycles(18);
	reached = dash_ground_far_check(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		dash_ground_brake_start(reached, anim_record);
		return true;
	}
	return false;
}

/* Brakes (substate GROUND_BRAKE): the slowing by its strength (the Upper's by its own) against
   the facing, friction and the animation. 'frame_word' the frame word the animation's advance leaves, in its low
   word (the original's D1). */
void boxer::dash_ground_brake_start(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t frame_slot = frame_word;

	player->substate = GROUND_BRAKE;
	player->anim_frames_left = 1u;
	uint8_t strength = my.dash_ground_straight_strength;
	const uint8_t move = my.special_id;
	cycles((move & 4u) == 0u ? 70 : 68);
	if ((move & 4u) != 0u)
	{
		strength = my.dash_ground_upper_strength;
		cycles(12);
	}
	player->accel_x = boxer_slide_start_accel_x[(int16_t)((int8_t)strength * 2u) / 2];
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
	anim::advance(player, frame_slot, anim_record);
	set_low_word(frame_word, frame_slot);
}

/* A dash's brake (the original has it three times: the ground dashes', the dashes' and, with the computer's
   neutral, the computer's ground dashes'): slows by friction while still moving forward, then at the
   animation's end the neutral takes over. 'frame_slot' the frame word the animation's advance leaves (the original's
   D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'third' the sound request's third longword, as it leaves it (the original's D3). 'throw_reach' the throw's
   reach word the neutral handlers take on (the original's D4). 'anim_record' the animation record the animation's
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::brake(neutral_handler neutral, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const auto end_or_advance = [&] {
		const uint16_t anim_frame = p_player->anim_frame;
		cycles((int16_t)anim_frame < 0 ? 22 : 20);
		if ((int16_t)anim_frame < 0)
		{
			cycles(10);
			loader_facing = 0u;
			neutral(frame_slot, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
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

/* D1 1 (the zero flag clear) when the player has gone its range (dash_ground_range) from where it started,
   or is within 0x58 of the opponent. 'reached' 1 when the dash went far enough, else 0 (the original's D1). */
uint32_t boxer::dash_ground_far_check(bool &p_zero)
{
	uint16_t gone = (uint16_t)(player->pos_x - my.dash_straight_start_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t range = my.dash_ground_range;
	cycles((range <= gone) ? 22 : 20);
	bool far = range <= gone;
	if (!far)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap <= 0x58u) ? 26 : 24);
		far = x_gap <= 0x58u;
	}
	const uint32_t reached = far ? 1u : 0u;
	cycles(20);
	p_zero = !far;
	return reached;
}

/* D1 1 (the zero flag clear) when the player has gone its distance (dash_ground_start_x) from where it
   started. 'reached' 1 when the dash went far enough, else 0 (the original's D1). */
uint32_t boxer::dash_ground_distance_check(bool &p_zero)
{
	uint16_t gone = (uint16_t)(player->pos_x - my.dash_straight_start_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t distance = my.dash_ground_start_x;
	cycles((distance <= gone) ? 22 : 20);
	const bool far = distance <= gone;
	const uint32_t reached = far ? 1u : 0u;
	cycles(20);
	p_zero = !far;
	return reached;
}

/* The Crazy Buffalo: its start, the super's freeze, the rushes, their slowing, the last hit's wait and the
   recovery, by the substate through the table 0x08F9F4. 'frame_word' the dispatch table's entry, then the frame word
   the animation's advance leaves (the original's D1). 'throw_reach' the throw's reach word the neutral handlers take
   on (the original's D4). */
void boxer::crazy_buffalo(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_crazy_buffalo_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case BUFFALO_START:
		boxer(p_player).crazy_buffalo_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_FREEZE:
		boxer(p_player).crazy_buffalo_freeze(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_RUSH:
		boxer(p_player).crazy_buffalo_rush(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_SLOW:
		boxer(p_player).crazy_buffalo_slow(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_LAST_HIT:
	{
		boxer self(p_player);
		self.buffalo_last_hit(self.my.crazy_buffalo_last_hit, self.my.turn_punch_facing_right, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	case BUFFALO_RECOVER:
		buffalo_recover(return_to_neutral, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_crazy_buffalo_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the Crazy Buffalo: the super's freeze (6 frames, the opponent's 8, the action locked), its
   effect and its animation (group 0x56, 0xA). 'anim_group' the super effect's scratch, then the animation group (the
   original's D1). */
void boxer::crazy_buffalo_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	player->action_lock = 1u;
	cycles(84);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = 0xAu;
	set_low_word(anim_group, 0x56u);
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* After the freeze: unlocked, with sprite trails, the first rush. 'anim_group' the animation group, then the rush's
   sound id (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3). */
void boxer::crazy_buffalo_freeze(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t hold_gate = player->hold_gate;
	cycles((hold_gate != 0u) ? 22 : 20);
	if (hold_gate != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->action_lock = 0u;
	player->sprite_trails = 1u;
	my.crazy_buffalo_rush = 0u;
	my.effect_timer = 0u;
	cycles(90);
	crazy_buffalo_next_rush(anim_group, loader_facing, third, anim_record, anim_loader);
}

/* A rush: once the round is won or against the wall ahead, the last hit; past its range or near the
   opponent (0x30), it slows (substate BUFFALO_SLOW); leaving its trail. 'loader_facing' the facing set_animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third longword,
   as it leaves it (the original's D3). 'frame_word' the frame word the animation's advance leaves (the original's D1).
   'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::crazy_buffalo_rush(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 24);
	if (winner != 0u)
	{
		my.crazy_buffalo_rush = 8u;
		cycles(26);
		crazy_buffalo_next_rush(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(18);
	apply_friction(player);
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead != cornered) ? 38 : 36);
	if (wall_ahead == cornered)
	{
		my.crazy_buffalo_rush = 8u;
		cycles(26);
		crazy_buffalo_next_rush(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	uint16_t gone = (uint16_t)(player->pos_x - my.crazy_buffalo_start_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t range = my.crazy_buffalo_range;
	cycles((range <= gone) ? 22 : 20);
	bool slow = true;
	if (gone < range)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= 0x30u) ? 26 : 24);
		slow = x_gap < 0x30u;
	}
	if (slow)
	{
		player->substate = BUFFALO_SLOW;
		player->accel_x = my.crazy_buffalo_accel;
		cycles(36);
	}
	cycles(18);
	spawn_trail(anim_record, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A rush's slowing: once the round is won, the last hit; while still moving forward, a change of the
   button held sets the next rush's strength; stopped, the next rush (the last hit against the wall
   ahead). 'frame_word' the frame word the animation's advance leaves, in its low word (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'third' the sound request's third longword, as it leaves it (the original's D3). 'anim_record' the animation
   record the animation's advance leaves (the original's A0). */
void boxer::crazy_buffalo_slow(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 20);
	if (winner != 0u)
	{
		my.crazy_buffalo_rush = 8u;
		cycles(26);
		crazy_buffalo_next_rush(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	cycles(18);
	const uint32_t friction = apply_friction(player);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 22 : 20);
	const int16_t vel_x = (int16_t)player->vel_x;
	cycles((vel_x >= 0) ? 22 : 20);
	/* still moving toward the facing */
	const bool moving = (facing != FACING_LEFT) ? vel_x >= 0 : vel_x < 0;
	if (facing == FACING_LEFT && moving)
		cycles(10);
	if (moving)
	{
		const uint8_t buttons_held = my.crazy_buffalo_buttons_held;
		cycles((buttons_held != 0u) ? 22 : 20);
		if (buttons_held == 0u)
		{
			cycles(18);
			frame_word = rush_strength_check((uint8_t)friction, frame_word);
			cycles(10);
		}
		cycles(18);
		spawn_trail(anim_record, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead != cornered) ? 38 : 40);
	if (wall_ahead == cornered)
	{
		my.crazy_buffalo_rush = 8u;
		cycles(26);
	}
	crazy_buffalo_next_rush(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The Crazy Buffalo's last hit (and the computer's, with its own fields): waits its frames at an
   animation frame's start, then the last punch's slide (0x800 slowing by 0x60, toward the facing, which
   it notes) and its sound. 'sound_id' the frame word the animation's advance leaves, or the last hit's sound id (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::buffalo_last_hit(uint8_t &pause, uint8_t &facing_right, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start != 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		cycles(10);
		anim::advance(player, sound_id, anim_record);
		return;
	}
	const uint8_t frames = pause;
	cycles((frames == 0u) ? 22 : 20);
	if (frames != 0u)
	{
		pause--;
		cycles(32);
		return;
	}
	player->substate += 2u;
	facing_right = 1u;
	player->vel_x = 0x800;
	player->accel_x = 0x60;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 86 : 84);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		facing_right = 0u;
		cycles(48);
	}
	const uint8_t side = facing ^ 1u;
	sound_id = 0x160008Au;
	set_low_word(third, 0x80u);
	cycles(38);
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
}

/* The Crazy Buffalo's recovery (and the computer's, with its neutral): leaves its trail every frame with
   friction until the animation ends, then the neutral takes over. 'frame_slot' the frame word the animation's
   advance leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's
   pan on the way (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's
   D3). 'throw_reach' the throw's reach word the neutral handlers take on (the original's D4). 'anim_record' the
   animation record the animation's advance leaves (the original's A0). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::buffalo_recover(neutral_handler neutral, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		neutral(frame_slot, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(20);
	player_follower_4f::spawn_object_4d(address_of(p_player), anim_record, anim_loader);
	cycles(18);
	apply_friction(p_player);
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The next rush: its animation, speed, slowing and range by the rush and the strength, toward
   the facing; the rush counted, where it starts and its sound. After the fourth (or when it was set to
   8), the last hit's wait instead (14 frames of freeze each, one frame's pause). 'anim_group' the animation group,
   then the rush's sound id (the original's D1). 'rush_offset' the rush's animation index, then its table offset, the
   sound's pan (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3). */
void boxer::crazy_buffalo_next_rush(uint32_t &anim_group, uint32_t &rush_offset, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	my.crazy_buffalo_buttons_held = 0u;
	set_low_word(anim_group, 0x56u);
	uint32_t anim_index = (uint8_t)(my.crazy_buffalo_rush + my.crazy_buffalo_strength_committed);
	rush_offset = anim_index;
	cycles(78);
	set_animation(player, anim_index, anim_group, rush_offset, anim_record, anim_loader, negative);
	set_low_word(rush_offset, rush_offset << 3);
	player->vel_x = boxer_move_crazy_buffalo_start_vel_x[(int16_t)rush_offset / 2];
	my.crazy_buffalo_accel = boxer_move_crazy_buffalo_start_crazy_buffalo_accel[(int16_t)rush_offset / 2];
	my.crazy_buffalo_range = boxer_move_crazy_buffalo_start_crazy_buffalo_range[(int16_t)rush_offset / 2];
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 148 : 146);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		my.crazy_buffalo_accel = 0u - my.crazy_buffalo_accel;
		cycles(32);
	}
	const uint8_t rush = my.crazy_buffalo_rush;
	cycles((rush != 8u) ? 26 : 24);
	if (rush != 8u)
	{
		player->substate = BUFFALO_RUSH;
		my.crazy_buffalo_rush += 2u;
		my.crazy_buffalo_start_x = player->pos_x;
		const uint8_t side = player->facing ^ 1u;
		anim_group = 0x160008Au;
		set_low_word(third, 0x80u);
		cycles(102);
		sound_req_side(side, player, anim_group, rush_offset, third, anim_loader);
		return;
	}
	player->hitfreeze_self = 0xEu;
	player->hitfreeze_target = 0xEu;
	player->substate = BUFFALO_LAST_HIT;
	my.effect_timer = 0u;
	my.crazy_buffalo_last_hit = 1u;
	cycles(96);
}

/* With a punch or kick (0x770) held, its strength (0 a punch, 1 a kick) is the next rush's; a change of
   it from the last is noted (crazy_buffalo_buttons_held). Hands back the buttons read. (With none held,
   the strength kept is what it was handed: the original hands it what apply_friction left in D0.) 'buttons_word' the
   buttons read (punches only when any is held), handed back (the original's D1). */
uint32_t boxer::rush_strength_check(uint8_t strength, uint32_t buttons_word)
{
	set_low_word(buttons_word, player->curr_input);
	const uint16_t buttons = buttons_word & 0x770u;
	set_low_word(buttons_word, buttons);
	cycles((buttons == 0u) ? 30 : 28);
	if (buttons != 0u)
	{
		strength = 0u;
		const uint16_t punches = buttons_word & 0x70u;
		set_low_word(buttons_word, punches);
		cycles((punches != 0u) ? 26 : 24);
		if (punches == 0u)
		{
			strength = 1u;
			cycles(8);
		}
	}
	my.crazy_buffalo_buttons_held = 0u;
	const uint8_t committed = my.crazy_buffalo_strength_committed;
	cycles((strength == committed) ? 38 : 36);
	if (strength != committed)
	{
		my.crazy_buffalo_buttons_held = 1u;
		cycles(16);
	}
	my.crazy_buffalo_strength_committed = strength;
	cycles(28);
	return buttons_word;
}

/* The Buffalo Headbutt: its start, takeoff, rise, fall to the landing and the landing's end, by the
   substate through the table 0x08FC7C. 'frame_word' the dispatch table's entry, then the frame word the animation's
   advance leaves (the original's D1). 'throw_reach' the throw's reach word the neutral handlers take on (the
   original's D4). */
void boxer::buffalo_headbutt(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_buffalo_headbutt_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = boxer(p_player).buffalo_headbutt_start(substate, frame_word, loader_facing, anim_record);
		return;
	case HEADBUTT_TAKEOFF:
		boxer(p_player).buffalo_headbutt_takeoff(frame_word, anim_record);
		return;
	case HEADBUTT_RISE:
		boxer(p_player).headbutt_rise(0x70, frame_word, anim_record);
		return;
	case HEADBUTT_FALL:
		landing_clamp_air_state_advance_pair_sound(p_player, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_LAND:
		anim::advance_or_return_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(boxer_buffalo_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the Buffalo Headbutt: its speeds and accelerations by its strength,
   toward the facing, and its animation (group 0x54). 'index_word' the word whose high byte the strength index keeps
   (the original's D0). 'group_word' the animation group, left in its low word (the original's D1). */
uint32_t boxer::buffalo_headbutt_start(uint16_t index_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	const uint16_t strength_x8 = (uint16_t)((uint32_t)(uint16_t)((index_word & ~0xFFu) | my.buffalo_headbutt_strength) << 3);
	player->vel_x = boxer_buffalo_headbutt_start_vel_x[(int16_t)strength_x8 / 2];
	player->vel_y = boxer_buffalo_headbutt_start_vel_y[(int16_t)strength_x8 / 2];
	player->accel_x = boxer_buffalo_headbutt_start_accel_x[(int16_t)strength_x8 / 2];
	player->accel_y = boxer_buffalo_headbutt_start_accel_y[(int16_t)strength_x8 / 2];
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
void boxer::buffalo_headbutt_takeoff(uint32_t &frame_word, uint32_t &anim_record)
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

/* The Buffalo Headbutt's rise (and the computer's, with its own fall): animates until the animation
   holds, and at the rise's top falls straight down (accel_y) on the animation's next frame. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to
   (the original's A0). */
void boxer::headbutt_rise(uint16_t accel_y, uint32_t &frame_word, uint32_t &anim_record)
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
		player->accel_y = accel_y;
		player->anim_frames_left = 1u;
		cycles(114);
		anim::advance(player, frame_word, anim_record);
	}
	cycles(16);
}

/* The Dash Straight and Dash Upper: their start, the dash and the brake, by the substate through the table
   0x08FD7A. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'third' the sound request's third longword, as it leaves it (the original's D3). 'throw_reach' the
   throw's reach word the neutral handlers take on (the original's D4). */
void boxer::dash(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_dash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DASH_START:
		boxer(p_player).dash_start(substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case DASH_RUN:
		boxer(p_player).dash_run(frame_word, anim_record, anim_loader);
		return;
	case DASH_BRAKE:
		brake(return_to_neutral, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_dash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts a dash by its strength (the Upper's, any other special id, its own): its speed toward the facing
   and its range, where it starts, its animation (group 0x4E, the Upper's 0x50) and
   its sounds. 'index_word' the word whose high byte the strength index keeps (the original's D0). 'sound_id' the
   dash's sound id, as the sound request leaves it (the original's D1). 'third' the sound request's third longword,
   as it leaves it (the original's D3). */
void boxer::dash_start(uint16_t index_word, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	player->vel_x = boxer_dash_straight_start_vel_x[(int16_t)strength / 2];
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
	my.dash_straight_range = boxer_dash_straight_start_dash_straight_range[(int16_t)strength / 2];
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

/* The dash: until the wall ahead, its range or the opponent's reach (0x50), animates at frame starts and
   leaves its trail; then brakes (substate DASH_BRAKE) by its strength against the facing. 'frame_word' the frame word
   the animation's advance leaves (the original's D1). 'anim_loader' the animation loader entry set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
void boxer::dash_run(uint32_t &frame_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead == cornered) ? 38 : 40);
	if (wall_ahead != cornered)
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
	player->accel_x = boxer_dash_straight_dash_accel_x[(int16_t)((int8_t)strength * 2u) / 2];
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

/* The Turn Punch: its start, the wind-up's wait and the swing, by the substate through the table
   0x08FEAA. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). */
void boxer::turn_punch(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_turn_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TURN_START:
		boxer(p_player).turn_punch_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TURN_WAIT:
		boxer(p_player).turn_punch_wait(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TURN_SWING:
		turn_punch_swing(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_turn_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the Turn Punch: a random wait (0x08FEFE, in the high byte of speed_select_timer), its animation
   by its strength (group 0x4C) and its voice (the strongest's own, the others' by strength on the
   player's side). 'sound_id' the voice's sound id, as the sound request leaves it (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'anim_record' the animation record the animation's advance leaves (the original's A0). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::turn_punch_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.effect_timer = 0u;
	cycles(50);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((boxer_turn_punch_sub_windows[random & 0x1Fu] & 0xFFu) << 8u);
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
   strength toward the facing, which it notes, and its sound. 'sound_pan' the sound request's pan, as the sound
   request leaves it (the original's D2). 'third' the sound request's third longword, as it leaves it (the original's
   D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void boxer::turn_punch_wait(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	player->vel_x = boxer_turn_punch_hold_vel_x[(int16_t)strength_x4 / 2];
	player->accel_x = boxer_turn_punch_hold_accel_x[(int16_t)strength_x4 / 2];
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

/* The swing: leaves its trail with friction until the animation ends, then back to neutral. 'frame_word' the frame
   word the animation's advance leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves,
   the sound request's pan on the way (the original's D2). */
void boxer::turn_punch_swing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	boxer(p_player).spawn_trail(anim_record, anim_loader);
	cycles(18);
	apply_friction(p_player);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* Spawns the trail's object (player_follower_4f's 0x4D) every fourth call, counting in effect_timer. 'anim_loader'
   the animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::spawn_trail(uint32_t &new_free_sp, uint32_t &anim_loader)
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

/* The computer's attacks: during the hit freeze counts it down (setting crazy_buffalo_accel's high byte to
   1 while it lasts); otherwise a normal by the action mode (the table 0x0B1D94), or in its move mode a
   special move by the action phase (the table 0x0B2198). 'frame_word' the dispatch table's entry, then the frame
   word the animation's advance leaves (the original's D1). 'hit_offset_x' the hit effect's x offset handed to the
   hit helpers (the original's D4). */
void boxer::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		p_player->hitfreeze_counter = hitfreeze - 1u;
		cycles((hitfreeze == 1u) ? 26 : 24);
		if (hitfreeze != 1u)
		{
			p_player->boxer.crazy_buffalo_accel = (p_player->boxer.crazy_buffalo_accel & 0xFFu) | 0x100u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	const uint8_t move_mode = p_player->cpu_move_mode;
	cycles((move_mode != 0u) ? 22 : 24);
	if (move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, boxer_cpu_dispatch_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case ACTION_JUMP:
		{
			bool negative = false;
			boxer_cpu_jump_attack_start(p_player, frame_word, loader_facing, sound_third, anim_record, anim_loader, negative);
			return;
		}
		default:
			invalid_jump(boxer_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, boxer_cpu_dispatch_table_2[(int16_t)move / 2]);
	cycles(40);
	switch (move)
	{
	case CPU_DASH_GROUND_STRAIGHT:
	case CPU_DASH_GROUND_UPPER:
		cpu_dash_ground(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_CRAZY_BUFFALO:
		cpu_crazy_buffalo(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_TURN_PUNCH:
		cpu_turn_punch(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_DASH_STRAIGHT:
	case CPU_DASH_UPPER:
		cpu_dash(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_BUFFALO_HEADBUTT:
		cpu_buffalo_headbutt(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal, by the action phase (the table 0x0B1DA6): a punch or the kick button's
   punch. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the original's
   D1). */
void boxer::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, boxer_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch: its start, then its animation, by the substate through the table
   0x0B1DB6. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'sound_third' the sound request's third longword (the original's D3). 'hit_offset_x' the hit
   effect's x offset handed to the hit helpers (the original's D4). 'anim_record' the animation record the animation
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		boxer(p_player).cpu_punch_start(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		cpu_punch_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's standing punch: its step and sound by its strength (the table 0x0B1DDA), its
   animation (group 0x40) and its first frame. A4 what the animation's start leaves there. 'index_word' the word
   whose high byte the strength index keeps (the original's D0). 'frame_word' the dispatch table's entry, then the
   frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the animation's
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_punch_start(uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, boxer_cpu_punch_start_table[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_zero_sound_0(kept_pointer, player, frame_word, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		cpu_punch_or_throw(4u, 0x29u, 2u, 5u, 1u, anim_record, kept_pointer, frame_word, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		cpu_punch_or_throw(3u, 0x1Fu, 1u, 6u, 2u, anim_record, kept_pointer, frame_word, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(boxer_cpu_punch_start_table_ADDRESS + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x40u);
	uint32_t new_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* The computer's standing medium and heavy punches: the far step (and its sound), or within reach the
   near one, where with its throw try a throw is tried (throw_step when it throws, and no sound; the near
   sound 1). */
void boxer::cpu_punch_or_throw(uint8_t far_step, uint16_t reach, uint8_t near_step, uint8_t throw_step, uint8_t far_sound, uint32_t saved_pointer, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap >= reach)
	{
		cycles(18);
		sound_req_variant(far_sound, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = near_step;
	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 38 : 36);
	if (throw_try != 0u)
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
	cycles(18);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's standing punch by its step (the table 0x0B1E60): step 0 its animation, steps 1 to 4 their
   recovery, 5 and 6 the throw. 'frame_word' the dispatch table's entry, then the frame word the animation's advance
   leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'anim_record' the animation record the animation's advance leaves (the original's
   A0). */
void boxer::cpu_punch_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)((uint16_t)((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, boxer_cpu_punch_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
		cpu_normal_animate(cpu_neutral_stand, cpu_punch, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2:
	case 4:
	case 6:
	case 8:
		cpu_stand_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 10:
	case 12:
		cpu_throw(step_x2, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_punch_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A computer's normal's animation (the original's three copies, for its standing punch and kick and its
   crouching attack): at its end, its neutral. At a frame's start, unless its projectile gate holds it,
   when its checks allow, the attack again (again), else its neutral pose. 'frame_word' the dispatch table's entry,
   then the frame word the animation's advance leaves (the original's D1). 'loader_facing' the facing set_animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'push_scratch' the push helpers' scratch
   word, the sound request's third on the way (the original's D3). 'overlap_flag' the overlap flag the computer's
   neutral takes on (the original's D4). 'anim_record' the animation record the animation's advance leaves (the
   original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on
   the way (the original's A4). */
void boxer::cpu_normal_animate(neutral_handler neutral, cpu_attack again, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		neutral(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t frame_start = (uint8_t)p_player->anim_frame;
	cycles((frame_start == 0u) ? 22 : 20);
	if (frame_start == 0u)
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
	uint32_t checked = 0;
	cycles(20);
	player_methods(p_player).cpu_stand_checks(checked, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_player->substate = NORMAL_START;
		cycles(26);
		again((uint16_t)checked, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(12);
	cpu_neutral_pose_dispatch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* A computer's standing normal's recovery (the original's two copies): animates until the animation
   holds, then its standing neutral. 'frame_word' the dispatch table's entry, then the frame word the animation's
   advance leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's
   pan on the way (the original's D2). 'anim_record' the animation record the animation's advance leaves (the
   original's A0). */
void boxer::cpu_stand_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t anim_frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)anim_frame_high >= 0 ? 22 : 20);
	if ((int8_t)anim_frame_high >= 0)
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

/* The computer's throw (steps 5 and 6): its start, then the mashing, by the state variant through the
   table 0x0B1EBA. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'push_scratch' the push helpers' scratch word, the sound request's third on the way (the
   original's D3). 'overlap_flag' the overlap flag the computer's neutral takes on (the original's D4). 'anim_record'
   the animation record the animation's advance leaves (the original's A0). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, boxer_cpu_throw_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case THROW_START:
		anim_loader = boxer(p_player).cpu_throw_start(frame_word);
		return;
	case THROW_MASH:
		cpu_throw_mash(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's throw: the opponent's mashing (0x23) and its own (0x12, damage class 8), and 0xD2
   frames of it, which the computer counts in the word of dash_straight_strength and special_id. 'class_word' low
   word: the damage class (the original's D1). 'player_address'
   this player's address, as the mash timer leaves it (the original's A4). */
uint32_t boxer::cpu_throw_start(uint32_t &class_word)
{
	player->state_variant += 2u;
	cycles(42);
	mash_arm_opponent(0x23u);
	uint32_t damage_class = 8u;
	uint32_t player_address = 0;
	cycles(34);
	player_address = mash_timer(0x12u, damage_class);
	my.dash_straight_strength = 0u;
	my.special_id = 0xD2u;
	cycles(44);
	set_low_word(class_word, damage_class);
	return player_address;
}

/* The computer's throw's mashing (throw_mash's, with its own timer and neutral): at its time's end or the
   opponent's escape, the opponent's reaction and its standing neutral; otherwise its mashing hastens the
   animation and at each frame's start a hit lands, which when it does not knock out ends the throw too. 'frame_word'
   the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'third' the sound request's third longword, as it leaves it (the original's D3). 'hit_push' the hit's push toward
   the facing, then what the neutral leaves (the original's D4). 'anim_record' the animation record the animation's
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_throw_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_push, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;

	const auto neutral = [&] {
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		p_player = player;
		cpu_neutral_stand(frame_word, loader_facing, third, hit_push, anim_record, anim_loader, p_player);
	};
	const auto release = [&] {
		set_low_byte(frame_word, player->facing);
		player->facing_latch = player->facing;
		cycles(50);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		player->facing_latch = player->facing;
		cycles(30);
		neutral();
	};

	const uint16_t timer = (((uint32_t)player->boxer.dash_straight_strength << 8u) | player->boxer.special_id);
	const uint32_t timer_left = timer - 1u;
	player->boxer.dash_straight_strength = (uint8_t)(timer_left >> 8u);
	player->boxer.special_id = (uint8_t)timer_left;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		release();
		return;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, third, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		release();
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, third, anim_record, anim_loader, zero);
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
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	set_low_word(loader_facing, 0xAu);
	third = (uint32_t)player->action_anim_sel >> 1;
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
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, hit_push, anim_record, third, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		frame_word = 0x15F0089u;
		cycles(22);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		p_player = player;
		return;
	}
	player->facing_latch = player->facing;
	cycles(30);
	neutral();
}

/* The computer's kick button's standing punch: its start, then its animation, by the substate through the
   table 0x0B1F5E. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way)
   (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way
   (the original's D2). 'sound_third' the sound request's third longword (the original's D3). 'hit_offset_x' the hit
   effect's x offset handed to the hit helpers (the original's D4). 'anim_record' the animation record the animation
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		boxer(p_player).cpu_kick_start(substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		cpu_kick_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts it: its step and sound by its strength (the table 0x0B1F82), its animation (group 0x42) and its
   first frame. A4 what the animation's start leaves there. 'index_word' the word whose high byte the strength index
   keeps (the original's D0). 'frame_word' the dispatch table's entry, then the frame word the animation's advance
   leaves (the original's D1). 'sound_third' the sound request's third longword, as it leaves it (the original's D3).
   'anim_record' the animation record the animation's advance leaves (the original's A0). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_kick_start(uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, boxer_cpu_kick_start_table[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_zero_sound_0(kept_pointer, player, frame_word, loader_facing, sound_third);
		break;
	case STRENGTH_MEDIUM:
		cpu_kick_by_reach(3u, 0x1Fu, 1u, 1u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	case STRENGTH_HEAVY:
		cpu_kick_by_reach(4u, 0x29u, 2u, 2u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	default:
		invalid_jump(boxer_cpu_kick_start_table_ADDRESS + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x42u);
	uint32_t new_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* The computer's kick button's standing medium and heavy punches: the far step, or within reach the near
   one, and the sound. 'kept_pointer' the value the sound request keeps (the original's A4).
   'sound_id' the sound request's id word, as the sound request leaves it (the original's D1). 'sound_pan' the sound
   request's pan, as the sound request leaves it (the original's D2). 'third' the sound request's third longword, as
   it leaves it (the original's D3). */
void boxer::cpu_kick_by_reach(uint8_t far_step, uint16_t reach, uint8_t near_step, uint8_t sound_variant, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* Its animation by its step (the table 0x0B1FDC): step 0 its animation, steps 1 to 4 their recovery. 'frame_word'
   the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::cpu_kick_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, boxer_cpu_kick_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
		cpu_normal_animate(cpu_neutral_stand, cpu_kick, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2:
	case 4:
	case 6:
	case 8:
		cpu_stand_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_kick_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching attack: its start, then its animation, by the substate through the table
   0x0B2032. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'sound_third' the sound request's third longword (the original's D3). 'hit_offset_x' the hit
   effect's x offset handed to the hit helpers (the original's D4). 'anim_record' the animation record the animation
   advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		boxer(p_player).cpu_crouch_start(substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		cpu_crouch_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts it: its step and sound, both the strength's (the table 0x0B2060), its animation (group 0x44, in
   action phase ATTACK_PUNCH 0x46) and its first frame. A4 what the animation's start leaves there. 'index_word' the
   word whose high byte the strength index keeps (the original's D0). 'frame_word' the dispatch table's entry, then
   the frame word the animation's advance leaves (the original's D1). 'sound_third' the sound request's third
   longword, as it leaves it (the original's D3). 'anim_record' the animation record the animation's advance leaves
   (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value
   on the way (the original's A4). */
void boxer::cpu_crouch_start(uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, boxer_cpu_crouch_start_table[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		action_step_zero_sound_0(kept_pointer, player, frame_word, loader_facing, sound_third);
		break;
	case STRENGTH_MEDIUM:
		cpu_step_and_sound(1u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	case STRENGTH_HEAVY:
		cpu_step_and_sound(2u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	default:
		invalid_jump(boxer_cpu_crouch_start_table_ADDRESS + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x44u);
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase != ATTACK_PUNCH) ? 42 : 40);
	if (action_phase == ATTACK_PUNCH)
	{
		set_low_word(frame_word, 0x46u);
		cycles(8);
	}
	uint32_t new_loader = 0;
	bool negative = false;
	cycles(18);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* The step and the sound of the same number (action_step_zero_sound_0's code for steps 1 and 2; the
   original has these twice for each). 'kept_pointer' the value the sound request keeps (the original's A4) (the
   original's A4). 'sound_id' the sound request's id word, as the sound request leaves it (the original's D1).
   'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third' the sound
   request's third longword, as it leaves it (the original's D3). */
void boxer::cpu_step_and_sound(uint8_t step, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = step;
	cycles(34);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* Its animation by its step (the table 0x0B209E): step 0 its animation, steps 1 to 3 their recovery. 'frame_word'
   the dispatch table's entry, then the frame word the animation's advance leaves (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'anim_record' the animation record the animation's advance leaves (the original's A0). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_crouch_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, boxer_cpu_crouch_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
		cpu_normal_animate(cpu_neutral_crouch, cpu_crouch, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2:
	case 4:
	case 6:
		cpu_crouch_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_crouch_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching attack's recovery (a copy of the dictator's): animates until
   the animation ends, then the crouching neutral (with D2 and A4 cleared). 'frame_word' the dispatch table's entry,
   then the frame word the animation's advance leaves (the original's D1). 'loader_facing' the facing set_animation's
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_record' the animation record the
   animation's advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void boxer::cpu_crouch_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame >= 0)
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

/* The computer's ground dashes: their start, the dash, the slide past their distance and the brake, by the
   substate through the table 0x0B21B2. 'frame_word' the dispatch table's entry, then the frame word the animation's
   advance leaves (the original's D1). 'sound_third' the sound request's third longword, as it leaves it (the
   original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4). */
void boxer::cpu_dash_ground(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_dash_ground_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DASH_START:
		boxer(p_player).cpu_dash_ground_start(frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case DASH_RUN:
		boxer(p_player).cpu_dash_ground_run(frame_word, anim_record, anim_loader);
		return;
	case GROUND_SLIDE:
		boxer(p_player).cpu_dash_ground_slide(frame_word, anim_record, anim_loader);
		return;
	case GROUND_BRAKE:
		brake(boxer_cpu_neutral_pick, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_dash_ground_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's ground dash: its meter (5, in action phase CPU_DASH_GROUND_UPPER 6), its speed
   by its strength (action_anim_sel) toward the facing, its range and distance (which the computer keeps in
   the words of dash_upper_motion_window and press_timer, and of dash_upper_strength_limit and pending),
   where it starts (cpu_anchor_x), its animation (group 0x58, the Upper's 0x5A) and its sounds. 'sound_id' the dash's
   sound id, as the sound request leaves it (the original's D1). 'third' the sound request's third longword, as it
   leaves it (the original's D3). */
void boxer::cpu_dash_ground_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint16_t meter = 5u;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase & 4u) == 0u ? 46 : 44);
	if ((action_phase & 4u) != 0u)
	{
		meter = 6u;
		cycles(4);
	}
	cycles(18);
	super_meter_add((uint8_t)meter);
	const uint32_t strength = player->action_anim_sel;
	player->vel_x = boxer_cpu_dash_ground_start_data[strength / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 56 : 54);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	my.dash_upper_motion_step = CHARGE_START;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	const uint32_t range = boxer_cpu_phase_a_start_dash_upper_motion_window[strength / 2u];
	my.dash_upper_motion_window = (uint8_t)(range >> 8u);
	my.dash_upper_press_timer = (uint8_t)range;
	const uint32_t distance = boxer_cpu_phase_a_start_dash_upper_strength_limit[strength / 2u];
	my.dash_upper_strength_limit = (uint8_t)(distance >> 8u);
	my.dash_upper_strength_pending = (uint8_t)distance;
	my.cpu_anchor_x = player->pos_x;
	uint32_t anim_index = strength >> 1;
	uint32_t anim_group = 0x58u;
	const uint8_t action_phase_now = player->action_phase;
	cycles((action_phase_now & 4u) == 0u ? 170 : 168);
	if ((action_phase_now & 4u) != 0u)
	{
		anim_group = 0x5Au;
		cycles(8);
	}
	bool negative = false;
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	uint32_t ignored = 0;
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

/* The computer's ground dash (dash_ground_run's, with its own checks and charges). 'reached' 1 when the dash went
   far enough, else 0, then the frame word the advance leaves (the original's D1). 'anim_loader' the animation loader
   entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_dash_ground_run(uint32_t &reached, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;

	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead == cornered) ? 38 : 36);
	if (wall_ahead == cornered)
	{
		cpu_dash_ground_brake_start(reached, anim_record);
		return;
	}
	cycles(18);
	reached = cpu_dash_ground_far_check(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cpu_dash_ground_brake_start(reached, anim_record);
		return;
	}
	cycles(18);
	reached = cpu_dash_ground_distance_check(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		const uint8_t frame_start = (uint8_t)player->anim_frame;
		cycles((frame_start != 0u) ? 22 : 20);
		if (frame_start == 0u)
		{
			cycles(18);
			anim::advance(player, reached, anim_record);
		}
	}
	else
	{
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(50);
		anim::advance(player, reached, anim_record);
		cycles(10);
	}
	cycles(20);
	spawn_trail(anim_record, anim_loader);
	cycles(10);
	apply_friction(player);
}

/* Past its distance (dash_ground_slide's, with its own checks and charges). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_dash_ground_slide(uint32_t &reached, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;

	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead == cornered) ? 38 : 36);
	if (wall_ahead != cornered)
	{
		cycles(18);
		reached = cpu_dash_ground_far_check(zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(20);
			spawn_trail(anim_record, anim_loader);
			cycles(10);
			apply_friction(player);
			return;
		}
	}
	cpu_dash_ground_brake_start(reached, anim_record);
}

/* Brakes (substate GROUND_BRAKE): the slowing by its strength (the table 0x0B22D0) against the facing,
   friction and the animation. 'frame_word' the frame word the animation's advance leaves, in its low word (the
   original's D1). */
void boxer::cpu_dash_ground_brake_start(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t frame_slot = frame_word;

	player->substate = GROUND_BRAKE;
	player->anim_frames_left = 1u;
	player->accel_x = boxer_cpu_slide_start_accel_x[(int16_t)(int8_t)player->action_anim_sel / 2];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 92 : 90);
	if (facing == FACING_LEFT)
	{
		player->accel_x = 0u - player->accel_x;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	set_low_word(frame_word, frame_slot);
}

/* D1 1 (the zero flag clear) when the player is its range (the word of dash_upper_motion_window and
   press_timer) from where it started (cpu_anchor_x), or within 0x58 of the opponent. 'reached' 1 when the dash went
   far enough, else 0 (the original's D1). */
uint32_t boxer::cpu_dash_ground_far_check(bool &p_zero)
{
	uint16_t gone = (uint16_t)(player->pos_x - my.cpu_anchor_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t range = (((uint32_t)my.dash_upper_motion_window << 8u) | my.dash_upper_press_timer);
	cycles((range <= gone) ? 22 : 20);
	bool far = range <= gone;
	if (!far)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap <= 0x58u) ? 26 : 24);
		far = x_gap <= 0x58u;
	}
	const uint32_t reached = far ? 1u : 0u;
	cycles(20);
	p_zero = !far;
	return reached;
}

/* D1 1 (the zero flag clear) when the player is its distance (the word of dash_upper_strength_limit and
   pending) from where it started (cpu_anchor_x). 'reached' 1 when the dash went far enough, else 0 (the original's
   D1). */
uint32_t boxer::cpu_dash_ground_distance_check(bool &p_zero)
{
	uint16_t gone = (uint16_t)(player->pos_x - my.cpu_anchor_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t distance = (((uint32_t)my.dash_upper_strength_limit << 8u) | my.dash_upper_strength_pending);
	cycles((distance <= gone) ? 22 : 20);
	const bool far = distance <= gone;
	const uint32_t reached = far ? 1u : 0u;
	cycles(20);
	p_zero = !far;
	return reached;
}

/* The computer's Crazy Buffalo: its start, the super's freeze, the rushes, their slowing, the last hit's
   wait and the recovery, by the substate through the table 0x0B2350. 'frame_word' the dispatch table's entry, then
   the frame word the animation's advance leaves (the original's D1). 'hit_offset_x' the hit effect's x offset handed
   to the hit helpers (the original's D4). */
void boxer::cpu_crazy_buffalo(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_crazy_buffalo_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case BUFFALO_START:
		boxer(p_player).cpu_crazy_buffalo_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_FREEZE:
		boxer(p_player).cpu_crazy_buffalo_freeze(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_RUSH:
		boxer(p_player).cpu_crazy_buffalo_rush(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case BUFFALO_SLOW:
		boxer(p_player).cpu_crazy_buffalo_slow(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case BUFFALO_LAST_HIT:
	{
		boxer self(p_player);
		self.buffalo_last_hit(self.my.cpu_roll_timer, self.my.cpu_roll_flag, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	case BUFFALO_RECOVER:
		buffalo_recover(boxer_cpu_neutral_pick, frame_word, loader_facing, third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_crazy_buffalo_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's Crazy Buffalo: stopped, the super's freeze (6 frames, the opponent's 8, the
   action locked), its pattern of rushes (cpu_roll_pattern: the move's variant and operand), its effect and
   its animation (group 0x56, 0xA). 'anim_group' the super effect's scratch, then the animation group (the original's
   D1). */
void boxer::cpu_crazy_buffalo_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	my.dash_ground_upper_strength_pending = player->cpu_move_variant;
	set_low_byte(my.cpu_roll_pattern, player->cpu_move_operand4);
	player->action_lock = 1u;
	cycles(188);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = 0xAu;
	set_low_word(anim_group, 0x56u);
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* After the freeze: unlocked, with sprite trails, the first rush. 'sound_id' the rush's sound id word, as the sound
   request leaves it (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound
   request's pan on the way (the original's D2). 'third' the sound request's third longword, as it leaves it (the
   original's D3). 'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::cpu_crazy_buffalo_freeze(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t hold_gate = player->hold_gate;
	cycles((hold_gate != 0u) ? 22 : 20);
	if (hold_gate != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->action_lock = 0u;
	player->sprite_trails = 1u;
	my.cpu_roll_segment = 0u;
	my.dash_upper_motion_step = CHARGE_START;
	cycles(90);
	cpu_roll_segment_set(sound_id, loader_facing, third, anim_record, anim_loader);
}

/* A rush: once the round is won or against the wall ahead, the last hit; past its range (dash_ground_range)
   or near the opponent (0x30), it slows (substate BUFFALO_SLOW, by dash_ground_start_x); leaving its
   trail. 'frame_word' the frame word the animation's advance leaves, in its low word (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::cpu_crazy_buffalo_rush(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto last_hit = [&] {
		my.cpu_roll_segment = 8u;
		cycles(26);
		cpu_crazy_buffalo_last_hit_start(frame_word, loader_facing, anim_record, anim_loader);
	};

	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 24);
	if (winner != 0u)
	{
		last_hit();
		return;
	}
	cycles(18);
	apply_friction(player);
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead != cornered) ? 38 : 36);
	if (wall_ahead == cornered)
	{
		last_hit();
		return;
	}
	uint16_t gone = (uint16_t)(player->pos_x - my.cpu_start_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t range = my.dash_ground_range;
	cycles((range <= gone) ? 22 : 20);
	bool slow = true;
	if (range > gone)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= 0x30u) ? 26 : 24);
		slow = x_gap < 0x30u;
	}
	if (slow)
	{
		player->substate = BUFFALO_SLOW;
		player->accel_x = my.dash_ground_start_x;
		cycles(36);
	}
	cycles(20);
	spawn_trail(anim_record, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A rush's slowing: once the round is won, the last hit; stopped, the next rush, or after the fourth or
   against the wall ahead the last hit; leaving its trail. 'frame_word' the frame word the animation's advance leaves
   in its low word, or the next rush's sound id (the original's D1). 'loader_facing' the facing set_animation's loader
   leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third longword, as it leaves
   it (the original's D3). 'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::cpu_crazy_buffalo_slow(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto last_hit = [&] {
		my.cpu_roll_segment = 8u;
		cycles(26);
		cpu_crazy_buffalo_last_hit_start(frame_word, loader_facing, anim_record, anim_loader);
	};

	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 20);
	if (winner != 0u)
	{
		last_hit();
		return;
	}
	cycles(18);
	apply_friction(player);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 22 : 20);
	const int16_t vel_x = (int16_t)player->vel_x;
	cycles((vel_x >= 0) ? 22 : 20);
	const bool moving = (facing != FACING_LEFT) ? vel_x >= 0 : vel_x < 0;
	if (facing == FACING_LEFT && moving)
		cycles(10);
	if (moving)
	{
		cycles(10);
		cycles(20);
		spawn_trail(anim_record, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	const uint8_t wall_ahead = (uint8_t)(player->facing + 1u);
	const uint8_t cornered = player->cornered_flag;
	cycles((wall_ahead != cornered) ? 38 : 40);
	if (wall_ahead == cornered)
	{
		last_hit();
		return;
	}
	my.cpu_roll_segment += 2u;
	const uint8_t segment = my.cpu_roll_segment;
	cycles((segment == 8u) ? 42 : 44);
	if (segment == 8u)
	{
		cpu_crazy_buffalo_last_hit_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cpu_roll_segment_set(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The next rush: its strength the pattern's nibble for the segment (cpu_roll_pattern shifted right by
   12 - 2 * segment), its animation (group 0x56), speed, slowing and range by them (0x0B24CC) toward the
   facing, where it starts and its sound. 'sound_id' the rush's sound id word, as the sound request leaves it (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3). 'rush_table' the
   rushes' speed table's address (the original's A0). */
void boxer::cpu_roll_segment_set(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &rush_table, uint32_t &anim_loader)
{
	const uint8_t segment_x2 = (uint8_t)(my.cpu_roll_segment * 2u);
	const bool extend = segment_x2 > 0xCu;
	const uint8_t shift = (uint8_t)(0xCu - segment_x2);
	const uint16_t pattern = my.cpu_roll_pattern;
	cycles((shift & 0x3Fu) << 1);
	my.cpu_roll_index = m68k_shift(M68K_LSR, pattern, shift & 0x3Fu, extend, 16) & 0xFu;
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = (uint8_t)(my.cpu_roll_segment + my.cpu_roll_index);
	uint32_t rush_offset = anim_index;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(128);
	set_animation(player, anim_index, anim_group, rush_offset, ignored, anim_loader, negative);
	set_low_word(rush_offset, rush_offset << 3);
	rush_table = boxer_cpu_roll_segment_set_data_ADDRESS;
	player->vel_x = TABLE16(boxer_cpu_roll_segment_set_data, (uint32_t)(int16_t)rush_offset);
	my.dash_ground_start_x = TABLE16(boxer_cpu_roll_segment_set_dash_ground_start_x, (uint32_t)(int16_t)rush_offset);
	my.dash_ground_range = TABLE16(boxer_cpu_roll_segment_set_dash_ground_range, (uint32_t)(int16_t)rush_offset);
	player->accel_x = 0;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 124 : 122);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		my.dash_ground_start_x = 0u - my.dash_ground_start_x;
		cycles(32);
	}
	player->substate = BUFFALO_RUSH;
	my.cpu_start_x = player->pos_x;
	const uint8_t side = player->facing ^ 1u;
	sound_id = 0x160008Au;
	set_low_word(third, 0x80u);
	cycles(86);
	loader_facing = rush_offset;
	sound_req_side(side, player, sound_id, loader_facing, third, anim_loader);
}

/* The last hit's wait: the segment's animation (group 0x56), stopped, its range and slowing cleared, 14
   frames of freeze each, one frame's pause (cpu_roll_timer). 'group_word' the animation group, left in its low word
   (the original's D1). 'loader_facing' the segment's animation index, then the facing set_animation's loader leaves
   (the original's D2). */
void boxer::cpu_crazy_buffalo_last_hit_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t anim_group = 0x56u;
	uint32_t anim_index = my.cpu_roll_segment;
	loader_facing = anim_index;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	player->vel_x = 0;
	my.dash_ground_range = 0u;
	my.dash_ground_start_x = 0u;
	player->hitfreeze_self = 0xEu;
	player->hitfreeze_target = 0xEu;
	player->substate = BUFFALO_LAST_HIT;
	my.dash_upper_motion_step = CHARGE_START;
	my.cpu_roll_timer = 1u;
	cycles(144);
	set_low_word(group_word, anim_group);
}

/* The computer's Turn Punch: its start, the wind-up's wait and the swing, by the substate through the
   table 0x0B25F4. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). */
void boxer::cpu_turn_punch(uint16_t move, uint32_t &frame_word, uint32_t &push_amount, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_turn_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TURN_START:
		boxer(p_player).cpu_turn_punch_start(frame_word, push_amount, third, anim_record, anim_loader);
		return;
	case TURN_WAIT:
		boxer(p_player).cpu_turn_punch_wait(frame_word, push_amount, third, anim_record, anim_loader);
		return;
	case TURN_SWING:
		cpu_turn_punch_swing(frame_word, push_amount, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_turn_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's Turn Punch (turn_punch_start's, by the move's variant): a random wait,
   its meter by its strength, its animation (group 0x4C) and its voice. 'sound_id' the voice's sound id, as the sound
   request leaves it (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound
   request's pan on the way (the original's D2). 'anim_record' the animation record the animation's advance leaves
   (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value
   on the way (the original's A4). */
void boxer::cpu_turn_punch_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.dash_upper_motion_step = CHARGE_START;
	cycles(50);
	uint32_t ignored = 0;
	bool zero = false;
	const uint32_t random = rng(ignored, zero);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((boxer_cpu_punch_sub_windows[random & 0x1Fu] & 0xFFu) << 8u);
	const uint16_t strength = player->cpu_move_variant & 7u;
	const uint8_t meter = boxer_cpu_turn_punch_start_data[strength];
	cycles(86);
	super_meter_add(meter);
	uint32_t anim_index = strength;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(18);
	anim::advance(player, ignored, anim_record);
	sound_id = 0x1FC00BEu;
	const uint8_t variant = player->cpu_move_variant;
	cycles((variant == 7u) ? 38 : 36);
	if (variant == 7u)
	{
		cycles(10);
		sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
		return;
	}
	sound_id = 0x1F301E9u;
	uint32_t voice = player->cpu_move_variant;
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

/* The wind-up (turn_punch_wait's, by the move's variant and without noting the facing). 'sound_pan' the sound
   request's pan, as the sound request leaves it (the original's D2). 'third' the sound request's third longword, as
   it leaves it (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void boxer::cpu_turn_punch_wait(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start != 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	cycles((wait == 0u) ? 22 : 20);
	if (wait != 0u)
	{
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((uint8_t)(wait - 1u) << 8u);
		cycles(32);
		return;
	}
	player->substate += 2u;
	const uint16_t strength_x4 = (uint16_t)((player->cpu_move_variant & 7u) << 2);
	player->vel_x = boxer_cpu_punch_sub_2_data[strength_x4 / 2u];
	player->accel_x = boxer_cpu_punch_animate_accel_x[strength_x4 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 112 : 110);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	my.dash_upper_motion_step = CHARGE_START;
	player->vel_y = 0;
	player->accel_y = 0;
	cycles(74);
	sound_req_variant(2u, player, frame_slot, sound_pan, third, anim_loader);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The swing: at the animation's end its standing neutral; until then friction and its trail. 'frame_slot' the frame
   word the animation's advance leaves (the original's D1). 'anim_record' the animation record the animation's
   advance leaves (the original's A0). */
void boxer::cpu_turn_punch_swing(uint32_t &frame_slot, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint16_t anim_frame = player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_slot, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, player);
	}
	else
	{
		cycles(18);
		apply_friction(player);
		cycles(20);
		boxer(player).spawn_trail(anim_record, anim_loader);
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
	}
	p_player = player;
}

/* The computer's dashes: their start, the dash and the brake, by the substate through the table
   0x0B271A. 'frame_word' the dispatch table's entry, then the frame word the animation's advance leaves (the
   original's D1). */
void boxer::cpu_dash(uint16_t move, uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_dash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case DASH_START:
		boxer(p_player).cpu_dash_start(frame_word, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case DASH_RUN:
		boxer(p_player).cpu_dash_run(frame_word, anim_record, anim_loader);
		return;
	case DASH_BRAKE:
		cpu_dash_brake(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_dash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's dash: its meter (6 in action phase CPU_DASH_STRAIGHT, else 5), its speed by its
   strength (action_anim_sel) toward the facing, its range (which the computer keeps in the word of
   dash_straight_motion_step and charge_timer), where it starts (cpu_anchor_x), its animation (group 0x4E,
   in CPU_DASH_UPPER 0x50) and its sounds. 'sound_id' the dash's sound id, as the sound request leaves it (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). 'third' the sound request's third longword, as it leaves it (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_dash_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint16_t meter = 6u;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase == CPU_DASH_STRAIGHT) ? 46 : 44);
	if (action_phase != CPU_DASH_STRAIGHT)
	{
		meter = 5u;
		cycles(4);
	}
	cycles(18);
	super_meter_add((uint8_t)meter);
	my.dash_upper_motion_step = CHARGE_START;
	const uint32_t strength = player->action_anim_sel;
	player->vel_x = boxer_cpu_dash_start_data[strength / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 72 : 70);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	const uint32_t range = boxer_cpu_kick_start_dash_straight_motion_step[strength / 2u];
	my.dash_straight_motion_step = (uint8_t)(range >> 8u);
	my.dash_straight_charge_timer = (uint8_t)range;
	my.cpu_anchor_x = player->pos_x;
	uint32_t anim_index = strength >> 1;
	uint32_t anim_group = 0x50u;
	const uint8_t action_phase_now = player->action_phase;
	cycles((action_phase_now == CPU_DASH_UPPER) ? 132 : 130);
	if (action_phase_now != CPU_DASH_UPPER)
	{
		anim_group = 0x4Eu;
		cycles(8);
	}
	bool negative = false;
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	uint32_t ignored = 0;
	cycles(26);
	sound_req_variant(2u, player, ignored, loader_facing, third, anim_loader);
	sound_id = 0x160008Au;
	set_low_word(third, 0x80u);
	cycles(38);
	sound_req_by_facing(player, sound_id, loader_facing, third, anim_loader);
	cycles(10);
	apply_friction(player);
}

/* The computer's dash: until a wall, its range or the opponent's reach (0x50) leaves its trail; then
   brakes (substate DASH_BRAKE) by its strength against the facing. 'frame_word' the frame word the animation's
   advance leaves, in its low word (the original's D1). 'anim_loader' the animation loader entry set_animation
   leaves, the sound request's kept value on the way (the original's A4). */
void boxer::cpu_dash_run(uint32_t &frame_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto brake_start = [&] {
		player->substate += 2u;
		my.dash_upper_motion_step = CHARGE_START;
		player->accel_x = boxer_cpu_kick_slide_accel_x[(int16_t)(int8_t)player->action_anim_sel / 2];
		const uint8_t facing = player->facing;
		cycles((facing != FACING_LEFT) ? 92 : 90);
		if (facing == FACING_LEFT)
		{
			player->accel_x = 0u - player->accel_x;
			cycles(16);
		}
		cycles(20);
		spawn_trail(anim_record, anim_loader);
		cycles(18);
		apply_friction(player);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	};

	const uint8_t cornered = player->cornered_flag;
	cycles((cornered != 0u) ? 22 : 20);
	if (cornered != 0u)
	{
		brake_start();
		return;
	}
	uint16_t gone = (uint16_t)(player->pos_x - my.cpu_anchor_x);
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 46 : 44);
	if (facing == FACING_LEFT)
	{
		gone = (uint16_t)(0u - gone);
		cycles(4);
	}
	const uint16_t range = (((uint32_t)my.dash_straight_motion_step << 8u) | my.dash_straight_charge_timer);
	cycles((range <= gone) ? 22 : 20);
	if (range <= gone)
	{
		brake_start();
		return;
	}
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap <= 0x50u) ? 26 : 24);
	if (x_gap > 0x50u)
	{
		cycles(20);
		spawn_trail(anim_record, anim_loader);
		cycles(10);
		apply_friction(player);
		return;
	}
	brake_start();
}

/* The computer's dash's brake: slows by friction with its trail while still moving forward, then
   animates to the animation's end and its standing neutral. 'frame_slot' the frame word the animation's advance
   leaves (the original's D1). 'anim_record' the animation record the animation's advance leaves (the original's A0). */
void boxer::cpu_dash_brake(uint32_t &frame_slot, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const auto slow = [&] {
		cycles(20);
		boxer(player).spawn_trail(anim_record, anim_loader);
		cycles(18);
		apply_friction(player);
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		p_player = player;
	};

	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 22 : 20);
	if (facing == FACING_LEFT)
	{
		const uint16_t vel_x = player->vel_x;
		cycles((int16_t)vel_x >= 0 ? 22 : 20);
		if ((int16_t)vel_x < 0)
		{
			slow();
			return;
		}
	}
	else
	{
		const uint16_t vel_x = player->vel_x;
		cycles((int16_t)vel_x < 0 ? 22 : 20);
		if ((int16_t)vel_x >= 0)
		{
			cycles(10);
			slow();
			return;
		}
	}
	const uint16_t anim_frame = player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		p_player = player;
		cpu_neutral_stand(frame_slot, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_player = player;
}

/* The computer's Buffalo Headbutt: its start, takeoff, rise, fall to the landing and the landing's end,
   by the substate through the table 0x0B2856. 'frame_word' the dispatch table's entry, then the frame word the
   animation's advance leaves (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the
   sound request's pan on the way (the original's D2). 'third' the sound request's third longword, as it leaves it
   (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value
   on the way (the original's A4). */
void boxer::cpu_buffalo_headbutt(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, boxer_cpu_buffalo_headbutt_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HEADBUTT_START:
		anim_loader = boxer(p_player).cpu_headbutt_start(frame_word, loader_facing, anim_record);
		return;
	case HEADBUTT_TAKEOFF:
		boxer(p_player).cpu_headbutt_takeoff(frame_word, anim_record);
		return;
	case HEADBUTT_RISE:
		boxer(p_player).headbutt_rise(0x48, frame_word, anim_record);
		return;
	case HEADBUTT_FALL:
		boxer(p_player).cpu_headbutt_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HEADBUTT_LAND:
		cpu_headbutt_land(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(boxer_cpu_buffalo_headbutt_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's Buffalo Headbutt: its meter (5), its speeds and accelerations by its strength
   (action_anim_sel) toward the facing, and its animation (group 0x54). 'group_word' the animation group, left in its
   low word (the original's D1). */
uint32_t boxer::cpu_headbutt_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = boxer_cpu_headbutt_start_data[strength_x4 / 2u];
	player->vel_y = boxer_cpu_phase_8_start_vel_y[strength_x4 / 2u];
	player->accel_x = boxer_cpu_phase_8_start_accel_x[strength_x4 / 2u];
	player->accel_y = boxer_cpu_phase_8_start_accel_y[strength_x4 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 132 : 130);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x54u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The takeoff: animates, and once the animation's frame word is not zero goes up (in the air). 'frame_word' the
   frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void boxer::cpu_headbutt_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame == 0u) ? 22 : 20);
	if (anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(16);
}

/* The fall: animates at frame starts, with friction, until it lands; then on the ground, the landing's
   sound and the animation's next frame. 'frame_slot' the frame word the animation's advance leaves, the ground gap
   on the way (the original's D1). */
void boxer::cpu_headbutt_fall(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start != 0u) ? 22 : 24);
	if (frame_start == 0u)
	{
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	bool above_ground = false;
	{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_slot, above_ground); }
	cycles(above_ground ? 10 : 12);
	if (above_ground)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	cycles(34);
	sound_req_pair(player, frame_slot, sound_pan, third, kept_pointer);
	player->air_state = 0u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_slot, anim_record);
}

/* The landing's end (player_neutral_anim_step's code, the original's copy, with the computer's neutral):
   animates to the animation's end, then the neutral. 'frame_slot' the frame word the animation's advance leaves (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the
   original's D2). */
void boxer::cpu_headbutt_land(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame < 0 ? 22 : 24);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		boxer_cpu_neutral_pick(frame_slot, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The win pose's start (boxer_win_pose's entry 0): the pose by a random bit of a mask
   (pose 1 for a clear bit; the mask 0x1110, at the match's win 0xEEEF, in the linked game's forced pose
   0), its animation (group 0x52) and its first frame. 'pose_mask' the random routine's scratch, then the win pose's
   mask, then the animation group (the original's D1). 'chosen_bit' the random bit of the mask, left in its low word
   (the original's D2). 'anim_record' the animation record the animation's advance leaves (the original's A0). */
uint32_t boxer::win_pose_start(uint32_t &pose_mask, uint32_t &chosen_bit, uint32_t &anim_record)
{
	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	win_pose_begun = 1u;
	cycles(66);
	bool zero = false;
	const uint32_t random = rng(pose_mask, zero);
	uint32_t bit = random & 0xFu;
	uint32_t win_pose = 0u;
	set_low_word(pose_mask, 0x1110u);
	const uint8_t rounds_won = player->rounds_won;
	cycles((rounds_won != 2u) ? 50 : 48);
	if (rounds_won == 2u)
	{
		set_low_word(pose_mask, 0xEEEFu);
		cycles(8);
	}
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced != 0u)
		{
			set_low_word(pose_mask, 0u);
			cycles(8);
		}
	}
	const uint32_t mask = shl32(1u, (int)(bit));
	cycles((pose_mask & mask) != 0u ? 16 : 14);
	if ((pose_mask & mask) == 0u)
	{
		win_pose = 1u;
		cycles(4);
	}
	my.win_pose = win_pose;
	uint32_t anim_group = 0x52u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(34);
	set_animation(player, win_pose, anim_group, bit, anim_record, anim_loader, negative);
	cycles(10);
	anim::advance(player, anim_group, anim_record);
	pose_mask = anim_group;
	set_low_word(chosen_bit, bit);
	return anim_loader;
}

/* The win pose (boxer_win_pose's entry 2), by the pose through the table 0x0B29BE: pose
   0 with its objects, pose 1 animating. 'frame_word' the frame word the animation's advance leaves, in its low word
   (the original's D1). 'effect_object' the effect object the spawn leaves (the original's A4). */
void boxer::win_pose_animate(uint16_t state_variant, uint32_t &frame_word, uint32_t &count, uint32_t &anim_record, uint32_t &effect_object)
{
	const uint16_t pose_x2 = (uint16_t)((uint16_t)((state_variant & ~0xFFu) | my.win_pose) * 2u);
	uint32_t frame_slot = winlose_character_pose_j_state_variant_2_table[pose_x2 / 2u];
	cycles(44);
	switch (pose_x2)
	{
	case WIN_POSE_EFFECTS:
		win_pose_objects(pose_x2, frame_slot, count, anim_record, effect_object);
		break;
	case WIN_POSE_PLAIN:
		{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, frame_slot, anim_record); }
		break;
	default:
		invalid_jump(winlose_character_pose_j_state_variant_2_table_ADDRESS + (int16_t)frame_slot);
	}
	set_low_word(frame_word, frame_slot);
}

/* Pose 0, by its step (final_pose_step) through the table 0x0B29CE: its objects once, then animating. 'frame_word'
   the frame word the animation's advance leaves, in its low word (the original's D1). 'effect_object' the effect
   object the spawn leaves (the original's A4). */
void boxer::win_pose_objects(uint16_t pose_x2, uint32_t &frame_word, uint32_t &count, uint32_t &anim_record, uint32_t &effect_object)
{
	const uint16_t step = (uint16_t)((pose_x2 & ~0xFFu) | my.final_pose_step);
	uint32_t frame_slot = winlose_character_pose_j_state_variant_2_c7_0_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FINAL_POSE_SPAWN:
		win_pose_spawn_effects(frame_slot, anim_record, count, effect_object);
		break;
	case FINAL_POSE_ANIMATE:
		{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, frame_slot, anim_record); }
		break;
	default:
		invalid_jump(winlose_character_pose_j_state_variant_2_c7_0_table_ADDRESS + (int16_t)frame_slot);
	}
	set_low_word(frame_word, frame_slot);
}

/* Pose 0's effects: once the animation frame's low byte is not zero, steps on and places two player effects
   (type 0x3A, variants 1 and 0, while objects are free) at the player, owned by it; animates either way. p_count
   the count left. 'frame_word' the frame word the animation's advance leaves, in its low word (the original's D1).
   'anim_record' obj8_alloc's free pointer, then the animation record the animation's advance leaves (the original's
   A0). */
void boxer::win_pose_spawn_effects(uint32_t &frame_word, uint32_t &anim_record, uint32_t &p_count, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t frame_start = (uint8_t)player->anim_frame;
	cycles((frame_start == 0u) ? 22 : 20);
	if (frame_start == 0u)
	{
		anim::advance_keep_frame_word(player, frame_word, anim_record);
		p_object = object;
		return;
	}
	my.final_pose_step += 2u;
	p_count = 1u;
	cycles(20);
	uint16_t left = 0;
	do
	{
		bool none_free = false;

		cycles(18);
		obj8_alloc(anim_record, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		object->active = 1u;
		object->obj_type = OBJ_PLAYER_EFFECT_3A;
		object->variant = p_count;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->owner = address_of(player);
		left = p_count - 1u;
		p_count = left;
		cycles((left != 0xFFFFu) ? 106 : 110);
	} while (left != 0xFFFFu);
	anim::advance_keep_frame_word(player, frame_word, anim_record);
	p_object = object;
}
