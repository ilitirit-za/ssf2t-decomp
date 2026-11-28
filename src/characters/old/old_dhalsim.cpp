/**
 *    Name:        characters/old/old_dhalsim.cpp
 *    Description: Dhalsim as the earlier version (the old roster) has him, as the class old_dhalsim on the
 *                 player record: his attacks' starts, the commands of his special moves (Yoga Fire, Yoga
 *                 Flame, Yoga Teleport) and their commits, his reversal, his normals (the noogie and toss
 *                 throws, the slide, the drill) and the special moves themselves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The new Dhalsim (characters/dhalsim.cpp) is mostly the same moves with newer numbers. The stick by his
 *    facing (curr_input_facing's low four bits): STICK_BACK, STICK_FORWARD, STICK_DOWN, STICK_DOWN_BACK,
 *    STICK_DOWN_FORWARD. The buttons: PUNCHES (LIGHT_PUNCH, MEDIUM_PUNCH), KICKS. An attack's button
 *    (action_anim_sel) and the Yoga Fire's and Yoga Flame's strengths: STRENGTH_LIGHT, STRENGTH_MEDIUM,
 *    STRENGTH_HEAVY (0, 2, 4); the Yoga Teleport's strength (0 to 6) is where he reappears.
 */
#include "game.h"

/* The I bank's attack start (0x09EF42): on an attack button's edge, the attack counted in attacks_started,
   action mode ACTION_STAND and, by the action phase, stand_punch_pick (with the stick as read) or
   stand_kick_pick. p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked
   strength, then the dispatch entry handed on (the original's D1). */
void old_dhalsim::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_dhalsim_input_edge_i_table[action_phase / 2u]);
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
		invalid_jump(old_dhalsim_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start (0x09EF4E): on an attack button's edge, the attack counted in attacks_started,
   action mode ACTION_CROUCH and, by the action phase, crouch_punch_pick or crouch_kick_pick. p_zero set where
   there was no edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry handed
   on (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'kept_pointer' the pointer kept across the sound request (the original's
   A4). */
void old_dhalsim::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_dhalsim_input_edge_j_table[action_phase / 2u]);
	cycles(84);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(old_dhalsim_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The K bank's attack start (0x09EF5A): on an attack button's edge, the attack counted in attacks_started and
   action mode ACTION_JUMP; the heavy one from a height of 0x48 up with the stick held down is the drill
   (action step 6, the normal-attack state, p_negative set for the caller); else the attack's animation by its
   strength, one on from it when moving (anim group 0x48, the kick's 0x4A). p_zero set where there was no edge
   (p_negative then cleared). 'picked_strength' the attack's picked strength, then the anim group (the original's
   D1). */
void old_dhalsim::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	uint32_t action_step = player->action_anim_sel;
	cycles((action_step != STRENGTH_HEAVY) ? 62 : 64);
	if (action_step == STRENGTH_HEAVY)
	{
		const uint16_t pos_y = player->pos_y;
		cycles((pos_y < 0x48u) ? 26 : 24);
		if (pos_y >= 0x48u)
		{
			/* the stick held down, as read (curr_input) */
			const uint16_t down = player->curr_input & 4u;
			cycles((down == 0u) ? 30 : 28);
			if (down != 0u)
			{
				player->action_step = 6u;
				player->state = PLAYER_NORMAL_ATTACK;
				cycles(46);
				cycles(16);
				p_negative = true;
				return;
			}
		}
	}
	player->action_step = action_step;
	picked_strength = 0x48u;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase == ATTACK_PUNCH) ? 38 : 36);
	if (action_phase != ATTACK_PUNCH)
	{
		picked_strength = 0x4Au;
		cycles(4);
	}
	const uint16_t vel_x = player->vel_x;
	cycles((vel_x == 0u) ? 22 : 20);
	if (vel_x != 0u)
	{
		action_step = (uint8_t)(action_step + 1u);
		cycles(4);
	}
	cycles(18);
	set_animation(player, action_step, picked_strength, loader_facing, anim_record, anim_loader, p_negative);
	cycles(4);
	cycles(16);
	p_negative = false;
}

/* The command reader (0x09EF66): clears the reversal latch and steps each of his commands on by the stick and
   the buttons: the Yoga Teleport, the Yoga Flame and the Yoga Fire. 'motion_word' the commands' leftover word
   (step offset, buttons tested or the strength pick's) (the original's D1). */
void old_dhalsim::motion_driver(uint32_t &motion_word, uint32_t &kicks)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	yoga_teleport_motion(motion_word, kicks);
	cycles(18);
	const uint32_t flame_word = yoga_flame_motion(motion_word);
	cycles(10);
	/* the Yoga Fire's command: down, down-forward, forward, a punch. The original's index is the step over the
	   d0 the Yoga Flame's steps leave (its high byte clear but where the strength pick leaves the window's
	   count) */
	const int16_t step = (int16_t)((flame_word & ~0xFFu) | my.yoga_fire_motion_step);
	set_low_word(motion_word, old_dhalsim_motion_driver_table[step / 2]);
	cycles(40);
	switch (step)
	{
	case FIRE_CMD_DOWN:
		if (motion_direction_first(my.yoga_fire_motion_step, STICK_DOWN))
			motion_window_pick(my.yoga_fire_motion_window, old_dhalsim_yoga_fire_motion_windows, motion_word);
		break;
	case FIRE_CMD_DOWN_FORWARD:
		if (motion_direction_next(my.yoga_fire_motion_step, my.yoga_fire_motion_window, STICK_DOWN_FORWARD, 24))
			motion_window_pick(my.yoga_fire_motion_window, old_dhalsim_yoga_fire_motion_windows, motion_word);
		break;
	case FIRE_CMD_FORWARD:
		motion_word = yoga_fire_motion_forward(motion_word);
		break;
	case FIRE_CMD_PUNCH:
		motion_word = yoga_fire_motion_punch(motion_word);
		break;
	default:
		invalid_jump(old_dhalsim_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (0x09EF76): with a reversal pending and its button held, commits the move its id names;
   else committed 0 and p_zero set. 'committed' 1 once the move commits, else 0 (the original's D0). 'scratch'
   the hold test's and difficulty range's scratch word (the original's D1). 'strength_table' the difficulty
   range's scratch pointer (the original's A0). */
void old_dhalsim::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	const uint8_t reversal_flag = player->reversal_flag;
	cycles((reversal_flag == 0u) ? 22 : 20);
	if (reversal_flag != 0u)
	{
		cycles(18);
		scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero)
		{
			const uint8_t special_id = player->reversal_id;
			my.special_id = special_id;
			scratch = old_dhalsim_reversal_entry_e_table[special_id / 2u];
			cycles(64);
			switch (special_id)
			{
			case YOGA_TELEPORT:
				committed = reversal_yoga_teleport(scratch, strength_table, p_zero);
				return;
			case YOGA_FLAME:
				committed = reversal_yoga_flame(scratch, strength_table, p_zero);
				return;
			case YOGA_FIRE:
				committed = reversal_yoga_fire(scratch, strength_table, p_zero);
				return;
			default:
				invalid_jump(old_dhalsim_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
			}
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* A command's window counted down: at its end the command starts over (true). 'open_cycles' is the charge
   while it lasts: 24, or 28 in the Yoga Flame's last step. */
bool old_dhalsim::motion_window_out(uint8_t &step, uint8_t &window, int open_cycles)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : open_cycles);
	if (left != 1u)
		return false;
	step = 0u;
	cycles(32);
	return true;
}

/* A command's first step: the stick at direction moves it on (true); anything else keeps it at the start. */
bool old_dhalsim::motion_direction_first(uint8_t &step, uint8_t direction)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		step = 0u;
		cycles(32);
		return false;
	}
	step += 2u;
	cycles(26);
	return true;
}

/* A command's next direction: within its window, the stick at direction moves it on (true); at the
   window's end the command starts over. */
bool old_dhalsim::motion_direction_next(uint8_t &step, uint8_t &window, uint8_t direction, int open_cycles)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return false;
	}
	step += 2u;
	cycles(26);
	return true;
}

