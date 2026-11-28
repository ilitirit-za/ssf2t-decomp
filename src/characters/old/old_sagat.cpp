/**
 *    Name:        characters/old/old_sagat.cpp
 *    Description: the old Sagat's code (the earlier versions' roster): his attack checks, the commands of
 *                 his special moves (Tiger Shot, Ground Tiger Shot, Tiger Uppercut, Tiger Knee) and his
 *                 reversals, his normals and throw, and the special moves themselves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Sets the shot's recovery (the timer's high byte) by its strength, from one of his two tables (the other where
   alt_speed_table is set; the tables at 0x0983A6). Hands back the table's address (A0). As sagat::recovery_pick. */
uint32_t old_sagat::recovery_pick(void)
{
	const uint16_t strength = (uint16_t)player->action_anim_sel >> 1;
	uint32_t table = old_sagat_recovery_pick_data_2_ADDRESS;
	cycles((my.alt_speed_table == 0u) ? 54 : 52);
	if (my.alt_speed_table != 0u)
	{
		table = old_sagat_recovery_pick_data_3_ADDRESS;
		cycles(8);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((DATA8(table + strength) & 0xFFu) << 8u);
	cycles(38);
	return table;
}

/* The I bank's attack start: on an attack button's edge, action mode ACTION_STAND and, by the action phase,
   punch_pick (handed the stick as read, curr_input) or kick_pick; the attack counted in attacks_started. p_zero
   set where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry
   (the original's D1). */
void old_sagat::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_sagat_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_sagat_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start: on an attack button's edge, the attack counted in attacks_started, action mode
   ACTION_CROUCH, the chain cleared (chain_allowed), and the step half the animation select, with its sound.
   p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound's
   first word (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the
   sound request (the original's A4). */
void old_sagat::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	/* (the select into the low byte of what attack_edge_decode left in D0, the word halved: bit 8 of D0 goes into
	   the step's top bit) */
	const uint32_t action_step = (uint16_t)((decoded & ~0xFFu) | player->action_anim_sel) >> 1;
	player->action_step = action_step;
	cycles(98);
	sound_req_variant((uint8_t)action_step, player, picked_strength, sound_pan, third, kept_pointer);
	cycles(20);
}

/* The K bank's attack start: on an attack button's edge, the attack counted in attacks_started, action mode
   ACTION_JUMP and its step half the animation select (3 on when moving across), with its sound and animation
   (group 0x52, 0x48 for a kick). p_zero set where there was no edge, else clear; p_negative cleared.
   'picked_strength' the attack's picked strength, the sound's first word, then the animation group (the original's
   D1). 'loader_facing' the sound request's pan, then the animation loader's facing word (the original's D2).
   'third' the sound request's third longword (the original's D3). 'anim_loader' the sound request's kept pointer,
   then the animation loader entry (the original's A4). */
void old_sagat::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(82);
	sound_req_variant(action_step, player, picked_strength, loader_facing, third, anim_loader);
	set_low_word(picked_strength, 0x52u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(picked_strength, 0x48u);
		cycles(8);
	}
	cycles((player->vel_x == 0) ? 22 : 20);
	if (player->vel_x != 0)
	{
		player->action_step += 3u;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, picked_strength, loader_facing, anim_record, anim_loader, p_negative);
	cycles(20);
	p_negative = false;
}

/* The Tiger Shot's fields and constants (special_move): down, down-forward, forward and a punch. */
old_sagat::special_move old_sagat::tiger_shot_move(void)
{
	return { TIGER_SHOT, my.tiger_shot_motion_step, my.tiger_shot_motion_window, my.tiger_shot_strength,
		my.tiger_shot_strength_pending, old_sagat_move_88_move_state_windows, old_sagat_strength_pick_data,
		0x10u, true, true };
}

/* The Ground Tiger Shot's: down, down-forward, forward and a kick (its least windows in
   old_sagat_tiger_knee_strength_pick_4_data, its table despite the name). */
old_sagat::special_move old_sagat::ground_tiger_shot_move(void)
{
	return { GROUND_TIGER_SHOT, my.ground_tiger_shot_motion_step, my.ground_tiger_shot_motion_window,
		my.ground_tiger_shot_strength, my.ground_tiger_shot_strength_pending, old_sagat_motion_8c_windows,
		old_sagat_tiger_knee_strength_pick_4_data, 0x100u, true, true };
}

/* The Tiger Uppercut's: forward, down, down-forward and a punch. */
old_sagat::special_move old_sagat::tiger_uppercut_move(void)
{
	return { TIGER_UPPERCUT, my.tiger_uppercut_motion_step, my.tiger_uppercut_motion_window,
		my.tiger_uppercut_strength, my.tiger_uppercut_strength_pending, old_sagat_tiger_uppercut_motion_windows,
		old_sagat_tiger_uppercut_strength_pick_data, 0x10u, false, false };
}

/* The Tiger Knee's: down, forward, up-forward and a kick. */
old_sagat::special_move old_sagat::tiger_knee_move(void)
{
	return { TIGER_KNEE, my.tiger_knee_motion_step, my.tiger_knee_motion_window, my.tiger_knee_strength,
		my.tiger_knee_strength_pending, old_sagat_move_windows, old_sagat_tiger_knee_strength_pick_data, 0x100u,
		false, true };
}

/* Clears the reversal latch and steps each special move's motion by the input: the Tiger Uppercut's, the Tiger
   Shot's, the Tiger Knee's and the Ground Tiger Shot's (by its step, 0x0A13DE). Hands back D1. 'motion_word' the
   motion word the motions leave: the step's table entry, the random taps or the button tested (the original's
   D1). */
uint32_t old_sagat::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = tiger_uppercut_motion(motion_word);
	cycles(18);
	motion_word = tiger_shot_motion(motion_word);
	cycles(18);
	motion_word = tiger_knee_motion(motion_word);
	cycles(10);

	const special_move move = ground_tiger_shot_move();
	const uint8_t step = move.step;
	set_low_word(motion_word, old_sagat_motion_driver_table[step / 2u]);
	cycles(44);
	uint32_t pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(DOWN, move, motion_word);    /* (rng's D1 left in D1, as the original has it for this motion) */
		return motion_word;
	case MOTION_NEXT:
		motion_next(DOWN_FORWARD, move, motion_word);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, KICKS, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint16_t)pressed);
	default:
		invalid_jump(old_sagat_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* A reversal (char_dispatch_e_reversal_entry's row for the old Sagat): with the reversal flag set, the special
   move the reversal id names goes ahead at the reversal's strength where action_hold_plain says so (0x0A0FC0 the
   table). p_zero clear where it went ahead, else set, and D0 0. 'committed' 1 once a move is committed, 0 when none
   went ahead (the original's D0). 'scratch' the hold test's answer, then the special's jump offset (the original's
   D1). 'strength_table' left at the computer strength table by the difficulty event (the original's A0). */
void old_sagat::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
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
	my.special_id = player->reversal_id;
	scratch = old_sagat_reversal_entry_e_table[my.special_id / 2u];
	cycles(64);
	switch (my.special_id)
	{
	case TIGER_KNEE:
		reversal_commit(tiger_knee_move(), committed, scratch, strength_table, p_zero);
		break;
	case TIGER_UPPERCUT:
		reversal_commit(tiger_uppercut_move(), committed, scratch, strength_table, p_zero);
		break;
	case TIGER_SHOT:
		reversal_commit(tiger_shot_move(), committed, scratch, strength_table, p_zero);
		break;
	case GROUND_TIGER_SHOT:
		reversal_commit(ground_tiger_shot_move(), committed, scratch, strength_table, p_zero);
		break;
	default:
		invalid_jump(old_sagat_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* Steps the Tiger Knee's motion by its step (0x0A0FD6). Hands back D1. 'motion_word' the motion's working word: the
   step's table entry, then the button tested (the original's D1). */
uint32_t old_sagat::tiger_knee_motion(uint32_t motion_word)
{
	const special_move move = tiger_knee_move();
	const uint8_t step = move.step;
	set_low_word(motion_word, old_sagat_tiger_knee_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(DOWN, move, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_next(FORWARD, move, ignored);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(UP_FORWARD, KICKS, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint16_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(KICKS, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint16_t)pressed);
	default:
		invalid_jump(old_sagat_tiger_knee_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Steps the Tiger Uppercut's motion by its step (0x0A112E). Hands back D1. 'motion_word' the motion's working word:
   the step's table entry, then the button tested (the original's D1). */
uint32_t old_sagat::tiger_uppercut_motion(uint32_t motion_word)
{
	const special_move move = tiger_uppercut_move();
	const uint8_t step = move.step;
	set_low_word(motion_word, old_sagat_tiger_uppercut_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(FORWARD, move, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_next(DOWN, move, ignored);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(DOWN_FORWARD, PUNCHES, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint8_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(PUNCHES, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint8_t)pressed);
	default:
		invalid_jump(old_sagat_tiger_uppercut_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Steps the Tiger Shot's motion by its step (0x0A1280). Hands back D1. 'motion_word' the motion's working word: the
   step's table entry, then the button tested (the original's D1). */
uint32_t old_sagat::tiger_shot_motion(uint32_t motion_word)
{
	const special_move move = tiger_shot_move();
	const uint8_t step = move.step;
	set_low_word(motion_word, old_sagat_tiger_shot_motion_table[step / 2u]);
	cycles(44);
	uint32_t ignored = 0, pressed = 0;
	switch (step)
	{
	case MOTION_START:
		motion_start(DOWN, move, ignored);
		return motion_word;
	case MOTION_NEXT:
		motion_next(DOWN_FORWARD, move, ignored);
		return motion_word;
	case MOTION_LAST:
		if (!motion_last(FORWARD, PUNCHES, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint8_t)pressed);
	case MOTION_BUTTON:
		if (!motion_button(PUNCHES, move, motion_word, pressed))
			return motion_word;
		return strength_pick(move, (uint8_t)pressed);
	default:
		invalid_jump(old_sagat_tiger_shot_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Counts a motion's window down a frame: when it runs out (it was 1), the motion starts over (its step 0) and this
   hands back true. */
bool old_sagat::motion_window_out(uint8_t &step, uint8_t &window)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
		return false;
	step = 0u;
	cycles(32);
	return true;
}

/* A window for a motion's next step, at random from windows (one of 0x20). 'rng_taps' the taps word rng leaves
   (the original's D1). */
uint8_t old_sagat::random_window(const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	return windows[random & 0x1Fu];
}

/* A special move's first motion step (the four share it): with the stick at direction, moves on and opens a
   random window for the next; else the motion starts over. 'rng_taps' the taps word rng leaves (the original's
   D1). */
void old_sagat::motion_start(uint8_t direction, const special_move &move, uint32_t &rng_taps)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		move.step = 0u;
		cycles(32);
		return;
	}
	move.step += 2u;
	cycles(26);
	move.window = random_window(move.windows, rng_taps);
	cycles(46);
}

/* Its second: within the window (else the motion starts over), with the stick at direction moves on and
   opens a random window for the next. 'rng_taps' the taps word rng leaves (the original's D1). */
void old_sagat::motion_next(uint8_t direction, const special_move &move, uint32_t &rng_taps)
{
	if (motion_window_out(move.step, move.window))
		return;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return;
	}
	move.step += 2u;
	cycles(26);
	move.window = random_window(move.windows, rng_taps);
	cycles(46);
}

/* Its third: within the window, with the stick at direction moves on to the button with 0xC frames; and
   with one of buttons pressed (or else released) this frame, in p_pressed, hands back true: the strength pick
   follows. 'button_word' the buttons tested, in its low word (the original's D1). */
bool old_sagat::motion_last(uint8_t direction, uint16_t buttons, const special_move &move, uint32_t &button_word, uint32_t &p_pressed)
{
	if (motion_window_out(move.step, move.window))
		return false;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return false;
	}
	move.step += 2u;
	move.window = 0xCu;
	bool none = false;
	set_low_word(button_word, buttons);
	cycles(58);
	input_edge((uint16_t)button_word, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(button_word, buttons);
		cycles(26);
		input_newly_released((uint16_t)button_word, p_pressed, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* Its button: within the window, with one of buttons pressed (or else released) this frame, in p_pressed, hands
   back true: the strength pick follows. 'button_word' the buttons tested, in its low word (the original's D1). */
bool old_sagat::motion_button(uint16_t buttons, const special_move &move, uint32_t &button_word, uint32_t &p_pressed)
{
	if (motion_window_out(move.step, move.window))
		return false;
	bool none = false;
	set_low_word(button_word, buttons);
	cycles(26);
	input_edge((uint16_t)button_word, p_pressed, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(button_word, buttons);
		cycles(26);
		input_newly_released((uint16_t)button_word, p_pressed, none);
		cycles(none ? 10 : 8);    /* (the release test charges the other way round from the press test's, as the original does) */
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* Picks a special move's strength by the button in pressed (LIGHT, MEDIUM, else HEAVY); with the motion done
   within the window that strength needs (and, for a projectile, none of his out), records it pending and as the
   reversal's unless one is latched; where action_hold_plain releases the current action, commits the move, else
   with the reversal flag set latches the reversal (the Tiger Uppercut's without reading the latch again). Hands
   back the strength where it stops before the hold test, else the hold test's answer or the scratch word the
   commit leaves (the original's D1). */
uint32_t old_sagat::strength_pick(const special_move &move, uint16_t pressed)
{
	const uint16_t light = move.light_button, medium = (uint16_t)(move.light_button << 1);
	uint32_t strength = LIGHT;
	cycles((pressed & light) != 0u ? 24 : 22);
	if ((pressed & light) == 0u)
	{
		strength = MEDIUM;
		cycles((pressed & medium) != 0u ? 24 : 22);
		if ((pressed & medium) == 0u)
		{
			strength = HEAVY;
			cycles(4);
		}
	}
	const uint8_t least_window = (uint8_t)move.least_windows[strength / 2u];
	cycles((move.window < least_window) ? 36 : 34);
	if (move.window < least_window)
	{
		cycles(16);
		return strength;
	}
	if (move.one_projectile)
	{
		cycles((player->owned_object_ptr != 0u) ? 22 : 20);
		if (player->owned_object_ptr != 0u)
		{
			cycles(16);
			return strength;
		}
	}
	move.pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = move.id;
		player->reversal_strength = strength;
		cycles(28);
	}

	bool released = false;    /* (the hold test's zero flag: set where the action may be released) */
	cycles(18);
	uint32_t scratch = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = move.id;
		move.strength = move.pending;
		cycles(46);
		uint32_t ignored = 0, ignored_2 = 0;
		special_commit(move, ignored, scratch, ignored_2, released);
		return scratch;
	}
	if (move.latch_recheck)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
		{
			cycles(16);
			return scratch;
		}
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return scratch;
}

/* A reversal's commit of a special move: at the reversal's strength. 'committed' 1 once the move is committed (the
   original's D0). 'scratch' a scratch word the difficulty event keeps the low word of (the original's D1).
   'strength_table' left at the computer strength table by the difficulty event (the original's A0). */
void old_sagat::reversal_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	move.strength = player->reversal_strength;
	cycles(20);
	special_commit(move, committed, scratch, strength_table, p_zero);
}

/* Commits a special move (the four share it): the special move state, its motion over, the substate and
   variant cleared, the attack flag set and counted, and the difficulty event. p_zero clear. 'committed' 1 once the
   move is committed (the original's D0). 'scratch' a scratch word the difficulty event keeps the low word of (the
   original's D1). 'strength_table' left at the computer strength table by the difficulty event (the original's
   A0). */
void old_sagat::special_commit(const special_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	move.step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	difficulty_event(ignored, scratch, strength_table);
	committed = 1u;
	cycles(20);
	p_zero = false;
}


/* A standing punch's choice by its strength, action_anim_sel (0x0A155C): light, medium or heavy. 'curr_input' the
   stick and buttons as the caller read them. 'sound_id' the dispatch entry, the sound request's first word kept
   across it (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_sagat::punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_sagat_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		light_punch(sound_id, sound_pan, third, kept_pointer);
		return;
	case MEDIUM:
		punch_or_throw(2u, 0x1Du, 1u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case HEAVY:
		punch_or_throw(4u, 0x35u, 2u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_sagat_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The light punch: action step 1, 0 when the opponent is closer than 0x2A, with its sound. 'sound_id' the sound
   request's first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void old_sagat::light_punch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.chain_allowed = 0u;
	player->action_step = 1u;
	cycles((player->x_gap >= 0x2Au) ? 58 : 56);
	if (player->x_gap < 0x2Au)
	{
		player->action_step = 0u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The medium and the heavy punch (the original has them twice, with their own steps, reach and sound): with
   the stick held left or right (curr_input, as read) and a throw made by throw_attempt_grounded, the throw (action
   step THROW_STEP, facing left, right with the stick's bit 2 set); else the far step (near_step + 1), the near one
   when the opponent is closer than reach, with its sound. */
void old_sagat::punch_or_throw(uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const auto near_or_far = [&] {
		player->action_step = near_step + 1u;
		cycles((player->x_gap >= reach) ? 42 : 40);
		if (player->x_gap < reach)
		{
			player->action_step = near_step;
			cycles(16);
		}
		cycles(14);
		sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
	};

	my.chain_allowed = 0u;
	const uint16_t way = curr_input & 3u;    /* (left or right as the stick reads, not by the facing) */
	cycles((way == 0u) ? 34 : 32);
	if (way == 0u)
	{
		near_or_far();
		return;
	}
	uint32_t throw_move = 0u;    /* (a punch's throw) */
	bool no_throw = false;
	cycles(22);
	throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
	cycles(no_throw ? 10 : 8);
	if (no_throw)
	{
		near_or_far();
		return;
	}
	player->action_step = THROW_STEP;
	player->facing = FACING_LEFT;
	cycles(((player->curr_input & 2u) == 0u) ? 62 : 60);
	if ((player->curr_input & 2u) != 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(16);
}

/* A kick: its step by its strength, with its sound. 'sound_id' the sound request's first word, kept across it (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void old_sagat::kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t action_step = player->action_anim_sel >> 1;
	player->action_step = action_step;
	cycles(50);
	sound_req_variant(action_step, player, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
}

/* The normal attack's state (player_states): while the hit freeze lasts, counts it down; otherwise runs the normal
   by its action mode (0x0A169A), standing (normal_stand) or crouching (normal_crouch). 'char_x4' the register
   whose high byte the table index keeps (the original's D0). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave
   (the original's D4). */
void old_sagat::normal_state(uint32_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_sagat_normal_state_table[(int16_t)action_mode / 2]);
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
		invalid_jump(old_sagat_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action step (0x0A16AC): the six normals (normal_run), or the throw (step THROW_STEP,
   throw_step). 'action_mode' the register whose high byte the table index keeps (the original's D0). 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_sagat::normal_stand(uint32_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_sagat_normal_stand_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0 * 2:
	case 1 * 2:
	case 2 * 2:
	case 3 * 2:
	case 4 * 2:
	case 5 * 2:
		normal_run(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case THROW_STEP * 2:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_sagat_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A normal by its substate (0x0A16C6): its animation started (normal_anim_start), then animated to its end
   (normal_animate). 'step_x2' the register whose high byte the table index keeps (the original's D0). 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_sagat::normal_run(uint32_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_sagat_normal_run_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_sagat(p_player).normal_anim_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_sagat_normal_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on and sets the normal's animation by its action step, in the group of its mode and phase (standing
   0x42, a kick 0x44; crouching 0x46, a kick 0x4E). 'group_word' the animation's group in its low word, handed back
   (the original's D1). 'loader_facing' the facing byte the animation's prologue leaves (the original's D2). Hands
   back the animation loader table's address (the original's A4). */
uint32_t old_sagat::normal_anim_start(uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_group = 0;

	player->substate += 2u;
	cycles((player->action_mode == ACTION_STAND) ? 38 : 36);
	if (player->action_mode == ACTION_STAND)
	{
		anim_group = 0x42u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase != ATTACK_PUNCH)
		{
			anim_group = 0x44u;
			cycles(8);
		}
	}
	else
	{
		anim_group = 0x46u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase != ATTACK_PUNCH)
		{
			anim_group = 0x4Eu;
			cycles(18);
		}
	}
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0, anim_loader = 0;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* Animates the normal; at its end, back to neutral. On a frame that allows a chain (chain_allowed, the frame's low
   byte not 0), with the normal's button (attack_button_bit) newly pressed: where player_stand_checks allows it, the
   chained normal (near or far by the opponent's distance), counted, with its sound and animation; else the
   neutral handler of the player's pose (the stick and the kicks only kept in the input first where the button is
   bit 8). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_sagat::normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	const auto animate = [&] {
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
	};
	cycles((player->old_sagat.chain_allowed == 0u) ? 22 : 20);
	if (player->old_sagat.chain_allowed == 0u)
	{
		animate();
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		animate();
		return;
	}
	const uint32_t newly_pressed = (uint16_t)~player->prev_input & player->curr_input;
	set_low_byte(frame_word, player->old_sagat.attack_button_bit);
	const uint32_t button = shl32(1u, (int)(frame_word & 0x1Fu));
	cycles((newly_pressed & button) == 0u ? 56 : 54);
	if ((newly_pressed & button) == 0u)
	{
		animate();
		return;
	}
	cycles(20);
	const bool chain = player_methods(player).player_stand_checks();
	cycles(chain ? 10 : 8);
	if (chain)
	{
		attacks_started++;
		player->hit_id_last = 0u;
		uint8_t action_step = player->old_sagat.near_action_step;
		set_low_word(frame_word, player->x_gap);
		const uint16_t far_range = (((uint32_t)player->old_sagat.far_range_high << 8u) | player->old_sagat.far_range_low);
		cycles((uint16_t)frame_word < far_range ? 90 : 88);
		if (far_range <= (uint16_t)frame_word)
		{
			action_step = player->old_sagat.far_action_step;
			cycles(12);
		}
		player->action_step = action_step;
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(50);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		uint32_t anim_index = player->action_step;
		set_low_word(frame_word, player->old_sagat.normal_anim_group);
		bool negative = false;
		cycles(34);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->old_sagat.attack_button_bit != 8u) ? 26 : 24);
	if (player->old_sagat.attack_button_bit == 8u)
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

/* The throw by its substate (0x0A178C): its animation, the hit, then turning round to neutral. 'step_x2' the
   register whose high byte the table index keeps (the original's D0). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation's
   prologue leaves, the sound pan on the way (the original's D2). 'frames_left' the third register the helpers below
   leave (the original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's D4).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_sagat::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_sagat_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = old_sagat(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		old_sagat(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_TURN:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_sagat_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on and sets the throw's animation (group 0x42, by the action step). 'group_word' the animation's group in
   its low word, handed back (the original's D1). 'loader_facing' the facing byte the animation's prologue leaves
   (the original's D2). Returns the animation loader table's address (the original's A4). */
uint32_t old_sagat::throw_start(uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x42u, ignored = 0, anim_loader = 0;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The throw's frames: on a frame marked negative, its sound; on the next marked one, the opponent thrown (hit 0xB,
   from the side he faces) and on. Animates. 'frame_word' the sound request's first word, the attacker's facing, then
   the frame word the advance leaves (the original's D1). 'loader_facing' the sound pan, then the hit class (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'damage' the hit's damage (the
   original's D4). 'anim_loader' the animation loader entry, kept across the sound request and the hit (the
   original's A4). */
void old_sagat::throw_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool marked = (int8_t)frame < 0;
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
		frame_word = 0x1690093u;
		cycles(46);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;    /* (away from the facing) */
	loader_facing = 0xBu;
	cycles(46);
	hit_apply(0u, frame_word, loader_facing, damage, ignored, anim_loader);
	player->substate += 2u;
	cycles(26);
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* A crouching normal by its action step (the table at 0x0A1800, steps 0 to 2): its three run the standing normals'
   code (normal_run). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_sagat::normal_crouch(uint32_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_sagat_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0 * 2:
	case 1 * 2:
	case 2 * 2:
		break;
	default:
		invalid_jump(old_sagat_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_run(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The special move state (player_arm_special's row 26 of char_dispatch_f_reversal_state): outside the hit
   freeze, runs the special move by its id (0x0A181E; the Ground Tiger Shot runs the Tiger Shot's code); in it,
   counts the freeze down. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'frames_left' the third register the helpers below leave (the original's D3). 'anim_loader'
   the animation loader entry, handed back (the original's A4). */
void old_sagat::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_sagat.special_id);
	set_low_word(frame_word, old_sagat_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case TIGER_KNEE:
		tiger_knee(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TIGER_SHOT:
	case GROUND_TIGER_SHOT:
		tiger_shot(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TIGER_UPPERCUT:
		tiger_uppercut(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_sagat_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Tiger Knee by its substate (0x0A1832). 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan
   on the way (the original's D2). 'frames_left' the third register the helpers below leave (the original's D3).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_sagat::tiger_knee(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_sagat_tiger_knee_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KNEE_START:
		anim_loader = old_sagat(p_player).tiger_knee_start(frame_word, loader_facing, frames_left, anim_record);
		return;
	case KNEE_ADVANCE:
		old_sagat(p_player).tiger_knee_advance(frame_word, anim_record);
		return;
	case KNEE_FALL:
		old_sagat(p_player).tiger_knee_fall(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case KNEE_LAND:
		old_sagat(p_player).tiger_knee_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case KNEE_RECOVER:
		anim::high_byte_advance_or_substate_step(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case KNEE_END:
		special_end(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(old_sagat_tiger_knee_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Posts a sound by his side: the id p1_id for player 1, p2_id for player 2, with pan_left facing left,
   pan_right facing right. 'third' the request's third longword (sound_req_post's) (the original's D3).
   'kept_pointer' the caller's A4, handed back by sound_req_post when nothing is posted (the original's A4). */
void old_sagat::side_sound_post(uint16_t p1_id, uint16_t p2_id, uint32_t pan_left, uint32_t pan_right, uint32_t third, uint32_t kept_pointer)
{
	uint16_t sound_id = p1_id;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = p2_id;
		cycles(8);
	}
	uint32_t sound_pan = pan_left;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = pan_right;
		cycles(12);
	}
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
}

/* The Tiger Knee's start: its steps across (0x0A1856) and its leap by its strength his way, its animation
   (strength / 2 of group 0x50), its voice and its sound; then its first frame. 'frame_word' the frame word the
   knee's first frame leaves, handed back (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves, the sound pan on the way (the original's D2). 'third' the sound request's third longword, handed back as
   the knee's sound left it (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). Returns the animation loader entry (the original's A4). As sagat::tiger_knee_start with its
   launch. */
uint32_t old_sagat::tiger_knee_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	my.tiger_knee_last_frame = 0u;
	const uint32_t strength = my.tiger_knee_strength;
	uint32_t anim_group = (frame_word & ~0xFFFFu) | strength;
	set_low_word(anim_group, anim_group << 2);
	const uint16_t strength_x4 = (uint16_t)anim_group;
	my.tiger_knee_steps = 0xA1856u + strength_x4;
	player->vel_x = old_sagat_tiger_knee_start_data[strength_x4 / 2u];
	player->accel_x = old_sagat_tiger_knee_start_accel_x[strength_x4 / 2u];
	player->vel_y = old_sagat_tiger_knee_start_vel_y[strength_x4 / 2u];
	player->accel_y = old_sagat_tiger_knee_start_accel_y[strength_x4 / 2u];
	cycles((player->facing != FACING_LEFT) ? 200 : 198);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	uint32_t anim_index = strength >> 1;
	uint32_t anim_loader = 0;
	bool negative = false;
	set_low_word(anim_group, 0x50u);
	cycles(34);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);

	uint32_t ignored = 0, ignored_2 = 0;
	uint32_t request = 0x20000C0u;
	cycles(18);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	side_sound_post(0x92u, 0x168u, 0x62010u, 0x50010u, request, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, request, ignored_2, anim_loader);
	anim_group = 0x18C018Bu;
	set_low_word(request, 0xB0u);
	cycles(38);
	sound_req_by_facing(player, anim_group, loader_facing, request, anim_loader);
	frame_word = anim_group;
	tiger_knee_advance(frame_word, anim_record);
	third = request;
	return anim_loader;
}

/* The Tiger Knee's frames: animates; at each new marked frame moves him by its step (from its steps' table) his
   way; at the frame that ends, into the air and on. 'frame_word' the frame word, then the knee's step across (the
   original's D1). 'anim_record' the animation's record, then the knee's steps (the original's A0). */
void old_sagat::tiger_knee_advance(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	else
	{
		cycles((frame == my.tiger_knee_last_frame) ? 22 : 20);
		if (frame != my.tiger_knee_last_frame)
		{
			anim_record = my.tiger_knee_steps;
			frame_word = mem_read16(anim_record + (int16_t)(((int8_t)frame - 1u) * 2u));
			cycles((player->facing != FACING_LEFT) ? 64 : 62);
			if (player->facing == FACING_LEFT)
			{
				frame_word = (uint16_t)(0u - frame_word);
				cycles(4);
			}
			player->pos_x += frame_word;
			my.tiger_knee_last_frame = (uint8_t)player->anim_frame;
			cycles(46);
		}
	}
	cycles(16);
}

/* The Tiger Knee's flight: with friction, animates until it tops out; then falls (0x100 his way, by 0x60) with
   animation 3 of group 0x50, and on. 'frame_word' the frame word the animation advance leaves, or the fall's
   animation group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). As sagat::tiger_knee_fall. */
void old_sagat::tiger_knee_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y < 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->vel_x = 0x100;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing != FACING_LEFT) ? 102 : 100);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	frame_word = 0x50u;
	uint32_t anim_index = 3u;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Tiger Knee's landing: with friction, falls until he lands: then on the ground, the landing's sounds and on.
   Animates on a frame that ends. 'frame_word' the floor gap floor_clamp leaves, the sound's first word, then the
   frame word (the original's D1). As sagat::tiger_knee_land. */
void old_sagat::tiger_knee_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool airborne = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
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

/* A special move's end (the Tiger Knee's and the Tiger Uppercut's): back to neutral. */
void old_sagat::special_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tiger Shot and the Ground Tiger Shot by the substate (0x0A19BA). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'anim_loader' the animation loader entry,
   handed back (the original's A4). */
void old_sagat::tiger_shot(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_sagat_tiger_shot_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHOT_START:
		old_sagat(p_player).tiger_shot_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SHOT_LAUNCH:
		old_sagat(p_player).tiger_shot_launch(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHOT_RECOVER:
		tiger_shot_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_sagat_tiger_shot_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Tiger Shot's start: its animation (group 0x4A; 1 for the Ground Tiger Shot). 'anim_group' the animation group
   handed to set_animation (the original's D1). */
void old_sagat::tiger_shot_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t anim_index = 0u;
	bool negative = false;

	player->substate += 2u;
	cycles((my.special_id == TIGER_SHOT) ? 42 : 40);
	if (my.special_id != TIGER_SHOT)
	{
		anim_index = 1u;
		cycles(4);
	}
	anim_group = 0x4Au;
	cycles(14);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The shot's frame: at the animation's end frame, moves on and launches the projectile (type PROJ_TIGER_SHOT_04)
   where he stands, at the strength of his shot, high or low (spawn_param 0 or 2) by which shot it is, owned by him,
   with its sound; then sets his recovery (recovery_pick) and animates. 'frame_word' the frame word the animation
   advance leaves, the sound request's first word kept across it (the original's D1). 'anim_record' the animation
   record, then the recovery table recovery_pick picks (the original's A0). 'p_object' the animation loader entry,
   then as obj4_alloc and sound_request_restore leave it (the original's A4). */
void old_sagat::tiger_shot_launch(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles((int16_t)player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	bool none_free = false;
	uint32_t ignored = 0;
	cycles(34);
	obj4_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_TIGER_SHOT_04;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = my.tiger_shot_strength;
		cycles((my.special_id == TIGER_SHOT) ? 134 : 132);
		if (my.special_id != TIGER_SHOT)
		{
			object->variant = my.ground_tiger_shot_strength;
			cycles(20);
		}
		object->spawn_param = 0u;
		cycles((my.special_id == TIGER_SHOT) ? 38 : 36);
		if (my.special_id != TIGER_SHOT)
		{
			object->spawn_param = 2u;
			cycles(16);
		}
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(42);
		sound_req_save(frame_word, sound_pan, third, 0u, address_of(object));
		side_sound_post(0x90u, 0x166u, 0x62010u, 0x50010u, 0x20000C0u, address_of(object));
		uint32_t ignored_2 = 0;
		cycles(18);
		sound_request_restore(frame_word, sound_pan, third, ignored_2, object.address);
	}
	cycles(20);
	anim_record = recovery_pick();
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* Animates through the shot's recovery (the timer's high byte); at its end, back to neutral. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing
   byte the animation loader leaves, cleared for the return to neutral (the original's D2). As
   sagat::tiger_shot_recover (the original has the code in Chun-Li's Kikoken too). */
void old_sagat::tiger_shot_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((left - 1u) & 0xFFu) << 8u);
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

/* The Tiger Uppercut by its substate (0x0A1A88): its start, the takeoff and the recovery shared ones, the rise and
   the landing his own. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'frames_left' the third register the helpers below leave (the original's D3). 'anim_loader' the
   animation loader entry, handed back (the original's A4). */
void old_sagat::tiger_uppercut(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_sagat_tiger_uppercut_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case UPPERCUT_START:
		old_sagat(p_player).tiger_uppercut_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case UPPERCUT_TAKEOFF:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case UPPERCUT_RISE:
		old_sagat(p_player).tiger_uppercut_rise(frame_word, anim_record);
		return;
	case UPPERCUT_LAND:
		old_sagat(p_player).tiger_uppercut_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case UPPERCUT_RECOVER:
		anim::high_byte_substate_step(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case UPPERCUT_END:
		special_end(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(old_sagat_tiger_uppercut_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Tiger Uppercut's start: its voice, 8 frames on the timer, its leap by its strength and its animation
   (group 0x4C). 'anim_group' the sound request's first word, then the animation group (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'third'
   the sound request's third longword, handed back as the voice left it (the original's D3). 'anim_loader' the
   animation loader entry, the caller's pointer kept across the voice (the original's A4). */
void old_sagat::tiger_uppercut_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	uint32_t request = 0u;
	side_sound_post(0x91u, 0x167u, 0x2000u, 0u, request, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, request, ignored_2, ignored_3);
	player->speed_select_timer = 8u;
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.tiger_uppercut_strength << 2);
	player->vel_x = old_sagat_tiger_uppercut_start_data[strength_x4 / 2u];
	player->accel_x = old_sagat_tiger_uppercut_start_accel_x[strength_x4 / 2u];
	player->vel_y = old_sagat_tiger_uppercut_start_vel_y[strength_x4 / 2u];
	player->accel_y = old_sagat_tiger_uppercut_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = ((strength_x4 & ~0xFFu) | my.tiger_uppercut_strength) >> 1;
	bool negative = false;
	anim_group = 0x4Cu;
	cycles(172);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	third = request;
}

/* The Tiger Uppercut's rise: with friction (the speed across turned round facing left), rises until it runs out:
   then stops across and on. Animates. 'frame_word' the frame word anim::advance hands back (the original's D1).
   'anim_record' the animation's record (the original's A0). As sagat::tiger_uppercut_rise. */
void old_sagat::tiger_uppercut_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(58);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		apply_friction(player);
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		apply_friction(player);
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Tiger Uppercut's landing: with friction, falls; landing, on the ground with the landing's sounds and on.
   Animates on a frame that ends. 'frame_word' the floor gap floor_clamp leaves, the sound's first word, then the
   frame word (the original's D1). As sagat::tiger_uppercut_land. */
void old_sagat::tiger_uppercut_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		bool airborne = false;
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles((!airborne) ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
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
