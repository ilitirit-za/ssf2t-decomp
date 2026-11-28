/**
 *    Name:        characters/dhalsim.cpp
 *    Description: Dhalsim (character 7): his attack starts and reversals, the commands of his special moves
 *                 (Yoga Fire, Yoga Flame, Yoga Blast, Yoga Teleport and the Yoga Inferno super), his normals,
 *                 jump attacks, throws (the noogie and the toss), slide and drills, his win poses, the
 *                 special moves themselves, and the computer's Dhalsim (its normals, throws, slide, drill and
 *                 special moves)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (char_dispatch_i_predicate's row 7, 0x08AD20): on an attack button's edge
   (attack_edge_decode), the attack counted in attacks_started, action mode ACTION_STAND and, by the action phase,
   dhalsim_stand_punch_pick or _b picks the punch's or the kick's step. p_zero set where there was no
   edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry handed on (the
   original's D1). */
void dhalsim::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input_facing = (uint8_t)player->curr_input_facing;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, dhalsim_input_edge_i_table[action_phase / 2u]);
	cycles(104);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		dhalsim_stand_punch_pick(curr_input_facing, curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		dhalsim_stand_kick_pick(curr_input_facing, player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(dhalsim_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The J bank's attack start (char_dispatch_j_predicate's row 7, 0x08AD2C): on an attack button's edge, the attack
   counted in attacks_started, action mode ACTION_CROUCH and, by the action phase, crouch_punch_pick or
   crouch_kick_pick (0x08B766). p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked
   strength, then the dispatch entry handed on (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the pointer kept
   across the sound request (the original's A4). */
void dhalsim::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	const uint8_t curr_input_facing = (uint8_t)player->curr_input_facing;
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, dhalsim_input_edge_j_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(curr_input_facing, picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		crouch_kick_pick(curr_input_facing, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(dhalsim_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(20);
}

/* The K bank's attack start (char_dispatch_k_predicate's row 7, 0x08AD38): on an attack button's edge, the attack
   counted in attacks_started, action mode ACTION_JUMP and, by the action phase, jump_punch_pick or jump_kick_pick
   (0x08B836) picks the animation, the drills among them (p_negative). p_zero set where there was no edge (p_negative
   then cleared). 'picked_strength' the attack's picked strength, then the dispatch entry, then the anim group (the
   original's D1). */
void dhalsim::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	/* the original's index is the action phase over the d0 the edge's decode leaves (1, its high byte clear) */
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, dhalsim_input_edge_k_table[action_phase / 2u]);
	cycles(72);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		anim_loader = jump_punch_pick(picked_strength, loader_facing, anim_record, p_zero, p_negative);
		break;
	case ATTACK_KICK:
		anim_loader = jump_kick_pick(picked_strength, loader_facing, anim_record, p_zero, p_negative);
		break;
	default:
		invalid_jump(dhalsim_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The command reader (char_dispatch_h_reaction's row 7, 0x08AD44): clears the reversal latch and steps each of his
   commands on by the stick and the buttons: the Yoga Teleport, Yoga Blast, Yoga Inferno, Yoga Flame and
   Yoga Fire (0x08B4E2). 'motion_word' the commands' leftover word (step offset, buttons tested or the strength
   pick's) (the original's D1). */
void dhalsim::motion_driver(uint32_t &motion_word, uint32_t &kicks)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	yoga_teleport_motion(motion_word, kicks);
	cycles(18);
	motion_word = yoga_blast_motion(motion_word);
	cycles(18);
	motion_word = yoga_inferno_motion(motion_word);
	cycles(18);
	yoga_flame_motion(motion_word);
	cycles(10);
	/* the Yoga Fire's command: down, down-forward, forward, a punch. The original's index is the step over
	   the d0 the Yoga Flame's steps leave (below 0x100) */
	const uint8_t step = my.yoga_fire_motion_step;
	set_low_word(motion_word, dhalsim_motion_driver_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case 0:
		if (motion_direction_first(my.yoga_fire_motion_step, STICK_DOWN))
			motion_window_pick(my.yoga_fire_motion_window, dhalsim_motion_cs_windows, motion_word);
		break;
	case 2:
		if (motion_direction_next(my.yoga_fire_motion_step, my.yoga_fire_motion_window, STICK_DOWN_FORWARD, 24))
			motion_window_pick(my.yoga_fire_motion_window, dhalsim_motion_cs_windows, motion_word);
		break;
	case 4:
		motion_word = yoga_fire_motion_forward(motion_word);
		break;
	case 6:
		motion_word = yoga_fire_motion_punch(motion_word);
		break;
	default:
		invalid_jump(dhalsim_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The reversal entry (char_dispatch_e_reversal_entry's row 7, 0x08AD5C): with a reversal pending and its button
   held, commits the move its id names (0x08AD92; the Yoga Inferno by its own hold check, action_hold); else
   committed 0 and p_zero set. 'committed' 1 once the move commits, else 0 (the original's D0). 'scratch' the hold
   test's and difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch
   pointer (the original's A0). */
void dhalsim::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	const uint8_t reversal_flag = player->reversal_flag;
	cycles((reversal_flag == 0u) ? 22 : 20);
	if (reversal_flag != 0u)
	{
		const uint8_t reversal_id = player->reversal_id;
		cycles((reversal_id != YOGA_INFERNO) ? 26 : 24);
		cycles(18);
		if (reversal_id == YOGA_INFERNO)
			scratch = action_hold(player, p_zero);
		else
			scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero && reversal_id == YOGA_INFERNO)
		{
			cycles(10);
			committed = reversal_yoga_inferno(scratch, strength_table, p_zero);
			return;
		}
		if (p_zero)
		{
			const uint8_t special_id = player->reversal_id;
			my.special_id = special_id;
			scratch = dhalsim_reversal_entry_e_table[special_id / 2u];
			cycles(64);
			switch (special_id)
			{
			case YOGA_FIRE:
				committed = reversal_yoga_fire(scratch, strength_table, p_zero);
				break;
			case YOGA_FLAME:
				committed = reversal_yoga_flame(scratch, strength_table, p_zero);
				break;
			case YOGA_TELEPORT:
				committed = reversal_yoga_teleport(scratch, strength_table, p_zero);
				break;
			case YOGA_INFERNO:
				committed = reversal_yoga_inferno(scratch, strength_table, p_zero);
				break;
			case YOGA_BLAST:
				committed = reversal_yoga_blast(scratch, strength_table, p_zero);
				break;
			default:
				invalid_jump(dhalsim_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
			}
			return;
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* A command's window counted down: at its end the command starts over (true). 'open_cycles' is the charge
   while it lasts: 24, or 28 in some of the original's steps. */
bool dhalsim::motion_window_out(uint8_t &step, uint8_t &window, int open_cycles)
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
bool dhalsim::motion_direction_first(uint8_t &step, uint8_t direction)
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
bool dhalsim::motion_direction_next(uint8_t &step, uint8_t &window, uint8_t direction, int open_cycles)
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
bool dhalsim::motion_forward(uint8_t &step, uint8_t &window, int open_cycles)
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

/* A command's button: one of buttons pressed, or else released, ends it (true, the buttons in pressed).
   after_forward: the step that saw the forward direction this frame (the original's charges differ).
   'tested_buttons' the buttons tested, in its low word (the original's D1). */
bool dhalsim::motion_press(uint16_t buttons, bool after_forward, uint32_t &tested_buttons, uint32_t &p_pressed)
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
void dhalsim::motion_window_pick(uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* The same, rng's taps word kept in a local. */
void dhalsim::motion_window_pick(uint8_t &window, const uint8_t *windows)
{
	uint32_t ignored = 0;

	motion_window_pick(window, windows, ignored);
}

/* The Yoga Teleport's command (0x08ADAA): forward or back, down, then down-forward or down-back, and all
   three punches or all three kicks together, each within a random window (0x08AEFA). 'motion_word' the command's
   leftover word (step offset, buttons tested or the strength pick's) (the original's D1). 'kicks' 1 for all three
   kicks, 0 for all three punches (the original's D4). */
void dhalsim::yoga_teleport_motion(uint32_t &motion_word, uint32_t &kicks)
{
	const uint8_t step = my.yoga_teleport_motion_step;
	set_low_word(motion_word, dhalsim_yoga_teleport_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_word = teleport_motion_start();
		return;
	case 2:
		if (motion_direction_next(my.yoga_teleport_motion_step, my.yoga_teleport_motion_window, STICK_DOWN, 24))
			motion_window_pick(my.yoga_teleport_motion_window, dhalsim_rng_pick_windows);
		return;
	case 4:
		teleport_motion_diagonal(motion_word, kicks);
		return;
	case 6:
		if (!motion_window_out(my.yoga_teleport_motion_step, my.yoga_teleport_motion_window, 24))
			kicks = teleport_motion_press(false, motion_word);
		return;
	default:
		invalid_jump(dhalsim_yoga_teleport_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* Its first step: forward or back starts it, noting the diagonal to come (down-forward, or down-back) and
   the side it began to (1 for back, by his facing), which is its result. */
uint32_t dhalsim::teleport_motion_start(void)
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
			my.yoga_teleport_motion_step = 0u;
			cycles(32);
			return side;
		}
	}
	my.yoga_teleport_motion_step += 2u;
	side = side ^ player->facing;
	my.yoga_teleport_side = side;
	cycles(58);
	motion_window_pick(my.yoga_teleport_motion_window, dhalsim_rng_pick_windows);
	return side;
}

/* Its third step: within the window, the diagonal its start noted; then the buttons may end it at once.
   'motion_word' the command's leftover word (step offset, buttons tested or the strength pick's) (the original's
   D1). 'kicks' 1 for all three kicks, 0 for all three punches (the original's D4). */
void dhalsim::teleport_motion_diagonal(uint32_t &motion_word, uint32_t &kicks)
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
	motion_window_pick(my.yoga_teleport_motion_window, dhalsim_rng_pick_windows);
	kicks = teleport_motion_press(true, motion_word);
}

/* Its buttons: all three punches (d4 0) or all three kicks (d4 1) pressed or released together pick its
   strength. after_diagonal: in the step of the diagonal (the original's charge after the kicks' check
   differs from the last step's). 'motion_word' the command's leftover word (step offset, buttons tested or the
   strength pick's) (the original's D1). 'kicks' 1 for all three kicks, 0 for all three punches (the original's D4). */
uint32_t dhalsim::teleport_motion_press(bool after_diagonal, uint32_t &motion_word)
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
   pending and none latched, latches it with the strength last used. */
uint32_t dhalsim::yoga_teleport_strength_pick(uint8_t kicks)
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
	bool zero = false;
	uint32_t result = action_hold_plain(zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		my.yoga_teleport_strength = my.yoga_teleport_strength_pending;
		my.special_id = YOGA_TELEPORT;
		cycles(46);
		uint32_t ignored = 0, ignored_2 = 0;
		special_commit(my.yoga_teleport_motion_step, 6u, ignored, result, ignored_2, zero);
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
bool dhalsim::yoga_teleport_buttons_check(uint16_t buttons)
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
uint32_t dhalsim::reversal_yoga_teleport(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_teleport_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_teleport_motion_step, 6u, committed, scratch, strength_table, p_zero);
	return committed;
}

/* Commits a special move: the special-move state from its start, the command's step cleared, the attack
   flag and count, the difficulty's event and meter_amount into the super meter (none for the Yoga Inferno, 0);
   p_zero clear: the move went ahead. One function for the original's five copies (the Yoga Teleport's 0x08AF40
   with 6, the Yoga Blast's with 8, the Yoga Flame's 0x08B280 with 8, the Yoga Fire's with 3, and the Yoga
   Inferno's 0x08B4B2 without the meter). 'committed' 1 once the move commits, else 0 (the original's D0).
   'scratch' the difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's
   scratch pointer (the original's A0). */
void dhalsim::special_commit(uint8_t &motion_step, uint8_t meter_amount, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	if (meter_amount != 0u)
	{
		cycles(22);
		super_meter_add(meter_amount);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The strength of the button in 'buttons': light for 'light', medium for 'medium', else heavy. */
uint32_t dhalsim::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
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
   action_hold_plain releases the current action (action_hold for the Yoga Inferno, 'super'): the move goes
   ahead then. 'p_strength' the strength, then the hold test's answer (the original's D1). */
bool dhalsim::reversal_publish_held(uint8_t &pending, uint8_t id, bool super, uint32_t &p_strength)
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
	if (super)
		p_strength = action_hold(player, released);
	else
		p_strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	return released;
}

/* Where a completed command's button is not held so: a pending reversal (reversal_flag) sets the reversal
   latch. */
void dhalsim::reversal_latch_set(void)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The Yoga Blast's command (0x08AF78): back, down-back, down, down-forward, forward and a kick pressed or
   released, each within its window. 'motion_word' the command's leftover word (step offset, buttons tested)
   (the original's D1). */
uint32_t dhalsim::yoga_blast_motion(uint32_t motion_word)
{
	const uint8_t step = my.yoga_blast_motion_step;
	uint32_t pressed = 0;

	set_low_word(motion_word, dhalsim_yoga_blast_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		if (motion_direction_first(my.yoga_blast_motion_step, STICK_BACK))
			motion_window_pick(my.yoga_blast_motion_window, dhalsim_move_9a_windows);
		return motion_word;
	case 2:
		if (motion_direction_next(my.yoga_blast_motion_step, my.yoga_blast_motion_window, STICK_DOWN_BACK, 24))
			motion_window_pick(my.yoga_blast_motion_window, dhalsim_move_9a_windows);
		return motion_word;
	case 4:
		if (motion_direction_next(my.yoga_blast_motion_step, my.yoga_blast_motion_window, STICK_DOWN, 24))
			motion_window_pick(my.yoga_blast_motion_window, dhalsim_move_9a_windows);
		return motion_word;
	case 6:
		if (motion_direction_next(my.yoga_blast_motion_step, my.yoga_blast_motion_window, STICK_DOWN_FORWARD, 24))
			motion_window_pick(my.yoga_blast_motion_window, dhalsim_move_9a_windows);
		return motion_word;
	case 8:    /* forward, and a kick */
		if (motion_forward(my.yoga_blast_motion_step, my.yoga_blast_motion_window, 24) && motion_press(KICKS, true, motion_word, pressed))
			return yoga_blast_strength_pick((uint16_t)pressed);
		return motion_word;
	case 10:    /* a kick */
		if (!motion_window_out(my.yoga_blast_motion_step, my.yoga_blast_motion_window, 28) && motion_press(KICKS, false, motion_word, pressed))
			return yoga_blast_strength_pick((uint16_t)pressed);
		return motion_word;
	default:
		invalid_jump(dhalsim_yoga_blast_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Yoga Blast's command completed: its strength by the kick (light, medium, else heavy), with the window
   still long enough for it (0x08B0A4) and no projectile of his out; published as the reversal, it goes ahead
   where action_hold_plain releases the current action, else a pending reversal sets the reversal latch. Hands
   back the strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's
   D1). */
uint32_t dhalsim::yoga_blast_strength_pick(uint16_t kicks)
{
	uint32_t strength = strength_from_buttons(kicks, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)dhalsim_yoga_blast_strength_pick_data[strength / 2u];
	cycles((my.yoga_blast_motion_window < needed) ? 36 : 34);
	if (my.yoga_blast_motion_window < needed)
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
	if (!reversal_publish_held(my.yoga_blast_strength_pending, YOGA_BLAST, false, strength))
	{
		reversal_latch_set();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = YOGA_BLAST;
	my.yoga_blast_strength = my.yoga_blast_strength_pending;
	cycles(46);
	special_commit(my.yoga_blast_motion_step, 8u, committed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Blast: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dhalsim::reversal_yoga_blast(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_blast_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_blast_motion_step, 8u, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The Yoga Flame's command (0x08B118): back, down-back, down, down-forward, forward and a punch pressed or
   released, each within its window. (The original leaves its steps' d0 to the reader, which reads only
   its high byte, clear.) 'motion_word' the command's leftover word (step offset, buttons tested or the strength
   picked) (the original's D1). */
void dhalsim::yoga_flame_motion(uint32_t &motion_word)
{
	const uint8_t step = my.yoga_flame_motion_step;
	uint32_t pressed = 0;

	set_low_word(motion_word, dhalsim_yoga_flame_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		if (motion_direction_first(my.yoga_flame_motion_step, STICK_BACK))
			motion_window_pick(my.yoga_flame_motion_window, dhalsim_move_84_data);
		return;
	case 2:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN_BACK, 24))
			motion_window_pick(my.yoga_flame_motion_window, dhalsim_move_84_data);
		return;
	case 4:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN, 24))
			motion_window_pick(my.yoga_flame_motion_window, dhalsim_move_84_data);
		return;
	case 6:
		if (motion_direction_next(my.yoga_flame_motion_step, my.yoga_flame_motion_window, STICK_DOWN_FORWARD, 24))
			motion_window_pick(my.yoga_flame_motion_window, dhalsim_move_84_data);
		return;
	case 8:    /* forward, and a punch */
		if (motion_forward(my.yoga_flame_motion_step, my.yoga_flame_motion_window, 24) && motion_press(PUNCHES, true, motion_word, pressed))
			motion_word = yoga_flame_strength_pick((uint16_t)pressed);
		return;
	case 10:    /* a punch */
		if (!motion_window_out(my.yoga_flame_motion_step, my.yoga_flame_motion_window, 28) && motion_press(PUNCHES, false, motion_word, pressed))
			motion_word = yoga_flame_strength_pick((uint16_t)pressed);
		return;
	default:
		invalid_jump(dhalsim_yoga_flame_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Yoga Flame's command completed: its strength by the punch (light, medium, else heavy), with the window
   still long enough for it (0x08B244) and no projectile of his out; published as the reversal, it goes ahead
   where action_hold_plain releases the current action, else a pending reversal sets the reversal latch. Hands
   back the strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's
   D1). */
uint32_t dhalsim::yoga_flame_strength_pick(uint16_t punches)
{
	uint32_t strength = strength_from_buttons(punches, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)dhalsim_yoga_flame_strength_pick_data[strength / 2u];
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
	if (!reversal_publish_held(my.yoga_flame_strength_pending, YOGA_FLAME, false, strength))
	{
		reversal_latch_set();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = YOGA_FLAME;
	my.yoga_flame_strength = my.yoga_flame_strength_pending;
	cycles(46);
	special_commit(my.yoga_flame_motion_step, 8u, committed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Flame: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dhalsim::reversal_yoga_flame(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_flame_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_flame_motion_step, 8u, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The Yoga Inferno's command (0x08B2BE), read only while reaction_gate allows it: back, down-back, down,
   down-forward twice over, then forward and a punch pressed or released, each within its window. 'motion_word'
   the command's leftover word (step offset, buttons tested) (the original's D1). */
uint32_t dhalsim::yoga_inferno_motion(uint32_t motion_word)
{
	cycles(18);
	const bool allowed = reaction_gate();
	cycles(allowed ? 8 : 10);
	if (!allowed)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.yoga_inferno_motion_step;
	uint32_t pressed = 0;
	set_low_word(motion_word, dhalsim_yoga_inferno_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		if (motion_direction_first(my.yoga_inferno_motion_step, STICK_BACK))
			yoga_inferno_window_pick();
		return motion_word;
	case 2:
		yoga_inferno_motion_next(STICK_DOWN_BACK, 24);
		return motion_word;
	case 4:
		yoga_inferno_motion_next(STICK_DOWN, 24);
		return motion_word;
	case 6:
		yoga_inferno_motion_next(STICK_DOWN_FORWARD, 24);
		return motion_word;
	case 8:
		yoga_inferno_motion_next(STICK_BACK, 24);
		return motion_word;
	/* the original's second half-circle charges 28 while its window lasts */
	case 10:
		yoga_inferno_motion_next(STICK_DOWN_BACK, 28);
		return motion_word;
	case 12:
		yoga_inferno_motion_next(STICK_DOWN, 28);
		return motion_word;
	case 14:
		yoga_inferno_motion_next(STICK_DOWN_FORWARD, 28);
		return motion_word;
	case 16:    /* forward, and a punch */
		if (motion_forward(my.yoga_inferno_motion_step, my.yoga_inferno_motion_window, 28) && motion_press(PUNCHES, true, motion_word, pressed))
			return yoga_inferno_strength_pick((uint8_t)pressed);
		return motion_word;
	case 18:    /* a punch */
		if (!motion_window_out(my.yoga_inferno_motion_step, my.yoga_inferno_motion_window, 28) && motion_press(PUNCHES, false, motion_word, pressed))
			return yoga_inferno_strength_pick((uint8_t)pressed);
		return motion_word;
	default:
		invalid_jump(dhalsim_yoga_inferno_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Yoga Inferno's next direction within its window. 'open_cycles' the window test's charge while it lasts. */
void dhalsim::yoga_inferno_motion_next(uint8_t direction, int open_cycles)
{
	if (motion_direction_next(my.yoga_inferno_motion_step, my.yoga_inferno_motion_window, direction, open_cycles))
		yoga_inferno_window_pick();
}

/* The Yoga Inferno's window: a random one of the table's 32 (0x08B48C), 8 frames longer. */
void dhalsim::yoga_inferno_window_pick(void)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	const uint32_t random = rng(ignored, zero);
	my.yoga_inferno_motion_window = dhalsim_motion_windows[random & 0x1Fu];
	my.yoga_inferno_motion_window += 8u;
	cycles(62);
}

/* The Yoga Inferno's command completed: its strength is heavy whatever the punch (the original tests the
   light and medium bits as for the others' strengths, and sets the heavy one each way). With at least 8
   frames left of the window and no projectile of his out, published as the reversal, it goes ahead where
   action_hold releases the current action, else a pending reversal sets the reversal latch. Hands back the
   strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t dhalsim::yoga_inferno_strength_pick(uint8_t punches)
{
	strength_from_buttons(punches, LIGHT_PUNCH, MEDIUM_PUNCH);
	uint32_t strength = STRENGTH_HEAVY;
	cycles((my.yoga_inferno_motion_window < 8u) ? 30 : 28);
	if (my.yoga_inferno_motion_window < 8u)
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
	if (!reversal_publish_held(my.yoga_inferno_strength_pending, YOGA_INFERNO, true, strength))
	{
		reversal_latch_set();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = YOGA_INFERNO;
	my.yoga_inferno_strength = my.yoga_inferno_strength_pending;
	cycles(46);
	special_commit(my.yoga_inferno_motion_step, 0u, committed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Inferno: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dhalsim::reversal_yoga_inferno(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_inferno_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_inferno_motion_step, 0u, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The Yoga Fire's forward step (its command, down, down-forward, forward and a punch, is read by
   motion_driver): within the window, forward, and then a punch may end it at once. 'motion_word' the command's
   leftover word (buttons tested) (the original's D1). */
uint32_t dhalsim::yoga_fire_motion_forward(uint32_t motion_word)
{
	uint32_t pressed = 0;

	if (motion_forward(my.yoga_fire_motion_step, my.yoga_fire_motion_window, 24) && motion_press(PUNCHES, true, motion_word, pressed))
		return yoga_fire_strength_pick((uint8_t)pressed);
	return motion_word;
}

/* The Yoga Fire's last step: within the window, a punch pressed or released. 'motion_word' the command's leftover
   word (buttons tested) (the original's D1). */
uint32_t dhalsim::yoga_fire_motion_punch(uint32_t motion_word)
{
	uint32_t pressed = 0;

	if (!motion_window_out(my.yoga_fire_motion_step, my.yoga_fire_motion_window, 24) && motion_press(PUNCHES, false, motion_word, pressed))
		return yoga_fire_strength_pick((uint8_t)pressed);
	return motion_word;
}

/* The Yoga Fire's command completed: its strength by the punch (light, medium, else heavy), with the window
   still long enough for it (0x08B5D2) and no projectile of his out; published as the reversal, it goes ahead
   where action_hold_plain releases the current action, else, the reversal latch clear, a pending reversal sets
   it. Hands back the strength, the hold test's answer, or the scratch word the difficulty event leaves (the
   original's D1). */
uint32_t dhalsim::yoga_fire_strength_pick(uint8_t punches)
{
	uint32_t strength = strength_from_buttons(punches, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)dhalsim_yoga_fire_strength_pick_data[strength / 2u];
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
	if (!reversal_publish_held(my.yoga_fire_strength_pending, YOGA_FIRE, false, strength))
	{
		/* unlike the others' picks, the Yoga Fire's tests the reversal latch first */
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
	special_commit(my.yoga_fire_motion_step, 3u, committed, strength, strength_table, zero);
	return strength;
}

/* A pending reversal's Yoga Fire: its strength, then the commit. Hands back 1, the move committed (the
   original's D0). 'scratch' the hold test's and difficulty range's scratch word (the original's D1).
   'strength_table' the difficulty range's scratch pointer (the original's A0). */
uint32_t dhalsim::reversal_yoga_fire(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t committed = 0;

	my.yoga_fire_strength = player->reversal_strength;
	cycles(20);
	special_commit(my.yoga_fire_motion_step, 3u, committed, scratch, strength_table, p_zero);
	return committed;
}

/* The crouching punch's step by its strength (0x08B776). 'picked_strength' the picked strength or dispatch entry,
   kept across the sound (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword, kept across it (the original's D3). 'kept_pointer' the pointer
   kept across the sound request (the original's A4). */
void dhalsim::crouch_punch_pick(uint8_t curr_input_facing, uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(picked_strength, dhalsim_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_punch_step(curr_input_facing, 0u, 0u, picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_punch_step(curr_input_facing, 2u, 1u, picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		crouch_punch_step(curr_input_facing, 4u, 2u, picked_strength, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(dhalsim_crouch_punch_pick_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* A crouching punch: step with the stick held back, the next step without, and its sound. One function for the
   original's three copies, one per strength. 'picked_strength' the picked strength or dispatch entry, kept across
   the sound (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third'
   the sound request's third longword, kept across it (the original's D3). 'kept_pointer' the pointer kept across
   the sound request (the original's A4). */
void dhalsim::crouch_punch_step(uint8_t curr_input_facing, uint8_t step, uint8_t sound_variant, uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = step;
	const bool back = (curr_input_facing & STICK_BACK) != 0u;
	cycles(back ? 34 : 32);
	if (!back)
	{
		player->action_step = step + 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, picked_strength, sound_pan, third, kept_pointer);
}

/* The crouching kick's step by its strength (0x08B7D0). 'picked_strength' the picked strength or dispatch entry,
   kept across the sound (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's
   D2). 'third' the sound request's third longword, kept across it (the original's D3). 'kept_pointer' the pointer
   kept across the sound request (the original's A4). */
void dhalsim::crouch_kick_pick(uint8_t curr_input_facing, uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(picked_strength, dhalsim_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_kick_step(curr_input_facing, 0u, 0u, picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		crouch_kick_step(curr_input_facing, 2u, 1u, picked_strength, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		/* the heavy kick's sound is the medium's, in the original */
		crouch_kick_step(curr_input_facing, 4u, 1u, picked_strength, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(dhalsim_crouch_kick_pick_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* A crouching kick: the slide (the next step, its sound its own) unless the stick is held back, then step and
   its sound. One function for the original's three copies, one per strength. 'picked_strength' the picked
   strength or dispatch entry, kept across the sound (the original's D1). 'sound_pan' the sound request's pan, kept
   across it (the original's D2). 'third' the sound request's third longword, kept across it (the original's D3).
   'kept_pointer' the pointer kept across the sound request (the original's A4). */
void dhalsim::crouch_kick_step(uint8_t curr_input_facing, uint8_t step, uint8_t sound_variant, uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = step + 1u;
	const bool back = (curr_input_facing & STICK_BACK) != 0u;
	cycles(!back ? 34 : 32);
	if (!back)
	{
		cycles(16);
		return;
	}
	player->action_step = step;
	cycles(30);
	sound_req_variant(sound_variant, player, picked_strength, sound_pan, third, kept_pointer);
}

/* A jumping attack's animation in 'anim_group': its step, one on from it when moving; p_negative and p_zero
   cleared. One function for the jumping punch's and kick's (the original has it in each). 'step' the strength
   (the original's D0). 'anim_group' the anim group, as the animation's start leaves it (the original's D1). */
uint32_t dhalsim::jump_attack_animate(uint32_t step, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, bool &p_zero, bool &p_negative)
{
	uint32_t anim_loader = 0;
	cycles((player->vel_x == 0) ? 22 : 20);
	if (player->vel_x != 0)
	{
		step = (uint8_t)(step + 1u);
		cycles(4);
	}
	player->action_step = step;
	cycles(30);
	set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	p_zero = false;
	cycles(20);
	return anim_loader;
}

/* The jumping punch: its animation by its strength, one on from it when moving (anim group 0x48); the heavy
   punch from a height of 0x48 up with the stick held down is the drill instead (animation 6, the
   normal-attack state, the negative flag set). 'picked_strength' the strength the edge's decode picks, then the
   dispatch table's entry, then the anim group (the original's D1). */
uint32_t dhalsim::jump_punch_pick(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &anim_record, bool &p_zero, bool &p_negative)
{
	uint32_t anim_loader = 0;
	uint32_t anim_group = 0x48u;
	const uint32_t strength = player->action_anim_sel;
	bool drill = false;
	cycles((strength != STRENGTH_HEAVY) ? 38 : 40);
	if (strength == STRENGTH_HEAVY)
	{
		const uint16_t pos_y = player->pos_y;
		cycles((pos_y < 0x48u) ? 26 : 24);
		if (pos_y >= 0x48u)
		{
			/* the stick held down, as read (curr_input) */
			const uint16_t down = player->curr_input & 4u;
			cycles((down == 0u) ? 30 : 28);
			drill = down != 0u;
		}
	}
	if (!drill)
		anim_loader = jump_attack_animate(strength, anim_group, loader_facing, anim_record, p_zero, p_negative);
	else
	{
		uint32_t anim_index = 6u;
		cycles(26);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		player->state = PLAYER_NORMAL_ATTACK;
		p_negative = true;
		p_zero = false;
		cycles(36);
	}
	set_low_word(picked_strength, anim_group);
	return anim_loader;
}

/* The jumping kick: its animation by its strength, one on from it when moving (anim group 0x4A); any kick
   from a height of 0x48 up with the stick held down is the drill instead (animation 6 on by the strength,
   the normal-attack state, the negative flag set). 'picked_strength' the strength the edge's decode picks, then the
   dispatch table's entry, then the anim group (the original's D1). */
uint32_t dhalsim::jump_kick_pick(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &anim_record, bool &p_zero, bool &p_negative)
{
	uint32_t anim_loader = 0;
	uint32_t anim_group = 0x4Au;
	const uint32_t strength = player->action_anim_sel;
	bool drill = false;
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y < 0x48u) ? 46 : 44);
	if (pos_y >= 0x48u)
	{
		/* the stick held down, as read (curr_input) */
		const uint16_t down = player->curr_input & 4u;
		cycles((down == 0u) ? 30 : 28);
		drill = down != 0u;
	}
	if (!drill)
		anim_loader = jump_attack_animate(strength, anim_group, loader_facing, anim_record, p_zero, p_negative);
	else
	{
		uint32_t anim_index = (uint8_t)((strength >> 1) + 6u);
		cycles(30);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		player->state = PLAYER_NORMAL_ATTACK;
		p_negative = true;
		p_zero = false;
		cycles(36);
	}
	set_low_word(picked_strength, anim_group);
	return anim_loader;
}

/* The normal attacks' state (char_dispatch_c_action's row 7, 0x08B8C2; as ryu::normal_state): while the hit freeze
   lasts, counts it down; else runs the attack by its action mode (0x08B8DC): standing
   (dhalsim_normal_stand), crouching, or the drill. 'frame_word' the dispatch table's entry, then the
   frame word the animation leaves (the original's D1). */
void dhalsim::normal_state(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = p_player->action_mode;
	set_low_word(frame_word, dhalsim_normal_state_table[action_mode / 2u]);
	cycles(44);
	switch (action_mode)
	{
	case ACTION_STAND:
		dhalsim_normal_stand(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		drill(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The standing punch by its action step (0x08B900; as ryu::normal_stand_punch): the plain attacks (steps 0 to 5),
   the noogie throw and the toss. 'frame_word' the dispatch table's entry, then the frame word the animation leaves
   (the original's D1). */
void dhalsim::normal_stand_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, dhalsim_normal_stand_punch_table[step_x2 / 2u]);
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
		invalid_jump(dhalsim_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain attack by its substate (0x08B91C; as ryu::normal_plain): its start, then its animation to the end.
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::normal_plain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_action_phase_a_punch_action_step_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case ATTACK_BEGIN:
		dhalsim(p_player).normal_plain_start(frame_word, loader_facing, anim_loader);
		return;
	case ATTACK_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_action_phase_a_punch_action_step_0_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain attack's start: the substate on and the animation of its step, from the group the shared table
   (action_anim_set_by_mode_c_data) gives for its mode and phase. 'anim_group' the animation group started (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). */
void dhalsim::normal_plain_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint16_t group = (uint16_t)(player->action_phase + player->action_mode * 2u);
	anim_group = action_anim_set_by_mode_c_data[group / 2u];
	uint32_t anim_index = player->action_step;
	cycles(88);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* Animates the plain attack until its frame's sign is set, then returns him to neutral. A copy of
   anim::advance_or_return_neutral_b but for the charge before the return (10 here, 12 there). 'frame_word' the frame
   word the animation leaves (the original's D1). 'loader_facing' the loader's facing, zeroed for the return to
   neutral (the original's D2). */
void dhalsim::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The noogie throw by its substate (0x08B960): its start, then the mash. 'frame_word' the dispatch table's entry,
   then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word handed to the
   return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral (the
   original's D4). */
void dhalsim::noogie_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_action_phase_a_punch_action_step_c_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case NOOGIE_START:
		dhalsim(p_player).noogie_start(frame_word, loader_facing, anim_loader);
		return;
	case NOOGIE_MASH:
		noogie_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_action_phase_a_punch_action_step_c_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The noogie's start: the opponent's mash (0x25) and his own (0xC, damage class 7), a hold of 0xB4 frames
   (speed_select_timer's high byte) and the throw's animation (group 0x40). 'anim_group' the animation group
   started (the original's D1). */
void dhalsim::noogie_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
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
void dhalsim::noogie_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The toss throw by its substate (0x08B9F6): its start, the throw, the turn back. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word handed to
   the return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral (the
   original's D4). */
void dhalsim::toss_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_action_phase_a_punch_action_step_e_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case TOSS_START:
		dhalsim(p_player).toss_start(frame_word, loader_facing, anim_loader);
		return;
	case TOSS_HIT:
		dhalsim(p_player).toss_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case TOSS_RECOVER:
		toss_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_action_phase_a_punch_action_step_e_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The toss's start: he faces right, or left with bit 0 of the input held, the opponent the other way, and
   the throw's animation (group 0x40). 'anim_group' the animation group started (the original's D1). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
void dhalsim::toss_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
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
void dhalsim::toss_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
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
void dhalsim::toss_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The standing kick by its action step (0x08BA84; as ryu::normal_stand_kick): every step is a plain attack (the
   table's six entries are one). 'frame_word' the dispatch table's entry, then the frame word the animation leaves
   (the original's D1). */
void dhalsim::normal_stand_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, dhalsim_normal_stand_kick_table[step_x2 / 2u]);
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
		invalid_jump(dhalsim_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The crouching attacks by their phase (0x08BA9C): the punch, the kick. 'frame_word' the dispatch table's entry,
   then the frame word the animation leaves (the original's D1). */
void dhalsim::normal_crouch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, dhalsim_normal_crouch_table[action_phase / 2u]);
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
		invalid_jump(dhalsim_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching punch by its action step (0x08BAAE): every step is a plain attack (the table's six entries are
   one). 'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::normal_crouch_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, dhalsim_normal_crouch_punch_table[step_x2 / 2u]);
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
		invalid_jump(dhalsim_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The crouching kick by its action step (0x08BAC8): the even steps are plain attacks, the odd ones the slide.
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::normal_crouch_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(p_player->action_step * 2u);
	set_low_word(frame_word, dhalsim_normal_crouch_kick_table[step_x2 / 2u]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 4:
	case 8:
		normal_plain(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2:
	case 6:
	case 10:
		slide_kick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide by its substate (0x08BAE0): its start, its sound, the braking, its end. 'frame_word' the dispatch
   table's entry, then the frame word the animation leaves (the original's D1). 'frames_left' the frames-left word
   handed to the return to neutral (the original's D3). 'throw_reach' the throw reach handed to the return to neutral
   (the original's D4). */
void dhalsim::slide_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_action_phase_b_kick_action_step_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		dhalsim(p_player).slide_start(frame_word, loader_facing, anim_loader);
		return;
	case SLIDE_SOUND:
		dhalsim(p_player).slide_sound(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case SLIDE_BRAKE:
		friction_heading_advance(p_player);
		return;
	case SLIDE_END:
		anim::advance_or_return_neutral_c(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_action_phase_b_kick_action_step_2_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start: its speed by the strength (0x08BB1C), forward, braking at 0x100, no vertical motion,
   and its animation (group 0x46). 'anim_group' the animation group started (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
void dhalsim::slide_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->vel_x = dhalsim_slide_start_data[player->action_anim_sel / 2u];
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
void dhalsim::slide_sound(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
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

/* The drill by its substate (0x08BB80): its start, its flight to the ground, the landing's wait. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'frames_left' the
   frames-left word handed to the return to neutral (the original's D3). */
void dhalsim::drill(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_drill_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case DRILL_START:
		dhalsim(p_player).drill_start();
		return;
	case DRILL_FLY:
		dhalsim(p_player).drill_fly(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case DRILL_LANDED:
		drill_landed(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_drill_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The drill's start: its speeds (0x2F92F4) and its direction, 0x16 for the punch's, the kick's by its
   strength (0x08BBC0), mirrored when he faces right. */
void dhalsim::drill_start(void)
{
	player->substate += 2u;
	player->walk_velocity_ptr = 0x2F92F4u;
	my.normal_move_direction = 0x16u;
	const uint8_t action_phase = player->action_phase;
	cycles((action_phase == ATTACK_PUNCH) ? 78 : 76);
	if (action_phase != ATTACK_PUNCH)
	{
		const uint16_t strength = player->action_anim_sel;
		my.normal_move_direction = dhalsim_drill_start_data[(uint8_t)((int8_t)strength >> 1)];
		cycles(46);
	}
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 22 : 20);
	if (facing != FACING_LEFT)
	{
		my.normal_move_direction = 0x20u - my.normal_move_direction;
		cycles(32);
	}
	cycles(16);
}

/* The drill's flight: moves him in its direction and animates until he reaches the ground; there the
   landing (out of the air, the attack flags clear, its sound, a wait of 7 frames, the animation 0xA). 'frame_word'
   the ground gap, the sound's id, the anim group, then the frame word (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
void dhalsim::drill_fly(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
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
void dhalsim::drill_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The win pose (char_dispatch_g_substate5's row 7, 0x08BC0A) by its step (0x08BC16): the wait for the
   slowdown, the pose's start, then the turning or the floating pose. 'row_offset' his row's offset, its high byte
   clear (the original's D0). 'frame_word' the low word the pose's steps leave (the original's D1). 'pose_mask' the
   pose's mask, then the loader's facing (the original's D2). */
void dhalsim::win_pose(uint16_t row_offset, uint32_t &frame_word, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	/* (D0 is his row's offset, 0x1C: its high byte is clear) */
	const uint16_t step = (uint16_t)((row_offset & ~0xFFu) | player->state_variant);
	/* the dispatch table's entry, then the word the step leaves */
	uint32_t work = dhalsim_substate5_g_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case WIN_WAIT:
		win_pose_wait();
		break;
	case WIN_START:
		win_pose_start(work, pose_mask, anim_record, anim_loader);
		break;
	case WIN_TURN:
		win_pose_turn(work, anim_record);
		break;
	case WIN_FLOAT:
		win_pose_float(work, anim_record);
		break;
	default:
		invalid_jump(dhalsim_substate5_g_table_ADDRESS + (int16_t)work);
	}
	set_low_word(frame_word, work);
}

/* Once the slowdown is over, steps on with a wait of 0x3C frames. */
void dhalsim::win_pose_wait(void)
{
	const uint8_t slowing = slowdown;
	cycles((slowing != 0u) ? 22 : 20);
	if (slowing == 0u)
	{
		player->state_variant += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3C00u;
		cycles(32);
	}
	cycles(16);
}

/* At the wait's end starts the win pose: the knockdown latch and the pose's flag, then a pose drawn by a
   random bit of a mask (the linked game's 0x5555; else 0x1088 for the first round won, 0xEF77 after): a
   clear bit turns him round (animation 0 of group 0x4E), a set one, or a pose the linked game forces,
   floats him (animation 1, the camera raised). 'pose_group' the animation group started (the original's D1).
   'pose_mask' the pose's random mask, then the loader's facing (the original's D2). */
void dhalsim::win_pose_start(uint32_t &pose_group, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t rng_taps = 0;

	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((wait - 1u & 0xFFu) << 8u);
	cycles((wait != 1u) ? 26 : 24);
	if (wait != 1u)
	{
		cycles(16);
		return;
	}
	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	win_pose_begun = 1u;
	set_low_word(pose_mask, 0x5555u);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 78 : 76);
	bool forced = false;
	if (linked == 0u)
	{
		set_low_word(pose_mask, 0x1088u);
		const uint8_t rounds_won = player->rounds_won;
		cycles((rounds_won == 1u) ? 34 : 32);
		if (rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEF77u);
			cycles(8);
		}
	}
	else
	{
		const uint8_t pose_forced = linked_pose_forced;
		cycles((pose_forced == 0u) ? 22 : 20);
		forced = pose_forced != 0u;
		if (forced)
			cycles(10);
	}
	if (!forced)
	{
		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		const uint32_t bit = shl32(1u, (int)(random & 0xFu));
		cycles((pose_mask & bit) == 0u ? 24 : 22);
		if ((pose_mask & bit) == 0u)
		{
			uint32_t anim_index = 0u;
			uint32_t anim_group = 0x4Eu;
			cycles(22);
			set_animation(player, anim_index, anim_group, pose_mask, anim_record, anim_loader, negative);
			set_low_word(pose_group, anim_group);
			return;
		}
	}
	player->state_variant += 2u;
	player->camera_raise = 1u;
	uint32_t anim_index = 1u;
	uint32_t anim_group = 0x4Eu;
	cycles(54);
	set_animation(player, anim_index, anim_group, pose_mask, anim_record, anim_loader, negative);
	set_low_word(pose_group, anim_group);
}

/* The turning pose: turns round on each marked frame of the animation. 'frame_word' the frame word the animation
   leaves, in its low word (the original's D1). */
void dhalsim::win_pose_turn(uint32_t &frame_word, uint32_t &anim_record)
{
	uint32_t frame_slot = frame_word;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->facing ^= 1u;
		cycles(20);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	set_low_word(frame_word, frame_slot);
}

/* The floating pose: animates on the unmarked frames; on the marked ones rises and sinks by the table at
   0x2F8EF4, a step a frame (the timer's high byte, 0 to 0x1F). 'frame_word' the frame word of the record the advance
   left (the original's D1). 'anim_record' the advance's animation record, or the float table's entry (the original's
   A0). */
void dhalsim::win_pose_float(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame == 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	const uint8_t float_step = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((float_step + 1u & 0xFFu) << 8u);
	player->speed_select_timer &= 0x1FFFu;
	anim_record = 0x2F8EF4u + (int16_t)((int8_t)float_step * 2u * 2u);
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)(int16_t)DATA16(anim_record) << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
	cycles(160);
}

/* The special-move state (char_dispatch_f_reversal_state's row 7, entered from player_arm_special): during the hit
   freeze counts it down; else runs the move his command committed by its id (0x08BCEC). 'frame_word' the dispatch
   table's entry, then the frame word the animation leaves (the original's D1). 'anim_loader' the animation loader's
   address (the original's A4). */
void dhalsim::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze_counter = p_player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	/* d0 is his row's offset (0x1C): its high byte is clear */
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->dhalsim.special_id);
	set_low_word(frame_word, dhalsim_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case YOGA_BLAST:
		yoga_blast(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_TELEPORT:
		yoga_teleport(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_FIRE:
		yoga_fire(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_FLAME:
		yoga_flame(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case YOGA_INFERNO:
		yoga_inferno(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Blast by its substate (0x08BD02): its start, the flame's release, the recovery. 'frame_word' the dispatch
   table's entry, then the frame word the animation leaves (the original's D1). 'sound_pan' the sound request's pan,
   then the loader's facing (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_blast(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_yoga_blast_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = dhalsim(p_player).special_start(p_player->dhalsim.yoga_blast_strength, 0x56u, sound_pan, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		dhalsim(p_player).blast_release(p_player->dhalsim.yoga_blast_strength, frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		flame_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_yoga_blast_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Fire's and Yoga Blast's start: the move's cry, a wait of 0xA frames for the end's sound, and
   the animation of its strength in its group (the Yoga Fire's 0x4C, the Yoga Blast's 0x56). One function
   for the original's two copies. Returns the animation group started (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t dhalsim::special_start(const uint8_t &strength, uint32_t anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t cry = 0x1560080u;
	cycles(46);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | 0xAu;
	uint32_t anim_index = strength >> 1;
	uint32_t started_group = anim_group;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, started_group, loader_facing, anim_record, anim_loader, negative);
	return started_group;
}

/* The Yoga Blast's flame, the human's and the computer's: on animation frame 4, a Yoga Flame projectile of
   variant 6 on from the strength at his place, his; animates. One function for the original's two
   copies. 'frame_slot' the frame word the animation leaves (the original's D1). 'anim_record' the animation record's
   address, the free list's top the allocation leaves on the way (the original's A0). 'p_object' the projectile where
   one was allocated (the original's A4). */
void dhalsim::blast_release(const uint8_t &strength, uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 4u) ? 26 : 24);
	if (frame != 4u)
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
		object->variant = strength + 6u;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(148);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* The Yoga Teleport by its substate (0x08BDD0): its start, the vanishing, the time away, the reappearing.
   'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1). 'sound_pan'
   the sound request's pan, then the loader's facing (the original's D2). 'third' the sound request's third longword
   (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_teleport(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_yoga_teleport_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TELEPORT_START:
		dhalsim(p_player).yoga_teleport_start(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case TELEPORT_VANISH:
		dhalsim(p_player).teleport_vanish(false, frame_word, sound_pan, anim_record, anim_loader);
		return;
	case TELEPORT_GONE:
		dhalsim(p_player).teleport_gone(false, frame_word, sound_pan, third, anim_loader);
		return;
	case TELEPORT_REAPPEAR:
		yoga_teleport_reappear(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_yoga_teleport_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Teleport's start: the opponent's x as the place to go by, its animation (0 of group 0x54), the
   cry and the teleport's sound, then the vanishing at once. 'sound_id' the sounds' ids, then the frame word the
   vanishing leaves (the original's D1). 'sound_pan' the loader's facing, then the sounds' pan (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_teleport_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	teleport_vanish(false, sound_id, sound_pan, anim_record, anim_loader);
}

/* The teleport's vanishing, the human's (cpu false) or the computer's: animates; on a marked frame steps
   on with the vanishing's 0xC frames and the reappearing's 8 and the animation 2 of group 0x54. One
   function for the original's two copies (on their own bytes). 'frame_word' the frame word the animation leaves, or
   the anim group started (the original's D1). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::teleport_vanish(bool cpu, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint8_t &vanish_timer = cpu ? my.cpu_teleport_vanish_timer : my.yoga_teleport_vanish_timer;
	uint8_t &reappear_timer = cpu ? my.cpu_teleport_reappear_timer : my.yoga_teleport_reappear_timer;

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
	vanish_timer = 0xCu;
	reappear_timer = 8u;
	frame_word = 0x54u;
	uint32_t anim_index = 2u;
	bool negative = false;
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The teleport's time away, the human's (cpu false) or the computer's: when the vanishing's frames are
   out, his new x (teleport_target_x) and, once, the teleport's sound; when the reappearing's are, steps on.
   One function for the original's two copies (on their own bytes). 'sound_id' the new x's low word, then the
   teleport's sound id (the original's D1). */
void dhalsim::teleport_gone(bool cpu, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint8_t &vanished = cpu ? my.cpu_teleport_vanished : my.yoga_teleport_vanished;
	uint8_t &vanish_timer = cpu ? my.cpu_teleport_vanish_timer : my.yoga_teleport_vanish_timer;
	uint8_t &reappear_timer = cpu ? my.cpu_teleport_reappear_timer : my.yoga_teleport_reappear_timer;

	const uint8_t was_vanished = vanished;
	cycles((was_vanished != 0u) ? 22 : 20);
	if (was_vanished == 0u)
	{
		const uint8_t vanish_left = vanish_timer;
		vanish_timer = vanish_left - 1u;
		cycles((vanish_left != 1u) ? 26 : 24);
		if (vanish_left != 1u)
		{
			cycles(16);
			return;
		}
		cycles(18);
		player->pos_x = teleport_target_x(cpu, sound_id);
		cycles(12);
	}
	cycles(10);
	const uint8_t now_vanished = vanished;
	cycles((now_vanished != 0u) ? 22 : 20);
	if (now_vanished == 0u)
	{
		sound_id = 0x1920191u;
		cycles(30);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		vanished = 1u;
		cycles(16);
	}
	const uint8_t reappear_left = reappear_timer;
	reappear_timer = reappear_left - 1u;
	cycles((reappear_left != 1u) ? 26 : 24);
	if (reappear_left == 1u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Yoga Teleport's reappearing: animates; on a marked frame, the human's neutral stand. 'frame_word' the frame
   word the animation leaves (the original's D1). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::yoga_teleport_reappear(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The teleport's new x, the human's (cpu false: by the Yoga Teleport's strength, 0x08BE7A) or the
   computer's (by the action's strength, 0x0B0590): his own x where the table has 0, else the table's
   distance from the place noted at the start, on his side of it. One function for the original's two
   copies (on their own bytes and tables, the same numbers). Returns his new x (the original's D0). 'result_word' the
   word it leaves: the new x when it moves him, else as it was (the original's D1). */
uint32_t dhalsim::teleport_target_x(bool cpu, uint32_t &result_word)
{
	uint16_t low_word = (uint16_t)result_word;

	const uint32_t strength = cpu ? player->action_anim_sel : my.yoga_teleport_strength;
	const uint16_t distance = cpu ? dhalsim_teleport_target_x_data[strength / 2u] : dhalsim_offset_pick_data[strength / 2u];
	uint32_t new_x = distance;
	cycles((distance == 0u) ? 40 : 38);
	if (distance == 0u)
	{
		new_x = (uint16_t)player->pos_x;
		cycles(28);
	}
	else
	{
		const uint16_t &target_x = cpu ? my.cpu_teleport_target_x : my.yoga_teleport_target_x;
		const uint16_t from_target = target_x - player->pos_x;
		cycles((int16_t)from_target >= 0 ? 34 : 32);
		if ((int16_t)from_target < 0)
		{
			new_x = (uint16_t)(0u - new_x);
			cycles(4);
		}
		new_x = (uint16_t)(new_x + target_x);
		low_word = (uint16_t)new_x;
		cycles(32);
	}
	set_low_word(result_word, low_word);
	return new_x;
}

/* The Yoga Fire by its substate (0x08BEF0): its start, the fire, the recovery. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'sound_pan' the sound request's pan, then the
   loader's facing (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_fire(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_yoga_fire_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = dhalsim(p_player).special_start(p_player->dhalsim.yoga_fire_strength, 0x4Cu, sound_pan, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		dhalsim(p_player).yoga_fire_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		yoga_fire_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_yoga_fire_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Fire's fire: on animation frame 1, a Yoga Fire projectile of its strength at his place, his;
   reloads the animation's timer and animates. 'frame_slot' the frame word the animation leaves (the original's D1).
   'anim_record' the animation record's address, the timer's reload on the way (the original's A0). 'p_object' the
   projectile where one was allocated (the original's A4). */
void dhalsim::yoga_fire_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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
	anim_record = dhalsim_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* The Yoga Fire's recovery: returns to neutral when the hold's frames (the timer's high byte) are out;
   until then counts the sound's wait (its low byte) down to the end's sound (0x7E, player 2's 0x154) on his
   side, and animates. 'frame_word' the frame word the animation leaves, kept across the end's sound (the original's
   D1). 'loader_facing' the loader's facing, kept across the end's sound (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_fire_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hold = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((hold - 1u) & 0xFFu) << 8u);
	cycles((hold == 1u) ? 26 : 28);
	if (hold == 1u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, player);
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
				sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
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
				third = 0x2800200u;
				cycles(38);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The Yoga Flame by its substate (0x08BFC4): its start, the flame, the recovery. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). 'sound_pan' the sound request's pan, then the
   loader's facing (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::yoga_flame(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_yoga_flame_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = dhalsim(p_player).yoga_flame_start(sound_pan, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		dhalsim(p_player).yoga_flame_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		flame_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_yoga_flame_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Flame's start: the move's cry, a wait of 0xA frames for the end's sound, and the animation 3 on
   from its strength in group 0x4C. Returns the animation group started (the original's D1). 'loader_facing' the low
   byte the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t dhalsim::yoga_flame_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
void dhalsim::yoga_flame_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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

/* The Yoga Inferno by its substate (0x08C08E): its start, the super's flash, the hold, the flames' release,
   the recovery (its start, flash and release the computer's, which the original has twice). 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'anim_loader' the animation
   loader's address (the original's A4). */
void dhalsim::yoga_inferno(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_yoga_inferno_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case INFERNO_START:
		frame_word = dhalsim(p_player).yoga_inferno_start(sound_pan, third, anim_record, anim_loader);
		return;
	case INFERNO_FLASH:
		dhalsim(p_player).yoga_inferno_flash(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case INFERNO_HOLD:
		dhalsim(p_player).yoga_inferno_hold();
		return;
	case INFERNO_RELEASE:
		dhalsim(p_player).yoga_inferno_release(frame_word, anim_record, anim_loader);
		return;
	case INFERNO_RECOVER:
		flame_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_yoga_inferno_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Yoga Inferno's hold: until the hold gate opens; then steps on, the action unlocked and the sprite's
   trails on. (The original's charges differ from the computer's copy, cpu_yoga_inferno_hold.) */
void dhalsim::yoga_inferno_hold(void)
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
	cycles(64);
}

/* The Yoga Inferno's start, the human's and the computer's: the move's cry, the action locked, a wait of
   0xA frames and its animation (6 of group 0x4C). The original has it twice (0x08C098, 0x0B0234). Returns the
   animation group started (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the
   sound's pan on the way (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::yoga_inferno_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t cry = 0x1560080u;
	cycles(46);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	player->action_lock = 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | 0xAu;
	uint32_t anim_index = 6u;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The Yoga Inferno's flash: on animation frame 4, the super's effect; else animates. The original has it
   twice. 'effect_pointer' the pointer the super's effect starts from, zeroed (the original's A4). */
void dhalsim::yoga_inferno_flash(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &effect_pointer)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 4u) ? 26 : 24);
	if (frame == 4u)
	{
		player->substate += 2u;
		cycles(28);
		effect_pointer = 0u;
		super_effect_start(player, frame_slot, sound_pan, third, effect_pointer);
		return;
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Yoga Inferno's flames: on animation frame 1, the projectile of type 0x09 at his place, his;
   animates. The original has it twice. 'frame_slot' the frame word the animation leaves (the original's D1).
   'anim_record' the animation record's address, the free list's top the allocation leaves on the way (the
   original's A0). 'p_object' the projectile where one was allocated (the original's A4). */
void dhalsim::yoga_inferno_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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
		object->obj_type = PROJ_DHALSIM_PROJECTILE_09;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(116);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* The computer's attacks (char_dispatch_l_action's row 7): during the hit freeze counts it down (setting the byte
   of yoga_inferno_strength_pending to 1 each frame but the last); else its normals by their mode
   (0x0AFA2E) or, in its move mode, its special moves by their phase (0x0B0140). 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze_counter = p_player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		const uint8_t left = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			p_player->dhalsim.yoga_inferno_strength_pending = 1u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	const uint8_t cpu_move_mode = p_player->cpu_move_mode;
	cycles((cpu_move_mode != 0u) ? 22 : 24);
	if (cpu_move_mode == 0u)
	{
		/* d0 is his row's offset (0x1C): its high byte is clear */
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, dhalsim_cpu_dispatch_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			cpu_stand_normal(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			cpu_crouch_normal(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_JUMP:
			cpu_drill(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(dhalsim_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, cpu_normal_dispatch_f_table[action_phase / 2u]);
	cycles(44);
	switch (action_phase)
	{
	case CPU_YOGA_BLAST:
		dhalsim_cpu_yoga_blast(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_YOGA_INFERNO:
		cpu_yoga_inferno(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_YOGA_FIRE:
		cpu_yoga_fire(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_YOGA_FLAME:
		cpu_yoga_flame(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_YOGA_TELEPORT:
		cpu_yoga_teleport(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cpu_normal_dispatch_f_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing attacks by their phase (0x0AFA40): the punch, the kick. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::cpu_stand_normal(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, dhalsim_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its strength (0x0AFA50). 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). */
void dhalsim::cpu_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = p_player->action_anim_sel;
	set_low_word(frame_word, dhalsim_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_punch_light(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_medium(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_heavy(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's light standing punch by its substate (0x0AFA62): its start, its animation. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::cpu_punch_light(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		cpu_punch_light_start(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: step 0, or 1 with the attack set up, and its sound; then, as the original runs on into it,
   the medium punch's handler (in its animation's substate now). 'entry_substate' the substate, handed to the
   animation's start (the original's D0). 'frame_word' the animation's start's word, then the frame word the medium
   punch leaves (the original's D1). */
void dhalsim::cpu_punch_light_start(uint16_t entry_substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	player->action_step = 0u;
	const uint8_t ai_attack_setup = player->ai_attack_setup;
	cycles((ai_attack_setup == 0u) ? 54 : 52);
	if (ai_attack_setup != 0u)
	{
		player->action_step = 1u;
		cycles(16);
	}
	cycles(18);
	player_methods(player).action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
	cycles(22);
	sound_req_variant(0u, player, frame_word, loader_facing, third, anim_loader);
	p_player = player;
	cpu_punch_medium(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's medium standing punch by its substate (0x0AFA92): its start, its animation, the noogie's
   mash. 'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's D1).
   'loader_facing' the low byte the animation's loader leaves, the sound's pan on the way (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_punch_medium(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		frame_word = cpu_punch_medium_start(substate, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW:
		cpu_noogie_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: with a throw tried and taken, the noogie (step 6: the opponent's mash and his own, a hold of
   0xB4 frames, the throw's animation) and its mash at once; else the punch (cpu_attack_start: steps 3 and
   2, near under 0x30). 'entry_substate' the substate, or the throw's kind (0, the noogie) (the original's D0).
   Returns the frame word: the throw's animation group, then what the mash leaves, or what the punch's start leaves
   (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_record' the animation
   record's address (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::cpu_punch_medium_start(uint32_t entry_substate, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t frame_word = 0;
	ram_ptr<struct player> player = p_player;

	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 22 : 20);
	if (throw_try != 0u)
	{
		entry_substate = 0u;
		uint32_t ignored = 0;
		bool no_throw = false;
		cycles(22);
		player_methods(player).throw_attempt_grounded(entry_substate, ignored, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW;
			player->action_step = STEP_NOOGIE;
			cycles(54);
			player_methods(player).mash_arm_opponent(0x25u);
			uint32_t pending_damage_class = 7u;
			cycles(26);
			anim_loader = player_methods(player).mash_timer(0xCu, pending_damage_class);
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xB400u;
			uint32_t anim_index = player->action_step;
			frame_word = 0x40u;
			bool negative = false;
			cycles(50);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			p_player = player;
			cpu_noogie_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return frame_word;
		}
	}
	dhalsim(player).cpu_attack_start((uint16_t)entry_substate, 3u, 0x30u, 1u, frame_word, loader_facing, third, anim_record, anim_loader);
	p_player = player;
	return frame_word;
}

/* The computer's noogie mash: noogie_mash but for the sound, here on frame 0x85 and not on the blows. 'frame_word'
   the facing, the sound's id, then the frame word the animation leaves (the original's D1). 'loader_facing' the
   loader's facing, the hit's class on the way (the original's D2). 'frames_left' the frames-left word, the hit's
   variant on the way (the original's D3). 'throw_reach' the throw reach, the hit's x offset on the way (the
   original's D4). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_noogie_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	const auto let_go = [&]() {
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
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
	mash_tick_opponent(player, frame_word, loader_facing, frames_left, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		let_go();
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
		p_player = player;
		return;
	}
	cycles(((uint8_t)player->anim_frame != 0x85u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 0x85u)
	{
		frame_word = 0x1560080u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
		cycles(10);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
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
	frame_word = player_methods(player).hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, anim_record, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The computer's heavy standing punch by its substate (0x0AFB7A): its start, its animation, the toss's
   throw and its end. 'frame_word' the dispatch table's entry, then the frame word the animation leaves (the
   original's D1). 'third' the sound request's third longword, the frames-left word on return (the original's D3).
   'throw_reach' the throw reach, the toss's damage on the way (the original's D4). 'anim_record' the animation
   record's address (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_punch_heavy(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		dhalsim(p_player).cpu_punch_heavy_start(substate, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader);
		return;
	case CPU_THROW:
		dhalsim(p_player).cpu_toss_hit(frame_word, loader_facing, throw_reach, anim_record, anim_loader);
		return;
	case CPU_THROW_RECOVER:
		cpu_toss_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: with a throw tried and taken, the toss (step 7: he turns from the side he saved, the
   opponent the other way, the throw's animation and sound) and its throw at once; else the punch
   (cpu_attack_start: steps 5 and 4, near under 0x3C). 'entry_substate' the substate, or the throw's kind (1, the
   toss) (the original's D0). 'sound_id' the throw's sound id, then the frame word the toss leaves (the original's
   D1). 'loader_facing' the low byte the animation's loader leaves, the sound's pan on the way (the original's D2).
   'anim_record' the animation record's address (the original's A0). 'anim_loader' the animation loader's address
   (the original's A4). */
void dhalsim::cpu_punch_heavy_start(uint32_t entry_substate, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 22 : 20);
	if (throw_try != 0u)
	{
		entry_substate = 1u;
		uint32_t ignored = 0, ignored_2 = 0;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(entry_substate, ignored, loader_facing, third, throw_reach, anim_record, ignored_2, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW;
			player->action_step = STEP_TOSS;
			const uint8_t facing = player->facing_saved ^ 1u;
			player->step_index = facing;
			player->facing = facing;
			mem_write8((int16_t)player->opponent + 0x12u, player->facing ^ 1u);
			uint32_t anim_index = player->action_step;
			uint32_t anim_group = 0x40u;
			bool negative = false;
			cycles(154);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			sound_id = 0x1390063u;
			cycles(30);
			sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
			cycles(10);
			cpu_toss_hit(sound_id, loader_facing, throw_reach, anim_record, anim_loader);
			return;
		}
	}
	cpu_attack_start((uint16_t)entry_substate, 5u, 0x3Cu, 2u, sound_id, loader_facing, third, anim_record, anim_loader);
}

/* The computer's toss: toss_hit without the sound (its start made it). 'frame_word' the facing the hit comes from,
   then the frame word the animation leaves (the original's D1). 'hit_class' the hit's class (0xC) (the original's
   D2). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::cpu_toss_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		hit_class = 0xCu;
		set_low_byte(frame_word, player->facing);
		frame_word ^= 1u;
		cycles(62);
		hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's toss's end: toss_recover with the caller's a0 for the animation's record. 'frame_word' the frame
   word the animation leaves, or his new facing (the original's D1). */
void dhalsim::cpu_toss_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint16_t anim_frame = player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		set_low_byte(frame_word, player->facing);
		frame_word ^= 1u;
		player->facing = frame_word;
		player->facing_latch = frame_word;
		cycles(54);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* The computer's standing kick by its strength (0x0AFC52). 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). */
void dhalsim::cpu_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = p_player->action_anim_sel;
	set_low_word(frame_word, dhalsim_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_attack(dhalsim_cpu_stand_kick_light_table, dhalsim_cpu_stand_kick_light_table_ADDRESS, 1u, 0x33u, 0u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_attack(dhalsim_cpu_attack_table, dhalsim_cpu_attack_table_ADDRESS, 3u, 0x38u, 1u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_attack(dhalsim_cpu_stand_kick_heavy_table, dhalsim_cpu_stand_kick_heavy_table_ADDRESS, 5u, 0x42u, 2u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A computer's normal of a start and an animation, by its own table: its start (cpu_attack_start with
   far_step, near_gap and sound_variant), then its animation to the end. One function for the original's
   five (the standing kicks', the medium and heavy crouching punches'). 'frame_word' the frame word the animation
   advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing
   set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers
   (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value
   on the way (the original's A4). */
void dhalsim::cpu_attack(const uint16_t *table, uint32_t table_address, uint8_t far_step, uint16_t near_gap, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		dhalsim(p_player).cpu_attack_start(substate, far_step, near_gap, sound_variant, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_ATTACK_ANIMATE:
		{ uint32_t scratch = 0; anim::advance_or_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player); }
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* A computer's normal's start: far_step, or the step before it (the near one) when the opponent is
   nearer than near_gap, or with the attack set up as 2; its animation and its sound. One function for the
   original's seven copies. 'entry_substate' the substate, handed to the animation's start (the original's D0).
   'frame_word' the animation's start's word, kept across the sound (the original's D1). 'sound_third' the sound
   request's third longword (the original's D3). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::cpu_attack_start(uint16_t entry_substate, uint8_t far_step, uint16_t near_gap, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_step = far_step;
	const uint8_t ai_attack_setup = player->ai_attack_setup;
	cycles((ai_attack_setup == 0u) ? 54 : 52);
	if (ai_attack_setup == 0u)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= near_gap) ? 26 : 24);
		if (x_gap < near_gap)
		{
			player->action_step = far_step - 1u;
			cycles(16);
		}
	}
	else
	{
		const uint8_t setup = player->ai_attack_setup;
		cycles((setup != 2u) ? 26 : 24);
		if (setup == 2u)
		{
			player->action_step = far_step - 1u;
			cycles(26);
		}
	}
	cycles(18);
	action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
	cycles(14);
	sound_req_variant(sound_variant, player, frame_word, loader_facing, sound_third, anim_loader);
}

/* The computer's crouching attacks by their phase (0x0AFD3C): the punch, the kick. 'frame_word' the dispatch table's
   entry, then the frame word the animation leaves (the original's D1). */
void dhalsim::cpu_crouch_normal(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = p_player->action_phase;
	set_low_word(frame_word, dhalsim_cpu_crouch_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_crouch_punch(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_crouch_kick(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching punch by its strength (0x0AFD4C). 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). */
void dhalsim::cpu_crouch_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = p_player->action_anim_sel;
	set_low_word(frame_word, dhalsim_cpu_crouch_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_crouch_punch_light(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_attack(dhalsim_cpu_crouch_punch_medium_table, dhalsim_cpu_crouch_punch_medium_table_ADDRESS, 3u, 0x2Fu, 1u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_attack(dhalsim_cpu_crouch_punch_heavy_table, dhalsim_cpu_crouch_punch_heavy_table_ADDRESS, 5u, 0x2Fu, 2u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's light crouching punch by its substate (0x0AFD5E): its start, its animation. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the return to
   neutral (the original's D4). */
void dhalsim::cpu_crouch_punch_light(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_crouch_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		dhalsim(p_player).cpu_crouch_punch_light_start(substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_crouch_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: step 1, or 0 when the opponent is nearer than 0x2F without the attack set up; its animation
   and its sound. 'entry_substate' the substate, handed to the animation's start (the original's D0). 'frame_word'
   the animation's start's word, kept across the sound (the original's D1). 'sound_third' the sound request's third
   longword (the original's D3). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::cpu_crouch_punch_light_start(uint16_t entry_substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->action_step = 1u;
	const uint8_t ai_attack_setup = player->ai_attack_setup;
	cycles((ai_attack_setup != 0u) ? 54 : 52);
	if (ai_attack_setup == 0u)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= 0x2Fu) ? 26 : 24);
		if (x_gap < 0x2Fu)
		{
			player->action_step = 0u;
			cycles(16);
		}
	}
	cycles(18);
	action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
	cycles(14);
	sound_req_variant(0u, player, frame_word, loader_facing, sound_third, anim_loader);
}

/* The computer's crouching kick by its strength (0x0AFE26). 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). 'sound_third' the sound request's third longword (the original's
   D3). 'hit_offset_x' the hit effect's x offset handed to the return to neutral (the original's D4). 'anim_record'
   the animation record's address (the original's A0). */
void dhalsim::cpu_crouch_kick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = p_player->action_anim_sel;
	set_low_word(frame_word, dhalsim_cpu_crouch_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_crouch_kick_light(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_crouch_kick_slide(dhalsim_cpu_crouch_kick_slide_table, dhalsim_cpu_crouch_kick_slide_table_ADDRESS, 3u, 0x3Cu, 1u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_crouch_kick_slide(dhalsim_cpu_crouch_kick_heavy_table, dhalsim_cpu_crouch_kick_heavy_table_ADDRESS, 5u, 0x38u, 2u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's light crouching kick by its substate (0x0AFE38): its start, the kick's animation, or the
   slide's start, sound, braking and end (the shared code's). 'frame_word' the dispatch table's entry, then the frame
   word the animation leaves (the original's D1). 'sound_third' the sound request's third longword (the original's
   D3). 'hit_offset_x' the hit effect's x offset handed to the return to neutral (the original's D4). 'anim_record'
   the animation record's address (the original's A0). */
void dhalsim::cpu_crouch_kick_light(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_crouch_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		dhalsim(p_player).cpu_crouch_kick_light_start(substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	case CPU_SLIDE_START:
		player_methods(p_player).dhalsim_cpu_slide_start(substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_SLIDE_SOUND:
		anim::end_sound_side(p_player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_SLIDE_BRAKE:
		friction_heading_advance(p_player);
		return;
	case CPU_SLIDE_END:
		anim::advance_or_return_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_crouch_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: the slide (step 1) unless the opponent is nearer than 0x30 without the attack set up, or it
   is set up as 2: then the kick (step 0) and its sound. 'entry_substate' the substate, handed to the animation's
   start (the original's D0). 'frame_word' the animation's start's word, kept across the sound (the original's D1).
   'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation record's address
   (the original's A0). */
void dhalsim::cpu_crouch_kick_light_start(uint16_t entry_substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate = CPU_SLIDE_START;
	player->action_step = 1u;
	const uint8_t ai_attack_setup = player->ai_attack_setup;
	cycles((ai_attack_setup == 0u) ? 54 : 52);
	if (ai_attack_setup == 0u)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= 0x30u) ? 26 : 24);
		if (x_gap >= 0x30u)
		{
			cycles(10);
			action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
			return;
		}
	}
	else
	{
		const uint8_t setup = player->ai_attack_setup;
		cycles((setup != 2u) ? 26 : 24);
		if (setup != 2u)
		{
			cycles(10);
			action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
			return;
		}
		cycles(10);
	}
	player->substate = CPU_ATTACK_ANIMATE;
	player->action_step = 0u;
	cycles(50);
	action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
	cycles(14);
	sound_req_variant(0u, player, frame_word, loader_facing, sound_third, anim_loader);
}

/* The computer's medium or heavy crouching kick by its substate (0x0AFE8E, 0x0AFEE2), by its own table, as the
   light one's: its start (cpu_crouch_kick_start with far_step, near_gap and sound_variant), the kick's animation,
   or the slide's start, sound, braking and end. One function for the original's two. 'frame_word' the dispatch
   table's entry, then the frame word the animation leaves (the original's D1). 'sound_third' the sound request's
   third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the return to neutral (the
   original's D4). 'anim_record' the animation record's address (the original's A0). */
void dhalsim::cpu_crouch_kick_slide(const uint16_t *table, uint32_t table_address, uint8_t far_step, uint16_t near_gap, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_ATTACK_START:
		dhalsim(p_player).cpu_crouch_kick_start(substate, far_step, near_gap, sound_variant, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_ATTACK_ANIMATE:
		anim::advance_or_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	case CPU_SLIDE_START:
		player_methods(p_player).dhalsim_cpu_slide_start(substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_SLIDE_SOUND:
		anim::end_sound_side(p_player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_SLIDE_BRAKE:
		friction_heading_advance(p_player);
		return;
	case CPU_SLIDE_END:
		anim::advance_or_return_neutral(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The computer's medium or heavy crouching kick's start: the slide (far_step) when the opponent is at
   near_gap or farther without the attack set up, or set up otherwise than as 2; else the kick (the step
   before it) and its sound. One function for the original's two copies. 'entry_substate' the substate, handed to the
   animation's start (the original's D0). 'frame_word' the animation's start's word, kept across the sound (the
   original's D1). 'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation
   record's address (the original's A0). */
void dhalsim::cpu_crouch_kick_start(uint16_t entry_substate, uint8_t far_step, uint16_t near_gap, uint8_t sound_variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const auto slide = [&]() -> bool {
		player->substate = CPU_SLIDE_START;
		player->action_step = far_step;
		const uint8_t setup = player->ai_attack_setup;
		cycles((setup == 2u) ? 58 : 56);
		if (setup == 2u)
			return false;
		cycles(10);
		action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
		return true;
	};

	const uint8_t ai_attack_setup = player->ai_attack_setup;
	cycles((ai_attack_setup != 0u) ? 22 : 20);
	if (ai_attack_setup == 0u)
	{
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap >= near_gap) ? 26 : 24);
		if (x_gap >= near_gap && slide())
			return;
	}
	else if (slide())
		return;
	player->substate = CPU_ATTACK_ANIMATE;
	player->action_step = far_step - 1u;
	cycles(50);
	action_anim_start(entry_substate, frame_word, loader_facing, anim_record, anim_loader);
	cycles(14);
	sound_req_variant(sound_variant, player, frame_word, loader_facing, sound_third, anim_loader);
}

/* The computer's drill by its substate (0x0B00E0): its flight to the ground, the landing's wait. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'third' the sound request's
   third longword, the frames-left word on landing (the original's D3). */
void dhalsim::cpu_drill(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_drill_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_DRILL_FLY:
		anim_record = dhalsim(p_player).cpu_drill_fly(frame_word, loader_facing, third, anim_loader);
		return;
	case CPU_DRILL_LANDED:
		cpu_drill_landed(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_drill_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's drill's flight: drill_fly with the speeds' address left in A0 and its direction read from
   the byte the Yoga Teleport keeps its vanished flag in, as the original has it. 'frame_word' the ground gap, the
   sound's id, the anim group, then the frame word (the original's D1). 'loader_facing' the low byte the animation's
   loader leaves, the sound's pan on the way (the original's D2). Hands back the speeds' address, then the
   animation record's (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::cpu_drill_fly(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t anim_record = player->walk_velocity_ptr;
	uint32_t work = my.yoga_teleport_vanished;
	cycles(46);
	player_offset_move(address_of(player), work, anim_record);
	cycles(18);
	bool zero = false;
	{ uint32_t scratch = 0; floor_clamp(player, work, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return anim_record;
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
	anim_loader = set_animation_reset(work, player, frame_word, loader_facing, anim_record);
	return anim_record;
}

/* The computer's drill's landing: counts the wait down, then clears its special and defence flags and
   returns to neutral. */
void dhalsim::cpu_drill_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((wait - 1u) & 0xFFu) << 8u);
	cycles((wait != 1u) ? 30 : 28);
	if (wait != 1u)
	{
		cycles(16);
		return;
	}
	player->cpu_special_active = 0u;
	player->ai_defense_flag = 0u;
	cycles(42);
	p_player = player;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's Yoga Blast's start (from dhalsim_cpu_yoga_blast's table, 0x0B0156): 8 into the super meter,
   the move's cry, a wait of 0xA frames and the animation of its strength in group 0x56. 'anim_group' the animation
   group started (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound's pan on
   the way (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::cpu_yoga_blast_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(8u);
	uint32_t cry = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFF00u) | 0xAu;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x56u;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The computer's Yoga Blast's flame: blast_release by the action's strength. 'anim_record' the animation record's
   address (the original's A0). */
void dhalsim::cpu_yoga_blast_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	blast_release(player->action_anim_sel, frame_slot, anim_record, p_object);
}

/* The flames' recovery, the computer's Yoga Blast's (dhalsim_cpu_yoga_blast's table) and the Yoga Inferno's,
   and the human's Yoga Blast, Yoga Flame and Yoga Inferno: returns to neutral once no projectile of his is
   out; until then counts the sound's wait (the timer's low byte) down to the end's sound (0x7F, player 2's
   0x155) on his side, and animates. The original has it five times. 'frame_word' the frame word the animation
   leaves, kept across the end's sound (the original's D1). 'loader_facing' the loader's facing, kept across the
   end's sound (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader's address (the original's A4). */
void dhalsim::flame_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint16_t owned_object_ptr = player->owned_object_ptr;
	cycles((owned_object_ptr == 0u) ? 22 : 20);
	if (owned_object_ptr == 0u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, player);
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
				sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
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
				third = 0x1400200u;
				cycles(30);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The computer's Yoga Inferno by its substate (0x0B022A): the human's start, flash and flames, its own
   hold, and the flames' recovery. 'frame_word' the dispatch table's entry, then the frame word the animation leaves
   (the original's D1). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_yoga_inferno(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_yoga_inferno_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case INFERNO_START:
		frame_word = dhalsim(p_player).yoga_inferno_start(sound_pan, third, anim_record, anim_loader);
		return;
	case INFERNO_FLASH:
		dhalsim(p_player).yoga_inferno_flash(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case INFERNO_HOLD:
		dhalsim(p_player).cpu_yoga_inferno_hold();
		return;
	case INFERNO_RELEASE:
		dhalsim(p_player).yoga_inferno_release(frame_word, anim_record, anim_loader);
		return;
	case INFERNO_RECOVER:
		flame_recover(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_yoga_inferno_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Yoga Inferno's hold: yoga_inferno_hold with the original's other charges (the code
   Honda's Oni Muso releases its lock with). */
void dhalsim::cpu_yoga_inferno_hold(void)
{
	const uint8_t hold_gate = player->hold_gate;
	cycles((hold_gate != 0u) ? 22 : 20);
	if (hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		player->sprite_trails = 1u;
		cycles(48);
	}
	cycles(16);
}

/* The computer's Yoga Fire by its substate (0x0B031C): its start, the fire, the recovery. 'frame_word' the dispatch
   table's entry, then the frame word the animation leaves (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation loader's
   address (the original's A4). */
void dhalsim::cpu_yoga_fire(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_yoga_fire_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = dhalsim(p_player).cpu_yoga_fire_start(loader_facing, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		dhalsim(p_player).cpu_yoga_fire_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		cpu_yoga_fire_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_yoga_fire_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: 5 into the super meter, the move's cry, a wait of 0xA frames for the end's sound (in the
   byte of yoga_inferno_motion_window) and the animation of its strength in group 0x4C. Returns the animation group
   started (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the sound's pan on
   the way (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::cpu_yoga_fire_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	uint32_t cry = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	my.yoga_inferno_motion_window = 0xAu;
	uint32_t anim_index = player->action_anim_sel >> 1;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* Its fire: on animation frame 1, the frame counter and spawn cursor reset unless he stands at a height of
   0x28, a Yoga Fire projectile of its strength at his place, his; reloads the animation's timer and
   animates. 'frame_slot' the frame word the animation leaves (the original's D1). 'anim_record' the animation
   record's address, the timer's reload on the way (the original's A0). 'p_object' the animation loader's address,
   then the projectile where one was allocated (the original's A4). */
void dhalsim::cpu_yoga_fire_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y == 0x28u) ? 42 : 40);
	if (pos_y != 0x28u)
	{
		frame_number = 0u;
		spawn_write_cursor = (spawn_write_cursor & 0xFFu) | 0x100u;
		cycles(16);
	}
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(18);
	obj4_alloc(free_list_top, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_YOGA_FIRE_01;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = player->action_anim_sel;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(136);
	}
	cycles(20);
	anim_record = dhalsim_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* Its recovery: yoga_fire_recover with the sound's wait in the byte of yoga_inferno_motion_window. 'frame_word' the
   frame word the animation leaves, kept across the end's sound (the original's D1). 'loader_facing' the loader's
   facing, kept across the end's sound (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_yoga_fire_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hold = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((hold - 1u) & 0xFFu) << 8u);
	cycles((hold == 1u) ? 26 : 28);
	if (hold == 1u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, player);
	}
	else
	{
		const uint8_t wait = player->dhalsim.yoga_inferno_motion_window;
		cycles((int8_t)wait < 0 ? 22 : 20);
		if ((int8_t)wait >= 0)
		{
			const uint8_t wait_left = player->dhalsim.yoga_inferno_motion_window - 1u;
			player->dhalsim.yoga_inferno_motion_window = wait_left;
			cycles((int8_t)wait_left >= 0 ? 26 : 24);
			if ((int8_t)wait_left < 0)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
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
				third = 0x2800200u;
				cycles(38);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The computer's Yoga Flame by its substate (0x0B0404): its start, the flame, the recovery. 'frame_word' the
   dispatch table's entry, then the frame word the animation leaves (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves, the sound's pan on the way (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
void dhalsim::cpu_yoga_flame(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_yoga_flame_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SPECIAL_START:
		frame_word = dhalsim(p_player).cpu_yoga_flame_start(loader_facing, third, anim_record, anim_loader);
		return;
	case SPECIAL_RELEASE:
		dhalsim(p_player).cpu_yoga_flame_release(frame_word, anim_record, anim_loader);
		return;
	case SPECIAL_RECOVER:
		cpu_yoga_flame_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_yoga_flame_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: 8 into the super meter, the move's cry, a wait of 0xA frames for the end's sound (in the
   byte of yoga_inferno_motion_window) and the animation 3 on from its strength in group 0x4C. Returns the
   animation group started (the original's D1). 'loader_facing' the low byte the animation's loader leaves, the
   sound's pan on the way (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
uint32_t dhalsim::cpu_yoga_flame_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(8u);
	uint32_t cry = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, cry, loader_facing, third, anim_loader);
	my.yoga_inferno_motion_window = 0xAu;
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* Its flame: on animation frame 1, the frame counter and spawn cursor reset unless he stands at a height
   of 0x28, a Yoga Flame projectile of its strength at his place, his; animates. 'frame_slot' the frame word the
   animation leaves (the original's D1). 'anim_record' the animation record's address, the free list's top the
   allocation leaves on the way (the original's A0). 'p_object' the animation loader's address, then the projectile
   where one was allocated (the original's A4). */
void dhalsim::cpu_yoga_flame_release(uint32_t &frame_slot, uint32_t &anim_record, ram_ref<struct object> p_object)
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
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y == 0x28u) ? 26 : 24);
	if (pos_y != 0x28u)
	{
		frame_number = 0u;
		spawn_write_cursor = (spawn_write_cursor & 0xFFu) | 0x100u;
		cycles(16);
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
		object->variant = player->action_anim_sel;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		cycles(136);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
	p_object = object;
}

/* Its recovery: flame_recover with the sound's wait in the byte of yoga_inferno_motion_window. 'frame_word'
   the frame word the animation leaves, kept across the end's sound (the original's D1). 'loader_facing' the loader's
   facing, kept across the end's sound (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_yoga_flame_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint16_t owned_object_ptr = player->owned_object_ptr;
	cycles((owned_object_ptr == 0u) ? 22 : 20);
	if (owned_object_ptr == 0u)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, player);
	}
	else
	{
		const uint8_t wait = player->dhalsim.yoga_inferno_motion_window;
		cycles((int8_t)wait < 0 ? 22 : 20);
		if ((int8_t)wait >= 0)
		{
			const uint8_t wait_left = player->dhalsim.yoga_inferno_motion_window - 1u;
			player->dhalsim.yoga_inferno_motion_window = wait_left;
			cycles((int8_t)wait_left >= 0 ? 26 : 24);
			if ((int8_t)wait_left < 0)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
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
				third = 0x1400200u;
				cycles(30);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				uint32_t ignored = 0;
				cycles(18);
				sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
			}
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	p_player = player;
}

/* The computer's Yoga Teleport by its substate (0x0B04E2): its start, the vanishing, the time away, the
   reappearing. 'frame_word' the dispatch table's entry, then the frame word the animation leaves (the original's
   D1). 'loader_facing' the low byte the animation's loader leaves, the sound's pan on the way (the original's D2).
   'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_yoga_teleport(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_yoga_teleport_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case TELEPORT_START:
		dhalsim(p_player).cpu_yoga_teleport_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case TELEPORT_VANISH:
		dhalsim(p_player).teleport_vanish(true, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case TELEPORT_GONE:
		dhalsim(p_player).teleport_gone(true, frame_word, loader_facing, third, anim_loader);
		return;
	case TELEPORT_REAPPEAR:
		cpu_yoga_teleport_reappear(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_yoga_teleport_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Its start: 6 into the super meter, then the human's (the opponent's x noted, the animation, the cry and
   the teleport's sound) on the computer's bytes, and the vanishing at once. 'sound_id' the sounds' ids, then the
   frame word the vanishing leaves (the original's D1). 'sound_pan' the loader's facing, then the sounds' pan (the
   original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void dhalsim::cpu_yoga_teleport_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	my.cpu_teleport_vanished = 0u;
	my.cpu_teleport_target_x = mem_read16((int16_t)player->opponent + 6u);
	uint32_t anim_group = 0x54u;
	uint32_t anim_index = 0u;
	cycles(78);
	set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
	sound_id = 0x1560080u;
	cycles(30);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	sound_id = 0x1920191u;
	cycles(30);
	sound_req_player_saved(player, sound_id, sound_pan, third, anim_loader);
	teleport_vanish(true, sound_id, sound_pan, anim_record, anim_loader);
}

/* Its reappearing: animates; on a marked frame returns to neutral. 'frame_word' the frame word the animation leaves
   (the original's D1). */
void dhalsim::cpu_yoga_teleport_reappear(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}