/* A command's last direction, forward: within its window moves it on (true) with a window of 0xC frames
   for the button; at the window's end the command starts over. */
bool old_dhalsim::motion_forward(uint8_t &step, uint8_t &window, int open_cycles)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != STICK_FORWARD) ? 38 : 36);
	if (stick != STICK_FORWARD)
	{
		cycles(16);
		return false;
	}
	step += 2u;
	window = 0xCu;
	return true;
}

/* A command's button: one of buttons pressed, or else released, ends it (true, the buttons in p_pressed).
   after_forward: the step that saw the forward direction this frame (the original's charges differ).
   'tested_buttons' the buttons tested, in its low word (the original's D1). */
bool old_dhalsim::motion_press(uint16_t buttons, bool after_forward, uint32_t &tested_buttons, uint32_t &p_pressed)
{
	bool zero = false;

	set_low_word(tested_buttons, buttons);
	cycles(after_forward ? 58 : 26);
	input_edge((uint16_t)tested_buttons, p_pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return true;
	set_low_word(tested_buttons, buttons);
	cycles(26);
	input_newly_released((uint16_t)tested_buttons, p_pressed, zero);
	if (after_forward)
		cycles((!zero) ? 10 : 8);
	else
		cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return false;
	}
	return true;
}

/* A command's window: a random one of the table's 32. 'rng_taps' the random generator's taps word rng leaves
   (the original's D1). */
void old_dhalsim::motion_window_pick(uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* The same, rng's taps word kept in a local. */
void old_dhalsim::motion_window_pick(uint8_t &window, const uint8_t *windows)
{
	uint32_t ignored = 0;

	motion_window_pick(window, windows, ignored);
}

/* The Yoga Teleport's command: forward or back, down, then down-forward or down-back, and all three punches
   or all three kicks together, each within a random window (0x09F0FE). 'motion_word' the command's leftover
   word (step offset, buttons tested or the strength pick's) (the original's D1). 'kicks' 1 for all three kicks,
   0 for all three punches (the original's D4). */
void old_dhalsim::yoga_teleport_motion(uint32_t &motion_word, uint32_t &kicks)
{
	const uint8_t step = my.yoga_teleport_motion_step;
	set_low_word(motion_word, old_dhalsim_yoga_teleport_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case TELEPORT_CMD_START:
		motion_word = teleport_motion_start();
		return;
	case TELEPORT_CMD_DOWN:
		if (motion_direction_next(my.yoga_teleport_motion_step, my.yoga_teleport_motion_window, STICK_DOWN, 24))
			motion_window_pick(my.yoga_teleport_motion_window, old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window);
		return;
	case TELEPORT_CMD_DIAGONAL:
		teleport_motion_diagonal(motion_word, kicks);
		return;
	case TELEPORT_CMD_PRESS:
		if (!motion_window_out(my.yoga_teleport_motion_step, my.yoga_teleport_motion_window, 24))
			kicks = teleport_motion_press(false, motion_word);
		return;
	default:
		invalid_jump(old_dhalsim_yoga_teleport_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Its first step: forward or back starts it, noting the diagonal to come (down-forward, or down-back) and
   the side it began to (1 for back, by his facing), which is its result. */
uint32_t old_dhalsim::teleport_motion_start(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing & 0xFu;
	uint32_t side = 0u;
	my.yoga_teleport_direction = STICK_DOWN_FORWARD;
	cycles((stick == STICK_FORWARD) ? 58 : 56);
	if (stick != STICK_FORWARD)
	{
		side = 1u;
		my.yoga_teleport_direction = STICK_DOWN_BACK;
		cycles((stick != STICK_BACK) ? 38 : 36);
		if (stick != STICK_BACK)
		{
			my.yoga_teleport_motion_step = TELEPORT_CMD_START;
			cycles(32);
			return side;
		}
	}
	my.yoga_teleport_motion_step += 2u;
	side = side ^ player->facing;
	my.yoga_teleport_side = side;
	cycles(58);
	motion_window_pick(my.yoga_teleport_motion_window, old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window);
	return side;
}

/* Its third step: within the window, the diagonal its start noted; then the buttons may end it at once.
   'motion_word' the command's leftover word (step offset, buttons tested or the strength pick's) (the original's
   D1). 'kicks' 1 for all three kicks, 0 for all three punches (the original's D4). */
void old_dhalsim::teleport_motion_diagonal(uint32_t &motion_word, uint32_t &kicks)
{
	if (motion_window_out(my.yoga_teleport_motion_step, my.yoga_teleport_motion_window, 24))
		return;
	const uint16_t stick = (uint8_t)player->curr_input_facing & 0xFu;
	const uint16_t diagonal = my.yoga_teleport_direction;
	cycles((stick != diagonal) ? 42 : 40);
	if (stick != diagonal)
	{
		cycles(16);
		return;
	}
	my.yoga_teleport_motion_step += 2u;
	cycles(34);
	motion_window_pick(my.yoga_teleport_motion_window, old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window);
	kicks = teleport_motion_press(true, motion_word);
}

/* Its buttons: all three punches (d4 0) or all three kicks (d4 1) pressed or released together pick its
   strength; returns which were tested. after_diagonal: in the step of the diagonal (the original's charge
   after the kicks' check differs from the last step's). 'motion_word' the command's leftover word (step offset,
   buttons tested or the strength pick's) (the original's D1). */
uint32_t old_dhalsim::teleport_motion_press(bool after_diagonal, uint32_t &motion_word)
{
	uint32_t kicks = 0u;
	set_low_word(motion_word, PUNCHES);
	cycles(30);
	bool zero = yoga_teleport_buttons_check((uint16_t)motion_word);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		kicks = 1u;
		set_low_word(motion_word, KICKS);
		cycles(30);
		zero = yoga_teleport_buttons_check((uint16_t)motion_word);
		if (after_diagonal)
			cycles(zero ? 10 : 8);
		else
			cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			cycles(16);
			return kicks;
		}
	}
	motion_word = yoga_teleport_strength_pick((uint8_t)kicks);
	return kicks;
}

/* The Yoga Teleport's strength, its place: by the opponent's side of him, the side the command began to
   and the buttons (kicks: 1); arms the reversal and commits with the button held; else, with a reversal
   pending and none latched, latches it with the strength last used. Returns the hold test's answer. */
uint32_t old_dhalsim::yoga_teleport_strength_pick(uint8_t kicks)
{
	const uint16_t opponent_x = mem_read16((int16_t)player->opponent + 6u);
	const uint16_t pos_x = player->pos_x;
	const bool opponent_left = opponent_x < pos_x;
	cycles(opponent_left ? 46 : 44);
	const uint8_t side = my.yoga_teleport_side;
	cycles((side != 0u) ? 22 : 20);
	/* 2 (0 with the kicks) where side is set exactly when the opponent is to his left (lower x), else 4 (6 with
	   the kicks) */
	const bool agree = (side != 0u) == opponent_left;
	uint8_t strength = agree ? 2u : 4u;
	cycles((kicks == 0u) ? 18 : 16);
	if (kicks != 0u)
	{
		strength = agree ? 0u : 6u;
		cycles((opponent_left && side != 0u) ? 4 : 14);
	}
	my.yoga_teleport_strength_pending = strength;
	player->reversal_id = YOGA_TELEPORT;
	player->reversal_strength = strength;
	cycles(58);
	bool released = false;
	uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.yoga_teleport_strength = my.yoga_teleport_strength_pending;
		my.special_id = YOGA_TELEPORT;
		cycles(46);
		uint32_t ignored = 0, ignored_2 = 0;
		special_commit(my.yoga_teleport_motion_step, ignored, result, ignored_2, released);
		return result;
	}
	const uint8_t reversal_commit_latch = player->reversal_commit_latch;
	cycles((reversal_commit_latch != 0u) ? 22 : 20);
	if (reversal_commit_latch == 0u)
	{
		const uint8_t reversal_flag = player->reversal_flag;
		cycles((reversal_flag == 0u) ? 22 : 20);
		if (reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			player->reversal_strength = my.yoga_teleport_strength;
			player->reversal_id = YOGA_TELEPORT;
			cycles(52);
		}
	}
	cycles(16);
	return result;
}

/* Whether all of the buttons were pressed this frame, or else all of them released (the Yoga Teleport's three
   punches or three kicks). */
bool old_dhalsim::yoga_teleport_buttons_check(uint16_t buttons)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & buttons;
	bool all = pressed == buttons;
	cycles(all ? 46 : 44);
	if (!all)
	{
		all = (uint16_t)(~player->curr_input & player->prev_input & buttons) == buttons;
		cycles(36);
	}
	cycles(16);
	return all;
}

