/**
 *    Name:        characters/chun.cpp
 *    Description: Chun-Li's own code: her attack checks, her special moves' commands, strengths and commits
 *                 (Spinning Bird Kick, Hyakuretsukyaku, Kikoken, Up Kicks and the Senretsukyaku), her normals
 *                 and throws, her special moves' states, her win pose, and the computer's play of them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (char_dispatch_i row 5, 0x086F68; the tables' name for it is super_stubs): on an
   attack button's edge, clears the light normal's flag, counts the attack, sets action mode ACTION_STAND and
   picks the standing normal by the action phase (the shared chun_stand_punch_pick/_b). p_zero set
   where there was no edge. 'picked_strength' the attack edge's strength, then the normal's jump-table offset (the
   original's D1). 'sound_pan' the sound pan, kept across the voice request (the original's D2). 'third' the sound
   request's third value, kept across it (the original's D3). 'kept_pointer' the pointer kept across the voice
   request (the original's A4). */
void chun::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	attacks_started++;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, chun_input_edge_i_table[action_phase / 2u]);
	cycles(108);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		chun_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		chun_stand_kick_pick(player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(chun_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_CROUCH and
   picks the crouching punch or kick by the action phase. p_zero set where there was no edge.
   'picked_strength' the attack edge's strength, then the normal's jump-table offset (the original's D1). 'sound_pan'
   the sound pan, kept across the voice request (the original's D2). 'third' the sound request's third value, kept
   across it (the original's D3). 'kept_pointer' the pointer kept across the voice request (the original's A4). */
void chun::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input_facing = (uint8_t)player->curr_input_facing;
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, chun_input_edge_j_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch(picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		crouch_kick(curr_input_facing, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(chun_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The K bank's attack start: on an attack button's edge, sets action mode ACTION_JUMP, picks the jumping punch
   or kick by the action phase and counts the attack; an air throw or the head stomp (the plain jump attack
   flag, my.plain_jump_attack) puts the player in PLAYER_NORMAL_ATTACK, with p_negative
   set. p_zero set where there was no edge. 'picked_strength' the attack edge's strength, then the jump attack's
   animation group (the original's D1). 'third' the sound request's third value, kept across it (the original's
   D3). 'throw_reach' the throw attempt's reach word (the original's D4). 'anim_loader' the animation loader the
   jump attack leaves (the original's A4). */
void chun::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, chun_input_edge_k_table[action_phase / 2u]);
	cycles(80);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(chun_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	const uint8_t plain_jump_attack = my.plain_jump_attack;
	cycles((plain_jump_attack != 0u) ? 38 : 36);
	if (plain_jump_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		cycles(36);
		p_negative = true;
		return;
	}
	cycles(28);
}

/* Steps each special move's command by the input (char_dispatch_h_reaction row 5, 0x086F8C): clears the
   reversal latch, then the Up Kicks', the Senretsukyaku's, the Spinning Bird Kick's and the Kikoken's
   commands, and the Hyakuretsukyaku's button counting by its step. 'motion_word' the motion word the commands leave,
   handed back (the original's D1). 'pressed_word' the last kick button counted pressed (the original's D2). */
void chun::motion_driver(uint32_t &motion_word, uint32_t &pressed_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = up_kicks_motion(motion_word);
	cycles(18);
	motion_word = senretsu_kyaku_motion(motion_word);
	cycles(18);
	motion_word = spinning_bird_kick_motion(motion_word);
	cycles(18);
	motion_word = kikoken_motion(motion_word);
	cycles(10);
	const uint8_t step = my.hyakuretsu_kyaku_motion_step;
	set_low_word(motion_word, chun_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case RAPID_MOTION_ARM:
		hyakuretsu_kyaku_arm();
		break;
	case RAPID_MOTION_COUNT:
		pressed_word = hyakuretsu_kyaku_count(motion_word);
		break;
	default:
		invalid_jump(chun_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Senretsukyaku's command bytes: its charge restarts at the window's end (0x0981E7's length). */
chun::charge_command chun::senretsu_kyaku_command(void)
{
	return { my.senretsu_kyaku_motion_step, my.senretsu_kyaku_motion_window, true, input_step_init_981e7_data };
}

/* The Up Kicks': the same, with 0x0981E6's length. */
chun::charge_command chun::up_kicks_command(void)
{
	return { my.up_kicks_motion_step, my.up_kicks_motion_window, true, input_step_init_981e6_data };
}

/* The Kikoken's: its window's end goes back to MOTION_START; 0x0981E5's charge length. */
chun::charge_command chun::kikoken_command(void)
{
	return { my.kikoken_motion_step, my.kikoken_motion_window, false, chun_motion_wait_data };
}

/* The Senretsukyaku's command (charge back, forward, back, forward and a kick, with the super ready) by
   its step (0x086FB8). 'motion_word' the motion word: the step's table offset or the buttons tested, handed back
   (the original's D1). */
uint32_t chun::senretsu_kyaku_motion(uint32_t motion_word)
{
	cycles(18);
	const bool super_ready = reaction_gate();
	cycles((!super_ready) ? 10 : 8);
	if (!super_ready)
	{
		cycles(16);
		return motion_word;
	}
	const charge_command command = senretsu_kyaku_command();
	const uint8_t step = my.senretsu_kyaku_motion_step;
	set_low_word(motion_word, chun_senretsu_kyaku_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0;
	switch (step)
	{
	case SENRETSU_MOTION_START:
		motion_restart(command);
		return motion_word;
	case SENRETSU_MOTION_CHARGE:
		motion_charge(command, player->curr_input_facing & BACK);
		return motion_word;
	case SENRETSU_MOTION_RELEASE:
		senretsu_kyaku_release();
		return motion_word;
	case SENRETSU_MOTION_FORWARD:
		senretsu_kyaku_direction(FORWARD);
		return motion_word;
	case SENRETSU_MOTION_BACK:
		senretsu_kyaku_direction(BACK);
		return motion_word;
	case SENRETSU_MOTION_FORWARD_KICK:
		return senretsu_kyaku_forward_kick(motion_word);
	case SENRETSU_MOTION_KICK:
		if (!motion_button(command, KICKS, motion_word, ignored))
			return motion_word;
		return senretsu_kyaku_strength_pick(motion_word);
	default:
		invalid_jump(chun_senretsu_kyaku_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_START of the commands that restart their charge (the Senretsukyaku's 0x086FC6, the Up Kicks'
   0x08712E, and their charges let go or windows run out): the charge's count from its length. */
void chun::motion_restart(const charge_command &command)
{
	command.step = MOTION_CHARGE;
	command.window = command.length;
	cycles(64);
}

/* The window run out (or the charge let go): the charge restarted, or back to MOTION_START. */
void chun::motion_window_out(const charge_command &command)
{
	if (command.restarts)
	{
		motion_restart(command);
		return;
	}
	command.step = MOTION_START;
	cycles(32);
}

/* MOTION_START of the Kikoken's command (0x087290): with the charge's direction held (held, nonzero) steps
   on and starts the charge's count. */
void chun::motion_wait(const charge_command &command, uint16_t held)
{
	cycles((held == 0u) ? 30 : 28);
	if (held != 0u)
	{
		command.step += 2u;
		command.window = command.length;
		cycles(48);
	}
	cycles(16);
}

/* MOTION_CHARGE (the Senretsukyaku's, the Up Kicks' and the Kikoken's copies): while the direction is held
   counts the charge down and steps on at its end; letting go is the window's end (motion_window_out). */
void chun::motion_charge(const charge_command &command, uint16_t held)
{
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		motion_window_out(command);
		return;
	}
	const uint8_t left = command.window;
	command.window = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		command.step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* MOTION_RELEASE (the Up Kicks' and the Kikoken's): once the direction is let go, steps on with a window
   from windows, by rng. */
void chun::motion_release(const charge_command &command, uint16_t held, const uint8_t *windows)
{
	cycles((held != 0u) ? 30 : 28);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	command.step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	command.window = windows[random & 0x1Fu];
	cycles(46);
}

/* MOTION_DIRECTION (the Up Kicks' and the Kikoken's): within the window, the command's last direction (forward
   alone for the Kikoken, forward_alone; up for the Up Kicks) steps on with a window of 0xC and looks for the
   buttons pressed or else released; true with them in p_pressed, the buttons' mask left in D1's low word.
   'mask_word' the buttons' mask, left in its low word (the original's D1). */
bool chun::motion_direction(const charge_command &command, bool forward_alone, uint16_t buttons, uint32_t &mask_word, uint32_t &p_pressed)
{
	const uint8_t left = command.window;
	command.window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		motion_window_out(command);
		return false;
	}
	bool reached = false;
	if (forward_alone)
	{
		reached = (player->curr_input_facing & 0xFu) == FORWARD;
		cycles((!reached) ? 38 : 36);
	}
	else
	{
		reached = (player->curr_input_facing & UP) != 0u;
		cycles((!reached) ? 30 : 28);
	}
	if (!reached)
	{
		cycles(16);
		return false;
	}
	command.step += 2u;
	command.window = 0xCu;
	set_low_word(mask_word, buttons);
	cycles(58);
	bool none = false;
	input_edge(buttons, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released(buttons, p_pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* MOTION_BUTTON (the Up Kicks', the Kikoken's and the Senretsukyaku's last step): within the window, the
   buttons pressed or else released; true with them in p_pressed, the buttons' mask in D1's low word. 'mask_word' the
   buttons' mask, left in its low word (the original's D1). */
bool chun::motion_button(const charge_command &command, uint16_t buttons, uint32_t &mask_word, uint32_t &p_pressed)
{
	const uint8_t left = command.window;
	command.window = left - 1u;
	cycles((left == 1u) ? 26 : 28);
	if (left == 1u)
	{
		motion_window_out(command);
		return false;
	}
	set_low_word(mask_word, buttons);
	cycles(26);
	bool none = false;
	input_edge(buttons, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, buttons);
		cycles(26);
		input_newly_released(buttons, p_pressed, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* The Senretsukyaku's next step with a window from chun_charge_windows, by rng. */
void chun::senretsu_kyaku_next_window(void)
{
	my.senretsu_kyaku_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.senretsu_kyaku_motion_window = chun_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* SENRETSU_MOTION_RELEASE (0x086FF0): once back is let go, steps on. */
void chun::senretsu_kyaku_release(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held != 0u) ? 30 : 28);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	senretsu_kyaku_next_window();
}

/* SENRETSU_MOTION_FORWARD and SENRETSU_MOTION_BACK (0x087002, 0x08701C): within the window (out of it, the
   charge restarts), the direction steps on. */
void chun::senretsu_kyaku_direction(uint16_t direction)
{
	const uint8_t left = my.senretsu_kyaku_motion_window;
	my.senretsu_kyaku_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		motion_restart(senretsu_kyaku_command());
		return;
	}
	const uint16_t held = player->curr_input_facing & direction;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		cycles(16);
		return;
	}
	senretsu_kyaku_next_window();
}

/* SENRETSU_MOTION_FORWARD_KICK (0x087036): within the window, forward sets a window of 0xE and looks for a kick
   pressed or else released, to the strength pick. The step stays where it is (nothing here moves it on to
   SENRETSU_MOTION_KICK: the original's). 'motion_word' the motion word: the buttons tested, handed back (the
   original's D1). */
uint32_t chun::senretsu_kyaku_forward_kick(uint32_t motion_word)
{
	const uint8_t left = my.senretsu_kyaku_motion_window;
	my.senretsu_kyaku_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		motion_restart(senretsu_kyaku_command());
		return motion_word;
	}
	const uint16_t forward = player->curr_input_facing & FORWARD;
	cycles((forward == 0u) ? 30 : 28);
	if (forward == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.senretsu_kyaku_motion_window = 0xEu;
	set_low_word(motion_word, KICKS);
	cycles(42);
	bool none = false;
	uint32_t ignored = 0;
	input_edge(KICKS, ignored, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released(KICKS, ignored, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return senretsu_kyaku_strength_pick(motion_word);
}

/* The Senretsukyaku's command made, with two frames or more of the window left: names the reversal (unless
   latched) and starts the move at once if the button is let go (action_hold), or else latches the reversal
   while its flag is up. 'motion_word' the motion word, then the hold check's, then the commit's scratch word,
   handed back (the original's D1). */
uint32_t chun::senretsu_kyaku_strength_pick(uint32_t motion_word)
{
	const uint8_t left = my.senretsu_kyaku_motion_window;
	cycles((left < 2u) ? 30 : 28);
	if (left < 2u)
	{
		cycles(16);
		return motion_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SENRETSU_KYAKU;
		cycles(16);
	}
	cycles(18);
	bool released = false;
	motion_word = action_hold(player, released);
	cycles(released ? 10 : 12);
	if (released)
	{
		my.special_id = SENRETSU_KYAKU;
		cycles(26);
		uint32_t ignored = 0;
		senretsu_kyaku_commit(motion_word, ignored);
		return motion_word;
	}
	reversal_latch();
	return motion_word;
}

/* Unless the reversal is latched already, latches it while its flag is up (the strength picks' tails). */
void chun::reversal_latch(void)
{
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
}

/* Starts the Senretsukyaku: the special-move state at its start, the hit and command cleared, the attack
   flag, the attack counted and the difficulty event. Hands back -1, the reversal's result (the original's D0).
   'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the difficulty update's
   scratch address (the original's A0). */
uint32_t chun::senretsu_kyaku_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.senretsu_kyaku_motion_step = SENRETSU_MOTION_START;
	player->attack_flag = 1u;
	my.special_id = SENRETSU_KYAKU;
	attacks_started++;
	cycles(146);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	return 0xFFFFFFFFu;
}

/* The Up Kicks' command (charge down, then up and a kick) by its step (0x087124). 'motion_word' the motion word:
   the step's table offset or the buttons tested, handed back (the original's D1). */
uint32_t chun::up_kicks_motion(uint32_t motion_word)
{
	const charge_command command = up_kicks_command();
	const uint8_t step = my.up_kicks_motion_step;
	set_low_word(motion_word, chun_up_kicks_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_restart(command);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(command, player->curr_input_facing & DOWN);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(command, player->curr_input_facing & DOWN, chun_move_ba_windows);
		return motion_word;
	case MOTION_DIRECTION:
		if (!motion_direction(command, false, KICKS, motion_word, pressed))
			return motion_word;
		return up_kicks_strength_pick((uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(command, KICKS, motion_word, pressed))
			return motion_word;
		return up_kicks_strength_pick((uint16_t)pressed);
	default:
		invalid_jump(chun_up_kicks_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Up Kicks' command made: the strength by the kick (light, medium, else heavy: 0, 2, 4), if the window
   left is long enough for it (chun_up_kicks_strength_pick_data); names the reversal (unless latched) and
   starts the move at once if the button is let go (action_hold_plain), or else latches the reversal while
   its flag is up. Its D1 handed back: the strength, then action_hold_plain's. */
uint32_t chun::up_kicks_strength_pick(uint16_t pressed)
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
	my.up_kicks_strength_pending = strength;
	const uint8_t needed = (uint8_t)chun_up_kicks_strength_pick_data[strength / 2u];
	const uint8_t left = my.up_kicks_motion_window;
	cycles((left < needed) ? 48 : 46);
	if (left < needed)
	{
		cycles(16);
		return strength;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = UP_KICKS;
		player->reversal_strength = my.up_kicks_strength_pending;
		cycles(36);
	}
	cycles(18);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 12);
	if (released)
	{
		my.special_id = UP_KICKS;
		my.up_kicks_strength = my.up_kicks_strength_pending;
		cycles(46);
		up_kicks_commit();
		return strength;
	}
	reversal_latch();
	return strength;
}

/* Starts the Up Kicks: the special-move state at its start, the hit and command cleared, 8 into the super
   meter, the attack flag and the attack counted. Hands back -1, the reversal's result (the original's D0). */
uint32_t chun::up_kicks_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.hit_landed = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.up_kicks_motion_step = MOTION_START;
	const uint8_t meter_amount = 8u;
	cycles(102);
	super_meter_add(meter_amount);
	player->attack_flag = 1u;
	attacks_started++;
	cycles(52);
	return 0xFFFFFFFFu;
}

/* The Kikoken's command (charge back, then forward and a punch) by its step (0x087280). 'motion_word' the motion
   word: the step's table offset or the buttons tested, handed back (the original's D1). */
uint32_t chun::kikoken_motion(uint32_t motion_word)
{
	const charge_command command = kikoken_command();
	const uint8_t step = my.kikoken_motion_step;
	set_low_word(motion_word, chun_kikoken_motion_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_wait(command, player->curr_input_facing & BACK);
		return motion_word;
	case MOTION_CHARGE:
		motion_charge(command, player->curr_input_facing & BACK);
		return motion_word;
	case MOTION_RELEASE:
		motion_release(command, player->curr_input_facing & BACK, chun_move_b0_windows);
		return motion_word;
	case MOTION_DIRECTION:
		if (!motion_direction(command, true, PUNCHES, motion_word, pressed))
			return motion_word;
		return kikoken_strength_pick((uint8_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(command, PUNCHES, motion_word, pressed))
			return motion_word;
		return kikoken_strength_pick((uint8_t)pressed);
	default:
		invalid_jump(chun_kikoken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Kikoken's command made: the strength by the punch (light, medium, else heavy: 0, 2, 4), if the window
   left is long enough for it (chun_kikoken_strength_pick_data) and no fireball of hers is out; names the
   reversal (unless latched) and starts the move at once if the button is let go, or else latches the
   reversal while its flag is up. Its D1 handed back: the strength, then the commit's. */
uint32_t chun::kikoken_strength_pick(uint8_t pressed)
{
	uint32_t strength = STRENGTH_LIGHT;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = STRENGTH_MEDIUM;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = STRENGTH_HEAVY;
			cycles(8);
		}
	}
	const uint8_t needed = (uint8_t)chun_kikoken_strength_pick_data[strength / 2u];
	const uint8_t left = my.kikoken_motion_window;
	cycles((left < needed) ? 36 : 38);
	if (left < needed)
	{
		cycles(16);
		return strength;
	}
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		cycles(16);
		return strength;
	}
	my.kikoken_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = KIKOKEN;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = KIKOKEN;
		my.kikoken_strength = my.kikoken_strength_pending;
		cycles(46);
		uint32_t ignored = 0;
		kikoken_commit(strength, ignored);
		return strength;
	}
	reversal_latch();
	return strength;
}

/* Starts the Kikoken: the special-move state at its start, the command cleared, the attack flag and the
   attack counted, 5 into the super meter and the difficulty event. Hands back the difficulty event's word with
   its low byte 1, the reversal's result (the original's D0). 'scratch' the difficulty update's scratch word (the original's D1). 'strength_table' the
   difficulty update's scratch address (the original's A0). */
uint32_t chun::kikoken_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.kikoken_motion_step = MOTION_START;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	uint32_t committed = 5u;
	cycles(118);
	super_meter_add((uint8_t)committed);
	cycles(18);
	difficulty_event(committed, scratch, strength_table);
	set_low_byte(committed, 1u);
	cycles(24);
	return committed;
}

/* The Spinning Bird Kick's command (charge back, then forward and a kick pressed again and again: the presses
   counted give the strength) by its step (0x0873F8). 'motion_word' the motion word: the step's table offset or
   the buttons tested, handed back (the original's D1). */
uint32_t chun::spinning_bird_kick_motion(uint32_t motion_word)
{
	const uint8_t step = my.spinning_bird_kick_motion_step;
	set_low_word(motion_word, chun_spinning_bird_kick_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case MOTION_START:
		bird_arm();
		return motion_word;
	case MOTION_CHARGE:
		bird_charge();
		return motion_word;
	case MOTION_RELEASE:
		bird_release();
		return motion_word;
	case MOTION_DIRECTION:
		return bird_direction(motion_word);
	case MOTION_BUTTON:
		return bird_button(motion_word);
	default:
		invalid_jump(chun_spinning_bird_kick_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* MOTION_START of the Spinning Bird Kick's command: steps on with the charge's count from 0x0981E4. */
void chun::bird_arm(void)
{
	my.spinning_bird_kick_motion_step += 2u;
	my.spinning_bird_kick_charge_timer = charge_select_data;
	cycles(64);
}

/* MOTION_CHARGE: while back is held counts the charge down and steps on at its end; letting go restarts the
   count. */
void chun::bird_charge(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held == 0u) ? 30 : 28);
	if (held == 0u)
	{
		my.spinning_bird_kick_charge_timer = charge_select_data;
		cycles(48);
		return;
	}
	const uint8_t left = my.spinning_bird_kick_charge_timer;
	my.spinning_bird_kick_charge_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.spinning_bird_kick_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* MOTION_RELEASE (a copy of blanka_rolling_attack_motion_window_seed, the same C at its own addresses):
   once back is let go, steps on with a window by rng. */
void chun::bird_release(void)
{
	const uint16_t held = player->curr_input_facing & BACK;
	cycles((held != 0u) ? 30 : 28);
	if (held == 0u)
	{
		my.spinning_bird_kick_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.spinning_bird_kick_motion_window = chun_spinning_bird_kick_motion_window_seed_random_data[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* MOTION_DIRECTION: within the window (out of it, back to MOTION_START), forward alone steps on, starts the
   presses' window (8 frames: spinning_bird_kick_press_timer, cpu_range's low byte) and count (6:
   spinning_bird_kick_strength_limit, cpu_spin_speed's low byte), and looks for a kick pressed or else
   released, to the strength pick. 'motion_word' the motion word: the kick buttons tested, handed back (the
   original's D1). */
uint32_t chun::bird_direction(uint32_t motion_word)
{
	const uint8_t left = my.spinning_bird_kick_motion_window;
	my.spinning_bird_kick_motion_window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		my.spinning_bird_kick_motion_step = MOTION_START;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	const uint16_t direction = player->curr_input_facing & 0xFu;
	cycles((direction != FORWARD) ? 38 : 36);
	if (direction != FORWARD)
	{
		cycles(16);
		return motion_word;
	}
	my.spinning_bird_kick_motion_step += 2u;
	set_low_byte(my.cpu_range, 0x8u);
	set_low_byte(my.cpu_spin_speed, 0x6u);
	set_low_word(motion_word, KICKS);
	cycles(74);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(KICKS, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released(KICKS, pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return motion_word;
		}
	}
	return spinning_bird_kick_strength_pick((uint16_t)pressed);
}

/* MOTION_BUTTON: a kick pressed or else released goes to the strength pick; with none the presses' window
   counts down. 'motion_word' the motion word: the kick buttons tested, handed back (the original's D1). */
uint32_t chun::bird_button(uint32_t motion_word)
{
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool none = false;
	uint32_t pressed = 0;
	input_edge(KICKS, pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released(KICKS, pressed, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			bird_press_window_step();
			return motion_word;
		}
	}
	return spinning_bird_kick_strength_pick((uint16_t)pressed);
}

/* A kick of the Spinning Bird Kick's command: the strength by the kick (light, medium, else heavy: 0, 1, 2);
   once the presses' count (spinning_bird_kick_strength_limit) is down to 2, 4 or 6 for it, the move: in
   the air (above 0x58) at once if the button is let go (action_hold_mode0_human), on the ground naming the
   reversal (unless latched) and starting at once if the button is let go, or else latching the reversal
   while its flag is up. Otherwise the presses' window counts down. Its D1 handed back: the presses needed,
   then the hold's. */
uint32_t chun::spinning_bird_kick_strength_pick(uint16_t pressed)
{
	bool released = false;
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
	my.spinning_bird_kick_strength_pending = strength;
	uint32_t needed = (uint8_t)(strength * 2u + 2u);
	const uint8_t presses = (uint8_t)my.cpu_spin_speed;
	cycles((presses < needed) ? 42 : 40);
	if (presses < needed)
	{
		bird_press_window_step();
		return needed;
	}
	cycles((player->air_state != 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		const uint16_t pos_y = player->pos_y;
		cycles((pos_y < 0x58u) ? 26 : 24);
		if (pos_y >= 0x58u)
		{
			cycles(18);
			needed = action_hold_mode0_human(released);
			cycles((!released) ? 10 : 8);
			if (released)
			{
				my.spinning_bird_kick_in_air = 1u;
				my.special_id = SPINNING_BIRD_KICK;
				my.spinning_bird_kick_strength = my.spinning_bird_kick_strength_pending;
				cycles(62);
				spinning_bird_kick_commit();
				return needed;
			}
		}
		cycles(16);
		return needed;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SPINNING_BIRD_KICK;
		player->reversal_strength = my.spinning_bird_kick_strength_pending;
		cycles(36);
	}
	cycles(18);
	needed = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		spinning_bird_kick_ground_commit();
		return needed;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	bird_press_window_step();
	return needed;
}

/* Counts the presses' window down (cpu_range's low byte, spinning_bird_kick_press_timer); at each end the
   presses' count (cpu_spin_speed's low byte) drops by two and the window starts again at 2, and at its last
   the command goes back to MOTION_START. */
void chun::bird_press_window_step(void)
{
	const uint8_t window = (uint8_t)my.cpu_range;
	set_low_byte(my.cpu_range, window - 1u);
	cycles((window != 1u) ? 26 : 24);
	if (window != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t count = (uint8_t)my.cpu_spin_speed;
	set_low_byte(my.cpu_spin_speed, count - 2u);
	cycles((count == 2u) ? 26 : 24);
	if (count == 2u)
	{
		my.spinning_bird_kick_motion_step = MOTION_START;
		cycles(32);
		return;
	}
	set_low_byte(my.cpu_range, 0x2u);
	cycles(16);
	cycles(16);
}

/* The Spinning Bird Kick from the ground: the in-air flag cleared, then the commit. */
void chun::spinning_bird_kick_ground_commit(void)
{
	my.spinning_bird_kick_in_air = 0u;
	cycles(16);
	spinning_bird_kick_commit();
}

/* Starts the Spinning Bird Kick: the special-move state at its start, the strength from the pending one, the
   command cleared, the attack flag, 8 into the super meter. */
void chun::spinning_bird_kick_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_bird_kick_strength = my.spinning_bird_kick_strength_pending;
	player->substate = 0u;
	player->state_variant = 0u;
	my.spinning_bird_kick_motion_step = MOTION_START;
	my.special_id = SPINNING_BIRD_KICK;
	player->attack_flag = 1u;
	cycles(138);
	super_meter_add(8u);
	cycles(20);
}

/* The reversal's commit (char_dispatch_e_reversal_entry row 5, 0x087564): with the reversal flag up and its
   button let go (action_hold for the Senretsukyaku, action_hold_plain for the others), starts the named
   special with the latched strength. p_zero set when it does not. Hands back the commit's result, or 0 when none
   (the original's D0). 'scratch' the hold test's result, then the difficulty update's scratch (the original's
   D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
uint32_t chun::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	bool released = false;
	cycles((player->reversal_id != SENRETSU_KYAKU) ? 26 : 24);
	if (player->reversal_id == SENRETSU_KYAKU)
	{
		cycles(18);
		scratch = action_hold(player, released);
		cycles((!released) ? 10 : 8);
		if (!released)
		{
			cycles(20);
			p_zero = true;
			return 0u;
		}
		cycles(10);
		const uint32_t committed = senretsu_kyaku_commit(scratch, strength_table);
		p_zero = false;
		return committed;
	}
	cycles(18);
	scratch = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t strength = player->reversal_strength;
	const uint8_t special = player->reversal_id;
	my.special_id = special;
	cycles((special != SPINNING_BIRD_KICK) ? 42 : 40);
	if (special == SPINNING_BIRD_KICK)
	{
		my.spinning_bird_kick_in_air = 0u;
		my.spinning_bird_kick_strength_pending = strength;
		cycles(46);
		spinning_bird_kick_ground_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special == UP_KICKS) ? 26 : 28);
	if (special == UP_KICKS)
	{
		my.up_kicks_strength = strength;
		cycles(12);
		const uint32_t committed = up_kicks_commit();
		p_zero = false;
		return committed;
	}
	cycles((special == KIKOKEN) ? 26 : 28);
	if (special == KIKOKEN)
	{
		my.kikoken_strength = strength;
		cycles(12);
		const uint32_t committed = kikoken_commit(scratch, strength_table);
		p_zero = false;
		return committed;
	}
	cycles(18);
	hyakuretsu_kyaku_commit(strength);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* RAPID_MOTION_ARM of the Hyakuretsukyaku's button counting: steps on and opens the three kicks' windows.
   It clears the light kick's count three times and leaves the medium and heavy kicks' (the original's). */
void chun::hyakuretsu_kyaku_arm(void)
{
	my.hyakuretsu_kyaku_motion_step += 2u;
	my.hyakuretsu_kyaku_lk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	my.hyakuretsu_kyaku_mk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	my.hyakuretsu_kyaku_hk_armed = 1u;
	my.hyakuretsu_kyaku_lk_presses = 0u;
	cycles(128);
}

/* RAPID_MOTION_COUNT: counts each kick's presses within its window (the light kick's at +0x99, 15 frames;
   the medium's at +0x9B, 12; the heavy's at +0x9D, 9); a kick pressed now with five presses counted (the
   lightest such) is the move's strength (0, 1, 2): names the reversal (unless latched) and starts the move
   at once if the button is let go (action_hold_plain, handed a D1 of 0), or else latches the reversal while
   its flag is up. 'work' the press window length, the new buttons, then the hold result (the original's D1).
   'pressed_word' the last kick button counted pressed (the original's D2). */
uint32_t chun::hyakuretsu_kyaku_count(uint32_t &work)
{
	uint32_t pressed_word = 0;

	my.hyakuretsu_kyaku_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(work, 0xFu);
	cycles(82);
	button_count(LIGHT_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x99u);
	set_low_byte(work, 0xCu);
	cycles(42);
	button_count(MEDIUM_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x9Bu);
	set_low_byte(work, 9u);
	cycles(42);
	pressed_word = button_count(HEAVY_KICK, (uint8_t)work, pressed_word, address_of(player) + 0x9Du);
	set_low_word(work, my.hyakuretsu_kyaku_new_buttons);
	my.unread_a6 = 0u;
	uint8_t strength = 0u;
	for (;;)
	{
		const uint16_t button = (uint16_t)(LIGHT_KICK << strength);
		const bool pressed = (work & button) != 0u;
		if (strength == 0u)
			cycles((!pressed) ? 52 : 50);
		else
			cycles((!pressed) ? 24 : 22);
		if (pressed)
		{
			const uint8_t presses = (strength == 0u) ? my.hyakuretsu_kyaku_lk_presses
				: (strength == 1u) ? my.hyakuretsu_kyaku_mk_presses : my.hyakuretsu_kyaku_hk_presses;
			cycles((presses >= 5u) ? 26 : 24);
			if (presses >= 5u)
				break;
		}
		if (strength == 2u)
		{
			cycles(20);
			return pressed_word;
		}
		strength++;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = HYAKURETSU_KYAKU;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	const uint32_t hold = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
		hyakuretsu_kyaku_commit(strength);
	else
		reversal_latch();
	work = hold;
	return pressed_word;
}

/* Starts the Hyakuretsukyaku of the strength given: the special-move state at its start, the attack flag, 4
   into the super meter. */
void chun::hyakuretsu_kyaku_commit(uint8_t strength)
{
	my.hyakuretsu_kyaku_strength = strength;
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	my.special_id = HYAKURETSU_KYAKU;
	cycles(114);
	super_meter_add(4u);
	cycles(20);
}

/* One kick's count (window at counter, count at counter + 1): pressed now (in the new buttons), counts it and
   opens the window again (length); else the window counts down, the count cleared and the window opened
   again at its end. Hands back D2: the new buttons masked by the button. 'pressed_word' the new buttons word, left
   with the button's pressed bit (the original's D2). */
uint32_t chun::button_count(uint16_t button, uint8_t length, uint32_t pressed_word, uint32_t counter)
{
	set_low_word(pressed_word, my.hyakuretsu_kyaku_new_buttons);
	const uint16_t pressed = pressed_word & button;
	set_low_word(pressed_word, pressed);
	cycles((pressed == 0u) ? 26 : 24);
	if (pressed != 0u)
	{
		mem_write8(counter + 1u, mem_read8(counter + 1u) + 1u);
		mem_write8(counter, length);
		cycles(44);
		return pressed_word;
	}
	const uint8_t left = mem_read8(counter);
	mem_write8(counter, left - 1u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		mem_write8(counter + 1u, 0u);
		mem_write8(counter, length);
		cycles(28);
	}
	cycles(16);
	return pressed_word;
}

/* The light standing punch (chun_stand_punch_pick's entry 0, 0x087712): the light normal's
   set-up (stand_light) with a near range of 0x15, the light flag and the light punch to chain with. 'sound_id' the
   sound word, kept across the voice request (the original's D1). 'sound_pan' the sound pan, kept across the voice
   request (the original's D2). 'third' the sound request's third value, kept across it (the original's D3).
   'kept_pointer' the pointer kept across the voice request (the original's A4). */
void chun::stand_light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	stand_light(0x15u, 1u, LIGHT_PUNCH, sound_id, sound_pan, third, kept_pointer);
}

/* The light standing kick (chun_stand_kick_pick's entry 0, 0x0877BC): near range 0x24, no light
   flag, the light kick. 'sound_id' the sound word, kept across the voice request (the original's D1). 'sound_pan'
   the sound pan, kept across the voice request (the original's D2). 'third' the sound request's third value, kept
   across it (the original's D3). 'kept_pointer' the pointer kept across the voice request (the original's A4). */
void chun::stand_light_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	stand_light(0x24u, 0u, LIGHT_KICK, sound_id, sound_pan, third, kept_pointer);
}

/* A light standing normal: the far step (1), or the near one (0) within near_range; the chain's fields
   (light flag, near range, near and far steps, the button), and sound variant 0. 'sound_id' the sound word, kept
   across the voice request (the original's D1). 'sound_pan' the sound pan, kept across the voice request (the
   original's D2). 'third' the sound request's third value, kept across it (the original's D3). 'kept_pointer' the
   pointer kept across the voice request (the original's A4). */
void chun::stand_light(uint8_t near_range, uint8_t light, uint16_t attack_button, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 1u;
	cycles((player->x_gap >= near_range) ? 42 : 40);
	if (player->x_gap < near_range)
	{
		player->action_step = 0u;
		cycles(16);
	}
	my.light_attack = light;
	my.near_range_high = 0u;
	my.near_range_low = near_range;
	my.near_action_step = 0u;
	my.far_action_step = 1u;
	my.attack_button = attack_button;
	const uint8_t sound_variant = 0u;
	cycles(94);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A crouching punch (chun_attack_check_j's entry 0, 0x087858): the step by the strength; the light one sets
   the chain's fields (near range 0x33, both steps 0, the light punch, or the light kick out of the punch
   phase), and its sound. 'sound_id' the sound word, kept across the voice request (the original's D1). 'sound_pan'
   the sound pan, kept across the voice request (the original's D2). 'third' the sound request's third value, kept
   across it (the original's D3). 'kept_pointer' the pointer kept across the voice request (the original's A4). */
void chun::crouch_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t action_step = player->action_anim_sel >> 1;
	player->action_step = (uint8_t)action_step;
	cycles((action_step != 0u) ? 42 : 40);
	if (action_step == 0u)
	{
		my.light_attack = 0u;
		my.near_range_high = 0u;
		my.near_range_low = 0x33u;
		my.near_action_step = 0u;
		my.far_action_step = 0u;
		my.attack_button = LIGHT_PUNCH;
		cycles((player->action_phase == ATTACK_PUNCH) ? 102 : 100);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button = LIGHT_KICK;
			cycles(16);
		}
	}
	cycles(10);
	sound_req_variant((uint8_t)action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A crouching kick (chun_attack_check_j's entry 2): the step by the strength, or with forward held the hop
   kick (HOP_KICK, the medium) or the flip kick (FLIP_KICK, the heavy); the light one sets the chain's fields
   as crouch_punch's, and its sound. 'sound_id' the sound word, kept across the voice request (the original's D1).
   'sound_pan' the sound pan, kept across the voice request (the original's D2). 'third' the sound request's third
   value, kept across it (the original's D3). 'kept_pointer' the pointer kept across the voice request (the
   original's A4). */
void chun::crouch_kick(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t action_step = player->action_anim_sel >> 1;
	player->action_step = (uint8_t)action_step;
	cycles((action_step != 0u) ? 42 : 40);
	if (action_step != 0u)
	{
		const uint16_t forward = curr_input_facing & FORWARD;
		cycles((forward == 0u) ? 18 : 16);
		if (forward != 0u)
		{
			player->action_step = HOP_KICK;
			cycles((player->action_anim_sel == MEDIUM) ? 42 : 40);
			if (player->action_anim_sel != MEDIUM)
			{
				player->action_step = FLIP_KICK;
				cycles(16);
			}
		}
	}
	else
	{
		my.light_attack = 0u;
		my.near_range_high = 0u;
		my.near_range_low = 0x33u;
		my.near_action_step = 0u;
		my.far_action_step = 0u;
		my.attack_button = LIGHT_PUNCH;
		cycles((player->action_phase == ATTACK_PUNCH) ? 102 : 100);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button = LIGHT_KICK;
			cycles(26);
		}
	}
	cycles(10);
	sound_req_variant((uint8_t)action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping punch (chun_attack_check_k's entry 0, 0x087920): the plain jump attack flag cleared, the step by
   the strength (chun_attack_check_k_punch's table, 0x087940: the light one by action_step_0_or_3, the medium
   and heavy ones an air throw when they can), then its animation (group 0x48). 'frame_word' the strength's
   jump-table offset, then the animation group handed back (the original's D1). 'third' the sound request's third
   value (the original's D3). 'throw_reach' the throw attempt's reach word (the original's D4). 'anim_loader' the
   animation loader the new animation leaves (the original's A4). */
void chun::jump_punch_pick(uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;
	const uint32_t kept_pointer = anim_loader;

	my.plain_jump_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	work = (work & ~0xFFFFu) | chun_jump_punch_pick_table[strength / 2u];
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		action_step_0_or_3(kept_pointer, player, work, loader_facing, third);
		break;
	case MEDIUM:
		jump_normal_or_throw(1u, curr_input, anim_record, kept_pointer, work, loader_facing, third, throw_reach);
		break;
	case HEAVY:
		jump_normal_or_throw(2u, curr_input, anim_record, kept_pointer, work, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(chun_jump_punch_pick_table_ADDRESS + (int16_t)work);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(work, 0x48u);
	uint32_t new_loader = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, work, loader_facing, anim_record, new_loader, negative);
	frame_word = work;
	anim_loader = new_loader;
}

/* The medium (strength 1) or heavy (2) jumping punch: away from the ground, with a direction held, an air
   throw when one takes (throw_attempt_air_ok): the plain jump attack flag and the throw's step (strength +
   5); otherwise the punch's step (strength, + 3 while moving across) and its sound. 'anim_record' the animation
   record handed to the throw attempt (the original's A0). 'frame_word' the frame word handed to the throw attempt
   and kept across the voice (the original's D1). 'loader_facing' the loader's facing word handed to the throw
   attempt (the original's D2). 'third' the sound request's third value (the original's D3). 'throw_reach' the throw
   attempt's reach word (the original's D4). */
void chun::jump_normal_or_throw(uint8_t strength, uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	cycles(18);
	const bool near_ground = player_ground_proximity_test_30(player);
	cycles(near_ground ? 10 : 8);
	if (!near_ground)
	{
		const uint16_t direction = curr_input & 7u;
		cycles((direction == 0u) ? 18 : 16);
		if (direction != 0u)
		{
			uint32_t throw_move = 1u;
			bool zero = false, negative = false;
			cycles(22);
			frame_word = throw_attempt_air_ok(throw_move, loader_facing, third, throw_reach, anim_record, kept_pointer, zero, negative);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				my.plain_jump_attack = 1u;
				player->action_step = (uint8_t)(strength + 5u);
				cycles(48);
				return;
			}
		}
	}
	player->action_step = strength;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = (uint8_t)(strength + 3u);
		cycles(16);
	}
	cycles(14);
	sound_req_variant(strength, player, frame_word, loader_facing, third, kept_pointer);
}

/* A jumping kick (chun_attack_check_k's entry 2): the plain jump attack flag cleared, the step by the
   strength (chun_attack_check_k_kick's table, 0x0879EE), then its animation (group 0x4A). 'frame_word' the
   strength's jump-table offset, then the animation group handed back (the original's D1). 'third' the sound
   request's third value (the original's D3). 'anim_loader' the animation loader the new animation leaves (the
   original's A4). */
void chun::jump_kick_pick(uint8_t curr_input, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;
	const uint32_t kept_pointer = anim_loader;

	my.plain_jump_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	work = (work & ~0xFFFFu) | chun_jump_kick_pick_table[strength / 2u];
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_light_kick(kept_pointer, work, loader_facing, third);
		break;
	case MEDIUM:
		jump_medium_kick(curr_input, kept_pointer, work, loader_facing, third);
		break;
	case HEAVY:
		jump_heavy_kick(kept_pointer, work, loader_facing, third);
		break;
	default:
		invalid_jump(chun_jump_kick_pick_table_ADDRESS + (int16_t)work);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(work, 0x4Au);
	cycles(30);
	frame_word = work;
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The light jumping kick: step 0, or 5 while moving across; sound variant 0. 'kept_pointer' the pointer kept across
   the voice request (the original's A4). 'sound_id' the sound word, kept across the voice request (the original's
   D1). 'loader_facing' the loader's facing word, kept across the voice request (the original's D2). 'third' the
   sound request's third value (the original's D3). */
void chun::jump_light_kick(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = 0u;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
}

/* The medium jumping kick: step 3, or 6 while moving across; with down alone held the head stomp (step 1,
   or 8 moving), with the plain jump attack flag and the hit cleared; sound variant 1. 'kept_pointer' the pointer
   kept across the voice request (the original's A4). 'sound_id' the sound word, kept across the voice request (the
   original's D1). 'loader_facing' the loader's facing word, kept across the voice request (the original's D2).
   'third' the sound request's third value (the original's D3). */
void chun::jump_medium_kick(uint16_t curr_input, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	const uint8_t sound_variant = 1u;
	const uint16_t direction = curr_input & 0xFu;

	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step = 6u;
		cycles((direction != DOWN) ? 42 : 40);
		if (direction != DOWN)
		{
			cycles(14);
			sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
			return;
		}
		player->action_step = 8u;
		my.plain_jump_attack = 1u;
		my.hit_landed = 0u;
		cycles(62);
		sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
		return;
	}
	player->action_step = 3u;
	cycles((direction != DOWN) ? 42 : 40);
	if (direction == DOWN)
	{
		player->action_step = 1u;
		my.plain_jump_attack = 1u;
		my.hit_landed = 0u;
		cycles(48);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
}

/* The heavy jumping kick: step 4, or 7 while moving across; sound variant 2. 'kept_pointer' the pointer kept across
   the voice request (the original's A4). 'sound_id' the sound word, kept across the voice request (the original's
   D1). 'loader_facing' the loader's facing word, kept across the voice request (the original's D2). 'third' the
   sound request's third value (the original's D3). */
void chun::jump_heavy_kick(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	const uint8_t sound_variant = 2u;

	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step = 7u;
		cycles(30);
		sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
		return;
	}
	player->action_step = 4u;
	cycles(30);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
}

/* During the hit freeze: counts it down, what is left kept in my.hit_landed until its last frame (the
   normals' and the computer's). */
void chun::hitfreeze_count(void)
{
	const uint8_t left = player->hitfreeze_counter;
	player->hitfreeze_counter = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		my.hit_landed = player->hitfreeze_counter;
		cycles(20);
	}
	cycles(16);
}

/* The normal-attack state (char_dispatch_c_action row 5, 0x087AA0): out of the hit freeze, the normal by
   the action mode (standing, crouching, jumping); in it, counts it down. 'char_x4' the character word whose high
   byte rides into the mode (the original's D0). 'frame_word' the mode's jump-table offset, then the frame word the
   normal leaves (the original's D1). */
void chun::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, chun_normal_state_table[(int16_t)mode / 2]);
		cycles(40);
		switch (mode)
		{
		case ACTION_STAND:
			normal_stand(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			normal_crouch(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		case ACTION_JUMP:
			normal_jump(mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		default:
			invalid_jump(chun_normal_state_table_ADDRESS + (int16_t)frame_word);
		}
	}
	chun(p_player).hitfreeze_count();
}

/* A standing normal by the action phase (0x087AD2). 'frame_word' the phase's jump-table offset, then the frame word
   the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed through (the original's D4). */
void chun::normal_stand(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_normal_stand_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (0x087AE4): the six normals, or the throws. 'frame_word' the step's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void chun::normal_stand_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, chun_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * THROW_MEDIUM:
	case 2 * THROW_HEAVY:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (0x087B00): its start, then its animation. 'frame_word' the substate's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed
   through (the original's D4). */
void chun::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = chun(p_player).normal_plain_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* NORMAL_START: steps the substate on and sets the animation of the action's mode and phase (group from
   0x087B24) at its step. 'group_word' the animation group, left in its low word (the original's D1). 'loader_facing'
   the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation loader's address,
   handed back (the original's A4). */
uint32_t chun::normal_plain_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	uint32_t anim_group = chun_action_anim_set_by_mode_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u];
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(96);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* NORMAL_ANIMATE: back to neutral at the animation's end; a light normal (light flag) on a frame that
   allows it chains into itself again with its button pressed anew: when the stand checks allow, the attack
   counted, the opponent's +0x4A cleared, the near or far step by the range, its sound and animation; when
   not (the punch buttons taken out of the input for the light kick), the player's neutral pose takes over
   (by the table neutral_handlers). Otherwise the animation advances. 'frame_word' the frame word the animation step
   leaves (the original's D1). 'throw_reach' the throw's reach word, handed to the neutral return (the original's
   D4). */
void chun::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles((player->chun.light_attack == 0u) ? 22 : 20);
	if (player->chun.light_attack == 0u)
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
	const uint16_t pressed = ~player->prev_input & player->curr_input & player->chun.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool can_stand = player_methods(player).player_stand_checks();
	cycles(can_stand ? 10 : 8);
	if (can_stand)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		player->action_step = player->chun.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = (((uint32_t)player->chun.near_range_high << 8u) | player->chun.near_range_low);
		cycles((near_range <= x_gap) ? 98 : 100);
		if (x_gap < near_range)
		{
			player->action_step = player->chun.near_action_step;
			cycles(20);
		}
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, frame_word, loader_facing, frames_left, anim_loader);
		cycles(10);
		const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
		set_low_word(frame_word, chun_action_anim_set_by_mode_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(68);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->chun.attack_button != LIGHT_KICK) ? 26 : 24);
	if (player->chun.attack_button == LIGHT_KICK)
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

/* The standing throws by their substate (0x087BB2). 'frame_word' the substate's jump-table offset, then the frame
   word the throw leaves (the original's D1). 'throw_reach' the throw's reach and damage word (the original's D4). */
void chun::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = chun(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		chun(p_player).throw_hit(frame_word, loader_facing, third, throw_reach, anim_loader);
		return;
	case THROW_WAIT:
		throw_wait(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case THROW_RECOVER:
		anim::advance_then_neutral_on_sign_b(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* THROW_START: steps on, faces the way the stick is held (right with bit 0 of the input) and starts the
   throw's animation (group 0x40). 'group_word' the animation group, left in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader' the animation
   loader's address, handed back (the original's A4). */
uint32_t chun::throw_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	player->facing = FACING_LEFT;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 1u) == 0u ? 64 : 62);
	if ((curr_input & 1u) != 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* THROW_HIT: advances the animation; on a marked frame its sound (0x6C, 0x142 for the second player), and
   at its sign the throw's hit (reaction 0xC, 0xD for the medium throw, 0xB for the heavy). 'frame_word' the frame
   word, then the sound word, then the facing latched for the hit (the original's D1). 'hit_class' the sound pan,
   then the hit reaction's minor class (the original's D2). 'anim_loader' the animation loader, handed to the sound
   and the hit (the original's A4). */
void chun::throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool negative = frame >> 7;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(16);
		return;
	}
	cycles((!negative) ? 10 : 8);
	if (!negative)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x142006Cu;
		cycles(38);
		sound_req_player_saved(player, frame_word, hit_class, third, anim_loader);
		return;
	}
	player->substate += 2u;
	const uint8_t hit_reaction_major = 0xCu;
	hit_class = 0xDu;
	cycles((player->action_step == THROW_MEDIUM) ? 50 : 48);
	if (player->action_step != THROW_MEDIUM)
	{
		hit_class = 0xBu;
		cycles(4);
	}
	set_low_byte(frame_word, player->facing);
	player->facing_latch = frame_word;
	cycles(34);
	hit_apply(hit_reaction_major, frame_word, hit_class, damage, ignored, anim_loader);
}

/* THROW_WAIT: advances the animation, back to neutral at its end; once the hit is applied steps on with five
   frames less of the animation's frame (one at least). 'frame_word' the frame word the animation step leaves (the
   original's D1). 'third' the third word handed to the neutral return (the original's D3). */
void chun::throw_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, third, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(18);
	opponent_hit_cornered(player, ignored, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		uint16_t frames_left = (uint16_t)(player->anim_frames_left - 5u);
		cycles((int16_t)frames_left >= 1 ? 50 : 48);
		if ((int16_t)frames_left < 1)
		{
			frames_left = 1u;
			cycles(4);
		}
		player->anim_frames_left = frames_left;
		cycles(12);
	}
	cycles(16);
}

/* A standing kick by its action step (0x087C64): the six normals. 'frame_word' the step's jump-table offset, then
   the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed through (the
   original's D4). */
void chun::normal_stand_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, chun_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		break;
	default:
		invalid_jump(chun_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The crouching hop kick (HOP_KICK) by its substate (0x087C7C). 'frame_word' the substate's jump-table offset, then
   the frame word the hop leaves (the original's D1). 'frames_left' the frames-left word handed to the landing (the
   original's D3). */
void chun::kick_hop(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_kick_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOP_START:
		stand_animation_46_set(p_player, frame_word, loader_facing, anim_loader);
		return;
	case HOP_TAKEOFF:
		frame_word = chun(p_player).kick_hop_takeoff(frame_word);
		return;
	case HOP_LAND:
		kick_hop_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_kick_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* HOP_TAKEOFF: advances the animation; at its marked frame steps on and hops (0x180 across toward, 0x780 up,
   gravity 0x68), in the air 0x10 higher. Hands back D1. 'frame_slot' the frame slot the animation step leaves (the
   original's D1). */
uint32_t chun::kick_hop_takeoff(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_slot, ignored);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return frame_slot;
	}
	player->substate += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x780;
	player->accel_x = 0;
	player->accel_y = 0x68;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	player->pos_y += 0x10u;
	cycles(36);
	cycles(16);
	return frame_slot;
}

/* HOP_LAND: friction; on the floor its sound pair, on the ground and back to neutral; in the air the
   animation advances. 'frame_word' the ground gap and frame word, kept across the landing sound (the original's D1).
   'loader_facing' the loader's facing word, handed to the sound and the neutral return (the original's D2).
   'frames_left' the frames-left word, handed to the sound and the neutral return (the original's D3). 'anim_loader'
   the animation loader, handed to the sound and the neutral return (the original's A4). */
void chun::kick_hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored_2);
		p_player = player;
		return;
	}
	cycles(18);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	player->air_state = 0u;
	cycles(26);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
}

/* The crouching flip kick (FLIP_KICK) by its substate (0x087CF4). 'frame_word' the substate's jump-table offset,
   then the frame word the flip leaves (the original's D1). 'frames_left' the frames-left word handed to the landing
   (the original's D3). */
void chun::flip_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_flip_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FLIP_START:
		anim_loader = chun(p_player).flip_kick_start(frame_word, loader_facing);
		return;
	case FLIP_LAND:
		flip_kick_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_flip_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* FLIP_START: steps on and leaps (0x180 across, the way she faces, 0x780 up, gravity 0x50), in the air 0x10
   higher, with the animation of group 0x46 at her step. 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader'
   the animation loader's address, handed back (the original's A4). */
uint32_t chun::flip_kick_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x780;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	player->pos_y += 0x10u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x46u;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(66);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* FLIP_LAND: as HOP_LAND, turned round on landing. 'frame_word' the ground gap and frame word, kept across the
   landing sound (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the neutral
   return (the original's D2). 'frames_left' the frames-left word, handed to the sound and the neutral return (the
   original's D3). 'anim_loader' the animation loader, handed to the sound and the neutral return (the original's
   A4). */
void chun::flip_kick_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t anim_record = 0;

	cycles(18);
	apply_friction(player);
	bool above = false;
	cycles(18);
	{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	player->air_state = 0u;
	player->facing ^= 1u;
	cycles(46);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* A crouching normal by the action phase (0x087D60). 'frame_word' the phase's jump-table offset, then the frame word
   the normal leaves (the original's D1). */
void chun::normal_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_normal_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch by its action step (0x087D72): the three normals. 'frame_word' the step's jump-table offset,
   then the frame word the normal leaves (the original's D1). 'throw_reach' the throw's reach word, passed through
   (the original's D4). */
void chun::normal_crouch_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, chun_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(chun_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A crouching kick by its action step (0x087D86): the three normals, the hop kick or the flip kick. 'frame_word' the
   step's jump-table offset, then the frame word the normal leaves (the original's D1). */
void chun::normal_crouch_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, chun_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * HOP_KICK:
		kick_hop(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * FLIP_KICK:
		flip_kick(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A jumping normal by the action phase (0x087D9C): the air throw, or the head stomp. 'frame_word' the phase's
   jump-table offset, then the frame word the attack leaves (the original's D1). */
void chun::normal_jump(uint16_t mode, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_normal_jump_table[(int16_t)phase / 2]);
	cycles(40);
	switch (phase)
	{
	case ATTACK_PUNCH:
		air_throw(phase, frame_word, sound_pan, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		head_stomp(frame_word, sound_pan, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_normal_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air throw by its substate (0x087DAC). 'frame_word' the substate's jump-table offset, then the frame word the
   throw leaves (the original's D1). */
void chun::air_throw(uint16_t phase, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = chun(p_player).air_throw_start(sound_pan, third, kept_pointer);
		return;
	case AIR_THROW_FALL:
		chun(p_player).air_throw_fall(frame_word, sound_pan, damage, kept_pointer);
		return;
	case AIR_THROW_SLAM:
		chun(p_player).air_throw_slam();
		return;
	case AIR_THROW_RECOVER:
	{
		uint32_t anim_record = 0, ignored = 0;
		anim::advance_or_neutral(frame_word, sound_pan, third, damage, kept_pointer, ignored, p_player);    /* (the original has its own copy) */
		return;
	}
	default:
		invalid_jump(chun_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* AIR_THROW_START: steps on, faces the way the stick is held (right with bit 0 of the input), 12 frames of
   hit freeze, and the throw's sound (0x6C, 0x142 for the second player). Hands back the throw voice's sound word
   (the original's D1). */
uint32_t chun::air_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->facing = FACING_RIGHT;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	cycles((curr_input & 1u) != 0u ? 64 : 62);
	if ((curr_input & 1u) == 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	player->hitfreeze_counter = 0xCu;
	uint32_t sound_id = 0x142006Cu;
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* AIR_THROW_FALL: friction; rising, or falling still above the floor, the animation advances until its sign,
   which lets the opponent go (PLAYER_JUMPING's fall, reaction 8, 0xC); on the floor, steps on with the
   slam's animation (group 0x48, 8) and the throw's hit (reaction 0xC, 0xE). 'frame_word' the ground gap and frame
   word, then the facing latched for the hit (the original's D1). 'loader_facing' the loader's facing word, its low
   word left with the hit class (the original's D2). 'anim_loader' the animation loader, handed to the animation and
   the hit (the original's A4). */
void chun::air_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t facing_latch = frame_word;
	uint32_t hit_class = loader_facing;
	uint32_t anim_record = 0;

	cycles(18);
	apply_friction(player);
	const bool rising = (int16_t)player->vel_y >= 0;
	cycles(rising ? 22 : 20);
	if (!rising)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, facing_latch, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate += 2u;
			uint32_t anim_index = 8u;
			set_low_word(facing_latch, 0x48u);
			bool negative = false;
			cycles(46);
			set_animation(player, anim_index, facing_latch, hit_class, anim_record, anim_loader, negative);
			set_low_byte(facing_latch, player->facing);
			set_low_byte(hit_class, 0xEu);
			player->facing_latch = facing_latch;
			cycles(46);
			hit_apply(0xCu, facing_latch, hit_class, damage, anim_record, anim_loader);
			frame_word = facing_latch;
			set_low_word(loader_facing, hit_class);
			return;
		}
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame < 0 ? 22 : 20);
	if ((int8_t)frame >= 0)
	{
		cycles(10);
		anim::advance(player, facing_latch, anim_record);
		frame_word = facing_latch;
		set_low_word(loader_facing, hit_class);
		return;
	}
	player->state = PLAYER_JUMPING;
	player->substate = 6u;
	player->state_variant = 0u;
	player->attack_flag = 0u;
	set_low_byte(facing_latch, player->facing);
	set_low_byte(hit_class, 0xCu);
	player->facing_latch = facing_latch;
	cycles(110);
	hit_apply(8u, facing_latch, hit_class, damage, anim_record, anim_loader);
	frame_word = facing_latch;
	set_low_word(loader_facing, hit_class);
}

/* AIR_THROW_SLAM: steps on. */
void chun::air_throw_slam(void)
{
	player->substate += 2u;
	cycles(32);
}

/* The head stomp (the jumping medium kick with down): without a hit, friction and the animation, until
   the floor sends her back to neutral; with one (my.hit_landed), she bounces off (PLAYER_JUMPING at its
   substate 2: 0x400 across, 0x600 up), across the way she was going (the way she faces when she was not
   moving), unless the screen's middle band turned her round already (screen_middle_check). 'frame_word' the ground
   gap and frame word the step leaves (the original's D1). 'loader_facing' the loader's facing word, cleared for the
   neutral return (the original's D2). */
void chun::head_stomp(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((player->chun.hit_landed != 0u) ? 22 : 20);
	if (player->chun.hit_landed == 0u)
	{
		uint32_t anim_record = 0;
		cycles(18);
		apply_friction(player);
		cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
		if ((int16_t)player->vel_y < 0)
		{
			bool above = false;
			cycles(18);
			{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
			cycles(above ? 10 : 8);
			if (!above)
			{
				cycles(12);
				loader_facing = 0u;
				p_player = player;
				player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
				return;
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->state = PLAYER_JUMPING;
	player->substate = 2u;
	player->state_variant = 0u;
	player->attack_flag = 0u;
	const uint16_t vel_x = (uint16_t)player->vel_x;
	player->vel_x = 0x400;
	player->vel_y = 0x600;
	player->accel_x = 5;
	player->accel_y = 0x48;
	cycles(158);
	const bool in_middle = chun(player).screen_middle_check();
	cycles((!in_middle) ? 10 : 8);
	if (!in_middle)
	{
		cycles(16);
		return;
	}
	cycles((vel_x == 0u) ? 14 : 12);
	if (vel_x == 0u)
	{
		cycles((player->facing != FACING_LEFT) ? 22 : 20);
		if (player->facing != FACING_LEFT)
		{
			cycles(16);
			return;
		}
		player->vel_x = 0u - player->vel_x;
		cycles(32);
		return;
	}
	cycles((int16_t)vel_x >= 0 ? 10 : 8);
	if ((int16_t)vel_x >= 0)
	{
		cycles(16);
		return;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(32);
	cycles(16);
}

/* Whether the player is in the screen's middle band (screen_x plus 0x60 to plus 0x120); right of it, her
   speed and acceleration across are turned round. */
bool chun::screen_middle_check(void)
{
	const uint16_t band_left = (uint16_t)(screen_x + 0x60u);
	const uint16_t pos_x = player->pos_x;
	cycles((pos_x < band_left) ? 42 : 40);
	if (pos_x < band_left)
	{
		cycles(20);
		return false;
	}
	const uint16_t band_right = (uint16_t)(band_left + 0xC0u);
	cycles((band_right < pos_x) ? 30 : 28);
	if (pos_x <= band_right)
	{
		cycles(20);
		return true;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(32);
	cycles(20);
	return false;
}

/* The special-move state (0x0C, 0x087EEE), entered from player_arm_special: while the hit freeze lasts it
   counts it down; otherwise the move by its special_id (0x087F06). 'frame_word' the special's jump-table offset,
   then the frame word the move leaves (the original's D1). 'third' the third word, passed through to the move (the
   original's D3). */
void chun::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->chun.special_id);
	set_low_word(frame_word, chun_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case SENRETSU_KYAKU:
		senretsu_kyaku(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case UP_KICKS:
		up_kicks(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KIKOKEN:
		kikoken(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPINNING_BIRD_KICK:
		spinning_bird_kick(special, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HYAKURETSU_KYAKU:
		hyakuretsu_kyaku(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Senretsukyaku by its substate (0x087F1C). 'frame_word' the substate's jump-table offset, then the frame word
   the move leaves (the original's D1). 'loader_facing' the loader's facing word, passed through (the original's D2).
   'third' the third word, passed through (the original's D3). 'anim_loader' the animation loader, passed through
   (the original's A4). */
void chun::senretsu_kyaku(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_senretsu_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SENRETSU_START:
		chun(p_player).senretsu_kyaku_start(0x500, 0x50, (uint8_t)substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SENRETSU_FREEZE:
		chun(p_player).senretsu_kyaku_unfreeze();
		return;
	case SENRETSU_SLIDE:
		chun(p_player).senretsu_kyaku_slide(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SENRETSU_RECOVER:
		senretsu_kyaku_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_senretsu_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* SENRETSU_START (the player's 0x087F24, the computer's 0x0ADBFA with its own speed and friction): steps on,
   the hit freezes of the super (5 for her, 8 for the opponent), sliding at speed less friction a frame, the
   action locked, the super's effect started and its animation (group 0x64, anim_index) from its start. 'group_word'
   the effect's word, then the animation group 0x64 (the original's D1). */
void chun::senretsu_kyaku_start(int16_t speed, int16_t friction, uint8_t anim_index, uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_self = 5u;
	player->hitfreeze_target = 8u;
	player->vel_y = 0;
	player->accel_y = 0;
	player->vel_x = speed;
	player->accel_x = friction;
	player->action_lock = 1u;
	cycles(148);
	super_effect_start(player, group_word, loader_facing, third, anim_loader);
	set_low_word(group_word, 0x64u);
	cycles(18);
	anim_loader = set_animation_reset(anim_index, player, group_word, loader_facing, anim_record);
}

/* SENRETSU_FREEZE (a copy of honda_oni_muso_release_lock, the same C at its own addresses, the player's
   and the computer's): once the hold gate is down, steps on with the action unlocked and the sprite's
   trails. */
void chun::senretsu_kyaku_unfreeze(void)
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

/* SENRETSU_SLIDE (the player's, and the computer's; the original has its own copy of player_slide_decelerate
   for the player's): slows the slide and advances the animation; at its frame 2 steps on,
   sliding again (0xA00, friction 0x60); on a marked frame the kicks' sound (0x6B, 0x141 for the second
   player). 'frame_word' the frame word, then the slide voice's sound word (the original's D1). */
void chun::senretsu_kyaku_slide(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	player_slide_decelerate(player);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		player->anim_frame &= 0xFF00u;
		player->vel_x = 0xA00;
		player->accel_x = 0x60;
		cycles(64);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	player->anim_frame &= 0xFF00u;
	frame_word = 0x141006Bu;
	cycles(38);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* SENRETSU_RECOVER: slows the slide; the animation advances, back to neutral at its end. 'frame_word' the frame word
   the animation step leaves (the original's D1). 'loader_facing' the loader's facing word, cleared for the neutral
   return (the original's D2). */
void chun::senretsu_kyaku_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	player_slide_decelerate(p_player);    /* (the original has its own copy) */
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(12);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Up Kicks by their substate (0x087FF4). 'frame_word' the substate's jump-table offset, then the frame word the
   move leaves (the original's D1). 'loader_facing' the loader's facing word, passed through (the original's D2).
   'third' the third word, passed through (the original's D3). 'throw_reach' the throw's reach word, handed to the
   recovery (the original's D4). 'anim_record' the animation record, passed through (the original's A0).
   'anim_loader' the animation loader, passed through (the original's A4). */
void chun::up_kicks(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_up_kicks_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case UP_KICKS_START:
		chun(p_player).up_kicks_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case UP_KICKS_TAKEOFF:
		chun(p_player).up_kicks_takeoff(false, frame_word, anim_record);
		return;
	case UP_KICKS_RISE:
		chun(p_player).up_kicks_rise(false, frame_word, anim_record);
		return;
	case UP_KICKS_LAND:
		chun(p_player).up_kicks_land(false, frame_word, anim_record);
		return;
	case UP_KICKS_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(chun_up_kicks_table_ADDRESS + (int16_t)frame_word);
	}
}

/* UP_KICKS_START: steps on, her shout (0x6B, 0x141 for the second player, panned by her facing), the leap's
   speeds and accelerations by the strength (0x088060's tables) and its animation (group 0x62). 'group_word' the
   restored frame word, then the animation group 0x62 (the original's D1). 'loader_facing' the loader's facing word,
   kept across the sound (the original's D2). 'third' the sound request's third value (the original's D3).
   'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::up_kicks_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	sound_req_save(group_word, loader_facing, third, 0u, anim_loader);
	uint16_t sound_id = 0x6Bu;
	cycles((player->index == PLAYER_1) ? 30 : 28);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x141u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	third = 0x1800054u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	cycles(18);
	{ uint32_t ignored = 0, ignored_2 = 0; sound_request_restore(group_word, loader_facing, third, ignored, ignored_2); }
	const uint32_t strength_x4 = (uint16_t)((uint32_t)my.up_kicks_strength << 2);
	player->vel_x = chun_up_kicks_start_data[strength_x4 / 2u];
	player->accel_x = chun_up_kicks_start_accel_x[strength_x4 / 2u];
	player->vel_y = chun_up_kicks_start_vel_y[strength_x4 / 2u];
	player->accel_y = chun_up_kicks_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = (uint8_t)strength_x4 >> 3;
	set_low_word(group_word, 0x62u);
	bool negative = false;
	cycles(144);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* UP_KICKS_TAKEOFF (the player's, and the computer's, cpu, which keeps its falling flag in
   hyakuretsu_kyaku_timer): at the animation's marked frame steps on, in the air, not falling yet; the
   animation advances. 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void chun::up_kicks_takeoff(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		uint8_t &descending = cpu ? my.hyakuretsu_kyaku_timer : my.up_kicks_descending;
		descending = 0u;
		cycles(48);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* UP_KICKS_RISE: once going backwards (speed across below zero) steps on, stopped across; otherwise friction
   the way she faces (her speed and acceleration turned round for it when she faces left); then rise_step.
   'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record
   the advance goes on to (the original's A0). */
void chun::up_kicks_rise(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles((int16_t)player->vel_x < 0 ? 22 : 20);
	if ((int16_t)player->vel_x < 0)
	{
		player->substate += 2u;
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(48);
		rise_step(cpu, frame_word, anim_record);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles(18);
		apply_friction(player);
		cycles(10);
		rise_step(cpu, frame_word, anim_record);
		return;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(50);
	apply_friction(player);
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(42);
	rise_step(cpu, frame_word, anim_record);
}

/* At the animation's first frame it advances; past it, once falling, the fall's gravity (0x60) is set once
   (the falling flag: up_kicks_descending, the computer's hyakuretsu_kyaku_timer). 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void chun::rise_step(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	uint8_t &descending = cpu ? my.hyakuretsu_kyaku_timer : my.up_kicks_descending;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((descending != 0u) ? 22 : 20);
	if (descending == 0u)
	{
		cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
		if ((int16_t)player->vel_y < 0)
		{
			descending = 1u;
			player->accel_y = 0x60;
			cycles(32);
		}
	}
	cycles(16);
}

/* UP_KICKS_LAND: friction; falling onto the floor steps on with the animation's next frame at once;
   otherwise rise_step. 'frame_word' the frame word the animation's advance leaves, or the floor gap (the original's
   D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void chun::up_kicks_land(bool cpu, uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			player->anim_frames_left = 1u;
			cycles(42);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	rise_step(cpu, frame_word, anim_record);
}

/* The Kikoken by its substate (0x088124). 'frame_word' the substate's jump-table offset, then the frame word the
   move leaves (the original's D1). 'anim_loader' the animation loader, passed through (the original's A4). */
void chun::kikoken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_kikoken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KIKOKEN_START:
		anim_loader = chun(p_player).kikoken_start(frame_word, loader_facing, anim_record);
		return;
	case KIKOKEN_THROW:
		chun(p_player).kikoken_throw(false, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KIKOKEN_RECOVER:
		kikoken_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_kikoken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* KIKOKEN_START: steps on with the throw's animation (group 0x5E) by the strength. 'group_word' the animation group
   0x5E, handed back (the original's D1). */
uint32_t chun::kikoken_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x5Eu;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* KIKOKEN_THROW (the player's 0x08813C, and the computer's, cpu, whose fireball's variant is the action's
   strength in place of kikoken_strength): advances the animation; at its marked frame steps on and, with an
   object free, sends the fireball (PROJ_KIKOKEN_06, owned by her) with her shout (0x6D, 0x143 for the second
   player, panned by her facing); then the timer's record and the animation again. 'frame_word' the frame word, kept
   across the projectile's sound (the original's D1). 'loader_facing' the loader's facing word, kept across the
   projectile's sound (the original's D2). 'third' the sound request's third value (the original's D3). 'anim_record'
   the animation record the steps leave (the original's A0). 'anim_loader' the animation loader, passed through
   untouched (the original's A4). */
void chun::kikoken_throw(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		p_object = object;
		return;
	}
	player->substate += 2u;
	cycles(34);
	ignored = obj4_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_KIKOKEN_06;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = cpu ? player->action_anim_sel : my.kikoken_strength;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(154);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		uint16_t sound_id = 0x6Du;
		cycles((player->index == PLAYER_1) ? 34 : 32);
		if (player->index != PLAYER_1)
		{
			sound_id = 0x143u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		cycles((player->facing == FACING_LEFT) ? 34 : 32);
		if (player->facing != FACING_LEFT)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		third = 0x1500078u;
		cycles(30);
		sound_req_post(sound_id, sound_pan, third, address_of(object));
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored_3, object.address);
	}
	cycles(20);
	anim_record = chun_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* KIKOKEN_RECOVER: counts the recovery (speed_select_timer's high byte) down; the animation advances until
   its end, back to neutral. 'frame_word' the frame word the animation step leaves (the original's D1).
   'loader_facing' the loader's facing word, cleared for the neutral return (the original's D2). */
void chun::kikoken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Spinning Bird Kick by its substate: from the ground (0x0881DE) or in the air (my.spinning_bird_kick_in_air,
   0x08839E). 'frame_word' the substate's jump-table offset, then the frame word the move leaves (the original's D1).
   'loader_facing' the loader's facing word, passed through (the original's D2). 'third' the third word, passed
   through (the original's D3). 'anim_record' the animation record, passed through (the original's A0). 'anim_loader'
   the animation loader, passed through (the original's A4). */
void chun::spinning_bird_kick(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->chun.spinning_bird_kick_in_air != 0u) ? 22 : 24);
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	if (p_player->chun.spinning_bird_kick_in_air != 0u)
	{
		set_low_word(frame_word, chun_spinning_bird_kick_substate_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_BIRD_START:
			chun(p_player).air_bird_start(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case AIR_BIRD_RISE:
			chun(p_player).air_bird_rise(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case AIR_BIRD_SPIN:
			chun(p_player).air_bird_spin(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case AIR_BIRD_FALL:
			chun(p_player).air_bird_fall(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case AIR_BIRD_RECOVER:
			air_bird_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(chun_spinning_bird_kick_substate_table_ADDRESS + (int16_t)frame_word);
		}
	}
	else
	{
		set_low_word(frame_word, chun_spinning_bird_kick_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case BIRD_START:
			chun(p_player).bird_start(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case BIRD_LEAP:
			chun(p_player).bird_leap(frame_word, anim_record);
			return;
		case BIRD_SPIN_START:
			anim_loader = chun(p_player).bird_spin_start(false, frame_word, loader_facing, third, anim_record);
			return;
		case BIRD_SPIN_RISE:
			chun(p_player).bird_spin_rise(false, frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case BIRD_SPIN:
			chun(p_player).bird_spin(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case BIRD_SPIN_DOWN:
			chun(p_player).bird_spin_down(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case BIRD_LANDED:
			chun(p_player).bird_landed(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case BIRD_RECOVER:
			anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
			return;
		default:
			invalid_jump(chun_spinning_bird_kick_table_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* BIRD_START: steps on with the leap's animation (group 0x52) by the strength, her shout by her facing
   (0x6A, 0x140 for the second player), then BIRD_LEAP at once. 'frame_word' the leap voice's sound word, then the
   frame word the leap leaves (the original's D1). 'loader_facing' the loader's facing word, handed to the animation
   and the sound (the original's D2). 'third' the sound request's third value (the original's D3). 'anim_loader' the
   animation loader the new animation leaves (the original's A4). */
void chun::bird_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_group = 0x52u;
	uint32_t anim_index = my.spinning_bird_kick_strength;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x140006Au;
	set_low_word(third, 0x80u);
	cycles(38);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
	bird_leap(frame_word, anim_record);
}

/* BIRD_LEAP: at the animation's end steps on: the spin's first frame, its speed, slowing and length by the
   strength (0x0881EE's tables), the leap (0x400 up, gravity 0x60, 0x380 across the way she faces) with the
   difficulty event, in the air; the animation advances. 'frame_word' the frame word the animation's advance leaves
   (kept through the difficulty event) (the original's D1). 'anim_record' the animation record the advance goes on to
   (the original's A0). */
void chun::bird_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		my.spinning_bird_kick_frame = 0u;
		const uint16_t strength_x2 = (uint16_t)((int8_t)my.spinning_bird_kick_strength * 2u);
		my.spinning_bird_kick_speed = chun_spinning_bird_kick_leap_spinning_bird_kick_speed[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_accel = chun_spinning_bird_kick_leap_spinning_bird_kick_accel[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_speed_limit = my.spinning_bird_kick_speed;
		my.spinning_bird_kick_duration = chun_spinning_bird_kick_leap_spinning_bird_kick_duration[(int16_t)strength_x2 / 2];
		player->vel_y = 0x400;
		player->accel_y = 0x60;
		player->vel_x = 0x380;
		player->accel_x = 0;
		cycles(220);
		difficulty_event(ignored, frame_word, anim_record);
		player->air_state = 1u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* BIRD_SPIN_START (the player's, and the computer's, cpu): steps on to the spin's first frame. 'frame_word' the
   frame word the spin frame leaves (the original's D1). 'third' the sound request's third value (the original's D3). */
uint32_t chun::bird_spin_start(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(16);
	if (cpu)
		return cpu_spin_frame_set(frame_word, loader_facing, third, anim_record);
	return spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* A spin's frame: its count from the speed's high byte, its animation (by the strength's group, 0x0883B0's
   table) at the spin's frame, its sound on a marked frame, and friction. 'group_word' the spin's animation group
   (the original's D1). 'third' the sound request's third value (the original's D3). */
uint32_t chun::spin_frame_set(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	my.spinning_bird_kick_frame_timer = (uint8_t)(my.spinning_bird_kick_speed >> 8u);
	set_low_word(group_word, chun_spin_frame_set_data[my.spinning_bird_kick_strength]);
	uint32_t anim_index = my.spinning_bird_kick_frame;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(84);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(22);
		sound_req_variant(2u, player, group_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	apply_friction(player);
	return anim_loader;
}

/* BIRD_SPIN_RISE (the player's, and the computer's, cpu): at the leap's top she stops rising; the spin
   goes on. 'frame_word' the frame word the spin step leaves (the original's D1). 'third' the sound request's third
   value (the original's D3). */
void chun::bird_spin_rise(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->vel_y = 0;
		player->accel_y = 0;
		cycles(32);
	}
	if (cpu)
		cpu_spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
	else
		spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* Counts the spin's frame down (friction meanwhile); at its end the next of its 8 frames, the spin slowing
   (speed less its slowing); at the slowest (below 0x100) the substate moves on. 'frame_word' the frame word the spin
   frame leaves (the original's D1). 'third' the sound request's third value (the original's D3). */
void chun::spin_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t left = my.spinning_bird_kick_frame_timer;
	my.spinning_bird_kick_frame_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_frame++;
	my.spinning_bird_kick_frame &= 7u;
	my.spinning_bird_kick_speed -= my.spinning_bird_kick_accel;
	const uint16_t speed = my.spinning_bird_kick_speed;
	cycles((speed >= 0x100u) ? 94 : 96);
	if (speed < 0x100u)
	{
		player->substate += 2u;
		my.spinning_bird_kick_speed = 0x100u;
		cycles(42);
	}
	anim_loader = spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* BIRD_SPIN: counts the spin's length down; at its end steps on with a recovery of 12 (speed_select_timer's
   high byte) and friction; otherwise spin_step, staying in BIRD_SPIN (the substate stepped back when
   spin_step moved it on). 'frame_word' the frame word the spin step leaves (the original's D1). 'third' the sound
   request's third value (the original's D3). */
void chun::bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t left = my.spinning_bird_kick_duration;
	my.spinning_bird_kick_duration = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		player->substate += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xC00u;
		cycles(42);
		apply_friction(player);
		return;
	}
	cycles(18);
	spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
	player->substate -= 2u;
	cycles(32);
}

/* BIRD_SPIN_DOWN: counts the recovery down; past it, on the floor, steps on with the landing's animation
   (group 0x56) by the strength; still above, coming down (0x400, gravity -0x60). Meanwhile the spin's
   frames go on, the spin speeding up (speed plus its slowing) to its first speed at most. 'frame_word' the ground
   gap, then the animation group 0x56 or the spin frame's (the original's D1). 'third' the sound request's third
   value (the original's D3). 'anim_record' the animation record the steps leave (the original's A0). */
void chun::bird_spin_down(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t recovery = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((recovery & 0xFFu) << 8u);
	cycles((int8_t)recovery >= 0 ? 26 : 24);
	if ((int8_t)recovery < 0)
	{
		bool zero = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			uint32_t anim_index = my.spinning_bird_kick_strength;
			set_low_word(frame_word, 0x56u);
			bool negative = false;
			cycles(54);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		player->vel_y = -0x400;
		player->accel_y = -0x60;
		cycles(32);
	}
	const uint8_t left = my.spinning_bird_kick_frame_timer;
	my.spinning_bird_kick_frame_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_frame++;
	my.spinning_bird_kick_frame &= 7u;
	my.spinning_bird_kick_speed += my.spinning_bird_kick_accel;
	const uint16_t limit = my.spinning_bird_kick_speed_limit;
	const uint16_t speed = my.spinning_bird_kick_speed;
	cycles((speed <= limit) ? 102 : 104);
	if (speed > limit)
	{
		my.spinning_bird_kick_speed = my.spinning_bird_kick_speed_limit;
		cycles(30);
	}
	anim_loader = spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* BIRD_LANDED (the player's 0x08836E, the computer's 0x0AE078: the same C): at the animation's marked frame
   steps on, on the ground, with the landing's sound pair; otherwise the animation advances. 'frame_word' the frame
   word, kept across the landing sound (the original's D1). */
void chun::bird_landed(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(42);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* AIR_BIRD_START: steps on, a lift up (0x200, or 0x80 when already rising faster than 0x600), the spin's
   animation (group 0x60) by the strength, her shout by her facing (0x6A, 0x140 for the second player). 'frame_word'
   the start voice's sound word (the original's D1). 'loader_facing' the loader's facing word, handed to the
   animation and the sound (the original's D2). 'third' the sound request's third value (the original's D3).
   'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::air_bird_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint16_t lift = 0x200u;
	cycles((int16_t)player->vel_y <= 0x600 ? 50 : 48);
	if ((int16_t)player->vel_y > 0x600)
	{
		lift = 0x80u;
		cycles(8);
	}
	player->vel_y += lift;
	uint32_t anim_group = 0x60u;
	uint32_t anim_index = my.spinning_bird_kick_strength;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x140006Au;
	set_low_word(third, 0x80u);
	cycles(30);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
}

/* AIR_BIRD_RISE: until the animation's end, friction and the animation (moving across, landing turns her
   round: air_bird_turn); at its end steps on: the spin's length by the strength (0x0883EA), the difficulty
   event, 0x380 across the way she was going (0x180 the way she faces when she was not moving), and the
   spin's animation (group 0x60, strength + 3). 'frame_word' the ground gap, then the animation group 0x60 (the
   original's D1). 'anim_record' the animation record the steps leave (the original's A0). */
void chun::air_bird_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(18);
		apply_friction(player);
		cycles((player->vel_x == 0) ? 22 : 20);
		if (player->vel_x != 0)
		{
			cycles(18);
			{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
			cycles((!zero) ? 10 : 8);
			if (!zero)
			{
				air_bird_turn(frame_word, loader_facing, third, anim_record, anim_loader);
				return;
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	my.spinning_bird_kick_timer = chun_spinning_bird_kick_sub_2_data[my.spinning_bird_kick_strength];
	cycles(72);
	difficulty_event(ignored, frame_word, ignored_2);
	my.spinning_bird_kick_vel_x = 0x380u;
	player->accel_x = 0;
	const uint16_t vel_x = player->vel_x;
	negative = vel_x >> 15;
	cycles((vel_x != 0u) ? 54 : 52);
	if (vel_x != 0u)
	{
		cycles((!negative) ? 10 : 8);
		if (negative)
		{
			my.spinning_bird_kick_vel_x = 0u - my.spinning_bird_kick_vel_x;
			cycles(16);
		}
	}
	else
	{
		my.spinning_bird_kick_vel_x = 0x180u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			my.spinning_bird_kick_vel_x = 0u - my.spinning_bird_kick_vel_x;
			cycles(26);
		}
	}
	player->vel_x = my.spinning_bird_kick_vel_x;
	set_low_word(frame_word, 0x60u);
	uint32_t anim_index = (uint8_t)(my.spinning_bird_kick_strength + 3u);
	cycles(58);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* AIR_BIRD_SPIN: advances the animation; at its sign the spin's sound and a turn counted (spinning_bird_kick_timer):
   after the last, steps on with the fall's animation (group 0x60, 6). Friction, and falling onto the floor
   lands her turned round (air_bird_turn). 'frame_word' the frame word, then the ground gap or the animation group
   0x60 (the original's D1). 'anim_record' the animation record the steps leave (the original's A0). */
void chun::air_bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		const uint8_t sound_variant = 2u;
		cycles(22);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
		const uint8_t left = my.spinning_bird_kick_timer;
		my.spinning_bird_kick_timer = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left == 1u)
		{
			player->substate += 2u;
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 6u;
			cycles(42);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			air_bird_turn(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* Landed during the air Spinning Bird Kick: AIR_BIRD_RECOVER, turned round, the landing's sound pair, on the
   ground and stopped, with the landing's animation (group 0x60, 7). 'frame_word' the frame word, then the animation
   group 0x60 (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the animation
   (the original's D2). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::air_bird_turn(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate = AIR_BIRD_RECOVER;
	player->facing ^= 1u;
	cycles(54);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	player->air_state = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	set_low_word(frame_word, 0x60u);
	uint32_t anim_index = 7u;
	cycles(106);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* AIR_BIRD_FALL: advances the animation; friction, and falling onto the floor steps on, stopped, on the
   ground and turned round, with the landing's sound pair and animation (group 0x60, 8). 'frame_word' the frame word,
   then the ground gap or the animation group 0x60 (the original's D1). 'loader_facing' the loader's facing word,
   handed to the sound and the animation (the original's D2). 'anim_record' the animation record the steps leave (the
   original's A0). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::air_bird_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			player->air_state = 0u;
			player->facing ^= 1u;
			cycles(134);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 8u;
			cycles(26);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(16);
}

/* AIR_BIRD_RECOVER: the animation advances; at its end the in-air flag cleared and back to neutral. 'frame_word' the
   frame word the animation step leaves (the original's D1). 'loader_facing' the loader's facing word, cleared for
   the neutral return (the original's D2). */
void chun::air_bird_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->chun.spinning_bird_kick_in_air = 0u;
	cycles(26);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Hyakuretsukyaku by its substate (0x088516). 'frame_word' the substate's jump-table offset, then the frame word
   the move leaves (the original's D1). 'throw_reach' the throw's reach word, handed to the recovery (the original's
   D4). */
void chun::hyakuretsu_kyaku(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, chun_hyakuretsu_kyaku_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case RAPID_START:
		anim_loader = chun(p_player).hyakuretsu_kyaku_start(frame_word, loader_facing, third, anim_record);
		return;
	case RAPID_WINDUP:
		chun(p_player).hyakuretsu_kyaku_windup(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case RAPID_KICKING:
		chun(p_player).hyakuretsu_kyaku_kicking(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case RAPID_RECOVER:
		anim::high_byte_zero_advance_or_neutral_b(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_hyakuretsu_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* RAPID_START: steps on with the kicks' animation (group 0x58) by the strength, then RAPID_WINDUP at once.
   'group_word' the animation group 0x58 (the original's D1). */
uint32_t chun::hyakuretsu_kyaku_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.hyakuretsu_kyaku_strength;
	set_low_word(group_word, 0x58u);
	cycles(54);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	hyakuretsu_kyaku_windup(group_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* RAPID_WINDUP: the animation advances until its frame's high byte is set; then steps on with the difficulty
   event and 15 frames to keep kicking, and RAPID_KICKING at once. 'frame_word' the frame word the steps leave (the
   original's D1). 'loader_facing' the loader's facing word, handed to the kicking (the original's D2). 'anim_record'
   the animation record the steps leave (the original's A0). 'anim_loader' the animation loader, handed to the
   kicking (the original's A4). */
void chun::hyakuretsu_kyaku_windup(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame_high = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_high != 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(34);
	difficulty_event(ignored, frame_word, anim_record);
	my.hyakuretsu_kyaku_timer = 0xFu;
	cycles(16);
	hyakuretsu_kyaku_kicking(frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The Hyakuretsukyaku's end: steps on with the recovery's animation (group 0x58, strength + 3). 'frame_word' the
   frame word whose low word becomes the group (the original's D1). 'group_word' the animation group 0x58, handed
   back (the original's D1). */
void chun::hyakuretsu_kyaku_finish(uint32_t frame_word, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	set_low_word(frame_word, 0x58u);
	uint32_t anim_index = (uint8_t)(3u + my.hyakuretsu_kyaku_strength);
	cycles(54);
	group_word = frame_word;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* RAPID_KICKING: the kicks' sound on the animation's sign (0x6B, 0x141 for the second player); the round's
   end finishes the move, off the floor she falls (jump_plain_clear_entry). A kick pressed anew within the
   time its strength needs (0x0885E6) keeps the kicks going 15 frames more, switching to its strength's
   animation at the same frame; otherwise the time counts down to the move's end. 'frame_word' the frame word the
   kicking leaves (the original's D1). 'loader_facing' the loader's facing word, the strength's time limit, then the
   frame offset (the original's D2). 'anim_record' the animation record, then the frame's address (the original's
   A0). 'anim_loader' the animation loader, kept across the sound and the animation (the original's A4). */
void chun::hyakuretsu_kyaku_kicking(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		work = 0x141006Bu;
		cycles(30);
		sound_req_player_saved(player, work, loader_facing, third, anim_loader);
	}
	cycles((round_timer_expired != 0u) ? 22 : 20);
	if (round_timer_expired != 0u)
	{
		hyakuretsu_kyaku_finish(work, frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner != 0u)
	{
		hyakuretsu_kyaku_finish(work, frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	bool on_floor = false;
	cycles(20);
	pos_y_floor_clamp(on_floor);
	cycles(on_floor ? 10 : 8);
	if (!on_floor)
	{
		cycles(12);
		frame_word = work;
		jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	set_low_word(work, my.hyakuretsu_kyaku_new_buttons);
	const uint16_t kicks = work & KICKS;
	set_low_word(work, kicks);
	cycles((kicks == 0u) ? 30 : 28);
	bool keep_counting = kicks == 0u;
	uint32_t strength = 0u;
	if (!keep_counting)
	{
		cycles((work & LIGHT_KICK) != 0u ? 24 : 22);
		if ((work & LIGHT_KICK) == 0u)
		{
			strength = 1u;
			cycles((work & MEDIUM_KICK) != 0u ? 24 : 22);
			if ((work & MEDIUM_KICK) == 0u)
			{
				strength = 2u;
				cycles(12);
			}
		}
		set_low_byte(loader_facing, chun_hyakuretsu_kyaku_sub_4_data[strength]);
		const uint8_t time = my.hyakuretsu_kyaku_timer;
		cycles((time <= (uint8_t)loader_facing) ? 36 : 34);
		keep_counting = time <= (uint8_t)loader_facing;
	}
	if (keep_counting)
	{
		const uint8_t left = my.hyakuretsu_kyaku_timer;
		my.hyakuretsu_kyaku_timer = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left != 1u)
		{
			cycles(10);
			frame_word = work;
			anim::advance(player, frame_word, anim_record);
			return;
		}
		hyakuretsu_kyaku_finish(work, frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	my.hyakuretsu_kyaku_timer = 0xFu;
	const uint8_t current = my.hyakuretsu_kyaku_strength;
	cycles((strength == current) ? 38 : 36);
	if (strength == current)
	{
		cycles(10);
		frame_word = work;
		anim::advance(player, frame_word, anim_record);
		return;
	}
	my.hyakuretsu_kyaku_strength = strength;
	loader_facing = player->anim_frame & 0x1FFu;
	set_low_word(work, 0x58u);
	uint32_t ignored = 0;
	bool negative = false;
	cycles(62);
	set_animation(player, strength, work, loader_facing, ignored, anim_loader, negative);
	anim_record = player->anim_ptr + (int16_t)loader_facing;
	cycles(38);
	anim::install_resolved(rom_pointer(anim_record), player);
	frame_word = work;
}

/* The win pose by its step (state_variant; char_dispatch_g_substate5 row 5, 0x0885F8). 'char_x4' the character word
   whose high byte rides into the variant (the original's D0). 'frame_word' the variant's jump-table offset, then the
   frame word the pose leaves (the original's D1). 'anim_loader' the animation loader, passed through (the original's
   A4). */
void chun::win_pose(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t variant = (uint16_t)((char_x4 & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, chun_substate5_g_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case WIN_START:
		win_pose_start(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case WIN_WAIT:
		win_pose_wait(frame_word, anim_record);
		return;
	case WIN_VOICE:
		win_pose_voice(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	default:
		invalid_jump(chun_substate5_g_table_ADDRESS + (int16_t)frame_word);
	}
}

/* WIN_START: steps on, turned from the latched facing, and one of her two poses (animation group 0x50): by
   win_pose_pick against a mask (0xAAAA in the linked game, 0x1044 after one round won, 0xEFBB after two), or
   the second when the linked game forces it (that way charges 14 twice, as the original does). 'group_word' the
   animation group 0x50 (the original's D1). 'pose_mask' the win pose pick's mask, then the loader's facing word (the
   original's D2). */
void chun::win_pose_start(uint32_t &group_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->state_variant += 2u;
	player->facing = player->facing_latch ^ 1u;
	set_low_word(pose_mask, 0xAAAAu);
	uint32_t anim_index = 0;
	cycles((net_link_active == 0u) ? 78 : 76);
	if (net_link_active == 0u)
	{
		set_low_word(pose_mask, 0x1044u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEFBBu);
			cycles(8);
		}
		anim_index = win_pose_pick(pose_mask);
	}
	else
	{
		cycles((linked_pose_forced == 0u) ? 22 : 20);
		if (linked_pose_forced == 0u)
			anim_index = win_pose_pick(pose_mask);
		else
		{
			anim_index = 1u;
			cycles(14);
		}
	}
	group_word = 0x50u;
	cycles(14);
	set_animation(player, anim_index, group_word, pose_mask, anim_record, anim_loader, negative);
}

/* The pose by rng: the second (1) when the mask has the bit of rng's low four bits. */
uint32_t chun::win_pose_pick(uint32_t mask)
{
	bool zero = false;
	uint32_t ignored = 0, random = 0;

	cycles(18);
	random = rng(ignored, zero);
	uint32_t anim_index = 0u;
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) != 0u)
	{
		anim_index = 1u;
		cycles(4);
	}
	return anim_index;
}

/* WIN_WAIT: advances the animation; at its marked frame steps on, the win pose begun and the knockdown
   latched. 'frame_word' the frame word whose low word the animation step leaves (the original's D1). */
void chun::win_pose_wait(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t work = frame_word;

	cycles(18);
	anim::advance(player, work, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->state_variant += 2u;
		win_pose_begun = 1u;
		player->knockdown_latch = 1u;
		cycles(48);
	}
	cycles(16);
	set_low_word(frame_word, work);
}

/* WIN_VOICE: on the pose's marked frame her voice (0x6F on frame 0x4F, else 0x6E); the animation advances.
   'frame_word' the voice's sound word, then the frame word the step leaves (the original's D1). */
void chun::win_pose_voice(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame <= 0 ? 22 : 20);
	if ((int8_t)frame <= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = 0x6F006Fu;
	cycles((frame == 0x4Fu) ? 30 : 28);
	if (frame != 0x4Fu)
	{
		frame_word = 0x6E006Eu;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's jumping attack set-up (cpu_ai's row for her, 0x0AD310): a throw when one takes
   (chun_cpu_air_throw_try, p_negative set); otherwise the punch or the kick by the action phase, and with the plain
   jump attack flag (the head stomp) PLAYER_NORMAL_ATTACK with p_negative set. 'frame_word' the frame word, then the
   phase's jump-table offset (the original's D1). 'third' the third word, passed through (the original's D3).
   'throw_reach' the throw try's reach word, its low word handed back (the original's D4). */
void chun::cpu_jump_attack(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t reach_word = throw_reach;

	cycles(18);
	chun_cpu_air_throw_try(player, frame_word, loader_facing, third, reach_word, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		const uint16_t action_phase = player->action_phase;
		set_low_word(frame_word, cpu_action_setup_phase_b_table[action_phase / 2u]);
		cycles(52);
		switch (action_phase)
		{
		case ATTACK_PUNCH:
			cpu_jump_punch(frame_word, loader_facing, third, anim_record, anim_loader);
			break;
		case ATTACK_KICK:
			cpu_jump_kick(frame_word, loader_facing, third, anim_record, anim_loader);
			break;
		default:
			invalid_jump(cpu_action_setup_phase_b_table_ADDRESS + (int16_t)frame_word);
		}
		const uint8_t plain_jump_attack = (uint8_t)my.spinning_bird_kick_accel;
		p_negative = plain_jump_attack >> 7;
		cycles((plain_jump_attack == 0u) ? 26 : 24);
		if (plain_jump_attack != 0u)
		{
			player->state = PLAYER_NORMAL_ATTACK;
			p_negative = true;
			cycles(20);
		}
	}
	cycles(16);
	set_low_word(throw_reach, reach_word);
}

/* The computer's jumping punch: the plain jump attack flag cleared, then the shared set-ups by the strength
   (cpu_action_setup_phase_b_punch's table, 0x0AD348). 'frame_word' the strength's jump-table offset, then the frame
   word the punch leaves (the original's D1). 'third' the third word, passed through (the original's D3). */
void chun::cpu_jump_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	my.spinning_bird_kick_accel &= 0xFF00u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(frame_word, cpu_action_setup_phase_b_punch_table[strength / 2u]);
	cycles(56);
	switch (strength)
	{
	case LIGHT:
		anim_loader = chun_cpu_jump_light_punch(frame_word, loader_facing, third, anim_record);
		return;
	case MEDIUM:
		anim_loader = chun_cpu_jump_medium_punch(frame_word, loader_facing, third, anim_record);
		return;
	case HEAVY:
		anim_loader = chun_cpu_jump_heavy_punch(frame_word, loader_facing, third, anim_record);
		return;
	default:
		invalid_jump(cpu_action_setup_phase_b_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's jumping kick: the plain jump attack flag cleared, then by the strength (0x0AD3A6): the
   shared light one, or her medium and heavy ones. 'frame_word' the strength's jump-table offset, then the frame word
   the kick leaves (the original's D1). 'third' the third word, passed through (the original's D3). */
void chun::cpu_jump_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	my.spinning_bird_kick_accel &= 0xFF00u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(frame_word, cpu_action_setup_phase_b_kick_table[strength / 2u]);
	cycles(56);
	switch (strength)
	{
	case LIGHT:
		anim_loader = chun_cpu_jump_light_kick(frame_word, loader_facing, third, anim_record);
		return;
	case MEDIUM:
		anim_loader = cpu_jump_medium_kick(frame_word, loader_facing, third, anim_record);
		return;
	case HEAVY:
		cpu_jump_heavy_kick(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	default:
		invalid_jump(cpu_action_setup_phase_b_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's medium jumping kick (animation group 0x4A, sound variant 1): with an air special pending,
   the head stomp (the plain jump attack flag, the hit and +0x93 cleared; step 1, or 8 moving across);
   otherwise step 3, or 6 moving. 'group_word' the animation group 0x4A, kept across the voice (the original's D1).
   'third' the sound request's third value (the original's D3). */
uint32_t chun::cpu_jump_medium_kick(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	const uint8_t sound_variant = 1u;

	set_low_word(group_word, 0x4Au);
	uint32_t anim_index = 0;
	cycles((player->cpu_air_special_pending != 0u) ? 30 : 28);
	if (player->cpu_air_special_pending != 0u)
	{
		my.spinning_bird_kick_accel = (my.spinning_bird_kick_accel & 0xFF00u) | 0x1u;
		my.hit_landed = 0u;
		my.unread_93 = 0u;
		anim_index = 1u;
		cycles((player->vel_x == 0) ? 58 : 56);
		if (player->vel_x != 0)
		{
			anim_index = 8u;
			cycles(4);
		}
	}
	else
	{
		anim_index = 3u;
		cycles((player->vel_x == 0) ? 26 : 24);
		if (player->vel_x != 0)
		{
			anim_index = 6u;
			cycles(4);
		}
	}
	cycles(18);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The computer's heavy jumping kick (sound variant 2): step 4, or 7 moving across (animation group 0x4A);
   with an air special pending (cleared) and high enough (0x7C up), the air Spinning Bird Kick in its place
   (the special active, the plain jump attack flag, cpu_move_mode on CPU_AIR_SPINNING_BIRD_KICK at its
   start). 'group_word' the animation group 0x4A, kept across the voice (the original's D1). 'third' the sound
   request's third value (the original's D3). */
void chun::cpu_jump_heavy_kick(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->cpu_air_special_pending != 0u) ? 22 : 20);
	if (player->cpu_air_special_pending != 0u)
	{
		player->cpu_air_special_pending = 0u;
		const uint16_t pos_y = player->pos_y;
		cycles((pos_y < 0x7Cu) ? 42 : 40);
		if (pos_y >= 0x7Cu)
		{
			player->cpu_special_active = 1u;
			my.spinning_bird_kick_accel = (my.spinning_bird_kick_accel & 0xFF00u) | 0x1u;
			player->cpu_move_mode = 1u;
			player->action_phase = CPU_AIR_SPINNING_BIRD_KICK;
			player->substate = 0u;
			player->state_variant = 0u;
			cycles(112);
			return;
		}
	}
	bool negative = false;
	set_low_word(group_word, 0x4Au);
	uint32_t anim_index = 4u;
	cycles((player->vel_x == 0) ? 34 : 32);
	if (player->vel_x != 0)
	{
		anim_index = 7u;
		cycles(4);
	}
	cycles(18);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	const uint8_t sound_variant = 2u;
	cycles(14);
	sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
}

/* The computer's attacks (cpu_ai's row for her, 0x0AD44C): during the hit freeze counts it down; otherwise a
   normal by the action mode (0x0AD474), or with cpu_move_mode a special by the action phase (0x0ADBDA). 'frame_word'
   the mode's or special's jump-table offset, then the frame word the move leaves (the original's D1).
   'loader_facing' the loader's facing word, passed through (the original's D2). 'third' the third word, passed
   through (the original's D3). 'overlap_flag' the overlap flag, passed through (the original's D4). 'anim_loader'
   the animation loader, passed through (the original's A4). */
void chun::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		chun(p_player).hitfreeze_count();
		return;
	}
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, chun_cpu_dispatch_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(action_mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(action_mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case ACTION_JUMP:
			cpu_jump(action_mode, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(chun_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_cpu_dispatch_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case CPU_SENRETSU_KYAKU:
		cpu_senretsu_kyaku(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_UP_KICKS:
		cpu_up_kicks(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_KIKOKEN:
		chun_cpu_kikoken(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_SPINNING_BIRD_KICK:
		cpu_spinning_bird_kick(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_AIR_SPINNING_BIRD_KICK:
		cpu_air_spinning_bird_kick(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_HYAKURETSU_KYAKU:
		cpu_hyakuretsu_kyaku(special, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal by the action phase (0x0AD486). 'frame_word' the phase's jump-table offset, then
   the frame word the normal leaves (the original's D1). */
void chun::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_cpu_stand_normal_table[(int16_t)action_phase / 2]);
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
		invalid_jump(chun_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (0x0AD496). 'frame_word' the strength's jump-table offset, then the
   frame word the normal leaves (the original's D1). */
void chun::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, chun_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_punch_light(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_punch_medium(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_punch_heavy(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A normal of the computer's with nothing but its start (the light ones and the crouching ones), by its
   substate (table): CPU_NORMAL_START (cpu_normal_start with the normal's near and far steps, light flag,
   reach and sound variant), then CPU_NORMAL_ANIMATE. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's loader leaves,
   the sound request's pan on the way (the original's D2). 'sound_third' the sound request's third longword (the
   original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_record' the animation record the animation advance leaves (the original's A0). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void chun::cpu_plain_normal(uint16_t strength, const uint16_t *table, uint32_t table_address, uint8_t near_step, uint8_t far_step, bool light, uint16_t reach, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		chun(p_player).cpu_normal_start(near_step, far_step, light, reach, sound_variant, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The computer's light standing punch (0x0AD4A8): near step 0, far 1, light, reach 0x15. */
void chun::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_plain_normal(strength, chun_cpu_punch_light_table, chun_cpu_punch_light_table_ADDRESS, 0u, 1u, true, 0x15u, 0u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
}

/* CPU_NORMAL_START of the computer's normals (their copies at their own addresses: the light and crouching
   ones, and the medium and heavy standing ones when they do not throw): the substate on CPU_NORMAL_ANIMATE
   (from CPU_NORMAL_START: the original adds 2 or stores 2), the normal's near and far steps, light flag and
   reach kept (in the bytes ram.h names spinning_bird_kick_motion_step, spinning_bird_kick_charge_timer,
   spinning_bird_kick_accel's high byte and cpu_range), its sound, then its animation (cpu_normal_animation).
   'frame_word' the frame word, kept across the voice (the original's D1). 'loader_facing' the loader's facing word,
   kept across the voice (the original's D2). 'anim_loader' the animation loader the new animation leaves (the
   original's A4). */
void chun::cpu_normal_start(uint8_t near_step, uint8_t far_step, bool light, uint16_t reach, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate = CPU_NORMAL_ANIMATE;
	my.spinning_bird_kick_motion_step = near_step;
	my.spinning_bird_kick_charge_timer = far_step;
	if (light)
		my.spinning_bird_kick_accel = (my.spinning_bird_kick_accel & 0xFFu) | 0x100u;
	else
		my.spinning_bird_kick_accel &= 0xFFu;
	my.cpu_range = reach;
	cycles(102);
	sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	anim_loader = cpu_normal_animation(frame_word, loader_facing, third, anim_record);
}

/* The computer's medium standing punch by its substate (0x0AD4DE). */
void chun::cpu_punch_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_punch_medium_or_heavy(strength, chun_cpu_punch_medium_table, chun_cpu_punch_medium_table_ADDRESS, 2u, 3u, 0x24u, 1u, THROW_MEDIUM, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
}

/* The computer's heavy standing punch by its substate (0x0AD55A). */
void chun::cpu_punch_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_punch_medium_or_heavy(strength, chun_cpu_punch_heavy_table, chun_cpu_punch_heavy_table_ADDRESS, 4u, 5u, 0x29u, 2u, THROW_HEAVY, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
}

/* The computer's medium or heavy standing punch (their tables' copies at their own addresses) by its
   substate: the start (the punch, or the throw), the punch's animation, or the throw's steps. 'frame_word' the frame
   word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void chun::cpu_punch_medium_or_heavy(uint16_t strength, const uint16_t *table, uint32_t table_address, uint8_t near_step, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		chun(p_player).cpu_punch_or_throw_start(near_step, far_step, reach, sound_variant, throw_action_step, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_START:
		anim_loader = chun(p_player).cpu_throw_start(frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		chun(p_player).cpu_throw_hit(frame_word, loader_facing, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_THROW_WAIT:
		cpu_throw_wait(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_RECOVER:
		cpu_throw_recover(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* CPU_NORMAL_START of the computer's medium and heavy standing punches: when it tries a throw within 0x23
   and it takes (throw_attempt_grounded), the throw (CPU_THROW_START, facing as saved, the throw's step and
   animation, group 0x40, with its sound 0x6C, 0x142 for the second player); otherwise the punch
   (cpu_normal_start). 'frame_word' the frame word, then the throw voice's sound word (the original's D1).
   'loader_facing' the loader's facing word, handed to the throw and the animation (the original's D2). 'anim_record'
   the animation record, handed to the throw and the animation (the original's A0). 'anim_loader' the animation
   loader the new animation leaves (the original's A4). */
void chun::cpu_punch_or_throw_start(uint8_t near_step, uint8_t far_step, uint16_t reach, uint8_t sound_variant, uint8_t throw_action_step, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try != 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles((player->x_gap > 0x23u) ? 26 : 24);
		if (player->x_gap <= 0x23u)
		{
			uint32_t throw_move = 0u;
			bool zero = false;
			cycles(22);
			throw_attempt_grounded(throw_move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				player->substate = CPU_THROW_START;
				player->facing = player->facing_saved;
				player->action_step = throw_action_step;
				uint32_t anim_index = throw_action_step;
				uint32_t anim_group = 0x40u;
				bool negative = false;
				cycles(86);
				set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
				frame_word = 0x142006Cu;
				cycles(22);
				sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
				return;
			}
		}
	}
	cpu_normal_start(near_step, far_step, false, reach, sound_variant, frame_word, loader_facing, third, anim_record, anim_loader);
}

/* CPU_THROW_START: steps on with the throw's animation (group 0x40) at its step. 'group_word' the animation group
   0x40, handed back (the original's D1). */
uint32_t chun::cpu_throw_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* CPU_THROW_HIT: advances the animation; at its sign steps on with the throw's hit (reaction 0xC, 0xD for
   either throw: the original sets 0xD on both paths). 'hit_class' the hit reaction's minor class (the original's
   D2). 'anim_record' the animation record the step leaves (the original's A0). */
void chun::cpu_throw_hit(uint32_t &p_facing_latch, uint32_t &hit_class, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(18);
	anim::advance(player, p_facing_latch, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame >= 0 ? 22 : 20);
	if ((int8_t)frame < 0)
	{
		player->substate += 2u;
		uint8_t hit_reaction_major = 0xCu;
		hit_class = 0xDu;
		cycles((player->action_step == THROW_MEDIUM) ? 50 : 48);
		if (player->action_step != THROW_MEDIUM)
		{
			hit_class = 0xDu;
			cycles(4);
		}
		set_low_byte(p_facing_latch, player->facing);
		player->facing_latch = p_facing_latch;
		cycles(34);
		hit_apply(hit_reaction_major, p_facing_latch, hit_class, damage, anim_record, effect_object);
		return;
	}
	cycles(16);
}

/* The computer's attack over: the AI's attack and projectile request cleared, to the computer's neutral
   stand. */
uint32_t chun::cpu_attack_end(uint32_t &push_flags, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t push_amount = 0;
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	return push_amount;
}

/* CPU_THROW_WAIT: advances the animation, the attack over at its end; once the hit is applied steps on with
   five frames less of the animation's frame (one at least). 'frame_word' the frame word the animation step leaves
   (the original's D1). 'anim_record' the animation record the step leaves (the original's A0). */
void chun::cpu_throw_wait(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		push_amount = cpu_attack_end(frame_word, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	opponent_hit_cornered(player, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		uint16_t frames_left = (uint16_t)(player->anim_frames_left - 5u);
		cycles((int16_t)frames_left >= 1 ? 50 : 48);
		if ((int16_t)frames_left < 1)
		{
			frames_left = 1u;
			cycles(4);
		}
		player->anim_frames_left = frames_left;
		cycles(12);
	}
	cycles(16);
}

/* CPU_THROW_RECOVER: advances the animation, the attack over at its end. 'frame_word' the frame word the animation
   step leaves (the original's D1). 'anim_record' the animation record the step leaves (the original's A0). */
void chun::cpu_throw_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	cycles(10);
	p_player = player;
	push_amount = cpu_attack_end(frame_word, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's standing kick by its strength (0x0AD64C). 'frame_word' the strength's jump-table offset, then the
   frame word the normal leaves (the original's D1). */
void chun::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, chun_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_kick_light(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's light standing kick (0x0AD65E): near step 0, far 1, light, reach 0x24. */
void chun::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_plain_normal(strength, chun_cpu_kick_light_table, chun_cpu_kick_light_table_ADDRESS, 0u, 1u, true, 0x24u, 0u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
}

/* The computer's medium standing kick by its substate (0x0AD698): the start, the kick's animation, or the
   hop kick's steps. 'frame_word' the substate's jump-table offset, then the frame word the normal leaves (the
   original's D1). */
void chun::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		chun(p_player).cpu_kick_medium_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_HOP_START:
		anim_loader = chun(p_player).cpu_hop_start(frame_word, loader_facing, anim_record);
		return;
	case CPU_HOP_TAKEOFF:
		chun(p_player).cpu_hop_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_HOP_LAND:
		cpu_hop_land(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* CPU_NORMAL_START of the computer's medium standing kick: the hop kick (CPU_HOP_START, HOP_KICK), with the
   AI's attack set up or a throw tried within 0x29; otherwise the kick (near step 2, far 3, reach 0x29). 'frame_word'
   the frame word, kept across the voice (the original's D1). 'loader_facing' the loader's facing word, kept across
   the voice (the original's D2). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::cpu_kick_medium_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate = CPU_HOP_START;
	player->action_step = HOP_KICK;
	cycles((player->ai_attack_setup != 0u) ? 54 : 52);
	if (player->ai_attack_setup != 0u)
	{
		cycles(16);
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles((player->x_gap < 0x29u) ? 26 : 24);
		if (player->x_gap < 0x29u)
		{
			cycles(16);
			return;
		}
	}
	cpu_normal_start(2u, 3u, false, 0x29u, 1u, frame_word, loader_facing, third, anim_record, anim_loader);
}

/* CPU_HOP_START: steps on with the hop's animation (group 0x46) at its step. 'group_word' the animation group 0x46,
   handed back (the original's D1). */
uint32_t chun::cpu_hop_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x46u;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* CPU_HOP_TAKEOFF: advances the animation; at its marked frame steps on and hops (as kick_hop_takeoff),
   with sound variant 1. 'loader_facing' the loader's facing word, kept across the voice (the original's D2). 'third'
   the sound request's third value (the original's D3). 'anim_loader' the animation loader, kept across the voice
   (the original's A4). */
void chun::cpu_hop_takeoff(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->vel_x = 0x180;
		player->vel_y = 0x780;
		player->accel_x = 0;
		player->accel_y = 0x68;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
		player->air_state = 1u;
		player->pos_y += 0x10u;
		const uint8_t sound_variant = 1u;
		cycles(62);
		sound_req_variant(sound_variant, player, frame_slot, loader_facing, third, anim_loader);
	}
	cycles(16);
}

/* CPU_HOP_LAND: friction; on the floor, on the ground with the landing's sound pair, the attack over; in the
   air the animation advances. 'frame_word' the ground gap and frame word, kept across the landing sound (the
   original's D1). 'loader_facing' the loader's facing word, handed to the sound and the attack's end (the original's
   D2). 'third' the sound request's third value (the original's D3). 'anim_record' the animation record the step
   leaves (the original's A0). 'anim_loader' the animation loader, handed to the sound and the attack's end (the
   original's A4). */
void chun::cpu_hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, scratch = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	cycles(34);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	p_player = player;
	loader_facing = cpu_attack_end(frame_word, third, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's heavy standing kick by its substate (0x0AD766): the start, the kick's animation, or the
   flip kick's steps. 'frame_word' the substate's jump-table offset, then the frame word the normal leaves (the
   original's D1). */
void chun::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		chun(p_player).cpu_kick_heavy_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_FLIP_START:
		chun(p_player).cpu_flip_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_FLIP_LAND:
		cpu_flip_land(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* CPU_NORMAL_START of the computer's heavy standing kick: the flip kick (CPU_FLIP_START, FLIP_KICK, with
   sound variant 2), with the AI's attack set up or a throw tried within 0x29; otherwise the kick (near step
   4, far 5, reach 0x38). 'frame_word' the frame word, kept across the voice (the original's D1). 'loader_facing' the
   loader's facing word, kept across the voice (the original's D2). 'anim_loader' the animation loader the new
   animation leaves (the original's A4). */
void chun::cpu_kick_heavy_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t sound_variant = 2u;

	player->substate = CPU_FLIP_START;
	player->action_step = FLIP_KICK;
	cycles((player->ai_attack_setup != 0u) ? 54 : 52);
	if (player->ai_attack_setup != 0u)
	{
		cycles(14);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles((player->x_gap < 0x29u) ? 26 : 24);
		if (player->x_gap < 0x29u)
		{
			cycles(14);
			sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cpu_normal_start(4u, 5u, false, 0x38u, sound_variant, frame_word, loader_facing, third, anim_record, anim_loader);
}

/* CPU_FLIP_START: steps on and leaps (as flip_kick_start) with sound variant 2. 'group_word' the frame word, then
   the animation group 0x46 (the original's D1). 'third' the sound request's third value (the original's D3). */
void chun::cpu_flip_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x780;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	const uint8_t sound_variant = 2u;
	cycles(22);
	sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
	player->air_state = 1u;
	player->pos_y += 0x10u;
	uint32_t anim_index = player->action_step;
	set_low_word(group_word, 0x46u);
	cycles(66);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
}

/* CPU_FLIP_LAND: as CPU_HOP_LAND, turned round on landing. 'frame_word' the ground gap and frame word, kept across
   the landing sound (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the
   attack's end (the original's D2). 'third' the sound request's third value (the original's D3). 'anim_record' the
   animation record the step leaves (the original's A0). 'anim_loader' the animation loader, handed to the sound and
   the attack's end (the original's A4). */
void chun::cpu_flip_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, scratch = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	player->facing ^= 1u;
	cycles(54);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	cycles(10);
	p_player = player;
	loader_facing = cpu_attack_end(frame_word, third, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's crouching normal by the action phase (0x0AD82A). 'frame_word' the phase's jump-table offset, then
   the frame word the normal leaves (the original's D1). */
void chun::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, chun_cpu_crouch_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_crouch_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_crouch_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching punch by its strength (0x0AD83A): near and far steps the strength, no light
   flag, no reach. 'frame_word' the strength's jump-table offset, then the frame word the normal leaves (the
   original's D1). */
void chun::cpu_crouch_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, chun_cpu_crouch_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_plain_normal(strength, chun_cpu_punch_medium_or_heavy_table, chun_cpu_punch_medium_or_heavy_table_ADDRESS, 0u, 0u, false, 0u, 0u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_plain_normal(strength, chun_cpu_plain_normal_table, chun_cpu_plain_normal_table_ADDRESS, 1u, 1u, false, 0u, 1u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_plain_normal(strength, chun_cpu_crouch_punch_heavy_table, chun_cpu_crouch_punch_heavy_table_ADDRESS, 2u, 2u, false, 0u, 2u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching kick by its strength (0x0AD8EE): as the punch's, the light one with the light
   flag. 'frame_word' the strength's jump-table offset, then the frame word the normal leaves (the original's D1). */
void chun::cpu_crouch_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, chun_cpu_crouch_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_plain_normal(strength, chun_cpu_crouch_kick_light_table, chun_cpu_crouch_kick_light_table_ADDRESS, 0u, 0u, true, 0u, 0u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_plain_normal(strength, chun_cpu_crouch_kick_medium_table, chun_cpu_crouch_kick_medium_table_ADDRESS, 1u, 1u, false, 0u, 1u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_plain_normal(strength, chun_cpu_crouch_kick_heavy_table, chun_cpu_crouch_kick_heavy_table_ADDRESS, 2u, 2u, false, 0u, 2u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's jumping normal: with a throw tried, the air throw by its substate (0x0ADA54); with a hit of
   the head stomp, the bounce (as head_stomp's, the AI's attack put off, turning her speed and acceleration
   round both when she was not moving); otherwise friction and the animation until the floor, where the
   attack ends (cpu_neutral_jump_plain). 'frame_word' the substate's jump-table offset or ground gap, then the frame
   word left (the original's D1). 'anim_record' the animation record the steps leave (the original's A0). */
void chun::cpu_jump(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((player->throw_try != 0u) ? 22 : 24);
	if (player->throw_try != 0u)
	{
		const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | player->substate);
		set_low_word(frame_word, chun_cpu_jump_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case CPU_AIR_THROW_START:
			chun(player).cpu_air_throw_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
			p_player = player;
			return;
		case CPU_AIR_THROW_FALL:
			chun(player).cpu_air_throw_fall(frame_word, loader_facing, overlap_flag, anim_record, anim_loader);
			p_player = player;
			return;
		case CPU_AIR_THROW_RECOVER:
			p_player = player;
			cpu_air_throw_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(chun_cpu_jump_table_ADDRESS + (int16_t)frame_word);
		}
	}
	cycles((player->chun.hit_landed != 0u) ? 22 : 20);
	if (player->chun.hit_landed != 0u)
	{
		player->state = PLAYER_JUMPING;
		player->substate = 2u;
		player->state_variant = 0u;
		player->ai_attack_delay = 0x23u;
		player->ai_attack_go = 0u;
		player->attack_flag = 0u;
		const uint16_t vel_x = (uint16_t)player->vel_x;
		player->vel_x = 0x400;
		player->vel_y = 0x600;
		player->accel_x = 5;
		player->accel_y = 0x48;
		cycles(190);
		const bool in_middle = chun(player).screen_middle_check();
		cycles((!in_middle) ? 10 : 8);
		if (!in_middle)
		{
			cycles(16);
			return;
		}
		cycles((vel_x == 0u) ? 14 : 12);
		if (vel_x == 0u)
		{
			cycles((player->facing != FACING_LEFT) ? 22 : 20);
			if (player->facing != FACING_LEFT)
			{
				cycles(16);
				return;
			}
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(48);
			return;
		}
		cycles((int16_t)vel_x >= 0 ? 10 : 8);
		if ((int16_t)vel_x >= 0)
		{
			cycles(16);
			return;
		}
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
		cycles(16);
		return;
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool zero = false;
		uint32_t ignored = 0, scratch = 0;
		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->ai_defense_flag = 0u;
			cycles(26);
			player->ai_attack_active = 0u;
			player->ai_projectile_request = 0u;
			cycles(44);
			p_player = player;
			cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* CPU_AIR_THROW_START: steps on, 12 frames of hit freeze, facing as saved, the throw's animation (group 0x48,
   6) and its sound (0x6C, 0x142 for the second player). 'sound_id' the throw voice's sound word (the original's D1).
   'loader_facing' the loader's facing word, handed to the animation and the sound (the original's D2). 'anim_loader'
   the animation loader the new animation leaves (the original's A4). */
void chun::cpu_air_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	player->facing = player->facing_saved;
	uint32_t anim_group = 0x48u;
	uint32_t anim_index = 6u;
	bool negative = false;
	cycles(82);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x142006Cu;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* CPU_AIR_THROW_FALL: as air_throw_fall, letting the opponent go into PLAYER_JUMPING's substate 8 (reaction
   8, 0xE) with the AI's attack cleared. 'frame_word' the ground gap and frame word, then the facing latched for the
   hit (the original's D1). 'loader_facing' the loader's facing word, its low byte left with the hit class (the
   original's D2). 'anim_record' the animation record, handed to the animation and the hit (the original's A0).
   'anim_loader' the animation loader, handed to the animation and the hit (the original's A4). */
void chun::cpu_air_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing_latch = frame_word;

	cycles(18);
	apply_friction(player);
	const bool rising = (int16_t)player->vel_y >= 0;
	cycles(rising ? 22 : 20);
	if (!rising)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, facing_latch, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate += 2u;
			uint32_t anim_index = 8u;
			set_low_word(facing_latch, 0x48u);
			bool negative = false;
			cycles(46);
			set_animation(player, anim_index, facing_latch, loader_facing, anim_record, anim_loader, negative);
			set_low_byte(facing_latch, player->facing);
			set_low_byte(loader_facing, 0xEu);
			player->facing_latch = facing_latch;
			cycles(46);
			hit_apply(0xCu, facing_latch, loader_facing, damage, anim_record, anim_loader);
			frame_word = facing_latch;
			return;
		}
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame < 0 ? 22 : 20);
	if ((int8_t)frame >= 0)
	{
		cycles(10);
		anim::advance(player, facing_latch, anim_record);
		frame_word = facing_latch;
		return;
	}
	player->state = PLAYER_JUMPING;
	player->substate = 8u;
	player->state_variant = 0u;
	player->attack_flag = 0u;
	player->ai_attack_active = 0u;
	player->ai_attack_go = 0u;
	set_low_byte(facing_latch, player->facing);
	set_low_byte(loader_facing, 0xEu);
	player->facing_latch = facing_latch;
	cycles(142);
	hit_apply(8u, facing_latch, loader_facing, damage, anim_record, anim_loader);
	frame_word = facing_latch;
}

/* CPU_AIR_THROW_RECOVER: the animation advances; at its end the AI's attack cleared and the attack over
   (cpu_neutral_jump_plain). 'frame_word' the frame word the animation step leaves (the original's D1). 'anim_record'
   the animation record the step leaves (the original's A0). */
void chun::cpu_air_throw_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		player->ai_attack_go = 0u;
		player->ai_defense_flag = 0u;
		cycles(42);
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* CPU_NORMAL_ANIMATE: at the animation's end a neutral pick (chun_cpu_neutral_pick); a light normal (the
   light flag, spinning_bird_kick_accel's high byte) on a frame that allows it, when the AI's projectile
   gate and the stand checks let it, chains into itself again (its sound and cpu_normal_animation), or when
   the stand checks do not, the computer's neutral pose takes over; otherwise the animation advances. 'loader_facing'
   the loader's facing word, passed through (the original's D2). 'anim_record' the animation record the steps leave
   (the original's A0). */
void chun::cpu_normal_animate(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		chun_cpu_neutral_pick(frame_slot, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	const uint8_t light = (uint8_t)(p_player->chun.spinning_bird_kick_accel >> 8u);
	cycles((light == 0u) ? 22 : 20);
	if (light == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_slot, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(20);
	player_methods(p_player).cpu_stand_checks(ignored, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_slot, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint16_t sound_variant = p_player->action_anim_sel >> 1;
	cycles(38);
	sound_req_variant((uint8_t)sound_variant, p_player, frame_slot, loader_facing, third, anim_loader);
	cycles(10);
	anim_loader = chun(p_player).cpu_normal_animation(frame_slot, loader_facing, third, anim_record);
}

/* The computer's normal's animation: its near step, or its far one at its reach or beyond; the animation of
   the action's mode and phase (group from player_action_step_anim_sound_data) at that step, and a standing
   normal whose mode, phase and step add up to 6 (the heavy standing kick's far step) her sound 0x6B (0x141
   for the second player). 'group_word' the animation group, then the voice's sound word (the original's D1).
   'loader_facing' the loader's facing word, handed to the animation and the sound (the original's D2). Hands back
   the animation loader the new animation leaves (the original's A4). */
uint32_t chun::cpu_normal_animation(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->action_step = my.spinning_bird_kick_motion_step;
	const uint16_t x_gap = player->x_gap;
	const uint16_t reach = my.cpu_range;
	cycles((x_gap < reach) ? 54 : 52);
	if (reach <= x_gap)
	{
		player->action_step = my.spinning_bird_kick_charge_timer;
		cycles(20);
	}
	cycles(10);
	const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	set_low_word(group_word, player_action_step_anim_sound_data[(uint8_t)(mode_x2 + player->action_phase) / 2u]);
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(76);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	const uint8_t sum = (uint8_t)(player->action_mode + player->action_phase + player->action_step);
	cycles((player->action_mode != ACTION_STAND) ? 62 : 60);
	if (player->action_mode == ACTION_STAND)
	{
		cycles((sum != 6u) ? 18 : 16);
		if (sum == 6u)
		{
			group_word = 0x141006Bu;
			cycles(22);
			sound_req_player_saved(player, group_word, loader_facing, third, anim_loader);
			return anim_loader;
		}
	}
	cycles(16);
	return anim_loader;
}

/* The computer's Senretsukyaku by its substate (0x0ADBF2): the player's steps (faster: 0x600, friction 0x60)
   with its own recovery. 'frame_word' the substate's jump-table offset, then the frame word the move leaves (the
   original's D1). 'loader_facing' the loader's facing word, passed through (the original's D2). 'anim_loader' the
   animation loader, passed through (the original's A4). */
void chun::cpu_senretsu_kyaku(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_senretsu_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SENRETSU_START:
		chun(p_player).senretsu_kyaku_start(0x600, 0x60, (uint8_t)substate, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SENRETSU_FREEZE:
		chun(p_player).senretsu_kyaku_unfreeze();
		return;
	case SENRETSU_SLIDE:
		chun(p_player).senretsu_kyaku_slide(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SENRETSU_RECOVER:
		cpu_senretsu_kyaku_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_senretsu_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's SENRETSU_RECOVER: slows the slide; the animation advances, a neutral pick at its end.
   'loader_facing' the loader's facing word, cleared for the neutral pick (the original's D2). */
void chun::cpu_senretsu_kyaku_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	player_slide_decelerate(p_player);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	chun_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Up Kicks by their substate (0x0ADCC8): the player's steps, with its own start and
   recovery. 'frame_word' the substate's jump-table offset, then the frame word the move leaves (the original's D1).
   'loader_facing' the loader's facing word, passed through (the original's D2). */
void chun::cpu_up_kicks(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_up_kicks_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case UP_KICKS_START:
		chun(p_player).cpu_up_kicks_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case UP_KICKS_TAKEOFF:
		chun(p_player).up_kicks_takeoff(true, frame_word, anim_record);
		return;
	case UP_KICKS_RISE:
		chun(p_player).up_kicks_rise(true, frame_word, anim_record);
		return;
	case UP_KICKS_LAND:
		chun(p_player).up_kicks_land(true, frame_word, anim_record);
		return;
	case UP_KICKS_RECOVER:
		cpu_up_kicks_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_up_kicks_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's UP_KICKS_START: as the player's, with 8 into the super meter first and the strength the
   action's (0x0ADD38's tables). 'group_word' the restored frame word, then the animation group 0x62 (the original's
   D1). 'loader_facing' the loader's facing word, kept across the sound (the original's D2). 'third' the sound
   request's third value (the original's D3). 'anim_loader' the animation loader the new animation leaves (the
   original's A4). */
void chun::cpu_up_kicks_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t meter_amount = 8u;
	cycles(38);
	super_meter_add(meter_amount);
	cycles(18);
	sound_req_save(group_word, loader_facing, third, 0u, anim_loader);
	uint16_t sound_id = 0x6Bu;
	cycles((player->index == PLAYER_1) ? 30 : 28);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x141u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	uint32_t sound_third = 0x1800054u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, sound_third, anim_loader);
	cycles(18);
	uint32_t restored_word = 0, ignored = 0, ignored_2 = 0;
	sound_request_restore(restored_word, loader_facing, sound_third, ignored, ignored_2);
	const uint32_t strength_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = chun_cpu_up_kicks_start_data[strength_x4 / 2u];
	player->accel_x = chun_cpu_phase_8_start_accel_x[strength_x4 / 2u];
	player->vel_y = chun_cpu_phase_8_start_vel_y[strength_x4 / 2u];
	player->accel_y = chun_cpu_phase_8_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = (uint8_t)strength_x4 >> 3;
	set_low_word(restored_word, 0x62u);
	bool negative = false;
	cycles(144);
	group_word = restored_word;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	third = sound_third;
}

/* The computer's UP_KICKS_RECOVER: the animation advances, a neutral pick at its end. 'loader_facing' the loader's
   facing word, cleared for the neutral pick (the original's D2). */
void chun::cpu_up_kicks_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	chun_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's KIKOKEN_START (chun_cpu_kikoken's entry 0, 0x0ADDFE): steps on, 5 into the super meter, the
   throw's animation (group 0x5E) by the strength from its start. 'group_word' the animation group 0x5E, handed back
   (the original's D1). */
uint32_t chun::cpu_kikoken_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	const uint8_t meter_amount = 5u;
	cycles(38);
	super_meter_add(meter_amount);
	const uint8_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x5Eu;
	cycles(38);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's KIKOKEN_THROW (chun_cpu_kikoken's entry 2): kikoken_throw, the fireball's variant the
   action's strength. 'frame_word' the frame word, kept across the projectile's sound (the original's D1).
   'loader_facing' the loader's facing word, kept across the projectile's sound (the original's D2). 'third' the
   sound request's third value (the original's D3). 'anim_record' the animation record the steps leave (the
   original's A0). 'anim_loader' the animation loader, passed through untouched (the original's A4). */
void chun::cpu_kikoken_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	kikoken_throw(true, frame_word, loader_facing, third, anim_record, p_object);
}

/* The computer's KIKOKEN_RECOVER (chun_cpu_kikoken's entry 4): counts the recovery down; at its end a neutral
   pick, and the animation advances either way (after the pick too: the original's). 'loader_facing' the loader's
   facing word, handed to the neutral pick (the original's D2). */
void chun::cpu_kikoken_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t left = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		cycles(18);
		chun_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_player = player;
}

/* The computer's Spinning Bird Kick by its substate (0x0ADEB6): the player's steps with its own spin's
   bytes. 'frame_word' the substate's jump-table offset, then the frame word the move leaves (the original's D1). */
void chun::cpu_spinning_bird_kick(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_spinning_bird_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case BIRD_START:
		chun(p_player).cpu_bird_start(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BIRD_LEAP:
		chun(p_player).cpu_bird_leap(frame_word, anim_record);
		return;
	case BIRD_SPIN_START:
		kept_pointer = chun(p_player).bird_spin_start(true, frame_word, sound_pan, third, anim_record);
		return;
	case BIRD_SPIN_RISE:
		chun(p_player).bird_spin_rise(true, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BIRD_SPIN:
		chun(p_player).cpu_bird_spin(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BIRD_SPIN_DOWN:
		chun(p_player).cpu_bird_spin_down(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BIRD_LANDED:
		chun(p_player).bird_landed(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case BIRD_RECOVER:
		player_stand_request_check_b(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(chun_cpu_spinning_bird_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's BIRD_START: steps on, 8 into the super meter, her shout (0x6A, 0x140 for the second player,
   panned by her facing), and the leap's animation (group 0x52) by the action's strength, kept as the move's
   strength. 'group_word' the restored frame word, then the animation group 0x52 (the original's D1). 'loader_facing'
   the loader's facing word, kept across the sound (the original's D2). 'third' the sound request's third value (the
   original's D3). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::cpu_bird_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t meter_amount = 8u;
	cycles(38);
	super_meter_add(meter_amount);
	cycles(18);
	sound_req_save(group_word, loader_facing, third, 0u, anim_loader);
	uint16_t sound_id = 0x6Au;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x140u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	uint32_t sound_third = 0x1D0004Eu;
	cycles(30);
	sound_req_post(sound_id, sound_pan, sound_third, anim_loader);
	cycles(18);
	uint32_t restored_word = 0, ignored = 0, ignored_2 = 0;
	sound_request_restore(restored_word, loader_facing, sound_third, ignored, ignored_2);
	uint32_t strength = player->action_anim_sel >> 1;
	my.spinning_bird_kick_strength = strength;
	set_low_word(restored_word, 0x52u);
	bool negative = false;
	cycles(50);
	group_word = restored_word;
	set_animation(player, strength, group_word, loader_facing, anim_record, anim_loader, negative);
	third = sound_third;
}

/* The computer's BIRD_LEAP: as the player's, the spin's speed, slowing and frame count from 0x0ADF72's tables
   (in cpu_spin_speed, spinning_bird_kick_duration, and the frame and its count's word). 'frame_word' the frame word
   the animation's advance leaves (kept through the difficulty event) (the original's D1). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void chun::cpu_bird_leap(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		my.spinning_bird_kick_speed_limit &= 0xFF00u;
		const uint16_t strength_x2 = (uint16_t)((int8_t)my.spinning_bird_kick_strength * 2u);
		my.cpu_spin_speed = chun_cpu_spinning_bird_kick_launch_cpu_spin_speed[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_duration = chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_duration[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_speed = my.cpu_spin_speed;
		const uint32_t spin_length = chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_frame_timer_halfword[(int16_t)strength_x2 / 2];
		my.spinning_bird_kick_frame_timer = (uint8_t)(spin_length >> 8u);
		my.spinning_bird_kick_frame = (uint8_t)spin_length;
		player->vel_y = 0x400;
		player->accel_y = 0x60;
		player->vel_x = 0x380;
		player->accel_x = 0;
		cycles(220);
		difficulty_event(ignored, frame_word, anim_record);
		player->air_state = 1u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's spin frame: its count from special_id (cpu_spin_speed's high byte) into
   spinning_bird_kick_speed_limit's high byte, its animation (by the strength's group, 0x0ADFB2's table) at
   the spin's frame (speed_limit's low byte), its sound on a marked frame, and friction. 'group_word' the spin's
   animation group (the original's D1). 'third' the sound request's third value (the original's D3). */
uint32_t chun::cpu_spin_frame_set(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	my.spinning_bird_kick_speed_limit = (my.spinning_bird_kick_speed_limit & 0xFFu) | ((my.special_id & 0xFFu) << 8u);
	set_low_word(group_word, chun_cpu_spin_frame_set_data[my.spinning_bird_kick_strength]);
	uint32_t anim_index = (uint8_t)my.spinning_bird_kick_speed_limit;
	bool negative = false;
	cycles(84);
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		const uint8_t sound_variant = 2u;
		cycles(22);
		sound_req_variant(sound_variant, player, group_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	apply_friction(player);
	return anim_loader;
}

/* The computer's spin_step: its frame's count (speed_limit's high byte) down, then the next of 8 frames
   (speed_limit's low byte), cpu_spin_speed less spinning_bird_kick_duration, the substate on below 0x100.
   'frame_word' the frame word the spin frame leaves (the original's D1). 'third' the sound request's third value
   (the original's D3). */
void chun::cpu_spin_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t left = (uint8_t)(my.spinning_bird_kick_speed_limit >> 8u);
	my.spinning_bird_kick_speed_limit = (my.spinning_bird_kick_speed_limit & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_speed_limit = (my.spinning_bird_kick_speed_limit & 0xFF00u) | ((uint8_t)my.spinning_bird_kick_speed_limit + 1u & 0xFFu);
	my.spinning_bird_kick_speed_limit &= 0xFF07u;
	my.cpu_spin_speed -= my.spinning_bird_kick_duration;
	const uint16_t speed = my.cpu_spin_speed;
	cycles((speed >= 0x100u) ? 94 : 96);
	if (speed < 0x100u)
	{
		player->substate += 2u;
		my.cpu_spin_speed = 0x100u;
		cycles(42);
	}
	anim_loader = cpu_spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* The computer's BIRD_SPIN: as the player's, its length the frame and count's word. 'frame_word' the frame word the
   spin step leaves (the original's D1). 'third' the sound request's third value (the original's D3). */
void chun::cpu_bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t left = (((uint32_t)my.spinning_bird_kick_frame_timer << 8u) | my.spinning_bird_kick_frame);
	const uint32_t length = left - 1u;
	my.spinning_bird_kick_frame_timer = (uint8_t)(length >> 8u);
	my.spinning_bird_kick_frame = (uint8_t)length;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		player->substate += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xC00u;
		cycles(42);
		apply_friction(player);
		return;
	}
	cycles(18);
	cpu_spin_step(frame_word, loader_facing, third, anim_record, anim_loader);
	player->substate -= 2u;
	cycles(32);
}

/* The computer's BIRD_SPIN_DOWN: as the player's, with its own spin's bytes (cpu_spin_speed up to
   spinning_bird_kick_speed). 'frame_word' the ground gap, then the animation group 0x56 or the spin frame's (the
   original's D1). 'third' the sound request's third value (the original's D3). 'anim_record' the animation record
   the steps leave (the original's A0). */
void chun::cpu_bird_spin_down(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t recovery = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((recovery & 0xFFu) << 8u);
	cycles((int8_t)recovery >= 0 ? 26 : 24);
	if ((int8_t)recovery < 0)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			set_low_word(frame_word, 0x56u);
			uint32_t anim_index = my.spinning_bird_kick_strength;
			bool negative = false;
			cycles(54);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
		player->vel_y = -0x400;
		player->accel_y = -0x60;
		cycles(32);
	}
	const uint8_t left = (uint8_t)(my.spinning_bird_kick_speed_limit >> 8u);
	my.spinning_bird_kick_speed_limit = (my.spinning_bird_kick_speed_limit & 0xFFu) | ((left - 1u & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		apply_friction(player);
		return;
	}
	my.spinning_bird_kick_speed_limit = (my.spinning_bird_kick_speed_limit & 0xFF00u) | ((uint8_t)my.spinning_bird_kick_speed_limit + 1u & 0xFFu);
	my.spinning_bird_kick_speed_limit &= 0xFF07u;
	my.cpu_spin_speed += my.spinning_bird_kick_duration;
	const uint16_t limit = my.spinning_bird_kick_speed;
	const uint16_t speed = my.cpu_spin_speed;
	cycles((speed <= limit) ? 102 : 104);
	if (speed > limit)
	{
		my.cpu_spin_speed = my.spinning_bird_kick_speed;
		cycles(30);
	}
	anim_loader = cpu_spin_frame_set(frame_word, loader_facing, third, anim_record);
}

/* The computer's air Spinning Bird Kick by its substate (0x0AE0A6). 'frame_word' the substate's jump-table offset,
   then the frame word the move leaves (the original's D1). */
void chun::cpu_air_spinning_bird_kick(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_air_spinning_bird_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_BIRD_START:
		chun(p_player).cpu_air_bird_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_BIRD_RISE:
		chun(p_player).cpu_air_bird_rise(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_BIRD_SPIN:
		chun(p_player).cpu_air_bird_spin(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_BIRD_FALL:
		chun(p_player).cpu_air_bird_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_BIRD_RECOVER:
		cpu_air_bird_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_air_spinning_bird_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's AIR_BIRD_START: as the player's, with 8 into the super meter first, the medium strength's
   animation (2). 'frame_word' the start voice's sound word (the original's D1). 'loader_facing' the loader's facing
   word, handed to the animation and the sound (the original's D2). 'third' the sound request's third value (the
   original's D3). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::cpu_air_bird_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint8_t meter_amount = 8u;
	cycles(38);
	super_meter_add(meter_amount);
	uint16_t lift = 0x200u;
	cycles((int16_t)player->vel_y <= 0x600 ? 34 : 32);
	if ((int16_t)player->vel_y > 0x600)
	{
		lift = 0x80u;
		cycles(8);
	}
	player->vel_y += lift;
	uint32_t anim_group = 0x60u;
	uint32_t anim_index = 2u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x140006Au;
	set_low_word(third, 0x80u);
	cycles(30);
	sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's AIR_BIRD_RISE: as the player's, two turns (hyakuretsu_kyaku_motion_step), no difficulty
   event, the speed across kept in hyakuretsu_kyaku_new_buttons, animation 5; landing early turns her round
   (chun_cpu_air_bird_land). 'frame_word' the ground gap, then the animation group 0x60 (the original's D1).
   'anim_record' the animation record the steps leave (the original's A0). */
void chun::cpu_air_bird_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(18);
		apply_friction(player);
		cycles((player->vel_x == 0) ? 22 : 20);
		if (player->vel_x != 0)
		{
			bool above = false;
			cycles(18);
			{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
			cycles((!above) ? 10 : 8);
			if (!above)
			{
				chun_cpu_air_bird_land(frame_word, loader_facing, third, anim_record, anim_loader);
				return;
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	my.hyakuretsu_kyaku_motion_step = 2u;
	my.hyakuretsu_kyaku_new_buttons = 0x380u;
	player->accel_x = 0;
	const uint16_t vel_x = player->vel_x;
	bool negative = vel_x >> 15;
	cycles((vel_x != 0u) ? 86 : 84);
	if (vel_x != 0u)
	{
		cycles((!negative) ? 10 : 8);
		if (negative)
		{
			my.hyakuretsu_kyaku_new_buttons = 0u - my.hyakuretsu_kyaku_new_buttons;
			cycles(16);
		}
	}
	else
	{
		my.hyakuretsu_kyaku_new_buttons = 0x180u;
		cycles((player->facing != FACING_LEFT) ? 38 : 36);
		if (player->facing == FACING_LEFT)
		{
			my.hyakuretsu_kyaku_new_buttons = 0u - my.hyakuretsu_kyaku_new_buttons;
			cycles(26);
		}
	}
	player->vel_x = my.hyakuretsu_kyaku_new_buttons;
	set_low_word(frame_word, 0x60u);
	uint32_t anim_index = 5u;
	cycles(42);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's AIR_BIRD_SPIN: as the player's, its turns counted in hyakuretsu_kyaku_motion_step. 'frame_word' the
   frame word, then the ground gap or the animation group 0x60 (the original's D1). 'anim_record' the animation
   record the steps leave (the original's A0). */
void chun::cpu_air_bird_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		const uint8_t sound_variant = 2u;
		cycles(22);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, third, anim_loader);
		const uint8_t left = my.hyakuretsu_kyaku_motion_step;
		my.hyakuretsu_kyaku_motion_step = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left == 1u)
		{
			player->substate += 2u;
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 6u;
			bool negative = false;
			cycles(38);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			chun_cpu_air_bird_land(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* The computer's AIR_BIRD_FALL: as the player's, the attack flags cleared on landing. 'frame_word' the frame word,
   then the ground gap or the animation group 0x60 (the original's D1). 'loader_facing' the loader's facing word,
   handed to the sound and the animation (the original's D2). 'anim_record' the animation record the steps leave (the
   original's A0). 'anim_loader' the animation loader the new animation leaves (the original's A4). */
void chun::cpu_air_bird_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		cycles(18);
		{ uint32_t clamped = 0, scratch = 0; floor_clamp(player, clamped, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			player->substate += 2u;
			player->vel_x = 0;
			player->vel_y = 0;
			player->accel_x = 0;
			player->accel_y = 0;
			player->air_state = 0u;
			player->attack_flag = 0u;
			player->cpu_attack_flag = 0u;
			player->facing ^= 1u;
			cycles(166);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			set_low_word(frame_word, 0x60u);
			uint32_t anim_index = 8u;
			bool negative = false;
			cycles(26);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(16);
}

/* The computer's AIR_BIRD_RECOVER: the animation advances; at its end the AI's defence and special cleared
   and a neutral pick. 'loader_facing' the loader's facing word, cleared for the neutral pick (the original's D2). */
void chun::cpu_air_bird_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->ai_defense_flag = 0u;
	p_player->cpu_special_active = 0u;
	cycles(42);
	loader_facing = 0u;
	chun_cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Hyakuretsukyaku by its substate (0x0AE21C). 'frame_word' the substate's jump-table offset, then the
   frame word the move leaves (the original's D1). 'third' the third word, passed through (the original's D3). */
void chun::cpu_hyakuretsu_kyaku(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_hyakuretsu_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_RAPID_START:
		anim_loader = chun(p_player).cpu_hyakuretsu_kyaku_start(frame_word, loader_facing, anim_record);
		return;
	case CPU_RAPID_KICKING:
		chun(p_player).cpu_hyakuretsu_kyaku_kicking(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case CPU_RAPID_RECOVER:
		cpu_hyakuretsu_kyaku_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_hyakuretsu_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's RAPID_START: steps on, 5 into the super meter, its kicks counted from cpu_move_variant (into
   cpu_move_variant_copy), cpu_move_operand4 cleared, and the kicks' animation (group 0x58) by the strength.
   'group_word' the animation group 0x58, handed back (the original's D1). */
uint32_t chun::cpu_hyakuretsu_kyaku_start(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	const uint8_t meter_amount = 5u;
	cycles(38);
	super_meter_add(meter_amount);
	my.cpu_move_variant_copy = player->cpu_move_variant;
	player->cpu_move_operand4 = 0u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x58u;
	bool negative = false;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The computer's kicking: the kicks' sound on the animation's sign (0x6B, 0x141 for the second player); the
   kicks counted down (or the round won), then steps on with the recovery's animation (group 0x58, strength +
   3); otherwise the animation advances. 'frame_word' the kick voice's sound word, then the frame word or the group
   0x58 (the original's D1). 'loader_facing' the loader's facing word, handed to the sound and the animation (the
   original's D2). 'anim_record' the animation record the steps leave (the original's A0). 'anim_loader' the
   animation loader the new animation leaves (the original's A4). */
void chun::cpu_hyakuretsu_kyaku_kicking(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		frame_word = 0x141006Bu;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	}
	cycles((round_winner != 0u) ? 22 : 20);
	if (round_winner == 0u)
	{
		const uint8_t left = my.cpu_move_variant_copy;
		my.cpu_move_variant_copy = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left != 1u)
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
	set_low_word(frame_word, 0x58u);
	bool negative = false;
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's RAPID_RECOVER: at the animation's end (its frame's high byte 0x80) the attack over;
   otherwise the animation advances. 'frame_word' the frame word the animation step leaves (the original's D1).
   'loader_facing' the loader's facing word, cleared for the attack's end (the original's D2). 'anim_record' the
   animation record the step leaves (the original's A0). */
void chun::cpu_hyakuretsu_kyaku_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((frame_high == 0x80u) ? 26 : 28);
	if (frame_high == 0x80u)
	{
		loader_facing = 0u;
		loader_facing = cpu_attack_end(frame_word, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}