/* A pending reversal's Yoga Teleport: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t old_dhalsim::reversal_yoga_teleport(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_teleport_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_teleport_motion_step, committed, scratch, strength_table, p_zero);
	return committed;
}

/* Commits a special move: the special-move state from its start, the command's step cleared, the attack
   flag and count and the difficulty's event; p_zero clear: the move went ahead. One function for the
   original's three copies (the Yoga Teleport's, the Yoga Flame's and the Yoga Fire's). 'committed' 1 once the
   move commits (the original's D0). 'scratch' the difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
void old_dhalsim::special_commit(uint8_t &motion_step, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	motion_step = 0u;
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

/* The strength of the button in 'buttons': light for 'light', medium for 'medium', else heavy. */
uint32_t old_dhalsim::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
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

/* A completed command's reversal and its button: notes the strength (p_strength) in 'pending', publishes
   the move as the reversal (reversal_id 'id', unless the reversal latch is set), and hands back whether
   action_hold_plain releases the current action: the move goes ahead then. 'p_strength' the strength, then the
   hold test's answer (the original's D1). */
bool old_dhalsim::reversal_publish_held(uint8_t &pending, uint8_t id, uint32_t &p_strength)
{
	bool released = false;

	pending = p_strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = id;
		player->reversal_strength = p_strength;
		cycles(28);
	}
	cycles(18);
	p_strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	return released;
}

/* Where a completed command's button is not held so: a pending reversal (reversal_flag) sets the reversal
   latch. */
void old_dhalsim::reversal_latch_set(void)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The Yoga Flame's command: back, down-back, down, down-forward, forward and a punch pressed or released,
   each within its window (0x09F2B8). Returns the original's D0 as its steps leave it, which the command reader
   reads the high byte of: the punch pressed or released, or the strength pick's (the steps' other values,
   below 0x100, read as 0 there). 'motion_word' the command's leftover word (step offset, buttons tested or the
   strength picked) (the original's D1). */
uint32_t old_dhalsim::yoga_flame_motion(uint32_t &motion_word)
{
	const uint8_t step = my.yoga_flame_motion_step;
	uint32_t pressed = 0;

	set_low_word(motion_word, old_dhalsim_move_dispatch_84_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case FLAME_CMD_BACK:
		if (motion_direction_first(my.yoga_flame_motion_step, STICK_BACK))
			motion_window_pick(my.yoga_flame_motion_window, old_dhalsim_yoga_flame_data);
		return pressed;
	case FLAME_CMD_DOWN_BACK:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN_BACK, 24))
			motion_window_pick(my.yoga_flame_motion_window, old_dhalsim_yoga_flame_data);
		return pressed;
	case FLAME_CMD_DOWN:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN, 24))
			motion_window_pick(my.yoga_flame_motion_window, old_dhalsim_yoga_flame_data);
		return pressed;
	case FLAME_CMD_DOWN_FORWARD:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN_FORWARD, 24))
			motion_window_pick(my.yoga_flame_motion_window, old_dhalsim_yoga_flame_data);
		return pressed;
	case FLAME_CMD_FORWARD:    /* forward, and a punch */
		if (motion_forward(my.yoga_flame_motion_step, my.yoga_flame_motion_window, 24) && motion_press(PUNCHES, true, motion_word, pressed))
			motion_word = yoga_flame_strength_pick(pressed);
		return pressed;
	case FLAME_CMD_PUNCH:    /* a punch */
		if (!motion_window_out(my.yoga_flame_motion_step, my.yoga_flame_motion_window, 28) && motion_press(PUNCHES, false, motion_word, pressed))
			motion_word = yoga_flame_strength_pick(pressed);
		return pressed;
	default:
		invalid_jump(old_dhalsim_move_dispatch_84_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Yoga Flame's command completed: its strength by the punch (light, medium, else heavy), with the window
   still long enough for it (0x09F2A2) and no projectile of his out; published as the reversal, it goes ahead
   where action_hold_plain releases the current action, else a pending reversal sets the reversal latch. Hands
   back the strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's
   D1). 'pressed' the punch pressed or released, then the window the strength needs, 1 once committed (the
   original's D0). */
uint32_t old_dhalsim::yoga_flame_strength_pick(uint32_t &pressed)
{
	uint32_t strength = strength_from_buttons((uint16_t)pressed, LIGHT_PUNCH, MEDIUM_PUNCH);
	set_low_word(pressed, old_dhalsim_strength_pick_84_data[strength / 2u]);
	const uint8_t needed = (uint8_t)pressed;
	cycles((my.yoga_flame_motion_window < needed) ? 36 : 34);
	if (my.yoga_flame_motion_window < needed)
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
	if (!reversal_publish_held(my.yoga_flame_strength_pending, YOGA_FLAME, strength))
	{
		reversal_latch_set();
		return strength;
	}
	uint32_t strength_table = 0;
	bool zero = false;
	my.special_id = YOGA_FLAME;
	my.yoga_flame_strength = my.yoga_flame_strength_pending;
	cycles(46);
	special_commit(my.yoga_flame_motion_step, pressed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Flame: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t old_dhalsim::reversal_yoga_flame(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_flame_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_flame_motion_step, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The Yoga Fire's forward step (its command, down, down-forward, forward and a punch, each within a random
   window (0x09F414), is read by motion_driver): within the window, forward, and then a punch may end it at
   once. 'motion_word' the command's leftover word (buttons tested) (the original's D1). */
uint32_t old_dhalsim::yoga_fire_motion_forward(uint32_t motion_word)
{
	uint32_t pressed = 0;

	if (motion_forward(my.yoga_fire_motion_step, my.yoga_fire_motion_window, 24) && motion_press(PUNCHES, true, motion_word, pressed))
		return yoga_fire_strength_pick((uint8_t)pressed);
	return motion_word;
}

/* The Yoga Fire's last step: within the window, a punch pressed or released. 'motion_word' the command's leftover
   word (buttons tested) (the original's D1). */
uint32_t old_dhalsim::yoga_fire_motion_punch(uint32_t motion_word)
{
	uint32_t pressed = 0;

	if (!motion_window_out(my.yoga_fire_motion_step, my.yoga_fire_motion_window, 24) && motion_press(PUNCHES, false, motion_word, pressed))
		return yoga_fire_strength_pick((uint8_t)pressed);
	return motion_word;
}

/* The Yoga Fire's command completed: its strength by the punch (light, medium, else heavy), with the window
   still long enough for it (0x09F3FE) and no projectile of his out; published as the reversal, it goes ahead
   where action_hold_plain releases the current action, else, the reversal latch clear, a pending reversal sets
   it. Hands back the strength, the hold test's answer, or the scratch word the difficulty event leaves (the
   original's D1). */
uint32_t old_dhalsim::yoga_fire_strength_pick(uint8_t punches)
{
	uint32_t strength = strength_from_buttons(punches, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_dhalsim_strength_pick_data[strength / 2u];
	cycles((my.yoga_fire_motion_window < needed) ? 36 : 34);
	if (my.yoga_fire_motion_window < needed)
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
	if (!reversal_publish_held(my.yoga_fire_strength_pending, YOGA_FIRE, strength))
	{
		/* unlike the Yoga Flame's pick, the Yoga Fire's tests the reversal latch first */
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
		{
			cycles(16);
			return strength;
		}
		reversal_latch_set();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = YOGA_FIRE;
	my.yoga_fire_strength = my.yoga_fire_strength_pending;
	cycles(46);
	special_commit(my.yoga_fire_motion_step, committed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Fire: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t old_dhalsim::reversal_yoga_fire(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_fire_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_fire_motion_step, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The standing punch by its strength (0x09F48C): the light punch's far or near step, the medium punch's and the
   heavy punch's throw or their far or near steps. 'sound_id' the dispatch table's entry, then the sound id (the
   original's D1). */
void old_dhalsim::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_dhalsim_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		far_or_near_step(1u, 0u, 0x15u, 0u, sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_punch_throw(curr_input, 0u, STEP_NOOGIE, 3u, 2u, 0x30u, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		stand_punch_throw(curr_input, 1u, STEP_TOSS, 5u, 4u, 0x3Cu, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_dhalsim_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A standing punch's far step, or its near one with the gap to the opponent below reach, and its sound. One
   function for the original's four copies (the light punch's, and the medium's and the heavy's two each).
   'sound_id' the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'kept_pointer' the pointer kept across the
   sound request (the original's A4). */
void old_dhalsim::far_or_near_step(uint8_t far_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= reach) ? 42 : 40);
	if (x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* The standing medium or heavy punch: with the stick sideways (as read, curr_input & 3) a throw's try
   (throw_attempt_grounded, kind throw_kind); caught, the throw's action step (throw_step, no sound). Else the far
   or near step (far_or_near_step). One function for the medium punch's (the noogie, kind 0) and the heavy
   punch's (the toss, kind 1). */
void old_dhalsim::stand_punch_throw(uint8_t curr_input, uint32_t throw_kind, uint8_t throw_step, uint8_t far_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		bool zero = false;
		uint32_t throw_move = throw_kind;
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
	far_or_near_step(far_step, near_step, reach, sound_variant, sound_id, sound_pan, third, kept_pointer);
}

/* The standing kick by its strength (0x09F518): the shared near-or-far steps. 'sound_id' the dispatch table's
   entry, then the sound id (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'kept_pointer' the pointer kept across the sound
   request (the original's A4). */
void old_dhalsim::stand_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_dhalsim_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		old_dhalsim_stand_light_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		old_dhalsim_stand_medium_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		old_dhalsim_stand_heavy_kick(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(old_dhalsim_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching punch by its strength (0x09F598): the shared steps. 'picked_strength' the picked strength or
   dispatch entry, kept across the sound (the original's D1). 'sound_pan' the sound request's pan, kept across it
   (the original's D2). 'third' the sound request's third longword, kept across it (the original's D3).
   'kept_pointer' the pointer kept across the sound request (the original's A4). */
void old_dhalsim::crouch_punch_pick(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(picked_strength, old_dhalsim_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		old_dhalsim_crouch_light_punch(picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		old_dhalsim_crouch_medium_punch(picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		old_dhalsim_crouch_heavy_punch(picked_strength, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(old_dhalsim_crouch_punch_pick_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The crouching kick by its strength (0x09F5EA): the light and heavy kicks are the slide, the medium kick the
   slide far or a kick near. 'picked_strength' the picked strength or dispatch entry, kept across the sound (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword, kept across it (the original's D3). 'kept_pointer' the pointer kept across the
   sound request (the original's A4). */
void old_dhalsim::crouch_kick_pick(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(picked_strength, old_dhalsim_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_kick_slide(1u);
		return;
	case STRENGTH_MEDIUM:
		crouch_medium_kick(picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_kick_slide(4u);
		return;
	default:
		invalid_jump(old_dhalsim_crouch_kick_pick_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* A crouching kick that is the slide: its action step, with no sound here (the slide has its own). One
   function for the light kick's (step 1) and the heavy kick's (step 4). */
void old_dhalsim::crouch_kick_slide(uint8_t step)
{
	player->action_step = step;
	cycles(32);
}

/* The crouching medium kick: far (0x3C or more apart) the slide, step 3, with no sound here; near step 2
   and its sound. 'sound_id' the sound request word (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the pointer kept
   across the sound request (the original's A4). */
void old_dhalsim::crouch_medium_kick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = 3u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x3Cu) ? 42 : 40);
	if (x_gap >= 0x3Cu)
	{
		cycles(16);
		return;
	}
	player->action_step = 2u;
	cycles(30);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The normal attacks' state (0x09F672; as dhalsim::normal_state): while the hit freeze lasts, counts it down;
   else runs the attack by its action mode (the shared table 0x09F68C): standing, crouching, or the drill.
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void old_dhalsim::normal_state(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze_counter = p_player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = p_player->action_mode;
	set_low_word(frame_word, normal_action_mode_dispatch_n_table[action_mode / 2u]);
	cycles(44);
	switch (action_mode)
	{
	case ACTION_STAND:
		normal_stand(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		drill(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(normal_action_mode_dispatch_n_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing attacks by their phase (0x09F69E): the punch, the kick. 'frame_word' the dispatch table's entry,
   then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word handed to the
   return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral (the
   original's D4). */
void old_dhalsim::normal_stand(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, old_dhalsim_normal_stand_table[action_phase / 2u]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its action step (0x09F6B0; as dhalsim::normal_stand_punch): the plain attacks (steps 0
   to 5), the noogie throw and the toss. 'frame_word' the dispatch table's entry, then the frame word the
   animation leaves (the original's D1). */
void old_dhalsim::normal_stand_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, old_dhalsim_normal_stand_punch_table[step_x2 / 2u]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_NOOGIE:
		noogie_throw(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_TOSS:
		toss_throw(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain attack by its substate (the shared table 0x09F6CC; as dhalsim::normal_plain): its start, then its
   animation to the end (anim::advance_or_return_neutral_b_old_dhalsim). (The original's index keeps the high
   byte of the action step's offset, always clear here.) 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). */
void old_dhalsim::normal_plain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, substate_dispatch_arm_2a_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case ATTACK_BEGIN:
		old_dhalsim(p_player).normal_plain_start(frame_word, loader_facing, anim_loader);
		return;
	case ATTACK_ANIMATE:
		anim::advance_or_return_neutral_b_old_dhalsim(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(substate_dispatch_arm_2a_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain attack's start: the substate on and the animation of its step, from the group the shared table
   (action_anim_set_by_mode_f_data, 0x09F6EE) gives for its mode and phase. 'anim_group' the animation group
   started (the original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::normal_plain_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t group = (uint16_t)(player->action_phase + player->action_mode * 2u);
	anim_group = action_anim_set_by_mode_f_data[group / 2u];
	uint32_t anim_index = player->action_step;
	cycles(88);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The noogie throw by its substate (0x09F710): its start, then the mash. 'frame_word' the dispatch table's entry,
   then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word handed to the
   return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral (the
   original's D4). */
void old_dhalsim::noogie_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_normal_action_stand_punch_action_step_c_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case NOOGIE_START:
		old_dhalsim(p_player).noogie_start(frame_word, loader_facing, anim_loader);
		return;
	case NOOGIE_MASH:
		noogie_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_action_stand_punch_action_step_c_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The noogie's start: the opponent's mash (0x25) and his own (0xC, damage class 7), a hold of 0xB4 frames
   (speed_select_timer's high byte) and the throw's animation (group 0x40). 'anim_group' the animation group
   started (the original's D1). */
void old_dhalsim::noogie_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	cycles(38);
	mash_arm_opponent(0x25u);
	uint32_t pending_damage_class = 7u;
	cycles(26);
	ignored = mash_timer(0xCu, pending_damage_class);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xB400u;
	uint32_t anim_index = player->action_step;
	anim_group = 0x40u;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, ignored_2, anim_loader, negative);
}

/* The noogie's mash: at the hold's end, or once the opponent mashes free, lets go (his hit reaction) and
   returns to neutral; his own mashing speeds the animation, and each blow (frames other than 0 and 0x85)
   hits for the knock-out's check, with the throw's sound when it lands. 'frame_word' the facing, the sound's id,
   then the frame word the animation leaves (the original's D1). 'loader_facing' the loader's facing, the hit's class
   on the way (the original's D2). 'frames_left' the frames-left word, the hit's variant on the way (the original's
   D3). 'throw_reach' the throw reach, the hit's x offset on the way (the original's D4). 'anim_loader' the animation
   loader's address (the original's A4). */
void old_dhalsim::noogie_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;
	const auto let_go = [&]() {
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	};

	/* the hold's frames left, speed_select_timer's high byte, counted down */
	const uint8_t hold = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((hold - 1u & 0xFFu) << 8u);
	cycles((hold == 1u) ? 26 : 24);
	if (hold == 1u)
	{
		let_go();
		return;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		let_go();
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
	cycles(((uint8_t)player->anim_frame != 0x85u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 0x85u)
	{
		cycles(10);
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	/* a blow: the hit's class 0xA, variant 2, y offset 0x56, x offset -0x20 facing left (else 0x20) */
	loader_facing = 0xAu;
	frames_left = 2u;
	const uint16_t offset_y = 0x56u;
	set_low_word(throw_reach, 0xFFE0u);
	const uint32_t sounds = 0x111004Du;
	cycles((player->facing == FACING_LEFT) ? 58 : 56);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	cycles(18);
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	frame_word = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The toss throw by its substate (0x09F7A6): its start, the throw, the turn back. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word handed to
   the return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral (the
   original's D4). */
void old_dhalsim::toss_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_normal_action_stand_punch_action_step_e_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case TOSS_START:
		old_dhalsim(p_player).toss_start(frame_word, loader_facing, anim_loader);
		return;
	case TOSS_HIT:
		old_dhalsim(p_player).toss_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case TOSS_RECOVER:
		toss_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_action_stand_punch_action_step_e_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The toss's start: he faces right, or left with bit 0 of the input held, the opponent the other way, and
   the throw's animation (group 0x40). 'anim_group' the animation group started (the original's D1). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
void old_dhalsim::toss_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->facing = FACING_RIGHT;
	const uint16_t bit_0 = player->curr_input & 1u;
	cycles((bit_0 == 0u) ? 62 : 60);
	if (bit_0 != 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	mem_write8((int16_t)player->opponent + 0x12u, player->facing ^ 1u);
	uint32_t anim_index = player->action_step;
	anim_group = 0x40u;
	cycles(70);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The toss's throw: on the animation's marked frame, the throw's sound and the hit (reaction 0, 0xC) on
   the opponent, from behind him; animates. 'frame_word' the facing the hit comes from, then the frame word the
   animation leaves (the original's D1). 'hit_class' the sound's pan, then the hit's class (the original's D2).
   'anim_loader' the animation loader's address, kept across the sound and the hit (the original's A4). */
void old_dhalsim::toss_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		uint32_t sound_id = 0x1390063u;
		cycles(46);
		sound_req_player_saved(player, sound_id, hit_class, third, anim_loader);
		hit_class = 0xCu;
		frame_word = player->facing ^ 1u;
		cycles(50);
		hit_apply(0u, frame_word, hit_class, damage, ignored, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The toss's end: animates until the frame's sign is set, then turns round and returns to neutral. A copy
   of player_flip_and_return_neutral but for the charge before the return (54 here, 58 there). 'frame_word' the frame
   word the animation leaves, or his new facing (the original's D1). */
void old_dhalsim::toss_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const int16_t anim_frame = (int16_t)p_player->anim_frame;
	cycles(anim_frame >= 0 ? 22 : 20);
	if (anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	frame_word = ((frame_word & ~0xFFu) | p_player->facing) ^ 1u;
	p_player->facing = frame_word;
	p_player->facing_latch = frame_word;
	cycles(54);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The standing kick by its action step (0x09F834; as dhalsim::normal_stand_kick): every step is a plain attack
   (the table's six entries are one). 'frame_word' the dispatch table's entry, then the frame word the animation
   leaves (the original's D1). */
void old_dhalsim::normal_stand_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, old_dhalsim_normal_stand_kick_table[step_x2 / 2u]);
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
		invalid_jump(old_dhalsim_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The crouching attacks by their phase (0x09F84C): the punch, the kick. 'frame_word' the dispatch table's entry,
   then the frame word the animation leaves (the original's D1). */
void old_dhalsim::normal_crouch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, old_dhalsim_normal_crouch_table[action_phase / 2u]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching punch by its action step (0x09F85E): every step (0 to 4) is a plain attack (the table's entries
   are one). 'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's
   D1). */
void old_dhalsim::normal_crouch_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, old_dhalsim_normal_crouch_punch_table[step_x2 / 2u]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
		break;
	default:
		invalid_jump(old_dhalsim_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The crouching kick by its action step (0x09F876): step 2 is a plain attack, the others the slide. 'frame_word'
   the dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void old_dhalsim::normal_crouch_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, old_dhalsim_normal_crouch_kick_table[step_x2 / 2u]);
	cycles(44);
	switch (step_x2)
	{
	case 4:
		normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 6:
	case 8:
		slide_kick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide by its substate (0x09F88C): its start, its sound, the braking (friction_heading_advance), its end
   (anim::advance_or_return_neutral_c). 'frame_word' the dispatch table's entry, then the frame word the animation
   leaves (the original's D1). 'frames_left' the frames-left word handed to the return to neutral (the original's
   D3). 'throw_reach' the throw reach handed to the return to neutral (the original's D4). */
void old_dhalsim::slide_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_normal_action_crouch_kick_action_step_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		old_dhalsim(p_player).slide_start(frame_word, loader_facing, anim_loader);
		return;
	case SLIDE_SOUND:
		old_dhalsim(p_player).slide_sound(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_BRAKE:
		friction_heading_advance(p_player);    /* (the original has its own copy) */
		return;
	case SLIDE_END:
		anim::advance_or_return_neutral_c(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_dhalsim_normal_action_crouch_kick_action_step_0_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start: its speed by the strength (0x09F8C8), forward, braking at 0x100, no vertical motion,
   and its animation (group 0x46). 'anim_group' the animation group started (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
void old_dhalsim::slide_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->vel_x = old_dhalsim_slide_start_data[player->action_anim_sel / 2u];
	player->accel_x = 0x100;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 88 : 86);
	if (facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->vel_y = 0;
	player->accel_y = 0;
	uint32_t anim_index = player->action_step;
	anim_group = 0x46u;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The slide's sound on the animation's marked frame, on the side he faces from; animates. 'frame_word' the slide's
   sound id, then the frame word the animation leaves (the original's D1). 'loader_facing' the loader's facing, the
   sound's pan on the way (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::slide_sound(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		const uint8_t side = player->facing ^ 1u;
		frame_word = 0x1A30195u;
		set_low_word(third, 0xA0u);
		cycles(74);
		sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The drill by its substate (0x09F92C): its start, its flight to the ground, the landing's wait. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'frames_left' the
   frames-left word handed to the return to neutral (the original's D3). */
void old_dhalsim::drill(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_drill_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case DRILL_START:
		old_dhalsim(p_player).drill_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case DRILL_FLY:
		old_dhalsim(p_player).drill_fly(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case DRILL_LANDED:
		drill_landed(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_drill_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The drill's start: its speeds (0x2F92F4) and its direction (0x16, the kick's 0x15; 0xA and 0xB when he
   faces right), its animation (6 of group 0x48, the kick's 0x4A), and the flight at once. 'anim_group' the
   animation group started (0x48 or 0x4A), handed to the flight (the original's D1). */
void old_dhalsim::drill_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->walk_velocity_ptr = 0x2F92F4u;
	const bool punch = player->action_phase == ATTACK_PUNCH;
	cycles(punch ? 60 : 62);
	my.normal_move_direction = punch ? 0x16u : 0x15u;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 38 : 36);
	if (facing != FACING_LEFT)
	{
		my.normal_move_direction = punch ? 0xAu : 0xBu;
		cycles(16);
	}
	uint32_t anim_index = 6u;
	anim_group = punch ? 0x48u : 0x4Au;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	if (punch)
		cycles(10);
	drill_fly(anim_group, loader_facing, third, anim_loader);
}

/* The drill's flight: moves him in its direction and animates until he reaches the ground; there the
   landing (out of the air, the attack flags clear, its sound, a wait of 7 frames, the animation 0xA). As
   dhalsim::drill_fly. 'frame_word' the ground gap, the sound's id, the anim group, then the frame word (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound's pan on the way (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::drill_fly(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	uint32_t speeds = player->walk_velocity_ptr;
	uint32_t work = my.normal_move_direction;
	cycles(46);
	player_offset_move(address_of(player), work, speeds);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, work, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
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
	anim_loader = set_animation_reset(work, player, frame_word, loader_facing, ignored);
}

/* The drill's landing: counts the wait down, then returns to neutral. (The original's charges differ from
   guile::hop_end's, which it otherwise copies.) */
void old_dhalsim::drill_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const uint8_t wait = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((wait - 1u & 0xFFu) << 8u);
	cycles((wait != 1u) ? 30 : 28);
	if (wait != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The special-move state (0x09F9C0; char_dispatch_f_reversal_state's row 24, entered from player_arm_special):
   during the hit freeze counts it down; else runs the move his command committed by its id (0x09F9D8).
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1).
   'sound_pan' the sound request's pan, then the loader's facing (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
void old_dhalsim::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze_counter = p_player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_dhalsim.special_id);
	set_low_word(frame_word, old_dhalsim_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case YOGA_TELEPORT:
		yoga_teleport(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_FIRE:
		yoga_fire(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_FLAME:
		yoga_flame(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Teleport by its substate (0x09F9EA): its start, the vanishing, the time away, the reappearing.
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). 'sound_pan'
   the sound request's pan, then the loader's facing (the original's D2). 'third' the sound request's third longword
   (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::yoga_teleport(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_yoga_teleport_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TELEPORT_START:
		old_dhalsim(p_player).yoga_teleport_start(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case TELEPORT_VANISH:
		old_dhalsim(p_player).teleport_vanish(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case TELEPORT_GONE:
		old_dhalsim(p_player).teleport_gone(frame_word, sound_pan, third, anim_loader);
		return;
	case TELEPORT_REAPPEAR:
		yoga_teleport_reappear(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_yoga_teleport_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Teleport's start: the opponent's x as the place to go by, its animation (0 of group 0x54), the
   cry and the teleport's sound, then the vanishing at once. 'sound_id' the sounds' ids, then the frame word the
   vanishing leaves (the original's D1). 'sound_pan' the loader's facing, then the sounds' pan (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::yoga_teleport_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.yoga_teleport_vanished = 0u;
	my.yoga_teleport_target_x = mem_read16((int16_t)player->opponent + 6u);
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = 0u;
	bool negative = false;
	cycles(94);
	set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
	sound_id = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	sound_id = 0x1920191u;
	cycles(30);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	teleport_vanish(sound_id, sound_pan, anim_record, anim_loader);
}

/* The teleport's vanishing: animates; on a marked frame steps on with the vanishing's 0xC frames and the
   reappearing's 8 and the animation 2 of group 0x54. As dhalsim::teleport_vanish. 'frame_word' the frame word the
   animation leaves, or the anim group started (the original's D1). 'anim_record' the animation record's address
   (the original's A0). */
void old_dhalsim::teleport_vanish(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame == 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	my.yoga_teleport_vanish_timer = 0xCu;
	my.yoga_teleport_reappear_timer = 8u;
	frame_word = 0x54u;
	uint32_t anim_index = 2u;
	bool negative = false;
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The teleport's time away: when the vanishing's frames are out, his new x (teleport_target_x) and, once, the
   teleport's sound; when the reappearing's are, steps on. As dhalsim::teleport_gone. 'sound_id' the new x's low
   word, then the teleport's sound id (the original's D1). */
void old_dhalsim::teleport_gone(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t was_vanished = my.yoga_teleport_vanished;
	cycles((was_vanished != 0u) ? 22 : 20);
	if (was_vanished == 0u)
	{
		const uint8_t vanish_left = my.yoga_teleport_vanish_timer;
		my.yoga_teleport_vanish_timer = vanish_left - 1u;
		cycles((vanish_left != 1u) ? 26 : 24);
		if (vanish_left != 1u)
		{
			cycles(16);
			return;
		}
		cycles(18);
		player->pos_x = teleport_target_x(sound_id);
		cycles(12);
	}
	cycles(10);
	const uint8_t now_vanished = my.yoga_teleport_vanished;
	cycles((now_vanished != 0u) ? 22 : 20);
	if (now_vanished == 0u)
	{
		sound_id = 0x1920191u;
		cycles(30);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		my.yoga_teleport_vanished = 1u;
		cycles(16);
	}
	const uint8_t reappear_left = my.yoga_teleport_reappear_timer;
	my.yoga_teleport_reappear_timer = reappear_left - 1u;
	cycles((reappear_left != 1u) ? 26 : 24);
	if (reappear_left == 1u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Yoga Teleport's reappearing: animates; on a marked frame, the human's neutral stand. As
   dhalsim::yoga_teleport_reappear. 'frame_word' the frame word the animation leaves (the original's D1).
   'anim_record' the animation record's address (the original's A0). */
void old_dhalsim::yoga_teleport_reappear(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((anim_frame == 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	cycles(12);
	human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The teleport's new x, by the Yoga Teleport's strength (0x09FA94): his own x where the table has 0, else the
   table's distance from the place noted at the start, on his side of it. As dhalsim::teleport_target_x. Returns
   his new x (the original's D0). 'result_word' the word it leaves: the new x when it moves him, else as it was
   (the original's D1). */
uint32_t old_dhalsim::teleport_target_x(uint32_t &result_word)
{
	uint16_t low_word = (uint16_t)result_word;

	const uint32_t strength = my.yoga_teleport_strength;
	const uint16_t distance = old_dhalsim_teleport_target_x_data[strength / 2u];
	uint32_t new_x = distance;
	cycles((distance == 0u) ? 40 : 38);
	if (distance == 0u)
	{
		new_x = (uint16_t)player->pos_x;
		cycles(28);
	}
	else
	{
		const uint16_t from_target = my.yoga_teleport_target_x - player->pos_x;
		cycles((int16_t)from_target >= 0 ? 34 : 32);
		if ((int16_t)from_target < 0)
		{
			new_x = (uint16_t)(0u - new_x);
			cycles(4);
		}
		new_x = (uint16_t)(new_x + my.yoga_teleport_target_x);
		low_word = (uint16_t)new_x;
		cycles(32);
	}
	set_low_word(result_word, low_word);
	return new_x;
}

/* The Yoga Fire by its substate (0x09FB0A): its start, the fire, the recovery. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'sound_pan' the sound request's pan, then the
   loader's facing (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::yoga_fire(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_yoga_fire_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = old_dhalsim(p_player).yoga_fire_start(sound_pan, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		old_dhalsim(p_player).yoga_fire_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		yoga_fire_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_yoga_fire_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Fire's start: the move's cry, a wait of 0xA frames for the end's sound, and the animation of its
   strength in group 0x4C. Returns the animation group started (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t old_dhalsim::yoga_fire_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t cry = 0x1560080u;
	cycles(46);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | 0xAu;
	uint32_t anim_index = my.yoga_fire_strength >> 1;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The Yoga Fire's fire: on animation frame 1, a Yoga Fire projectile of its strength at his place, his;
   reloads the animation's timer and animates. 'frame_slot' the frame word the animation leaves (the original's D1).
   'anim_record' the animation record's address, the timer's reload on the way (the original's A0). 'p_object' the
   projectile where one was allocated (the original's A4). */
void old_dhalsim::yoga_fire_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 1u) ? 26 : 24);
	if (frame != 1u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_YOGA_FIRE_01;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = my.yoga_fire_strength;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(136);
	}
	cycles(20);
	anim_record = old_dhalsim_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* The Yoga Fire's recovery: returns to neutral when the hold's frames (the timer's high byte) are out;
   until then counts the sound's wait (its low byte) down to the end's sound (0x7E, player 2's 0x154) on his
   side, and animates. 'frame_word' the frame word the animation leaves, kept across the end's sound (the original's
   D1). 'loader_facing' the loader's facing, kept across the end's sound (the original's D2). 'frames_left' the
   frames-left word, kept across the end's sound (the original's D3). 'anim_loader' the animation loader's address
   (the original's A4). */
void old_dhalsim::yoga_fire_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hold = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((hold - 1u & 0xFFu) << 8u);
	cycles((hold == 1u) ? 26 : 28);
	if (hold == 1u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	else
	{
		const uint8_t wait = (uint8_t)player->speed_select_timer;
		cycles((int8_t)wait < 0 ? 22 : 20);
		if ((int8_t)wait >= 0)
		{
			const uint8_t wait_left = (uint8_t)player->speed_select_timer - 1u;
			player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | (wait_left & 0xFFu);
			cycles((int8_t)wait_left >= 0 ? 26 : 24);
			if ((int8_t)wait_left < 0)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, frames_left, 0u, anim_loader);
				uint16_t sound_id = 0x7Eu;
				const uint8_t index = player->index;
				cycles((index == PLAYER_1) ? 34 : 32);
				if (index != PLAYER_1)
				{
					sound_id = 0x154u;
					cycles(8);
				}
				uint32_t sound_pan = 0x62010u;
				const uint8_t facing = player->facing;
				cycles((facing == FACING_LEFT) ? 34 : 32);
				if (facing != FACING_LEFT)
				{
					sound_pan = 0x50010u;
					cycles(12);
				}
				set_low_byte(sound_pan, 0x10u);
				uint32_t third = 0x2800200u;
				cycles(38);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, frames_left, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The Yoga Flame by its substate (0x09FBDE): its start, the flame, the recovery. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'sound_pan' the sound request's pan, then the
   loader's facing (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void old_dhalsim::yoga_flame(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, old_dhalsim_yoga_flame_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = old_dhalsim(p_player).yoga_flame_start(sound_pan, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		old_dhalsim(p_player).yoga_flame_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		flame_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_dhalsim_yoga_flame_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Flame's start: the move's cry, a wait of 0xA frames for the end's sound, and the animation 3 on
   from its strength in group 0x4C. Returns the animation group started (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t old_dhalsim::yoga_flame_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t cry = 0x1560080u;
	cycles(46);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | 0xAu;
	uint32_t anim_index = (uint8_t)((my.yoga_flame_strength >> 1) + 3u);
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The Yoga Flame's flame: on animation frame 1, a Yoga Flame projectile of its strength at his place, his;
   animates. 'frame_slot' the frame word the animation leaves (the original's D1). 'anim_record' the animation
   record's address, the free list's top the allocation leaves on the way (the original's A0). 'p_object' the
   projectile where one was allocated (the original's A4). */
void old_dhalsim::yoga_flame_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 1u) ? 26 : 24);
	if (frame != 1u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	bool none_free = false;
	cycles(34);
	obj4_alloc(anim_record, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_YOGA_FLAME_02;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = my.yoga_flame_strength;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(136);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* The Yoga Flame's recovery: returns to neutral once his projectile is gone; until then counts the sound's wait
   (the timer's low byte) down to the end's sound (0x7F, player 2's 0x155) on his side, and animates. As
   dhalsim::flame_recover. 'frame_word' the frame word the animation leaves, kept across the end's sound (the
   original's D1). 'loader_facing' the loader's facing, kept across the end's sound (the original's D2).
   'frames_left' the frames-left word, kept across the end's sound (the original's D3). 'anim_loader' the animation
   loader's address (the original's A4). */
void old_dhalsim::flame_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint16_t owned_object_ptr = player->owned_object_ptr;
	cycles((owned_object_ptr == 0u) ? 22 : 20);
	if (owned_object_ptr == 0u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	else
	{
		const uint8_t wait = (uint8_t)player->speed_select_timer;
		cycles((int8_t)wait < 0 ? 22 : 20);
		if ((int8_t)wait >= 0)
		{
			const uint8_t wait_left = (uint8_t)player->speed_select_timer - 1u;
			player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | (wait_left & 0xFFu);
			cycles((int8_t)wait_left >= 0 ? 26 : 24);
			if ((int8_t)wait_left < 0)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, frames_left, 0u, anim_loader);
				uint16_t sound_id = 0x7Fu;
				const uint8_t index = player->index;
				cycles((index == PLAYER_1) ? 34 : 32);
				if (index != PLAYER_1)
				{
					sound_id = 0x155u;
					cycles(8);
				}
				uint32_t sound_pan = 0x62010u;
				const uint8_t facing = player->facing;
				cycles((facing == FACING_LEFT) ? 34 : 32);
				if (facing != FACING_LEFT)
				{
					sound_pan = 0x50010u;
					cycles(12);
				}
				uint32_t third = 0x1400200u;
				cycles(30);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, frames_left, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}
