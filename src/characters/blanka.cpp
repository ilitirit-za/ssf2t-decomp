/**
 *    Name:        characters/blanka.cpp
 *    Description: Blanka's own code, as the class blanka on the player record: his stage piece, his attacks'
 *                 starts, the commands of his special moves (Rolling Attack, Electric Thunder, Vertical
 *                 Rolling, Backstep Rolling, the hops, the Ground Shave Rolling) and their commits, his
 *                 normals and throw, the special moves themselves, his win pose's piece, and his moves as the
 *                 computer plays them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The player record's directions: curr_input_facing's bits BACK, FORWARD (by the side he faces), DOWN,
 *    UP. The buttons: PUNCHES (LIGHT_PUNCH, MEDIUM_PUNCH, HEAVY_PUNCH), KICKS (LIGHT_KICK, MEDIUM_KICK,
 *    HEAVY_KICK); an attack's button in action_anim_sel: LIGHT, MEDIUM, HEAVY (0, 2, 4; his special
 *    moves' strengths are 0, 1, 2). The computer's moves keep their state in other bytes of the record
 *    than the human's (the fields' names are the human's: rolling_attack_motion_step is the computer's
 *    "a hit landed", for one), as the original has them.
 */
#include "game.h"

/* The state handler of a piece of his stage (0x0779AC): set up, drawn while on screen, freed. 'work' scratch
   word left holding the jump offset, handed to the cull service and returned (the original's D1). */
uint32_t blanka::stage_obj6_0(uint32_t work, ram_ptr<struct object> object)
{
	const uint16_t state = object->state;

	set_low_word(work, blanka_stage_obj6_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case STAGE_PIECE_INIT:
		stage_piece_init(object);
		return work;
	case STAGE_PIECE_DRAW:
		cycles(10);
		return object_methods(object).obj_cull_service(work);
	case STAGE_PIECE_FREE:
	case STAGE_PIECE_FREE_2:
		stage_piece_free(object);
		return work;
	default:
		invalid_jump(blanka_stage_obj6_0_table_ADDRESS + (int16_t)work);
	}
}

/* The I bank's attack start: on an attack button's edge, the standing normal's start (stand_attack_start).
   p_zero set where there was no edge, else as the start leaves it. */
void blanka::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	stand_attack_start(picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
}

/* The J bank's attack start (0x082A84): on an attack button's edge, sets action mode ACTION_CROUCH, picks the
   crouching punch or kick by the action phase and counts the attack. p_zero set: no edge. 'picked_strength'
   strength the attack edge decode picks, then the sound word handed to the attack pick (the original's D1).
   'sound_pan' sound pan word handed to the attack pick (the original's D2). 'third' third sound word handed to
   the attack pick (the original's D3). 'kept_pointer' pointer the sound request keeps (the original's A4). */
void blanka::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, blanka_input_edge_j_table[action_phase / 2u]);
	cycles(68);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	case ATTACK_KICK:
		action_step_from_anim_sel(player, picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(blanka_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start (0x082AE0): on an attack button's edge, counts the attack, sets action mode
   ACTION_JUMP and starts the jumping punch or kick. p_zero set: no edge; p_negative is always cleared (by the
   attack edge decode). 'picked_strength' strength the attack edge decode picks, then the sound word handed to
   the jump attack pick (the original's D1). 'sound_pan' sound pan word handed to the jump attack pick (the
   original's D2). 'anim_loader' animation loader entry the jump attack pick leaves (the original's A4). */
void blanka::input_edge_k(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, blanka_input_edge_k_table[action_phase / 2u]);
	cycles(96);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_attack_pick(true, picked_strength, sound_pan, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_attack_pick(false, picked_strength, sound_pan, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(blanka_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	cycles(28);
}

/* His commands, polled each frame: the reversal latch cleared, then the hops, the Ground Shave Rolling, the
   Rolling Attack, the Electric Thunder, the Vertical Rolling and, by its step, the Backstep Rolling.
   'motion_word' scratch word threaded through the motion checks (the original's D1). 'mash_pressed' word the
   Electric Thunder's mash count leaves its pressed buttons in (the original's D2). */
void blanka::motion_driver(uint32_t &motion_word, uint32_t &mash_pressed)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = hop_motion(motion_word);
	cycles(18);
	motion_word = ground_shave_rolling_motion(motion_word);
	cycles(18);
	motion_word = rolling_attack_motion(motion_word);
	cycles(18);
	electric_thunder_motion(motion_word, mash_pressed);
	cycles(18);
	motion_word = vertical_rolling_motion(motion_word);
	cycles(10);
	const uint16_t step = my.backstep_rolling_motion_step;
	set_low_word(motion_word, blanka_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.backstep_rolling_motion_step, my.backstep_rolling_charge_timer, my.backstep_rolling_motion_window, blanka_charge_b_data);
		break;
	case CHARGE_BACK:
		charge_back(my.backstep_rolling_motion_step, my.backstep_rolling_charge_timer, my.backstep_rolling_motion_window, blanka_charge_b_data);
		break;
	case CHARGE_LET_GO:
		motion_word = backstep_rolling_let_go(motion_word);
		break;
	case CHARGE_DIRECTION:
		motion_word = backstep_rolling_forward_kick(motion_word);
		break;
	case CHARGE_BUTTON:
		motion_word = blanka_backstep_rolling_button(motion_word);
		break;
	default:
		invalid_jump(blanka_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The hops: all three kicks pressed or let go together, with forward (the forward hop) or back (the back
   hop), arm the reversal unless one is latched and commit the hop on the held button. 'motion_word' scratch
   word, returned holding the hop id when one is picked (the original's D1). */
uint32_t blanka::hop_motion(uint32_t motion_word)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & KICKS;
	cycles((pressed == KICKS) ? 54 : 52);
	if (pressed != KICKS)
	{
		const uint16_t let_go = ~player->curr_input & player->prev_input & KICKS;
		cycles((let_go != KICKS) ? 54 : 52);
		if (let_go != KICKS)
		{
			cycles(16);
			return motion_word;
		}
	}
	const uint8_t direction = (uint8_t)(player->curr_input_facing & (BACK | FORWARD));
	set_low_byte(motion_word, FORWARD_HOP);
	cycles((direction & FORWARD) != 0u ? 48 : 46);
	if ((direction & FORWARD) == 0u)
	{
		set_low_byte(motion_word, BACK_HOP);
		cycles((direction & BACK) == 0u ? 28 : 26);
		if ((direction & BACK) == 0u)
		{
			cycles(16);
			return motion_word;
		}
	}
	my.hop_id = motion_word;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = motion_word;
		player->reversal_strength = 0u;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	motion_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		my.special_id = my.hop_id;
		cycles(20);
		uint32_t ignored = 0;
		hop_commit(motion_word, ignored);
		return motion_word;
	}
	reversal_latch_if_flagged(true);
	cycles(16);
	return motion_word;
}

/* The reversal's latch at a command's end: unless it is latched already (when latch_read_again, else
   without that test), latches it while the reversal flag is up. */
void blanka::reversal_latch_if_flagged(bool latch_read_again)
{
	if (latch_read_again)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch != 0u)
			return;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
}

/* Commits a hop (the hops' and the reversal's with an id from FORWARD_HOP up): the special move's state,
   its substate and variant cleared, counted, without the attack flag. 'scratch' the difficulty update's scratch word
   (the original's D1). 'strength_table' the difficulty update's scratch address (the original's A0). */
void blanka::hop_commit(uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(66);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	player->attack_flag = 0u;
	cycles(52);
}

/* The Ground Shave Rolling's command, while the super gauge's gate is open (reaction_gate): back charged,
   let go, forward, back, then forward with a punch, each within its window; or a punch pressed or let go
   within the press window. 'motion_word' scratch word threaded through the motion checks and returned (the
   original's D1). */
uint32_t blanka::ground_shave_rolling_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles(open ? 10 : 8);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const uint16_t step = my.ground_shave_rolling_motion_step;
	set_low_word(motion_word, blanka_ground_shave_rolling_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUPER_START:
		charge_start(my.ground_shave_rolling_motion_step, my.ground_shave_rolling_charge_timer, my.ground_shave_rolling_motion_window, blanka_charge_data);
		return motion_word;
	case SUPER_BACK:
		charge_back(my.ground_shave_rolling_motion_step, my.ground_shave_rolling_charge_timer, my.ground_shave_rolling_motion_window, blanka_charge_data);
		return motion_word;
	case SUPER_LET_GO:
		super_let_go();
		return motion_word;
	case SUPER_FORWARD:
		super_direction(FORWARD);
		return motion_word;
	case SUPER_BACK_AGAIN:
		super_direction(BACK);
		return motion_word;
	case SUPER_FORWARD_BUTTON:
		return super_forward_punch(motion_word);
	case SUPER_BUTTON:
		return super_punch(motion_word);
	default:
		invalid_jump(blanka_ground_shave_rolling_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* A charge command's start (the Ground Shave Rolling's, the Backstep Rolling's, the Rolling Attack's: the
   original has it three times): steps on with the charge time and no window. */
void blanka::charge_start(uint8_t &motion_step, uint8_t &charge_timer, uint8_t &motion_window, uint8_t charge_time)
{
	motion_step += 2u;
	charge_timer = charge_time;
	motion_window = 0u;
	cycles(84);
}

/* A charge command's charge (the same three): while back is held counts the charge down and steps on at
   its end; letting go starts it again. */
void blanka::charge_back(uint8_t &motion_step, uint8_t &charge_timer, uint8_t &motion_window, uint8_t charge_time)
{
	cycles(((player->curr_input_facing & BACK) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		charge_timer = charge_time;
		motion_window = 0u;
		cycles(68);
		return;
	}
	const uint8_t timer = charge_timer;
	charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Ground Shave Rolling's command: once back is let go, steps on with a random window
   (blanka_charge_windows). */
void blanka::super_let_go(void)
{
	cycles(((player->curr_input_facing & BACK) != 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) != 0u)
	{
		cycles(16);
		return;
	}
	my.ground_shave_rolling_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.ground_shave_rolling_motion_window = blanka_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* The Ground Shave Rolling's command: within the window, the direction (FORWARD, then BACK) steps on with a
   new random window; at the window's end the command starts over (the original has it twice, one for each
   direction). */
void blanka::super_direction(uint16_t direction)
{
	const uint8_t window = my.ground_shave_rolling_motion_window;
	my.ground_shave_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.ground_shave_rolling_motion_step = 0u;
		cycles(32);
		return;
	}
	cycles(((player->curr_input_facing & direction) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & direction) == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	my.ground_shave_rolling_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.ground_shave_rolling_motion_window = blanka_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* The Ground Shave Rolling's command: within the window, forward opens the press window (0x10 frames)
   and a punch pressed or let go now picks the strength. The original also sets
   rolling_attack_strength_limit to 6 here. 'motion_word' scratch word threaded through the motion checks and
   returned (the original's D1). */
uint32_t blanka::super_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.ground_shave_rolling_motion_window;
	my.ground_shave_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.ground_shave_rolling_motion_step = 0u;
		cycles(32);
		return motion_word;
	}
	cycles(((player->curr_input_facing & FORWARD) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & FORWARD) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.ground_shave_rolling_motion_step += 2u;
	my.ground_shave_rolling_press_window = 0x10u;
	my.rolling_attack_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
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
	return super_strength_pick((uint8_t)pressed);
}

/* The Ground Shave Rolling's command: within the press window, a punch pressed or let go picks the
   strength; at the window's end the command starts over. 'motion_word' scratch word threaded through the
   motion checks and returned (the original's D1). */
uint32_t blanka::super_punch(uint32_t motion_word)
{
	const uint8_t window = my.ground_shave_rolling_press_window;
	my.ground_shave_rolling_press_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.ground_shave_rolling_motion_step = 0u;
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
	return super_strength_pick((uint8_t)pressed);
}

/* The Ground Shave Rolling's strength by the punch (0x10, 0x20, else 0x40: the button it keeps held),
   armed as the reversal unless one is latched; commits on the held button (action_hold), else latches
   the reversal while its flag is up. Returns action_hold's D1. */
uint32_t blanka::super_strength_pick(uint8_t pressed)
{
	uint8_t strength = 0x10u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 28 : 26);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength = 0x20u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 28 : 26);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength = 0x40u;
			cycles(8);
		}
	}
	my.ground_shave_rolling_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = GROUND_SHAVE_ROLLING;
		player->reversal_strength = my.ground_shave_rolling_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold(player, released);
	cycles(released ? 10 : 8);
	if (released)
	{
		ground_shave_rolling_commit();
		return result;
	}
	reversal_latch_if_flagged(false);
	cycles(16);
	return result;
}

/* Commits the Ground Shave Rolling: the special move's state with the hit freeze kept for its freeze, its
   strength, substate and variant cleared, counted, with the attack flag. */
void blanka::ground_shave_rolling_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.special_freeze = player->hitfreeze_counter;
	my.ground_shave_rolling_strength = my.ground_shave_rolling_strength_pending;
	my.hit_landed = 0u;
	my.ground_shave_rolling_released = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.ground_shave_rolling_motion_step = 0u;
	attacks_started++;
	player->attack_flag = 1u;
	my.special_id = GROUND_SHAVE_ROLLING;
	cycles(220);
}

/* The Vertical Rolling's command: down charged, let go, then up with a kick within the window; or a kick
   pressed or let go within the press window. 'motion_word' scratch word threaded through the motion checks
   and returned (the original's D1). */
uint32_t blanka::vertical_rolling_motion(uint32_t motion_word)
{
	const uint16_t step = my.vertical_rolling_motion_step;
	set_low_word(motion_word, blanka_vertical_rolling_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		vertical_rolling_charge_start();
		return motion_word;
	case CHARGE_BACK:
		vertical_rolling_charge_down();
		return motion_word;
	case CHARGE_LET_GO:
		vertical_rolling_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return vertical_rolling_up_kick(motion_word);
	case CHARGE_BUTTON:
		return vertical_rolling_kick(motion_word);
	default:
		invalid_jump(blanka_vertical_rolling_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Vertical Rolling's command: steps on with the charge time (blanka_vertical_rolling_motion_data). */
void blanka::vertical_rolling_charge_start(void)
{
	my.vertical_rolling_motion_step += 2u;
	my.vertical_rolling_charge_timer = blanka_vertical_rolling_motion_data;
	cycles(64);
}

/* The Vertical Rolling's command: while down is held counts the charge down and steps on at its end;
   letting go starts it again. */
void blanka::vertical_rolling_charge_down(void)
{
	cycles(((player->curr_input_facing & DOWN) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & DOWN) == 0u)
	{
		my.vertical_rolling_charge_timer = blanka_vertical_rolling_motion_data;
		cycles(48);
		return;
	}
	const uint8_t timer = my.vertical_rolling_charge_timer;
	my.vertical_rolling_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.vertical_rolling_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The Vertical Rolling's command: once down is let go (curr_input's bit 4), steps on with a random window
   (blanka_vertical_rolling_motion_windows). */
void blanka::vertical_rolling_let_go(void)
{
	cycles(((player->curr_input & 4u) != 0u) ? 30 : 28);
	if ((player->curr_input & 4u) != 0u)
	{
		cycles(16);
		return;
	}
	my.vertical_rolling_motion_step += 2u;
	cycles(34);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.vertical_rolling_motion_window = blanka_vertical_rolling_motion_windows[random & 0x1Fu];
	cycles(46);
}

/* The Vertical Rolling's command: within the window, up (curr_input's bit 8) opens the press window (0xC
   frames) and a kick pressed or let go now picks the strength; at the window's end the command starts
   over. 'motion_word' scratch word threaded through the motion checks and returned (the original's D1). */
uint32_t blanka::vertical_rolling_up_kick(uint32_t motion_word)
{
	const uint8_t window = my.vertical_rolling_motion_window;
	my.vertical_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.vertical_rolling_motion_step = 0u;
		cycles(32);
		return motion_word;
	}
	cycles(((player->curr_input & 8u) == 0u) ? 30 : 28);
	if ((player->curr_input & 8u) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.vertical_rolling_motion_step += 2u;
	my.vertical_rolling_press_window = 0xCu;
	set_low_word(motion_word, KICKS);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return vertical_rolling_strength_pick((uint16_t)pressed);
}

/* The Vertical Rolling's command: within the press window, a kick pressed or let go picks the strength;
   at the window's end the command starts over. 'motion_word' scratch word threaded through the motion checks
   and returned (the original's D1). */
uint32_t blanka::vertical_rolling_kick(uint32_t motion_word)
{
	const uint8_t window = my.vertical_rolling_press_window;
	my.vertical_rolling_press_window = window - 1u;
	cycles((window == 1u) ? 26 : 28);
	if (window == 1u)
	{
		my.vertical_rolling_motion_step = 0u;
		cycles(32);
		return motion_word;
	}
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		set_low_word(motion_word, KICKS);
		cycles(26);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return vertical_rolling_strength_pick((uint16_t)pressed);
}

/* The Vertical Rolling's strength by the kick (LIGHT_KICK, MEDIUM_KICK, else heavy), if the press window
   still has more frames left than the strength's (blanka_strength_pick_data); else the command starts over.
   Armed as the reversal unless one is latched; commits on the held button, else latches the reversal while
   its flag is up. Returns the strength where the window ran out, else the held button's test's D1. */
uint32_t blanka::vertical_rolling_strength_pick(uint16_t pressed)
{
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
	const uint8_t frames = blanka_strength_pick_data[strength];
	const uint8_t window = my.vertical_rolling_press_window;
	cycles((window <= frames) ? 36 : 38);
	if (window <= frames)
	{
		my.vertical_rolling_motion_step = 0u;
		cycles(32);
		return strength;
	}
	my.vertical_rolling_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = VERTICAL_ROLLING;
		player->reversal_strength = my.vertical_rolling_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		vertical_rolling_commit();
		return result;
	}
	reversal_latch_if_flagged(true);
	cycles(16);
	return result;
}

/* Commits the Vertical Rolling: the special move's state, its strength, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag, counted, and 7 to the super meter. */
void blanka::vertical_rolling_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.vertical_rolling_strength = my.vertical_rolling_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.vertical_rolling_motion_step = 0u;
	player->attack_flag = 1u;
	my.special_id = VERTICAL_ROLLING;
	attacks_started++;
	cycles(206);
	super_meter_add(7u);
	cycles(20);
}

/* The Backstep Rolling's command: once back is let go, steps on with a random window
   (blanka_charge_b_release_backstep_rolling_motion_window). 'motion_word' scratch word handed to the random
   draw as its taps and returned (the original's D1). */
uint32_t blanka::backstep_rolling_let_go(uint32_t motion_word)
{
	cycles(((player->curr_input_facing & BACK) != 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.backstep_rolling_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(motion_word, zero);
		my.backstep_rolling_motion_window = blanka_charge_b_release_backstep_rolling_motion_window[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return motion_word;
}

/* The Backstep Rolling's command: within the window, forward alone opens the press window (8 frames, 6
   presses' worth of strength) and a kick pressed or let go now picks the strength; at the window's end the
   command starts over. 'motion_word' scratch word threaded through the motion checks and returned (the
   original's D1). */
uint32_t blanka::backstep_rolling_forward_kick(uint32_t motion_word)
{
	const uint8_t window = my.backstep_rolling_motion_window;
	my.backstep_rolling_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.backstep_rolling_motion_step = 0u;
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
	my.backstep_rolling_motion_step += 2u;
	my.backstep_rolling_press_timer = 8u;
	my.backstep_rolling_strength_limit = 6u;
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
	return backstep_rolling_strength_pick((uint16_t)pressed);
}

/* The Backstep Rolling's strength by the kick (LIGHT_KICK, MEDIUM_KICK, else heavy); while the presses'
   limit (backstep_rolling_strength_limit) is under its 2 * strength + 2, only the press window runs.
   Armed as the reversal unless one is latched; commits on the held button, else latches the reversal
   while its flag is up and runs the press window. Returns 2 * strength + 2 where the limit is under it,
   else the held button's test's D1. */
uint32_t blanka::backstep_rolling_strength_pick(uint16_t pressed)
{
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
	my.backstep_rolling_strength_pending = strength;
	const uint32_t needed = (uint8_t)(strength * 2u + 2u);
	cycles((my.backstep_rolling_strength_limit < needed) ? 42 : 40);
	if (my.backstep_rolling_strength_limit < needed)
	{
		backstep_rolling_press_window_step();
		return needed;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = BACKSTEP_ROLLING;
		player->reversal_strength = my.backstep_rolling_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		backstep_rolling_commit();
		return result;
	}
	reversal_latch_if_flagged(true);
	backstep_rolling_press_window_step();
	return result;
}

/* The Backstep Rolling's press window: counts it down; at its end lowers the presses' limit by two and
   opens the window again for 2 frames, unless the limit ran out: then the command starts over. */
void blanka::backstep_rolling_press_window_step(void)
{
	const uint8_t timer = my.backstep_rolling_press_timer;
	my.backstep_rolling_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.backstep_rolling_strength_limit;
	my.backstep_rolling_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.backstep_rolling_motion_step = 0u;
		cycles(32);
		return;
	}
	my.backstep_rolling_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Backstep Rolling: the special move's state, its strength, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag, counted, and 7 to the super meter. */
void blanka::backstep_rolling_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.backstep_rolling_strength = my.backstep_rolling_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.backstep_rolling_motion_step = 0u;
	player->attack_flag = 1u;
	my.special_id = BACKSTEP_ROLLING;
	attacks_started++;
	cycles(206);
	super_meter_add(7u);
	cycles(20);
}

/* The Rolling Attack's command (0x082652): back charged, let go, then forward with a punch within the
   window; or a punch pressed or let go within the press window (blanka_rolling_attack_button). 'motion_word'
   scratch word threaded through the motion checks and returned (the original's D1). */
uint32_t blanka::rolling_attack_motion(uint32_t motion_word)
{
	const uint16_t step = my.rolling_attack_motion_step;
	set_low_word(motion_word, blanka_rolling_attack_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case CHARGE_START:
		charge_start(my.rolling_attack_motion_step, my.rolling_attack_charge_timer, my.rolling_attack_motion_window, blanka_rolling_attack_charge_time);
		return motion_word;
	case CHARGE_BACK:
		charge_back(my.rolling_attack_motion_step, my.rolling_attack_charge_timer, my.rolling_attack_motion_window, blanka_rolling_attack_charge_time);
		return motion_word;
	case CHARGE_LET_GO:
		rolling_attack_let_go();
		return motion_word;
	case CHARGE_DIRECTION:
		return rolling_attack_forward_punch(motion_word);
	case CHARGE_BUTTON:
		return blanka_rolling_attack_button(motion_word);
	default:
		invalid_jump(blanka_rolling_attack_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Rolling Attack's command: once back is let go, steps on with a random window
   (move_cursor_step_seed_windows). */
void blanka::rolling_attack_let_go(void)
{
	cycles(((player->curr_input_facing & BACK) != 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.rolling_attack_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.rolling_attack_motion_window = move_cursor_step_seed_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* The Rolling Attack's command: within the window, forward alone opens the press window (8 frames, 6
   presses' worth of strength) and a punch pressed or let go now picks the strength; at the window's end the
   command starts over. 'motion_word' scratch word threaded through the motion checks and returned (the
   original's D1). */
uint32_t blanka::rolling_attack_forward_punch(uint32_t motion_word)
{
	const uint8_t window = my.rolling_attack_motion_window;
	my.rolling_attack_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.rolling_attack_motion_step = 0u;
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
	my.rolling_attack_motion_step += 2u;
	my.rolling_attack_press_timer = 8u;
	my.rolling_attack_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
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
	return rolling_attack_strength_pick((uint8_t)pressed);
}

/* The Rolling Attack's strength by the punch (LIGHT_PUNCH, MEDIUM_PUNCH, else heavy); while the presses'
   limit (rolling_attack_strength_limit) is under its 2 * strength + 2, only the press window runs. Armed
   as the reversal unless one is latched; commits on the held button, else latches the reversal while its
   flag is up (without testing the latch again) and runs the press window. Returns 2 * strength + 2 where
   the limit is under it, else the held button's test's D1. */
uint32_t blanka::rolling_attack_strength_pick(uint8_t pressed)
{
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
	my.rolling_attack_strength_pending = strength;
	const uint32_t needed = (uint8_t)(strength * 2u + 2u);
	cycles((my.rolling_attack_strength_limit < needed) ? 42 : 40);
	if (my.rolling_attack_strength_limit < needed)
	{
		rolling_attack_press_window_step();
		return needed;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ROLLING_ATTACK;
		player->reversal_strength = my.rolling_attack_strength_pending;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	const uint32_t result = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		rolling_attack_commit();
		return result;
	}
	reversal_latch_if_flagged(false);
	rolling_attack_press_window_step();
	return result;
}

/* The Rolling Attack's press window: counts it down; at its end lowers the presses' limit by two and
   opens the window again for 2 frames, unless the limit ran out: then the command starts over. */
void blanka::rolling_attack_press_window_step(void)
{
	const uint8_t timer = my.rolling_attack_press_timer;
	my.rolling_attack_press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = my.rolling_attack_strength_limit;
	my.rolling_attack_strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		my.rolling_attack_motion_step = 0u;
		cycles(32);
		return;
	}
	my.rolling_attack_press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* Commits the Rolling Attack: the special move's state, its strength, the hit freeze kept for its freeze,
   substate and variant cleared, the attack flag, counted, and 7 to the super meter. */
void blanka::rolling_attack_commit(void)
{
	player->state = PLAYER_SPECIAL_MOVE;
	my.rolling_attack_strength = my.rolling_attack_strength_pending;
	my.special_freeze = player->hitfreeze_counter;
	my.hit_landed = 0u;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	my.rolling_attack_motion_step = 0u;
	player->attack_flag = 1u;
	my.special_id = ROLLING_ATTACK;
	attacks_started++;
	cycles(206);
	super_meter_add(7u);
	cycles(20);
}

/* His reversal (char_dispatch_e_reversal_entry): with a reversal pending and its button held (the Ground
   Shave Rolling's by action_hold, the others' by action_hold_plain), commits the move the reversal id
   names, with the reversal's strength. p_zero clear where a move committed, else set. Hands back 1 when the
   move was committed, else 0 (the original's D0). 'scratch' the hold test's flag, then the difficulty
   update's scratch (the original's D1). 'strength_table' the difficulty update's scratch address (the
   original's A0). */
uint32_t blanka::reversal_entry_e(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	bool released = false;
	cycles((player->reversal_id != GROUND_SHAVE_ROLLING) ? 26 : 24);
	if (player->reversal_id == GROUND_SHAVE_ROLLING)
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
		cycles(18);
		ground_shave_rolling_commit();
		cycles(20);
		p_zero = false;
		return 1u;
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
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	cycles((special_id != ROLLING_ATTACK) ? 30 : 28);
	if (special_id == ROLLING_ATTACK)
	{
		my.rolling_attack_strength_pending = player->reversal_strength;
		cycles(38);
		rolling_attack_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special_id >= FORWARD_HOP) ? 26 : 24);
	if (special_id >= FORWARD_HOP)
	{
		cycles(18);
		hop_commit(scratch, strength_table);
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special_id == BACKSTEP_ROLLING) ? 26 : 24);
	if (special_id == BACKSTEP_ROLLING)
	{
		my.backstep_rolling_strength_pending = player->reversal_strength;
		cycles(38);
		backstep_rolling_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	cycles((special_id != VERTICAL_ROLLING) ? 26 : 24);
	if (special_id == VERTICAL_ROLLING)
	{
		my.vertical_rolling_strength_pending = player->reversal_strength;
		cycles(38);
		vertical_rolling_commit();
		cycles(20);
		p_zero = false;
		return 1u;
	}
	const uint8_t strength = player->reversal_strength;
	cycles(30);
	electric_thunder_commit(strength);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Electric Thunder's command (0x082842): starts the punches' counts, then counts their presses. 'work' scratch
   word threaded through the mash check (the original's D1). 'mash_pressed' word the mash count leaves its pressed
   buttons in (the original's D2). */
void blanka::electric_thunder_motion(uint32_t &work, uint32_t &mash_pressed)
{
	const uint16_t step = my.electric_thunder_mash_step;
	set_low_word(work, blanka_electric_thunder_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case MASH_START:
		electric_thunder_mash_start();
		return;
	case MASH_COUNT:
		mash_pressed = electric_thunder_mash_count(work);
		return;
	default:
		invalid_jump(blanka_electric_thunder_motion_table_ADDRESS + (int16_t)work);
	}
}

/* MASH_START: steps on and arms the three punches' counts. The original clears the light punch's presses
   three times (the medium's and the heavy's not here). */
void blanka::electric_thunder_mash_start(void)
{
	my.electric_thunder_mash_step += 2u;
	my.electric_thunder_lp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	my.electric_thunder_mp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	my.electric_thunder_hp_armed = 1u;
	my.electric_thunder_lp_presses = 0u;
	cycles(128);
}

/* MASH_COUNT: counts each punch's presses within its window (light 0xF frames, medium 0xC, heavy 9); a
   punch newly pressed with five presses counted picks the strength (0, 1, 2: the first of them that has its
   five), armed as the reversal unless one is latched; commits on the held button, else latches the
   reversal while its flag is up. 'work' scratch word: mash windows, then the new buttons, left holding the
   hold result (the original's D1). Hands back the word the last count leaves its pressed button in (the
   original's D2). */
uint32_t blanka::electric_thunder_mash_count(uint32_t &work)
{
	uint32_t mash_pressed = 0;

	my.electric_thunder_new_buttons = ~player->prev_input_facing & player->curr_input_facing;
	set_low_byte(work, 0xFu);
	cycles(82);
	button_mash_count(LIGHT_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x99u);
	set_low_byte(work, 0xCu);
	cycles(42);
	button_mash_count(MEDIUM_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x9Bu);
	set_low_byte(work, 9u);
	cycles(42);
	mash_pressed = button_mash_count(HEAVY_PUNCH, (uint8_t)work, mash_pressed, address_of(player) + 0x9Du);
	set_low_word(work, my.electric_thunder_new_buttons);
	uint8_t strength = 0u;
	cycles((work & LIGHT_PUNCH) == 0u ? 36 : 34);
	bool picked = false;
	if ((work & LIGHT_PUNCH) != 0u)
	{
		const uint8_t presses = my.electric_thunder_lp_presses;
		cycles((presses >= 5u) ? 26 : 24);
		picked = presses >= 5u;
	}
	if (!picked)
	{
		strength = 1u;
		cycles((work & MEDIUM_PUNCH) == 0u ? 24 : 22);
		if ((work & MEDIUM_PUNCH) != 0u)
		{
			const uint8_t presses = my.electric_thunder_mp_presses;
			cycles((presses >= 5u) ? 26 : 24);
			picked = presses >= 5u;
		}
	}
	if (!picked)
	{
		strength = 2u;
		cycles((work & HEAVY_PUNCH) == 0u ? 24 : 22);
		if ((work & HEAVY_PUNCH) == 0u)
		{
			cycles(20);
			return mash_pressed;
		}
		const uint8_t presses = my.electric_thunder_hp_presses;
		cycles((presses >= 5u) ? 26 : 24);
		if (presses < 5u)
		{
			cycles(20);
			return mash_pressed;
		}
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ELECTRIC_THUNDER;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	const uint32_t hold = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (released)
		electric_thunder_commit(strength);
	else
	{
		reversal_latch_if_flagged(true);
		cycles(20);
	}
	work = hold;
	return mash_pressed;
}

/* Commits the Electric Thunder at the strength: the special move's state, the hit freeze kept for its
   freeze, substate and variant cleared, the attack flag, and 5 to the super meter. */
void blanka::electric_thunder_commit(uint8_t strength)
{
	my.electric_thunder_strength = strength;
	player->state = PLAYER_SPECIAL_MOVE;
	my.special_freeze = player->hitfreeze_counter;
	player->hitfreeze_counter = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	my.special_id = ELECTRIC_THUNDER;
	cycles(150);
	super_meter_add(5u);
	cycles(20);
}

/* A punch's count for the Electric Thunder (its window byte at count, its presses at count + 1): the
   button newly pressed counts a press and opens the window again; else the window counts down, and at its
   end the presses are forgotten. Returns D2 with the button's test in its low word. 'mash_pressed' new buttons word,
   returned holding this button's press bit (the original's D2). */
uint32_t blanka::button_mash_count(uint16_t button, uint8_t window, uint32_t mash_pressed, uint32_t count)
{
	set_low_word(mash_pressed, my.electric_thunder_new_buttons);
	const uint16_t pressed = mash_pressed & button;
	set_low_word(mash_pressed, pressed);
	cycles((pressed == 0u) ? 26 : 24);
	if (pressed != 0u)
	{
		mem_write8(count + 1u, mem_read8(count + 1u) + 1u);
		mem_write8(count, window);
		cycles(44);
		return mash_pressed;
	}
	const uint8_t left = mem_read8(count);
	mem_write8(count, left - 1u);
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		mem_write8(count + 1u, 0u);
		mem_write8(count, window);
		cycles(28);
	}
	cycles(16);
	return mash_pressed;
}

/* The standing normal's start (from input_edge_i, entered at 0x082960; the hand-grab family enters it
   at 0x082ABC): no light attack yet, the standing action mode, the normal picked by the punch or kick,
   counted. p_zero cleared. 'picked_strength' picked strength word, left holding the sound word the attack pick hands
   on (the original's D1). */
void blanka::stand_attack_start(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	my.light_attack = 0u;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, blanka_stand_attack_start_table[action_phase / 2u]);
	cycles(92);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		blanka_stand_kick_pick(picked_strength, sound_pan, third, kept_pointer);
		break;
	default:
		invalid_jump(blanka_stand_attack_start_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
	p_zero = false;
}

/* The standing punch's step by the button (0x082992): light and medium by the gap to the opponent, the
   heavy one a throw when it takes. 'sound_id' sound word handed to the punch's action step (the original's D1). */
void blanka::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t button = player->action_anim_sel;
	set_low_word(sound_id, blanka_stand_punch_pick_table[button / 2u]);
	cycles(40);
	switch (button)
	{
	case LIGHT:
		blanka_stand_light_punch(sound_id, sound_pan, third, kept_pointer);
		break;
	case MEDIUM:
		blanka_stand_medium_punch(curr_input, sound_id, sound_pan, third, kept_pointer);
		break;
	case HEAVY:
		blanka_stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(blanka_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching punch's step: the button halved with its sound, but the heavy one held forward
   STEP_SLIDE, without a sound here. 'sound_id' sound word handed to the sound request (the original's D1).
   'sound_pan' sound pan word handed to the sound request (the original's D2). 'third' third sound word handed to the
   sound request (the original's D3). 'kept_pointer' pointer the sound request keeps (the original's A4). */
void blanka::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t button = player->action_anim_sel;
	cycles((button != HEAVY) ? 30 : 28);
	if (button == HEAVY)
	{
		cycles(((player->curr_input_facing & FORWARD) == 0u) ? 30 : 28);
		if ((player->curr_input_facing & FORWARD) != 0u)
		{
			player->action_step = STEP_SLIDE;
			cycles(32);
			return;
		}
	}
	const uint8_t action_step = (uint8_t)(button >> 1);
	player->action_step = action_step;
	cycles(30);
	sound_req_variant(action_step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The jumping punch's (punch: no light attack yet, animation group 0x48) or kick's (0x4A) step by the
   button and the x velocity (action_step_0_or_3 ...: the original has its copies of them for each), then
   its animation. The original hands set_animation a cleared A4. 'sound_id' sound word handed to the action step,
   left holding the animation group (the original's D1). 'sound_pan' sound pan word, then the loader facing of the
   animation (the original's D2). 'anim_loader' animation loader entry the new animation leaves (the original's A4). */
void blanka::jump_attack_pick(bool punch, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t entry_loader = anim_loader;
	if (punch)
		my.light_attack = 0u;
	const uint16_t button = player->action_anim_sel;
	set_low_word(sound_id, (punch ? blanka_jump_attack_pick_table : blanka_attack_check_k_kick_table)[button / 2u]);
	cycles(punch ? 64 : 48);
	switch (button)
	{
	case LIGHT:
		action_step_0_or_3(entry_loader, player, sound_id, sound_pan, third);
		break;
	case MEDIUM:
		action_step_1_or_4(entry_loader, player, sound_id, sound_pan, third);
		break;
	case HEAVY:
		action_step_2_or_5(entry_loader, player, sound_id, sound_pan, third);
		break;
	default:
		invalid_jump((punch ? blanka_jump_attack_pick_table_ADDRESS : blanka_attack_check_k_kick_table_ADDRESS) + (int16_t)sound_id);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(sound_id, punch ? 0x48u : 0x4Au);
	cycles(30);
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, sound_id, sound_pan, anim_record, anim_loader, negative);
}

/* The normal-attack state (char_dispatch_c_action's row 2, dc.l $00082BB4 at 0x078E20): during the hit
   freeze counts it down; else the standing or crouching normal by the action mode. 'char_x4' character index
   times four; only its high byte reaches the mode index (the original's D0). 'frame_word' frame word handed down
   the normal-move dispatch (the original's D1). */
void blanka::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, blanka_normal_state_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			normal_stand(action_mode, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			normal_crouch(action_mode, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
			return;
		default:
			invalid_jump(blanka_normal_state_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_player->hitfreeze_counter--;
	cycles(32);
}

/* A standing normal: the punch's or the kick's step. 'frame_word' frame word handed down the normal-move dispatch
   (the original's D1). */
void blanka::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, blanka_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its step (0x082BEE): steps 0 to 6 the plain normal, STEP_THROW the throw. 'frame_word'
   frame word handed down the normal-move dispatch (the original's D1). */
void blanka::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, blanka_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		normal_plain(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * STEP_THROW:
	{
		uint32_t ignored = 0;
		throw_step(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, ignored, p_player);
		return;
	}
	default:
		invalid_jump(blanka_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate: its start, then its run. 'frame_word' frame word handed to the normal's start or
   run (the original's D1). 'hit_offset_x' hit offset word handed on to the neutral (the original's D4). */
void blanka::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = blanka(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_RUN:
		normal_plain_animate(frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start (action_phase_animation_start's code, with his table): steps on and starts the
   animation his table (blanka_action_step_a_phase_animation_start_anim_group) holds for the action mode
   doubled plus the action phase, at the action step. 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader may leave (the original's D2). 'anim_loader'
   the animation loader's address, handed back (the original's A4). 'substate_word' substate word; only its high byte
   reaches the mode index (the original's D0). */
uint32_t blanka::normal_plain_start(uint16_t substate_word, uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t mode_phase = (uint16_t)((substate_word & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = blanka_action_step_a_phase_animation_start_anim_group[(int16_t)mode_phase / 2];
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(92);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A plain normal's run: its animation out, back to neutral; else it animates, unless it is a light attack
   past its first frame and his attack button comes newly (as written, never: the test reads the same input
   twice) and the stand's checks let it: then the next normal, the near or far one by the gap to the
   opponent; the checks failing, the neutral handler of his pose (neutral_handlers, by the pose). 'frame_word' frame
   word the animation advance or the neutral leaves (the original's D1). 'throw_reach' throw reach word handed on to
   the neutral (the original's D4). */
void blanka::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->blanka.light_attack == 0u) ? 22 : 20);
	if (player->blanka.light_attack == 0u)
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
	const uint16_t pressed = ~player->curr_input & player->curr_input & player->blanka.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool can_stand = player_methods(player).player_stand_checks();
	cycles((!can_stand) ? 10 : 8);
	if (can_stand)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		player->action_step = player->blanka.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = (((uint32_t)player->blanka.near_range_high << 8u) | player->blanka.near_range_low);
		cycles((near_range <= x_gap) ? 98 : 96);
		if (x_gap < near_range)
		{
			player->action_step = player->blanka.near_action_step;
			cycles(30);
		}
		/* (the gap's high byte rides into the index's high byte) */
		const uint16_t mode_phase = (uint16_t)((x_gap & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
		set_low_word(frame_word, blanka_action_step_a_phase_animation_start_anim_group[(int16_t)mode_phase / 2]);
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

/* His throw (the standing punch's STEP_THROW, and the computer's heavy punch's) by its state variant: the
   grab, the mash, the landing. 'step_x2' doubled action step; only its high byte reaches the variant index (the
   original's D0). 'placed_y' word the throw places the player's y in (the original's D1). 'anim_loader' animation
   loader entry handed to the throw's grab and mash (the original's A4). */
void blanka::throw_step(uint16_t step_x2, uint32_t &placed_y, uint32_t &loader_facing, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(placed_y, blanka_throw_step_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case THROW_GRAB:
		anim_loader = blanka(p_player).throw_start((uint8_t)variant, placed_y, loader_facing, p_anim_record);
		return;
	case THROW_MASH:
		anim_loader = blanka(p_player).throw_mash(placed_y, loader_facing, effect_variant, hit_offset_x, p_anim_record);
		return;
	case THROW_LAND:
		throw_land(placed_y, loader_facing, effect_variant, hit_offset_x, anim_loader, p_anim_record, p_player);
		return;
	default:
		invalid_jump(blanka_throw_step_table_ADDRESS + (int16_t)placed_y);
	}
}

/* The throw's grab: steps on, animation group 0x4E at the variant's index (0), the opponent's mash count
   0x23, the mash timer (0xC, damage class 7), the hold timer 0x82 in speed_select_timer's high byte, the
   offsets by the opponent and the player placed by them. 'placed_y' the thrower's new y in its low word (the
   original's D1). 'loader_facing' the facing set_animation's loader leaves, low byte handed back (the original's
   D2). 'thrown_opponent' the held opponent the thrower is placed against (the original's A0). 'self_address' this
   player's address the mash timer leaves (the original's A4). */
uint32_t blanka::throw_start(uint8_t anim_index, uint32_t &placed_y, uint32_t &loader_facing, uint32_t &thrown_opponent)
{
	uint32_t facing_copy = loader_facing;
	player->state_variant += 2u;
	uint32_t anim_group = 0x4Eu, ignored = 0;
	cycles(42);
	set_animation_reset(anim_index, player, anim_group, facing_copy, ignored);
	cycles(26);
	mash_arm_opponent(0x23u);
	uint32_t damage_class = 7u, self_address = 0;
	cycles(30);
	self_address = mash_timer(0xCu, damage_class);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x8200u;
	cycles(34);
	throw_offsets_by_opponent();
	cycles(10);
	uint32_t new_y = 0;
	throw_place_player(player, new_y, thrown_opponent);
	set_low_word(placed_y, new_y);
	set_low_byte(loader_facing, facing_copy);
	return self_address;
}

/* The throw's let go: steps on and throws him off backwards (vel_x 0x180 mirrored by the facing, vel_y
   0x600, gravity 0xA0), animation group 0x4E step 1. 'work' scratch word; its low word becomes the release animation
   group (the original's D1). 'placed_y' placed y word, left holding the release animation group (the original's D1). */
void blanka::throw_release(uint32_t work, uint32_t &placed_y, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->state_variant += 2u;
	player->vel_x = 0x180;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0xA0;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	set_low_word(work, 0x4Eu);
	uint32_t anim_index = 1u;
	bool negative = false;
	cycles(22);
	placed_y = work;
	set_animation(player, anim_index, placed_y, loader_facing, anim_record, anim_loader, negative);
}

/* The throw's mash: at the hold timer's end, or when the opponent's mash breaks it, the reaction applied
   and the let go; else his own mash may speed the animation; past the frame's start the mash effect and
   the throw's damage (hit_apply_ko), and on a KO the let go; else the animation runs with the player
   placed by the offsets. 'placed_y' the frame word, then the thrower's new y in its low word (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'effect_variant' the hit effect's variant (0 for the KO check) (the original's D3). 'hit_offset_x' the hit
   effect's x offset handed to the hit helpers (the original's D4). 'thrown_opponent' the held opponent the thrower
   is placed against (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
uint32_t blanka::throw_mash(uint32_t &placed_y, uint32_t &loader_facing, uint32_t &effect_variant, uint32_t &hit_offset_x, uint32_t &thrown_opponent)
{
	uint32_t anim_loader = 0;
	uint32_t work = placed_y;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		loader_facing = 0x20u;
		set_low_byte(work, player->facing);
		cycles(38);
		hit_apply_reaction((uint8_t)work);
		throw_release(work, placed_y, loader_facing, thrown_opponent, anim_loader);
		return anim_loader;
	}
	cycles(18);
	mash_tick_opponent(player, work, loader_facing, effect_variant, ignored, ignored_2, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		loader_facing = 0x20u;
		set_low_byte(work, player->facing);
		cycles(38);
		hit_apply_reaction((uint8_t)work);
		throw_release(work, placed_y, loader_facing, thrown_opponent, anim_loader);
		return anim_loader;
	}
	cycles(18);
	mash_tick_self(work, loader_facing, effect_variant, ignored, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(20);
		{ uint32_t scratch = 0; spawn_throw_mash_effect((uint16_t)address_of(player), ignored, anim_loader); }
		set_low_word(loader_facing, 0xAu);
		effect_variant = 0u;
		set_low_word(hit_offset_x, 0u);
		cycles(58);
		work = hit_apply_ko(0xFF00u, 0x131005Du, loader_facing, hit_offset_x, ignored, effect_variant, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			throw_release(work, placed_y, loader_facing, thrown_opponent, anim_loader);
			return anim_loader;
		}
	}
	cycles(18);
	anim::advance(player, work, ignored);
	cycles(10);
	placed_y = work;
	throw_place_player(player, placed_y, thrown_opponent);
	return anim_loader;
}

/* The throw's landing: the animation runs, the friction; falling onto the floor, back to the neutral (the
   computer's, cpu_neutral_jump_plain, for the computer). 'frame_word' frame word the animation advance leaves (the
   original's D1). 'frames_left' frames left word handed on to the neutral (the original's D3). 'throw_reach' throw
   reach word handed on to the neutral (the original's D4). */
void blanka::throw_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 24);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		floor_clamp(player, ignored, frame_word, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			const uint8_t human = player->human_controlled;
			cycles((human == 0u) ? 22 : 20);
			cycles(12);
			if (human == 0u)
				cpu_neutral_jump_plain(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
			else
				player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* Loads the throw's offsets for the opponent's character (blanka_throw_offsets_by_opponent_data, by the
   word at its character byte, +0x391) into throw_offsets. */
void blanka::throw_offsets_by_opponent(void)
{
	const uint32_t offsets = blanka_throw_offsets_by_opponent_data;
	my.throw_offsets = offsets + (int16_t)mem_read16(offsets + (int16_t)((int8_t)mem_read8((int16_t)player->opponent + 0x391u) * 2u));
	cycles(118);
}

/* Places the thrower against the opponent by the offsets for the animation's held pose, x mirrored by the
   facing. D1's low word: the new y; p_player: the opponent. 'new_y' the thrower's new y in its low word (the
   original's D1). */
void blanka::throw_place_player(ram_ptr<struct player> thrower, uint32_t &new_y, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)thrower->opponent);
	const uint16_t pose_x8 = (uint16_t)((uint32_t)ANIM_RECORD(thrower->anim_ptr)->held_pose << 3);
	const uint32_t offsets = thrower->blanka.throw_offsets;
	uint16_t dx = mem_read16(offsets + pose_x8);
	cycles((thrower->facing == FACING_LEFT) ? 108 : 106);
	if (thrower->facing != FACING_LEFT)
	{
		dx = (uint16_t)(0u - dx);
		cycles(4);
	}
	thrower->pos_x = 0u - (dx - opponent->pos_x);
	const uint16_t pos_y = (uint16_t)(0u - (mem_read16(offsets + 2u + pose_x8) - opponent->pos_y));
	thrower->pos_y = pos_y;
	cycles(86);
	set_low_word(new_y, pos_y);
	p_player = opponent;
}

/* A standing kick by its step (0x082DEA): steps 0 to 5, the plain normal. 'frame_word' frame word handed down the
   normal-move dispatch (the original's D1). 'hit_offset_x' hit offset word handed on to the normal (the original's
   D4). */
void blanka::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, blanka_normal_stand_kick_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(blanka_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
}

/* A crouching normal: the punch's or the kick's step. 'frame_word' frame word handed down the normal-move dispatch
   (the original's D1). 'hit_offset_x' hit offset word handed on to the crouching normal (the original's D4). */
void blanka::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, blanka_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(action_phase, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(action_phase, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch by its step (0x082E14): steps 0 to 2 the plain normal, STEP_SLIDE the slide. 'frame_word'
   frame word handed down the normal-move dispatch (the original's D1). 'hit_offset_x' hit offset word handed on to
   the normal or slide (the original's D4). */
void blanka::normal_crouch_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, blanka_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * STEP_SLIDE:
		slide(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide (the crouching heavy punch held forward) by its substate (0x082E28): its start, the windup,
   the slide, its end. 'frame_word' frame word handed to the slide's substate (the original's D1). 'frames_left'
   frames left word handed to the slide's substate (the original's D3). 'hit_offset_x' hit offset word handed on to
   the neutral (the original's D4). */
void blanka::slide(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_slide_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SLIDE_START:
		anim_loader = blanka(p_player).slide_start(frame_word, loader_facing, frames_left);
		return;
	case SLIDE_WINDUP:
		blanka(p_player).slide_windup(frame_word, loader_facing, frames_left, anim_loader, ignored);
		return;
	case SLIDE_RUN:
		loader_facing = blanka(p_player).slide_stop(frame_word, ignored);
		return;
	case SLIDE_END:
		anim::advance_or_return_neutral_b(frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_slide_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start: steps on, animation group 0x44 at the action step, then the windup's first frame. 'frame_word'
   frame word, first the slide animation group (the original's D1). 'third' third sound word handed to the windup
   (the original's D3). */
uint32_t blanka::slide_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x44u);
	uint32_t anim_loader = 0, ignored = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	uint32_t anim_record = 0;
	slide_windup(frame_word, loader_facing, third, anim_loader, anim_record);
	return anim_loader;
}

/* The slide's windup (the human's and the computer's: the original has it twice): the animation runs; at
   a frame's start steps on with the slide's sound on the opponent's side and its speed forward (0x900,
   slowing by 0x90). 'frame_word' frame word the animation advance leaves, then the slide sound word (the original's
   D1). 'loader_facing' loader facing word, handed as the sound pan (the original's D2). 'third' third sound word of
   the slide sound (the original's D3). 'anim_loader' animation loader entry the sound request keeps (the original's
   A4). */
void blanka::slide_windup(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, p_anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		const uint8_t side = player->facing ^ 1u;
		frame_word = 0x1A30195u;
		set_low_word(third, 0xA0u);
		cycles(74);
		sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
		player->vel_x = 0x900;
		player->accel_x = 0x90;
		cycles((player->facing != FACING_LEFT) ? 54 : 52);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The slide (the human's and the computer's: the original has it twice): slows to a stop, then steps on
   and ends the frame; until then the animation runs at the frames' starts. 'frame_word' frame word the friction stop
   and the animation advance leave (the original's D1). Hands back the sign the friction stop keeps, cleared
   before it (the original's D2). */
uint32_t blanka::slide_stop(uint32_t &frame_word, uint32_t &p_anim_record)
{
	uint32_t kept_sign = 0;
	bool zero = false;
	cycles(18);
	apply_friction_x_stop(frame_word, kept_sign, zero);
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x == 0u)
	{
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_word, p_anim_record);
	}
	else
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
			cycles(16);
		else
		{
			cycles(10);
			anim::advance(player, frame_word, p_anim_record);
		}
	}
	return kept_sign;
}

/* A crouching kick by its action step (0x082EC2): steps 0 to 2, the plain normal. 'frame_word' the step's jump-table
   offset, then the frame word the normal leaves (the original's D1). 'hit_offset_x' hit offset word handed on to the
   normal (the original's D4). */
void blanka::normal_crouch_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, blanka_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(blanka_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
}

/* His special moves (the special move's state, from player_arm_special): while the hit freeze runs, counts
   it down, keeping its count in hit_landed; then the move by its id. 'frame_word' frame word handed down the
   special-move dispatch (the original's D1). */
void blanka::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		const uint8_t left = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = left - 1u;
		cycles((left == 1u) ? 26 : 24);
		if (left != 1u)
		{
			p_player->blanka.hit_landed = p_player->hitfreeze_counter;
			cycles(36);
			return;
		}
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->blanka.special_id);
	set_low_word(frame_word, blanka_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch ((int16_t)special_id)
	{
	case BACK_HOP:
		back_hop(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FORWARD_HOP:
		forward_hop(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case GROUND_SHAVE_ROLLING:
		ground_shave_rolling(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case VERTICAL_ROLLING:
		vertical_rolling(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACKSTEP_ROLLING:
		backstep_rolling(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ROLLING_ATTACK:
		rolling_attack(special_id, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ELECTRIC_THUNDER:
		electric_thunder(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A special move's freeze (special_freeze, the hit freeze its commit kept): counts it down. True while it
   ran (the move waits this frame). The original has it at each move's head. */
bool blanka::special_frozen(ram_ref<struct player> p_player)
{
	const uint8_t freeze = p_player->blanka.special_freeze;
	cycles((freeze == 0u) ? 22 : 20);
	if (freeze == 0u)
		return false;
	p_player->blanka.special_freeze--;
	cycles(32);
	return true;
}

/* The back hop (0x082F0E) by its substate: its start, the takeoff, the fall, the landing, the recovery
   (the computer's hop away has the same steps). 'frame_word' frame word handed to the hop's substate (the original's
   D1). 'loader_facing' loader facing word handed to the hop's substate (the original's D2). 'throw_reach' throw
   reach word handed on to the neutral (the original's D4). 'anim_loader' animation loader entry handed to the hop's
   substate (the original's A4). */
void blanka::back_hop(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_back_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case HOP_START:
		anim_loader = blanka(p_player).hop_start(3u, frame_word, loader_facing, anim_record);
		return;
	case HOP_TAKEOFF:
		blanka(p_player).back_hop_takeoff(frame_word, anim_record);
		return;
	case HOP_AIR:
		blanka(p_player).back_hop_fall(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case HOP_LAND:
		blanka(p_player).back_hop_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HOP_RECOVER:
		hop_recover(return_to_neutral, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_back_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A hop's start (the human's and the computer's hops, both ways: the original has it four times): steps
   on, 5 to the super meter, animation group 0x5C at the index (3 the back hop, 0 the forward one). 'frame_word'
   frame word, left holding the hop animation group (the original's D1). */
uint32_t blanka::hop_start(uint32_t anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	uint32_t anim_group = 0x5Cu;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The back hop's takeoff (the human's and the computer's): the animation runs; at a frame's start steps
   on and leaps backwards (vel_x 0x900 back, slowing by 0x20, vel_y 0x400, gravity 0x70), in the air. 'frame_word'
   the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void blanka::back_hop_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		player->anim_frame &= 0xFF00u;
		player->vel_x = -0x900;
		player->vel_y = 0x400;
		player->accel_x = -0x20;
		player->accel_y = 0x70;
		player->air_state = 1u;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 134 : 132);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The back hop in the air (the human's and the computer's): the friction; past the top steps on with a
   slow drift back (vel_x 0x100, slowing by 0x10) and animation group 0x5C step 4; until then the animation
   runs at the frames' starts. 'frame_word' frame word the animation advance leaves, or the fall animation group (the
   original's D1). 'anim_record' animation record the advance or new animation leaves (the original's A0). */
void blanka::back_hop_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		const uint8_t frame = (uint8_t)player->anim_frame;
		cycles((frame != 0u) ? 22 : 20);
		if (frame != 0u)
			cycles(16);
		else
		{
			cycles(10);
			anim::advance(player, frame_word, anim_record);
		}
	}
	else
	{
		player->substate += 2u;
		player->vel_x = -0x100;
		player->accel_x = -0x10;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 70 : 68);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		frame_word = 0x5Cu;
		uint32_t anim_index = 4u;
		cycles(26);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
}

/* The back hop's landing (the human's and the computer's): the friction; on the floor steps on, ends the
   frame, on the ground with the landing's sound; until then the animation runs at the frames' starts. 'frame_word'
   ground gap the floor clamp leaves, then the frame word and landing sound word (the original's D1). */
void blanka::back_hop_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		const uint8_t frame = (uint8_t)player->anim_frame;
		cycles((frame != 0u) ? 22 : 20);
		if (frame != 0u)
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
	player->air_state = 0u;
	cycles(26);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
}

/* The back hop's recovery: its animation out, the neutral (return_to_neutral for the human,
   blanka_cpu_neutral_pick for the computer: the original has it once for each); else the animation runs
   at the frames' starts. 'frame_word' frame word the animation advance or the neutral leaves (the original's D1).
   'loader_facing' loader facing word, cleared for the neutral (the original's D2). 'frames_left' frames left word
   handed on to the neutral (the original's D3). 'throw_reach' throw reach word handed on to the neutral (the
   original's D4). 'anim_record' animation record the advance or the neutral leaves (the original's A0).
   'anim_loader' animation loader entry the neutral leaves (the original's A4). */
void blanka::hop_recover(neutral_handler neutral, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t frame = (uint8_t)p_player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The forward hop (0x082FEE) by its substate: its start, the takeoff, the rise, the landing, the recovery
   (the computer's hop forward has the same steps, its own recovery). 'frame_word' frame word handed to the hop's
   substate (the original's D1). 'throw_reach' throw reach word handed on to the neutral (the original's D4).
   'anim_record' animation record handed to the hop's substate (the original's A0). */
void blanka::forward_hop(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_forward_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case HOP_START:
		anim_loader = blanka(p_player).hop_start(0u, frame_word, loader_facing, anim_record);
		return;
	case HOP_TAKEOFF:
		blanka(p_player).forward_hop_takeoff(frame_word, anim_record);
		return;
	case HOP_AIR:
		blanka(p_player).forward_hop_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case HOP_LAND:
		blanka(p_player).forward_hop_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case HOP_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(blanka_forward_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The forward hop's takeoff (the human's and the computer's): the animation runs; at a frame's start
   steps on and leaps forward (vel_x 0x700, speeding by 0x10, vel_y 0x400, gravity 0x70), in the air. 'frame_word'
   the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). */
void blanka::forward_hop_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		player->vel_x = 0x700;
		player->vel_y = 0x400;
		player->accel_x = 0x10;
		player->accel_y = 0x70;
		player->air_state = 1u;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 118 : 116);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The forward hop rising (the human's and the computer's): the friction; past the top steps on with
   animation group 0x5C step 1; until then the animation runs. 'frame_word' frame word the animation advance leaves,
   or the hop animation group (the original's D1). 'anim_record' animation record the advance or new animation leaves
   (the original's A0). */
void blanka::forward_hop_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		player->substate += 2u;
		frame_word = 0x5Cu;
		uint32_t anim_index = 1u;
		cycles(42);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
}

/* The forward hop's landing (the human's and the computer's): the friction; on the floor steps on, on the
   ground, animation group 0x5C step 2 and the landing's sound; until then the animation runs. The original
   hands set_animation a cleared A4 and the sound its result. 'frame_word' ground gap the floor clamp leaves, then
   the frame word and landing sound word (the original's D1). 'loader_facing' loader facing word, then the landing
   sound's pan (the original's D2). 'anim_record' animation record the advance or new animation leaves (the
   original's A0). 'anim_loader' animation loader entry the landing animation leaves (the original's A4). */
void blanka::forward_hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;
	uint32_t new_loader = 0, ignored = 0;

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
	player->substate += 2u;
	player->air_state = 0u;
	set_low_word(frame_word, 0x5Cu);
	uint32_t anim_index = 2u;
	cycles(66);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim_loader = new_loader;
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
}

/* The Ground Shave Rolling (0x0830C0): after the round's end, or once its punch is let go, it is
   released (ground_shave_rolling_released); then by its substate: its start, the freeze, the jump, the
   drop, the roll, the roll's end, the bounce back, the recovery. 'frame_word' frame word handed to the roll's
   substate (the original's D1). 'loader_facing' loader facing word handed to the roll's substate (the original's
   D2). 'third' third sound word handed to the roll's substate (the original's D3). 'throw_reach' throw reach word
   handed on to the neutral (the original's D4). 'anim_record' animation record handed to the roll's substate (the
   original's A0). 'anim_loader' animation loader entry handed to the roll's substate (the original's A4). */
void blanka::ground_shave_rolling(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t work = frame_word;
	uint32_t facing_work = loader_facing;
	ram_ptr<struct player> player = p_player;

	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 20);
	if (winner != 0u)
	{
		player->blanka.ground_shave_rolling_released = 1u;
		cycles(16);
	}
	else
	{
		const uint8_t released = player->blanka.ground_shave_rolling_released;
		cycles((released != 0u) ? 22 : 20);
		if (released == 0u)
		{
			/* Its button still held: the stick and buttons as read, against the button kept at the commit
			   (sign-extended to a word). */
			set_low_word(facing_work, player->curr_input);
			set_low_byte(work, player->blanka.ground_shave_rolling_strength);
			set_low_word(work, (uint16_t)(int8_t)work);
			const uint16_t held = (uint16_t)(facing_work & work);
			set_low_word(facing_work, held);
			cycles((held != 0u) ? 42 : 40);
			if (held == 0u)
			{
				player->blanka.ground_shave_rolling_released = 1u;
				cycles(16);
			}
		}
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | player->substate);
	set_low_word(work, blanka_ground_shave_rolling_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SHAVE_START:
		blanka(player).ground_shave_rolling_start(work, facing_work, third, anim_record, anim_loader);
		break;
	case SHAVE_FREEZE:
		blanka(player).roll_release_lock();
		break;
	case SHAVE_JUMP:
		{ uint32_t scratch = 0; blanka(player).roll_takeoff(0xA00, 0xA8, work, anim_record); }
		break;
	case SHAVE_DROP:
		blanka(player).ground_shave_rolling_land(work, facing_work, third, anim_loader, anim_record);
		break;
	case SHAVE_ROLL:
		blanka(player).ground_shave_rolling_roll(work, facing_work, third, anim_record, anim_loader);
		break;
	case SHAVE_ROLL_END:
		ground_shave_rolling_roll_end(player, work, facing_work, third, anim_loader, anim_record);
		break;
	case SHAVE_BOUNCE:
		{ uint32_t scratch_ = 0; blanka(player).roll_bounce_land(work, facing_work, third, anim_loader, anim_record); }
		break;
	case SHAVE_RECOVER:
		{ uint32_t scratch = 0; anim::advance_or_neutral(work, facing_work, third, throw_reach, anim_loader, anim_record, player); }    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(blanka_ground_shave_rolling_table_ADDRESS + (int16_t)work);
	}
	frame_word = work;
	loader_facing = facing_work;
	p_player = player;
}

/* The Ground Shave Rolling's start: steps on, its hit freezes (6 his, 8 the target's), its reach 0x40, the
   first segment, animation group 0x5A step 0, the action locked, and the super's flash. 'frame_word' frame word
   handed to the super effect (the original's D1). 'anim_loader' animation loader entry handed to the super effect
   (the original's A4). */
void blanka::ground_shave_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	player->reach_override_on = 1u;
	player->reach_override = 0x40u;
	my.ground_shave_rolling_segment = 0u;
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = 0u;
	cycles(130);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, ignored, negative);
	player->action_lock = 1u;
	cycles(28);
	super_effect_start(player, frame_word, loader_facing, third, anim_loader);
}

/* The Ground Shave Rolling's freeze (the human's and the computer's; the original has it twice, both
   copies of honda_oni_muso_release_lock): once the hold gate opens, steps on, the action unlocked, with
   sprite trails. */
void blanka::roll_release_lock(void)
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

/* The Ground Shave Rolling's jump (the human's: vel_y 0xA00, gravity 0xA8; the computer's: 0x800, 0x80;
   the original has it once for each): at the frame's start steps on and jumps (vel_x 0x100 forward), in
   the air; the animation runs. 'spare_word' word the caller passes; unused here (the original's A0). */
void blanka::roll_takeoff(int16_t vel_y, int16_t accel_y, uint32_t &frame_slot, uint32_t &p_anim_record)
{

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->vel_x = 0x100;
		player->vel_y = vel_y;
		player->accel_x = 0;
		player->accel_y = accel_y;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 118 : 116);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(10);
	anim::advance(player, frame_slot, p_anim_record);
}

/* The Ground Shave Rolling's drop: the friction; falling onto the floor, steps on, on the ground, stopped
   vertically, the roll's length 0x5A in speed_select_timer, its projectiles' timer and first type
   (0x14) with the first launched, the reaction override 0x12, and the next segment. Until then the
   animation runs (with its sound). 'ground_gap' the frame word the advance leaves, the floor clamp's gap on the way
   (the original's D1). 'loader_facing' loader facing word, then the launched effect type (the original's D2). 'third' third sound word handed to the frame sound or next segment (the original's D3). 'anim_loader'
   animation loader entry handed to the projectile and next segment (the original's A4). */
void blanka::ground_shave_rolling_land(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	uint32_t spare_record = 0;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(10);
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, p_anim_record);
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, p_anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->vel_y = 0;
	player->accel_y = 0;
	player->speed_select_timer = 0x5Au;
	my.hit_landed = 0u;
	my.ground_shave_rolling_effect_timer = 4u;
	my.ground_shave_rolling_effect_type = 0x14u;
	set_low_byte(loader_facing, my.ground_shave_rolling_effect_type);
	cycles(160);
	{ uint32_t scratch = 0; projectile_launch((uint8_t)loader_facing, player, ignored_2, anim_loader); }
	player->reaction_override_on = 1u;
	player->reaction_override = 0x12u;
	cycles(42);
	segment_next(ground_gap, loader_facing, third, anim_loader, p_anim_record);
}

/* The Ground Shave Rolling's roll: facing the latched side; a hit landed, the roll's length out, or the
   punch released, steps on to the roll's end (turned about, its frame count and the draw offset cleared,
   with the sound); else the projectiles, the draw offset's shake, the segment's countdown and the
   animation (with its sound). 'frame_word' frame word, also the ending sound word (the original's D1).
   'loader_facing' loader facing word, also the launched effect type and sound pan (the original's D2). 'third' third
   sound word (the original's D3). 'anim_record' animation record, also the projectile list top (the original's A0).
   'anim_loader' animation loader entry, also the launched projectile (the original's A4). */
void blanka::ground_shave_rolling_roll(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->facing = player->facing_latch;
	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed != 0u) ? 42 : 40);
	bool end = hit_landed != 0u;
	if (!end)
	{
		const uint16_t timer = player->speed_select_timer;
		player->speed_select_timer = timer - 1u;
		cycles((timer == 1u) ? 26 : 24);
		end = timer == 1u;
	}
	if (!end)
	{
		const uint8_t released = my.ground_shave_rolling_released;
		cycles((released == 0u) ? 22 : 20);
		end = released != 0u;
	}
	if (end)
	{
		player->substate += 2u;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 38 : 36);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		my.hit_landed = 0u;
		my.ground_shave_rolling_frame = 0u;
		player->reaction_override_on = 0u;
		player->draw_offset_x = 0u;
		frame_word = 0x151007Bu;
		set_low_word(third, 0xB0u);
		cycles(94);
		sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
		return;
	}
	cycles(18);
	projectile_periodic(loader_facing, anim_record, anim_loader);
	cycles(18);
	frame_word = blanka_shiver(frame_word);
	cycles(18);
	segment_countdown(frame_word, loader_facing, third, anim_record, anim_loader);
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);
}

/* The Ground Shave Rolling's roll's end: cornered, the recovery (0xF in the high byte of
   speed_select_timer); at the hit frame 3, the bounce back (vel_x 0x200 back, slowing by 8, vel_y 0xA00,
   gravity 0xA8), in the air; else the opponent's last hit cleared and, at a hit frame that ends it, the
   substate again with one more frame. Then the projectiles, the friction and the animation (with its
   sound). 'loader_facing' loader facing word, also the launched effect type (the original's D2). 'anim_loader' animation loader entry, also the launched
   projectile (the original's A4). 'opponent_ref' the opponent's record, kept in the caller's register (the
   original's A0). */
void blanka::ground_shave_rolling_roll_end(ram_ptr<struct player> self, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader, ram_ref<struct player> opponent_ref)
{
	uint32_t spare_record = 0;
	bool zero = false;

	const uint8_t cornered = (uint8_t)(self->facing + 1u);
	const uint8_t cornered_flag = self->cornered_flag;
	cycles((cornered != cornered_flag) ? 38 : 36);
	if (cornered == cornered_flag)
	{
		self->substate = SHAVE_RECOVER;
		self->speed_select_timer = (self->speed_select_timer & 0xFFu) | 0xF00u;
		cycles(48);
		return;
	}
	const uint8_t frame = self->blanka.ground_shave_rolling_frame;
	cycles((frame == 3u) ? 26 : 24);
	if (frame == 3u)
	{
		self->substate = SHAVE_BOUNCE;
		self->air_state = 1u;
		self->vel_x = -0x200;
		self->vel_y = 0xA00;
		self->accel_x = -8;
		self->accel_y = 0xA8;
		const uint8_t facing = self->facing;
		cycles((facing != 0u) ? 118 : 116);
		if (facing == 0u)
		{
			self->vel_x = 0u - self->vel_x;
			self->accel_x = 0u - self->accel_x;
			cycles(32);
		}
	}
	else
	{
		opponent_ref = pointer_to((int16_t)self->opponent);
		opponent_ref->hit_id_last = 0u;
		cycles(46);
		blanka(self).frame_select(frame_word, loader_facing, sound_third, opponent_ref.address, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			self->substate = SHAVE_ROLL_END;
			self->speed_select_timer = (self->speed_select_timer & 0xFFu) | 0x100u;
			cycles(42);
		}
	}
	cycles(18);
	blanka(self).projectile_periodic(loader_facing, opponent_ref.address, anim_loader);
	cycles(18);
	apply_friction(self);
	cycles(10);
	anim::advance_frame_sound(self, frame_word, loader_facing, sound_third, anim_loader, opponent_ref.address);
}

/* The Ground Shave Rolling's bounce back (the human's and the computer's: the original has it twice): the
   friction while rising, and the animation (with its sound); falling within 0x10 of the ground, steps on,
   on the ground with the landing's sound and animation group 0x5A step 4. 'frame_word' frame word, also the height
   above ground and landing sound word (the original's D1). 'loader_facing' loader facing word, also the landing
   sound's pan (the original's D2). 'spare_record' record pointer the caller passes; unused here (the original's A0).
   'anim_loader' animation loader entry the landing animation leaves (the original's A4). */
void blanka::roll_bounce_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	bool negative = false;

	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(18);
		apply_friction(player);
		cycles(10);
		anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, p_anim_record);
		return;
	}
	set_low_word(frame_word, player->pos_y);
	set_low_word(frame_word, frame_word - stage_ground_y);
	const uint16_t height = frame_word;
	set_low_word(frame_word, height - 0x10u);
	cycles((int16_t)height >= 0x10 ? 42 : 40);
	if ((int16_t)height >= 0x10)
	{
		cycles(18);
		apply_friction(player);
		cycles(10);
		anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, p_anim_record);
		return;
	}
	player->substate += 2u;
	player->pos_y = stage_ground_y;
	player->air_state = 0u;
	cycles(70);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	set_low_word(frame_word, 0x5Au);
	uint32_t anim_index = 4u;
	cycles(26);
	set_animation(player, anim_index, frame_word, loader_facing, p_anim_record, anim_loader, negative);
}

/* The Ground Shave Rolling's hit frames: at a hit landed (cleared), ends the frame and the animation runs
   (with its sound); then by the hit frame counted on: the second and third go on (p_zero set), the fourth
   with the reaction override 0x3C, the fifth ends the roll (p_zero clear). Without a hit, p_zero set. 'frame_word'
   the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's D1).
   'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's D2).
   'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   animation advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void blanka::frame_select(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed == 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		my.hit_landed = 0u;
		player->anim_frames_left = 1u;
		cycles(50);
		{ uint32_t scratch = 0; anim::advance_frame_sound(player, frame_word, loader_facing, sound_third, anim_loader, anim_record); }
		const uint16_t frame = my.ground_shave_rolling_frame;
		my.ground_shave_rolling_frame++;
		set_low_word(frame_word, blanka_frame_select_table[frame & 0x7FFFu]);
		cycles(64);
		switch ((uint16_t)(frame * 2u))
		{
		case 0:
		case 2:
			break;
		case 4:
			p_zero = hit_frame_override();
			return;
		case 6:
			p_zero = hit_frame_last();
			return;
		default:
			invalid_jump(blanka_frame_select_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_zero = hit_frame_next();
}

/* A roll's third hit frame (the human's and the computer's: the original has it twice): the reaction
   override 0x3C, then on. */
bool blanka::hit_frame_override(void)
{
	player->reaction_override_on = 1u;
	player->reaction_override = 0x3Cu;
	cycles(32);
	return hit_frame_next();
}

/* A roll's hit frame that goes on (the zero flag set; the human's and the computer's: the original has it
   twice). */
bool blanka::hit_frame_next(void)
{
	cycles(20);
	return true;
}

/* A roll's last hit frame (the zero flag clear; the human's and the computer's: the original has it
   twice). */
bool blanka::hit_frame_last(void)
{
	cycles(20);
	return false;
}

/* The Ground Shave Rolling's segment: counts it down (ground_shave_rolling_segment_timer); at its end,
   unless it was the last (2), the next. 'frame_word' frame word, left holding the roll animation group on a new
   segment (the original's D1). 'third' third sound word, left holding the frame times eight on a new segment (the
   original's D3). */
void blanka::segment_countdown(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = my.ground_shave_rolling_segment_timer;
	my.ground_shave_rolling_segment_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		cycles(16);
	else
	{
		const uint8_t segment = my.ground_shave_rolling_segment;
		cycles((segment == 2u) ? 26 : 24);
		if (segment == 2u)
			cycles(16);
		else
			segment_next(frame_word, loader_facing, third, anim_loader, anim_record);
	}
}

/* The Ground Shave Rolling's next segment: animation group 0x5A at the segment plus one, at the same
   frame of its animation; the segment's length (blanka_segment_next_data) and motion
   (blanka_segment_next_vel_x, ..._accel_x). 'frame_word' frame word, left holding the roll animation group (the
   original's D1). 'third' third sound word, left holding the frame times eight (the original's D3). 'spare_record'
   record pointer the caller passes; unused here (the original's A0). */
void blanka::segment_next(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	bool negative = false;
	uint32_t ignored = 0;

	uint32_t anim_index = (uint8_t)(my.ground_shave_rolling_segment + 1u);
	const uint16_t frame_x8 = (uint16_t)((player->anim_frame & 0xFu) << 3);
	frame_word = 0x5Au;
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	const uint32_t anim_record = player->anim_ptr;
	player->anim_frames_left = ANIM_RECORD(anim_record)->duration;
	player->anim_frame = ANIM_RECORD(anim_record)->frame;
	const uint8_t segment = my.ground_shave_rolling_segment;
	my.ground_shave_rolling_segment++;
	my.ground_shave_rolling_segment_timer = blanka_segment_next_data[segment];
	const uint8_t segment_x4 = (uint8_t)(segment << 2);
	player->vel_x = blanka_segment_next_vel_x[segment_x4 / 2u];
	player->accel_x = blanka_segment_next_accel_x[segment_x4 / 2u];
	cycles(242);
	set_low_word(third, frame_x8);
	p_anim_record = anim_record;
}

/* The Ground Shave Rolling's projectiles: every other frame the next type (0x14 to 0x1A, round again)
   launched. 'launched_variant' the variant of the effect launched, in its low byte (the original's D2). 'list_top'
   the object free list's new top the allocation leaves (the original's A0). */
void blanka::projectile_periodic(uint32_t &launched_variant, uint32_t &list_top, uint32_t &p_object)
{
	uint8_t effect_type = (uint8_t)launched_variant;

	const uint8_t timer = my.ground_shave_rolling_effect_timer;
	my.ground_shave_rolling_effect_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		cycles(16);
	else
	{
		my.ground_shave_rolling_effect_timer = 2u;
		my.ground_shave_rolling_effect_type += 2u;
		const uint8_t type = my.ground_shave_rolling_effect_type;
		cycles((type != 0x1Cu) ? 58 : 56);
		if (type == 0x1Cu)
		{
			my.ground_shave_rolling_effect_type = 0x14u;
			cycles(16);
		}
		effect_type = my.ground_shave_rolling_effect_type;
		cycles(24);
		{ uint32_t scratch = 0; projectile_launch(effect_type, player, list_top, p_object); }
	}
	set_low_byte(launched_variant, effect_type);
}

/* The Vertical Rolling (0x0833F4) by its substate: its start, the rise, the fall, the recovery, the
   bounce off a hit. 'frame_word' frame word handed to the roll's substate (the original's D1). */
void blanka::vertical_rolling(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	frame_word = (frame_word & ~0xFFFFu) | blanka_vertical_rolling_table[(int16_t)substate / 2];
	cycles(40);
	switch ((int16_t)substate)
	{
	case VERTICAL_START:
		blanka(p_player).vertical_rolling_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case VERTICAL_RISE:
		blanka(p_player).vertical_rolling_rise(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case VERTICAL_FALL:
		blanka(p_player).vertical_rolling_fall(frame_word, anim_record);
		return;
	case VERTICAL_RECOVER:
		roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	case VERTICAL_BOUNCE:
		vertical_rolling_bounce(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_vertical_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Vertical Rolling's start: steps on, no hit yet, animation group 0x56 at the strength, its roll's
   index (8 + 2 * strength), its motion by the strength (the table at 0x083492), in the air; the heavy one
   with his roar (0x7B, the second player's 0x151, panned by the facing). A0: the motion's address. 'frame_word'
   frame word, left holding the roll animation group (the original's D1). 'loader_facing' loader facing word of the
   roll animation (the original's D2). 'frames_left' word the sound request saves and restores (the original's D3).
   'motion_ptr' left pointing at the strength's motion data (the original's A0). 'anim_loader' animation loader entry
   the roll animation leaves (the original's A4). */
void blanka::vertical_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &motion_ptr, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	my.hit_landed = 0u;
	uint32_t anim_index = my.vertical_rolling_strength;
	set_low_word(frame_word, 0x56u);
	cycles(70);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	uint16_t strength_x2 = my.vertical_rolling_strength;
	my.roll_hit_index = 8u;
	strength_x2 = (uint8_t)(strength_x2 * 2u);
	my.roll_hit_index += strength_x2;
	const uint32_t motion = 0x83492u + (uint16_t)((uint32_t)strength_x2 << 2);
	player->vel_x = DATA16(motion);
	player->accel_x = DATA16(motion + 2u);
	player->vel_y = DATA16(motion + 4u);
	player->accel_y = DATA16(motion + 6u);
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 176 : 174);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	const uint8_t strength = my.vertical_rolling_strength;
	cycles((strength != 2u) ? 42 : 40);
	if (strength != 2u)
	{
		cycles(16);
		motion_ptr = motion;
		return;
	}
	cycles(18);
	sound_req_save(frame_word, loader_facing, frames_left, 0u, anim_loader);
	uint16_t sound_id = 0x7Bu;
	const uint8_t index = player->index;
	cycles((index == 0u) ? 30 : 28);
	if (index != 0u)
	{
		sound_id = 0x151u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	const uint8_t facing_2 = player->facing;
	cycles((facing_2 == 0u) ? 34 : 32);
	if (facing_2 != 0u)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	const uint32_t third = 0x3400098u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	cycles(10);
	sound_request_restore(frame_word, loader_facing, frames_left, ignored_2, anim_loader);
	motion_ptr = motion;
}

/* The Vertical Rolling rising: a hit landed bounces him off (the bounce's substate, the roll's index on,
   vel_x 0x200 back, vel_y 0xA00, gravity 0x80, the sub-pixels cleared); else the friction, and past the
   top steps on, stopped across, falling (gravity 0x70) with animation group 0x56 at 3 + strength / 2;
   until then the animation runs (with its sound). 'frame_word' frame word the advance leaves, or the fall animation
   group (the original's D1). 'frames_left' word handed to the frame sound (the original's D3). 'anim_record'
   animation record the advance or new animation leaves (the original's A0). */
void blanka::vertical_rolling_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		player->substate = VERTICAL_BOUNCE;
		my.roll_hit_index++;
		player->vel_x = 0x200;
		player->vel_y = 0xA00;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x_frac = 0u;
		player->pos_y_frac = 0u;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 150 : 148);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		cycles(16);
		return;
	}
	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		player->substate += 2u;
		player->vel_x = 0;
		player->accel_x = 0;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 70 : 68);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->vel_y = 0;
		player->accel_y = 0x70;
		uint32_t anim_index = (uint8_t)((my.vertical_rolling_strength >> 1) + 3u);
		set_low_word(frame_word, 0x56u);
		cycles(74);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, frames_left, anim_loader, anim_record);
}

/* The Vertical Rolling falling: the animation runs until a frame's start; then the friction, and on the
   floor steps on to the recovery. 'frame_word' the frame word the animation's advance leaves, or the floor gap (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void blanka::vertical_rolling_fall(uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(18);
	apply_friction(player);
	cycles(18);
	bool zero = false;
	uint32_t ground_gap = 0, ignored = 0, scratch = 0;
	floor_clamp(player, ignored, ground_gap, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, ground_gap, anim_record);
		set_low_word(frame_word, ground_gap);
		return;
	}
	player->substate += 2u;
	cycles(32);
	set_low_word(frame_word, ground_gap);
}

/* A roll's recovery (the Vertical Rolling's, the Backstep Rolling's and the Rolling Attack's): the
   landing's pose (roll_land_pose), and at its end back to neutral. */
void blanka::roll_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	bool zero = false;

	cycles(18);
	blanka(pointer_to(p_player)).roll_land_pose(frame_word, loader_facing, frames_left, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(16);
		return;
	}
	cycles(12);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Vertical Rolling's bounce off a hit: the friction; on the floor the recovery's substate and the
   recovery; until then the animation runs (with its sound). 'frame_word' ground gap the floor clamp leaves, then the
   frame word (the original's D1). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void blanka::vertical_rolling_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate = VERTICAL_RECOVER;
		cycles(26);
		p_player = player;
		roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	}
	anim::advance_frame_sound(player, frame_word, loader_facing, frames_left, anim_loader, anim_record);
	p_player = player;
}

/* A roll's landing pose (old_blanka::roll_land_pose's code): the first time, the landing's sound,
   stopped, no hit, on the ground, its length by the roll's index (blanka_roll_land_pose_data)
   in speed_select_timer's high byte and animation group 0x56 step 6; then at the frames' starts the
   animation runs (p_zero clear), else the length counts down, and at its end the state variant is cleared
   (p_zero set). 'frame_word' frame word, also the landing sound word and animation group (the original's D1).
   'loader_facing' loader facing word, also the landing sound's pan (the original's D2). 'anim_record' animation
   record the advance or new animation leaves (the original's A0). 'anim_loader' animation loader entry the landing
   animation leaves (the original's A4). */
void blanka::roll_land_pose(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	const uint8_t variant = player->state_variant;
	cycles((variant != 0u) ? 22 : 20);
	if (variant == 0u)
	{
		player->state_variant += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		my.hit_landed = 0u;
		player->air_state = 0u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((blanka_roll_land_pose_data[my.roll_hit_index] & 0xFFu) << 8u);
		set_low_word(frame_word, 0x56u);
		uint32_t anim_index = 6u;
		bool negative = false;
		cycles(168);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame != 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
		p_zero = false;
		cycles(20);
		return;
	}
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	const uint8_t left = timer - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left & 0xFFu) << 8u);
	cycles((timer != 1u) ? 30 : 28);
	if (timer == 1u)
	{
		player->state_variant = 0u;
		cycles(20);
	}
	cycles(16);
	p_zero = timer == 1u;
}

/* The Backstep Rolling (0x083618) by its substate: its start, the hop back and its landing (shared
   with the computer: the original has them twice), the roll's takeoff, the roll, the recovery. 'frame_word' frame word handed to the roll's substate (the original's D1). */
void blanka::backstep_rolling(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_backstep_rolling_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case BACKSTEP_START:
		anim_loader = blanka(p_player).backstep_rolling_start(frame_word, loader_facing, anim_record);
		return;
	case BACKSTEP_HOP:
		blanka(p_player).backstep_rolling_hop(frame_word, anim_record);
		return;
	case BACKSTEP_HOP_LAND:
		blanka(p_player).backstep_rolling_hop_land(frame_word, anim_record);
		return;
	case BACKSTEP_ROLL:
		blanka(p_player).backstep_rolling_takeoff(frame_word, anim_record);
		return;
	case BACKSTEP_ROLL_LAND:
		backstep_rolling_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case BACKSTEP_RECOVER:
		roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(blanka_backstep_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Backstep Rolling's start: steps on, no hit yet, its roll's index (0x10 + 2 * strength), the hop's
   motion by the strength (blanka_kind_move_state_86_6_start_data, ...) mirrored by the facing, animation
   group 0x58 at the strength. 'frame_word' frame word, left holding the roll animation group (the original's D1). */
uint32_t blanka::backstep_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	my.hit_landed = 0u;
	uint16_t strength_x2 = my.backstep_rolling_strength;
	my.roll_hit_index = 0x10u;
	strength_x2 = (uint8_t)(strength_x2 * 2u);
	my.roll_hit_index += strength_x2;
	const uint16_t strength_x8 = (uint16_t)((uint32_t)strength_x2 << 2);
	player->vel_x = blanka_kind_move_state_86_6_start_data[strength_x8 / 2u];
	player->accel_x = blanka_backstep_rolling_start_accel_x[strength_x8 / 2u];
	player->vel_y = blanka_backstep_rolling_start_vel_y[strength_x8 / 2u];
	player->accel_y = blanka_backstep_rolling_start_accel_y[strength_x8 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 212 : 210);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x58u;
	uint32_t anim_index = my.backstep_rolling_strength;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Backstep Rolling's roll takeoff: the animation runs; at a frame's start steps on with the roll's
   motion by the strength (blanka_kind_move_state_86_6_sub_6_data, ...) mirrored by the facing, in the
   air. 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void blanka::backstep_rolling_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		const uint16_t strength_x8 = (uint16_t)((uint32_t)my.backstep_rolling_strength << 3);
		player->vel_x = blanka_kind_move_state_86_6_sub_6_data[strength_x8 / 2u];
		player->accel_x = blanka_backstep_rolling_takeoff_accel_x[strength_x8 / 2u];
		player->vel_y = blanka_backstep_rolling_takeoff_vel_y[strength_x8 / 2u];
		player->accel_y = blanka_backstep_rolling_takeoff_accel_y[strength_x8 / 2u];
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 162 : 160);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->air_state = 1u;
		player->anim_frame &= 0xFF00u;
		cycles(32);
	}
	cycles(16);
}

/* The Backstep Rolling's roll: a hit landed at a frame with the 0x1000 flag bounces him off (staying in
   this substate, the roll's index on, vel_x 0x200 back, vel_y 0x480, gravity 0x50); another hit is only
   cleared; then the friction, and falling onto the floor steps on to the recovery; until then the
   animation runs (with its sound). 'frame_word' ground gap the floor clamp leaves, then the frame word (the
   original's D1). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void blanka::backstep_rolling_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t hit_landed = player->blanka.hit_landed;
	cycles((hit_landed == 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
		cycles((frame_flags & 0x10u) != 0u ? 26 : 24);
		if ((frame_flags & 0x10u) != 0u)
		{
			player->substate = BACKSTEP_ROLL_LAND;
			player->blanka.hit_landed = 0u;
			player->blanka.roll_hit_index++;
			player->vel_x = 0x200;
			player->vel_y = 0x480;
			player->accel_x = 4;
			player->accel_y = 0x50;
			player->pos_x_frac = 0u;
			player->pos_y_frac = 0u;
			const uint8_t facing = player->facing;
			cycles((facing == 0u) ? 166 : 164);
			if (facing != 0u)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			cycles(16);
			p_player = player;
			return;
		}
		player->blanka.hit_landed = 0u;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(26);
			p_player = player;
			roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
			return;
		}
	}
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, frames_left, anim_loader, anim_record);
	p_player = player;
}

/* The Rolling Attack (0x0837C2) by its substate: its start, the takeoff, the roll, the bounce back, the
   recovery. 'frame_word' frame word handed to the roll's substate (the original's D1). */
void blanka::rolling_attack(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_rolling_attack_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case ROLLING_START:
		anim_loader = blanka(p_player).rolling_attack_start(frame_word, loader_facing, frames_left, anim_record);
		return;
	case ROLLING_TAKEOFF:
		blanka(p_player).rolling_attack_takeoff(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ROLLING_ROLL:
		rolling_attack_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case ROLLING_BOUNCE:
		blanka(p_player).roll_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(blanka_rolling_attack_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Rolling Attack's start: steps on, its reach 0x40, animation group 0x50 at the strength, its roll's
   index (2 * strength), its speed by the strength (blanka_rolling_attack_start_data) mirrored by the
   facing; the heavy one with his roar (0x7B, the second player's 0x151, panned by the facing); then the
   takeoff. 'frame_word' frame word, first the roll animation group (the original's D1). 'loader_facing' loader
   facing word of the roll animation (the original's D2). 'third' third sound word, saved and restored around the
   voice (the original's D3). 'anim_loader' animation loader entry the roll animation leaves (the original's A4). */
uint32_t blanka::rolling_attack_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->reach_override_on = 1u;
	player->reach_override = 0x40u;
	uint32_t anim_index = my.rolling_attack_strength;
	set_low_word(frame_word, 0x50u);
	cycles(86);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	my.roll_hit_index = 0u;
	const uint16_t strength_x2 = (uint16_t)(my.rolling_attack_strength * 2u);
	my.roll_hit_index += strength_x2;
	player->vel_x = blanka_rolling_attack_start_data[strength_x2 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 96 : 94);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	const uint8_t strength = my.rolling_attack_strength;
	cycles((strength != 2u) ? 26 : 24);
	if (strength == 2u)
	{
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
		uint16_t sound_id = 0x7Bu;
		const uint8_t index = player->index;
		cycles((index == 0u) ? 30 : 28);
		if (index != 0u)
		{
			sound_id = 0x151u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		const uint8_t facing_2 = player->facing;
		cycles((facing_2 == 0u) ? 34 : 32);
		if (facing_2 != 0u)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		third = 0x3400098u;
		cycles(30);
		sound_req_post(sound_id, sound_pan, third, anim_loader);
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
	}
	player->pos_y_frac = 0u;
	cycles(16);
	rolling_attack_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The Rolling Attack's takeoff: steps on, in the air, not rising; the difficulty's event; the roll's
   length by the strength (blanka_rolling_attack_sub_2_data); a hit landed already bounces him off, else
   the animation runs (with its sound) and he moves. 'loader_facing' loader facing word handed to the frame sound
   (the original's D2). 'third' third sound word handed to the frame sound (the original's D3). 'anim_record'
   strength table the difficulty event leaves, then the animation record the advance leaves (the original's A0).
   'anim_loader' animation loader entry the frame sound keeps (the original's A4). */
void blanka::rolling_attack_takeoff(uint32_t &scratch, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->air_state = 1u;
	player->vel_y = 0;
	cycles(66);
	difficulty_event(ignored, scratch, anim_record);
	my.rolling_attack_timer = blanka_rolling_attack_sub_2_data[my.rolling_attack_strength];
	const uint8_t hit_landed = my.hit_landed;
	cycles((hit_landed != 0u) ? 60 : 62);
	if (hit_landed != 0u)
	{
		roll_bounce();
		return;
	}
	cycles(18);
	anim::advance_frame_sound(player, scratch, loader_facing, third, anim_loader, anim_record);
	cycles(10);
	apply_velocity(player);
}

/* The Rolling Attack's roll: a hit landed bounces him off; at a wall (cornered or touching it on the side
   he faces), pushed (collision_push_flag) or at the roll's length's end, the recovery's substate and the
   recovery; else the animation runs (with its sound) and he moves. 'frame_word' frame word, briefly the wall contact
   flags (the original's D1). 'anim_record' animation record the advance or recovery leaves (the original's A0). */
void blanka::rolling_attack_roll(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hit_landed = player->blanka.hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		blanka(player).roll_bounce();
		p_player = player;
		return;
	}
	set_low_byte(frame_word, player->cornered_flag);
	frame_word = frame_word | player->wall_contact;
	const uint8_t at_wall = (player->facing + 1u) & frame_word;
	cycles((at_wall != 0u) ? 54 : 56);
	if (at_wall == 0u)
	{
		const uint16_t pushed = collision_push_flag;
		cycles((pushed != 0u) ? 22 : 20);
		if (pushed == 0u)
		{
			const uint8_t timer = player->blanka.rolling_attack_timer;
			player->blanka.rolling_attack_timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 24);
			if (timer != 1u)
			{
				cycles(18);
				anim::advance_frame_sound(player, frame_word, loader_facing, frames_left, anim_loader, anim_record);
				cycles(10);
				apply_velocity(player);
				p_player = player;
				return;
			}
		}
	}
	player->substate = ROLLING_RECOVER;
	cycles(26);
	p_player = player;
	roll_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
}

/* The Rolling Attack's bounce off a hit: vel_x 0x200 back, vel_y 0xA00, gravity 0x80, the sub-pixels
   cleared, the bounce's substate, the roll's index on. */
void blanka::roll_bounce(void)
{
	player->vel_x = 0x200;
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0x80;
	player->pos_x_frac = 0u;
	player->pos_y_frac = 0u;
	player->substate = ROLLING_BOUNCE;
	my.roll_hit_index++;
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 150 : 148);
	if (facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* A roll's bounce back to the floor (the Rolling Attack's, the human's and the computer's: the original
   has it twice): the friction; on the floor steps on; until then the animation runs (with its sound).
   'loader_facing' loader facing word handed to the frame sound (the original's D2). 'third' third sound word handed
   to the frame sound (the original's D3). 'anim_loader' animation loader entry the frame sound keeps (the original's
   A4). */
void blanka::roll_land(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 12);
	if (zero)
	{
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(32);
}

/* The Electric Thunder (0x08395C) by its substate: its start, the charge, the discharge, its end, the
   recovery. 'frame_word' frame word handed to the thunder's substate (the original's D1). 'loader_facing' loader
   facing word handed to the thunder's substate (the original's D2). 'anim_loader' animation loader entry handed to
   the thunder's substate (the original's A4). */
void blanka::electric_thunder(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (special_frozen(p_player))
		return;
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, blanka_kind_move_state_86_2_table[substate / 2u]);
	cycles(44);
	switch (substate)
	{
	case THUNDER_START:
		anim_loader = blanka(p_player).electric_thunder_start(frame_word, loader_facing, third, anim_record);
		return;
	case THUNDER_CHARGE:
		blanka(p_player).electric_thunder_charge(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case THUNDER_DISCHARGE:
		blanka(p_player).electric_thunder_discharge(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case THUNDER_END:
		blanka(p_player).electric_thunder_end(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case THUNDER_RECOVER:
		electric_thunder_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_kind_move_state_86_2_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Electric Thunder's start: steps on, animation group 0x52 at the strength, then the charge. 'frame_word' frame
   word, first the thunder animation group (the original's D1). */
uint32_t blanka::electric_thunder_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.electric_thunder_strength;
	set_low_word(frame_word, 0x52u);
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	electric_thunder_charge(frame_word, loader_facing, third, anim_record, anim_loader);
	return anim_loader;
}

/* The Electric Thunder's crackle: every eighth frame its sound (0x11D0055), then the animation runs. 'frame_word'
   frame word the advance leaves, also the pulse sound word (the original's D1). */
void blanka::electric_thunder_pulse(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t timer = my.electric_thunder_pulse_timer;
	my.electric_thunder_pulse_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.electric_thunder_pulse_timer = 8u;
		frame_word = 0x11D0055u;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Electric Thunder's charge: until the animation's frame flags come, the crackle; then steps on with
   the difficulty's event, the discharge's length 0xF and the crackle's timer 8, and the discharge. 'anim_record'
   animation record, also the strength table the difficulty event leaves (the original's A0). */
void blanka::electric_thunder_charge(uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_flags != 0u) ? 22 : 20);
	if (frame_flags == 0u)
	{
		cycles(10);
		electric_thunder_pulse(scratch, sound_pan, third, anim_record, kept_pointer);
		return;
	}
	player->substate += 2u;
	cycles(34);
	difficulty_event(ignored, scratch, anim_record);
	my.electric_thunder_timer = 0xFu;
	my.electric_thunder_pulse_timer = 8u;
	cycles(32);
	electric_thunder_discharge(scratch, sound_pan, third, anim_record, kept_pointer);
}

/* The Electric Thunder's discharge ending: steps on, no light attack, its length 1. */
void blanka::electric_thunder_discharge_end(void)
{
	player->substate += 2u;
	my.light_attack = 0u;
	my.electric_thunder_timer = 1u;
	cycles(58);
}

/* The Electric Thunder's discharge: at the round's end (the timer out, or a winner) it ends; in the air,
   the landing's crackle (0x55, the second player's 0x11D, panned by his x) and the plain jump's state;
   else facing the latched side, while no punch comes the length counts down to the end; a punch picks
   the strength (light, medium, heavy) and, while the length is over the strength's frames
   (blanka_kind_move_state_86_2_sub_4_data), sets the length again (0xF) and, at a new strength, its
   animation at the same frame; else the length counts down. Then the crackle. 'frame_word' frame word, also the new
   punch buttons and animation group (the original's D1). 'loader_facing' loader facing word, also the strength's
   timer limit (the original's D2). 'saved_third' third sound word the sound request saves and restores (the
   original's D3). 'anim_record' animation record, set to the resolved frame on a strength change (the original's
   A0). 'anim_loader' animation loader entry the sound and new animation keep (the original's A4). */
void blanka::electric_thunder_discharge(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &saved_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;

	const uint8_t expired = round_timer_expired;
	cycles((expired != 0u) ? 22 : 20);
	if (expired != 0u)
		electric_thunder_discharge_end();
	else
	{
		const uint8_t winner = round_winner;
		cycles((winner != 0u) ? 22 : 20);
		if (winner != 0u)
			electric_thunder_discharge_end();
		else
		{
			cycles(20);
			pos_y_floor_clamp(zero);
			cycles((!zero) ? 10 : 8);
			if (!zero)
			{
				cycles(18);
				sound_req_save(frame_word, loader_facing, saved_third, 0u, anim_loader);
				cycles(22);
				const uint32_t sound_pan = sound_pan_from_x(address_of(player));
				uint16_t sound_id = 0x55u;
				const uint8_t index = player->index;
				cycles((index == 0u) ? 30 : 28);
				if (index != 0u)
				{
					sound_id = 0x11Du;
					cycles(8);
				}
				const uint32_t third = 0u;
				cycles(22);
				sound_req_post(sound_id, sound_pan, third, anim_loader);
				cycles(18);
				uint32_t ignored = 0, ignored_2 = 0;
				sound_request_restore(frame_word, loader_facing, saved_third, ignored, ignored_2);
				cycles(12);
				jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
				return;
			}
			cycles(18);
			facing_latch_apply();
			const uint16_t punches = my.electric_thunder_new_buttons & PUNCHES;
			set_low_word(frame_word, punches);
			cycles((punches == 0u) ? 30 : 28);
			bool count_down = true;
			if (punches != 0u)
			{
				uint32_t strength = 0u;
				cycles((punches & LIGHT_PUNCH) != 0u ? 24 : 22);
				if ((punches & LIGHT_PUNCH) == 0u)
				{
					strength = 1u;
					cycles((punches & MEDIUM_PUNCH) != 0u ? 24 : 22);
					if ((punches & MEDIUM_PUNCH) == 0u)
					{
						strength = 2u;
						cycles(4);
					}
				}
				const uint8_t limit = blanka_kind_move_state_86_2_sub_4_data[strength];
				set_low_byte(loader_facing, limit);
				const uint8_t timer = my.electric_thunder_timer;
				cycles((timer <= limit) ? 36 : 34);
				if (limit < timer)
				{
					my.electric_thunder_timer = 0xFu;
					const uint8_t current = my.electric_thunder_strength;
					cycles((strength == current) ? 38 : 36);
					if (strength != current)
					{
						my.electric_thunder_strength = strength;
						loader_facing = player->anim_frame & 0x1FFu;
						set_low_word(frame_word, 0x52u);
						cycles(62);
						uint32_t discarded_record = 0;
						set_animation(player, strength, frame_word, loader_facing, discarded_record, anim_loader, negative);
						anim_record = player->anim_ptr + (int16_t)loader_facing;
						cycles(38);
						anim::install_resolved(rom_pointer(anim_record), player);
						return;
					}
					cycles(10);
					count_down = false;
				}
			}
			if (count_down)
			{
				const uint8_t timer = my.electric_thunder_timer;
				my.electric_thunder_timer = timer - 1u;
				cycles((timer == 1u) ? 26 : 24);
				if (timer == 1u)
					electric_thunder_discharge_end();
				else
					cycles(10);
			}
		}
	}
	electric_thunder_pulse(frame_word, loader_facing, saved_third, anim_record, anim_loader);
}

/* The Electric Thunder's end: until its length is out, the crackle; then its sound once more, steps on
   with animation group 0x52 at 3 + strength. 'frame_word' frame word, also the end sound word and animation group
   (the original's D1). 'loader_facing' loader facing word, also the end sound's pan (the original's D2).
   'anim_loader' animation loader entry the end animation leaves (the original's A4). */
void blanka::electric_thunder_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	const uint8_t timer = my.electric_thunder_timer;
	my.electric_thunder_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		electric_thunder_pulse(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	}
	frame_word = 0x11D0055u;
	cycles(30);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
	player->substate += 2u;
	set_low_word(frame_word, 0x52u);
	uint32_t anim_index = (uint8_t)(my.electric_thunder_strength + 3u);
	cycles(50);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Electric Thunder's recovery: its animation out, back to neutral; else its sound at the frames'
   starts and the animation runs. 'frame_word' frame word the advance or the neutral leaves (the original's D1).
   'loader_facing' loader facing word handed on to the neutral (the original's D2). 'frames_left' frames left word
   handed on to the neutral (the original's D3). 'anim_loader' animation loader entry the neutral leaves (the
   original's A4). */
void blanka::electric_thunder_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t anim_frame = p_player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t frame = (uint8_t)p_player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		frame_word = 0x11D0055u;
		cycles(30);
		sound_req_player_saved(p_player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* Turns to the latched facing. */
void blanka::facing_latch_apply(void)
{
	const uint8_t facing = player->facing;
	const uint8_t facing_latch = player->facing_latch;
	cycles((facing == facing_latch) ? 34 : 32);
	if (facing != facing_latch)
	{
		player->facing ^= 1u;
		cycles(20);
	}
	cycles(16);
}

/* His win pose's piece (blanka_win_pose's entry 4): his knockdown latched; with the
   scene's cue 2, an object of type OBJ_PLAYER_EFFECT_25 (variant 0xA, list 6) his own, kept in
   knockdown_effect, and the state variant on; then the animation runs. 'frame_word' frame word the animation
   advance leaves (low word) (the original's D1). 'anim_record' free slot the allocator leaves, then the animation
   record (the original's A0). 'p_object' the object the allocator leaves (the original's A4). */
void blanka::win_pose_spawn_piece(uint32_t &frame_word, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	uint32_t frame_copy = frame_word;
	ram_ptr<struct object> object = p_object;

	player->knockdown_latch = 1u;
	const uint8_t cue = scene_cue;
	cycles((cue != 2u) ? 42 : 40);
	if (cue == 2u)
	{
		cycles(18);
		bool none_free = false;
		obj8_alloc(anim_record, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_PLAYER_EFFECT_25;
			object->variant = 0xAu;
			object->list_index = 6u;
			object->owner = address_of(player);
			my.knockdown_effect = address_of(object);
			player->state_variant += 2u;
			cycles(104);
		}
	}
	cycles(10);
	anim::advance(player, frame_copy, anim_record);
	set_low_word(frame_word, frame_copy);
	p_object = object;
}

/* His win pose's next step (blanka_win_pose's entry 6): at the animation's frame flags,
   once the piece (knockdown_effect) is within 0x50 of him, the state variant on and, by whether it faces
   his way, animation group 0x54 or, turned round, 0xC; else the animation runs. 'frame_word' frame word the advance
   or reset leaves (low word) (the original's D1). 'loader_facing' loader facing the reset leaves (low byte) (the
   original's D2). 'anim_record' animation record the advance or reset leaves (the original's A0). 'effect_ptr'
   knockdown effect pointer, then the loader entry the reset leaves (the original's A4). */
void blanka::win_pose_wait_piece(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &effect_ptr)
{
	uint32_t frame_copy = frame_word;
	uint32_t facing_copy = loader_facing;

	const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
	cycles((frame_flags == 0u) ? 22 : 20);
	if (frame_flags == 0u)
		{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, frame_copy, anim_record); }    /* (the original has its own copy) */
	else
	{
		effect_ptr = (int16_t)my.knockdown_effect;
		const uint16_t gap = (uint16_t)(mem_read16(effect_ptr + 6u) - player->pos_x + 0x50u);
		cycles((gap > 0xA0u) ? 62 : 60);
		if (gap > 0xA0u)
		{
			{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, frame_copy, anim_record); }    /* (the original has its own copy) */
			set_low_word(frame_word, frame_copy);
			set_low_byte(loader_facing, facing_copy);
			return;
		}
		player->state_variant += 2u;
		const uint8_t facing = player->facing;
		const uint8_t piece_facing = mem_read8(effect_ptr + 0x12u);
		cycles((facing != piece_facing) ? 50 : 48);
		if (facing != piece_facing)
		{
			frame_copy = 0x54u;
			cycles(18);
			effect_ptr = set_animation_reset(facing, player, frame_copy, facing_copy, anim_record);
		}
		else
		{
			player->facing ^= 1u;
			frame_copy = 0xCu;
			cycles(38);
			effect_ptr = set_animation_reset(facing, player, frame_copy, facing_copy, anim_record);
		}
	}
	set_low_word(frame_word, frame_copy);
	set_low_byte(loader_facing, facing_copy);
}

/* The computer playing him (from the CPU's dispatch): during the hit freeze counts it down, noting a hit
   (its rolling_attack_motion_step); else in its move mode the special move by the action phase (a freeze
   ending this frame goes on to it), otherwise the normal by the action mode (a freeze ending this frame still
   waits). 'frame_word' frame word handed down the CPU dispatch (the original's D1). 'loader_facing' loader
   facing word handed down the CPU dispatch (the original's D2). 'overlap_flag' push overlap flag handed down the
   CPU dispatch (the original's D4). */
void blanka::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t move_mode = p_player->cpu_move_mode;
	cycles((move_mode != 0u) ? 22 : 24);
	if (move_mode != 0u)
	{
		const uint8_t hitfreeze = p_player->hitfreeze_counter;
		cycles((hitfreeze == 0u) ? 22 : 20);
		if (hitfreeze != 0u)
		{
			p_player->hitfreeze_counter = hitfreeze - 1u;
			cycles((hitfreeze == 1u) ? 26 : 24);
			if (hitfreeze != 1u)
			{
				p_player->blanka.rolling_attack_motion_step = 1u;
				cycles(32);
				return;
			}
		}
		const uint16_t action_phase = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
		set_low_word(frame_word, blanka_cpu_dispatch_table_2[(int16_t)action_phase / 2]);
		cycles(40);
		switch ((int16_t)action_phase)
		{
		case CPU_GROUND_SHAVE_ROLLING:
			cpu_ground_shave_rolling(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_HOP:
			cpu_hop(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_BACKSTEP_ROLLING:
			blanka_cpu_backstep_rolling(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_VERTICAL_ROLLING:
			cpu_vertical_rolling(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_ROLLING_ATTACK:
			cpu_rolling_attack(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		case CPU_ELECTRIC_THUNDER:
			cpu_electric_thunder(action_phase, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(blanka_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
		}
		return;
	}
	const uint8_t hitfreeze = p_player->hitfreeze_counter;
	cycles((hitfreeze == 0u) ? 22 : 20);
	if (hitfreeze != 0u)
	{
		p_player->hitfreeze_counter = hitfreeze - 1u;
		cycles((hitfreeze == 1u) ? 26 : 24);
		if (hitfreeze != 1u)
		{
			p_player->blanka.rolling_attack_motion_step = 1u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, blanka_cpu_dispatch_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((int16_t)action_mode)
	{
	case ACTION_STAND:
		cpu_stand_normal(action_mode, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		cpu_crouch_normal(action_mode, frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal (0x0AA96A): the punch or the kick. 'frame_word' frame word handed down the CPU
   dispatch (the original's D1). */
void blanka::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, blanka_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch (0x0AA97A) by its button. 'frame_word' frame word handed down the CPU dispatch (the
   original's D1). */
void blanka::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, blanka_cpu_punch_table[(int16_t)button / 2]);
	cycles(40);
	switch ((int16_t)button)
	{
	case LIGHT:
		cpu_punch_light(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_punch_medium(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_punch_heavy(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light punch (0x0AA98C) by its substate: its start, then the normal's run. 'frame_word'
   frame word handed to the punch's start or run (the original's D1). */
void blanka::cpu_punch_light(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		blanka(p_player).cpu_normal_start(3u, 0u, 0x28u, 0u, 0x40u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A computer's standing normal's start (the light punch's, the light kick's, the medium kick's: the
   original has it three times): steps on, the far step, or within the near range the near one, its sound
   and the animation group's animation at the step. 'frame_word' frame word handed to the sound request, left holding
   the animation group (the original's D1). 'push_scratch' push scratch word handed to the sound request (the
   original's D3). */
void blanka::cpu_normal_start(uint8_t far_step, uint8_t near_step, uint16_t near_range, uint8_t sound_variant, uint16_t anim_group, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->action_step = far_step;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= near_range) ? 58 : 56);
	if (x_gap < near_range)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(26);
	sound_req_variant(sound_variant, player, frame_word, loader_facing, push_scratch, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, anim_group);
	cycles(30);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's standing medium punch (0x0AA9C8) by its substate: its start, then the normal's run. 'frame_word'
   frame word handed to the punch's start or run (the original's D1). */
void blanka::cpu_punch_medium(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		blanka(p_player).cpu_punch_medium_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium punch's start: steps on, step 4, or within 0x28 step 1 (6 when it tries
   a throw), its sound and animation group 0x40 at the step. 'frame_word' frame word handed to the sound request,
   left holding the animation group (the original's D1). 'push_scratch' push scratch word handed to the sound request
   (the original's D3). */
void blanka::cpu_punch_medium_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->action_step = 4u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x28u) ? 58 : 56);
	if (x_gap < 0x28u)
	{
		player->action_step = 1u;
		const uint8_t throw_try = player->throw_try;
		cycles((throw_try == 0u) ? 38 : 36);
		if (throw_try != 0u)
		{
			player->action_step = 6u;
			cycles(16);
		}
	}
	cycles(26);
	sound_req_variant(1u, player, frame_word, loader_facing, push_scratch, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x40u);
	cycles(30);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's standing heavy punch (0x0AAA10) by its substate: its start, the normal's run, the
   throw. 'frame_word' frame word handed to the punch's start, throw or run (the original's D1). 'push_scratch' push
   scratch word handed to the punch's start, throw or run (the original's D3). 'overlap_flag' push overlap flag
   handed to the punch's start, throw or run (the original's D4). */
void blanka::cpu_punch_heavy(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_HEAVY_START:
		blanka(p_player).cpu_punch_heavy_start(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_HEAVY_THROW:
		cycles(12);
		throw_step(substate, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	case CPU_HEAVY_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy punch's start: steps on; trying a throw that takes, the throw (its
   substate, step 7); else step 5 (near or far alike), its sound and animation group 0x40 at it. 'frame_word' frame
   word handed to the throw and sound request, left holding the animation group (the original's D1). 'loader_facing'
   loader facing word, also the sound pan (the original's D2). 'anim_record' animation record the throw or new
   animation leaves (the original's A0). 'anim_loader' animation loader entry the throw or new animation leaves (the
   original's A4). */
void blanka::cpu_punch_heavy_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false, negative = false;

	player->substate += 2u;
	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 38 : 36);
	if (throw_try != 0u)
	{
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_HEAVY_THROW;
			player->action_step = STEP_THROW;
			cycles(48);
			return;
		}
	}
	player->action_step = 5u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x32u) ? 42 : 40);
	if (x_gap < 0x32u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(22);
	sound_req_variant(2u, player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x40u);
	cycles(30);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's standing kick (0x0AAA6E) by its button. 'frame_word' frame word handed down the CPU dispatch (the
   original's D1). */
void blanka::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t button = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, blanka_cpu_kick_0AAA62_table[(int16_t)button / 2]);
	cycles(40);
	switch ((int16_t)button)
	{
	case LIGHT:
		cpu_kick_light(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_kick_medium(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_kick_heavy(button, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_kick_0AAA62_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing light kick (0x0AAA80) by its substate: its start, then the normal's run. 'frame_word'
   frame word handed to the kick's start or run (the original's D1). */
void blanka::cpu_kick_light(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		blanka(p_player).cpu_normal_start(3u, 0u, 0x2Bu, 0u, 0x42u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing medium kick (0x0AAABC) by its substate: its start, then the normal's run. 'frame_word'
   frame word handed to the kick's start or run (the original's D1). */
void blanka::cpu_kick_medium(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		blanka(p_player).cpu_normal_start(4u, 1u, 0x2Eu, 1u, 0x42u, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy kick (0x0AAAF8) by its substate: its start, then the normal's run. 'frame_word'
   frame word handed to the kick's start or run (the original's D1). */
void blanka::cpu_kick_heavy(uint16_t button, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((button & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		blanka(p_player).cpu_kick_heavy_start(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case NORMAL_RUN:
		player_neutral_anim_step(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing heavy kick's start: steps on, step 5 (near or far alike), its sound and
   animation group 0x42 at it. 'frame_word' frame word handed to the sound request, left holding the animation group
   (the original's D1). 'push_scratch' push scratch word handed to the sound request (the original's D3). */
void blanka::cpu_kick_heavy_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	player->action_step = 5u;
	const uint16_t x_gap = player->x_gap;
	cycles((x_gap >= 0x32u) ? 58 : 56);
	if (x_gap < 0x32u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(22);
	sound_req_variant(2u, player, frame_word, loader_facing, push_scratch, anim_loader);
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x42u);
	cycles(30);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's crouching normal (0x0AAB32) by its substate: its start, the normal's run, the slide's
   windup, the slide, its end. 'frame_word' frame word handed to the crouch's substate (the original's D1).
   'anim_record' animation record handed to the crouch's substate (the original's A0). */
void blanka::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_crouch_normal_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_CROUCH_START:
		blanka(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CPU_CROUCH_RUN:
		player_neutral_anim_step(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_CROUCH_SLIDE_WINDUP:
		blanka(p_player).slide_windup(frame_word, loader_facing, frames_left, anim_loader, anim_record);
		return;
	case CPU_CROUCH_SLIDE:
		loader_facing = blanka(p_player).slide_stop(frame_word, anim_record);
		return;
	case CPU_CROUCH_SLIDE_END:
		cpu_advance_or_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching normal's start: trying a throw with the heavy punch, the slide (its windup's
   substate, step 3, animation group 0x44); else steps on, the step by the button with its sound, and the
   crouching punch's (0x44) or kick's (0x46) animation at the step. 'frame_word' frame word handed to the sound
   request, left holding the animation group (the original's D1). 'frames_left' word handed to the sound request as
   its third (the original's D3). */
void blanka::cpu_crouch_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool slide = false;
	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 22 : 20);
	if (throw_try != 0u)
	{
		const uint8_t action_phase = player->action_phase;
		cycles((action_phase != ATTACK_PUNCH) ? 22 : 20);
		if (action_phase == ATTACK_PUNCH)
		{
			const uint8_t button = player->action_anim_sel;
			cycles((button != HEAVY) ? 26 : 24);
			slide = button == HEAVY;
		}
	}
	if (slide)
	{
		player->substate = CPU_CROUCH_SLIDE_WINDUP;
		set_low_word(frame_word, 0x44u);
		player->action_step = STEP_SLIDE;
		cycles(50);
	}
	else
	{
		player->substate += 2u;
		const uint8_t action_step = player->action_anim_sel >> 1;
		player->action_step = action_step;
		cycles(66);
		sound_req_variant(action_step, player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, 0x46u);
		const uint8_t action_phase = player->action_phase;
		cycles((action_phase != ATTACK_PUNCH) ? 30 : 28);
		if (action_phase == ATTACK_PUNCH)
		{
			set_low_word(frame_word, 0x44u);
			cycles(8);
		}
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* A computer's move's end (anim_advance_or_cpu_pick's code; the crouching normal's, the Ground Shave
   Rolling's, the forward hop's: the original has it three times): its animation out, the computer picks
   its neutral; else the animation runs. 'frame_word' frame word the advance or the neutral pick leaves (the
   original's D1). 'loader_facing' loader facing word, cleared for the neutral pick (the original's D2). */
void blanka::cpu_advance_or_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	loader_facing = 0u;
	blanka_cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The computer's Ground Shave Rolling (0x0AAC8E) by its substate, as the human's: its start, the freeze,
   the jump, the drop, the roll, the roll's end, the bounce back, the end. 'frame_word' frame word handed to the
   roll's substate (the original's D1). 'third' third sound word handed to the roll's substate (the original's D3).
   'anim_record' animation record handed to the roll's substate (the original's A0). */
void blanka::cpu_ground_shave_rolling(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_ground_shave_rolling_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SHAVE_START:
		blanka(p_player).cpu_ground_shave_rolling_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SHAVE_FREEZE:
		blanka(p_player).roll_release_lock();
		return;
	case SHAVE_JUMP:
		blanka(p_player).roll_takeoff(0x800, 0x80, frame_word, anim_record);
		return;
	case SHAVE_DROP:
		blanka(p_player).cpu_ground_shave_rolling_drop(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SHAVE_ROLL:
		blanka(p_player).cpu_ground_shave_rolling_roll(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SHAVE_ROLL_END:
		cpu_ground_shave_rolling_roll_end(p_player, frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	case SHAVE_BOUNCE:
		blanka(p_player).roll_bounce_land(frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	case SHAVE_RECOVER:
		cpu_advance_or_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_ground_shave_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Ground Shave Rolling's start: steps on, its hit freezes (6 his, 8 the target's), its
   reach 0x40, its hits' count (its move variant + 2, in backstep_rolling_strength_limit), the first
   segment, animation group 0x5A step 0, the action locked, and the super's flash. 'frame_word' frame word handed to
   the super effect (the original's D1). 'anim_loader' animation loader entry handed to the super effect (the
   original's A4). */
void blanka::cpu_ground_shave_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_self = 6u;
	player->hitfreeze_target = 8u;
	player->reach_override_on = 1u;
	player->reach_override = 0x40u;
	my.backstep_rolling_strength_limit = player->cpu_move_variant;
	my.backstep_rolling_strength_limit += 2u;
	my.cpu_segment = 0u;
	uint32_t anim_group = 0x5Au;
	uint32_t anim_index = 0u;
	cycles(166);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, ignored, negative);
	player->action_lock = 1u;
	cycles(28);
	super_effect_start(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's Ground Shave Rolling's drop: the friction; falling onto the floor, steps on, on the
   ground, no hit yet, stopped vertically, its projectiles' timer (backstep_rolling_charge_timer) and first
   type (0x14, in backstep_rolling_motion_step) with the first launched, the reaction override 0x12, and
   the next segment. Until then the animation runs (with its sound). 'loader_facing' loader facing word, also the
   launched effect type (the original's D2). 'third' third sound word handed to the frame sound or next segment (the
   original's D3). 'anim_loader' animation loader entry handed to the projectile and next segment (the original's
   A4). */
void blanka::cpu_ground_shave_rolling_drop(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(10);
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, anim_record);
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance_frame_sound(player, ground_gap, loader_facing, third, anim_loader, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	my.rolling_attack_motion_step = 0u;
	player->vel_y = 0;
	player->accel_y = 0;
	my.backstep_rolling_charge_timer = 4u;
	my.backstep_rolling_motion_step = 0x14u;
	set_low_byte(loader_facing, my.backstep_rolling_motion_step);
	cycles(144);
	{ uint32_t scratch = 0; projectile_launch((uint8_t)loader_facing, player, ignored_2, anim_loader); }
	player->reaction_override_on = 1u;
	player->reaction_override = 0x12u;
	cycles(42);
	cpu_segment_next(ground_gap, loader_facing, third, anim_record, anim_loader);
}

/* The computer's Ground Shave Rolling's roll: after the round's end its hits' count is 1; a hit landed,
   or (facing the latched side) its hits' count out, steps on to the roll's end (turned about, its frame
   count and the draw offset cleared, with the sound); else the projectiles, the draw offset's shake, the
   segment's countdown and the animation (with its sound). 'frame_word' frame word, also the ending sound word (the
   original's D1). 'loader_facing' loader facing word, also the launched effect type and sound pan (the original's
   D2). 'third' third sound word (the original's D3). 'anim_record' animation record, also the projectile list top
   (the original's A0). 'anim_loader' animation loader entry, also the launched projectile (the original's A4). */
void blanka::cpu_ground_shave_rolling_roll(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 20);
	if (winner != 0u)
	{
		my.backstep_rolling_strength_limit = 1u;
		cycles(16);
	}
	const uint8_t hit_landed = my.rolling_attack_motion_step;
	cycles((hit_landed != 0u) ? 22 : 20);
	bool end = hit_landed != 0u;
	if (!end)
	{
		player->facing = player->facing_latch;
		const uint8_t hits = my.backstep_rolling_strength_limit;
		my.backstep_rolling_strength_limit = hits - 1u;
		cycles((hits != 1u) ? 46 : 44);
		end = hits == 1u;
	}
	if (end)
	{
		player->substate += 2u;
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 38 : 36);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		my.rolling_attack_motion_step = 0u;
		my.backstep_rolling_press_timer = 0u;
		player->reaction_override_on = 0u;
		player->draw_offset_x = 0u;
		frame_word = 0x151007Bu;
		set_low_word(third, 0xB0u);
		cycles(94);
		sound_req_by_facing(player, frame_word, loader_facing, third, anim_loader);
		return;
	}
	cycles(18);
	cpu_projectile_periodic(loader_facing, anim_record, anim_loader);
	cycles(18);
	frame_word = blanka_cpu_shiver(frame_word, player);
	cycles(18);
	cpu_segment_countdown(frame_word, loader_facing, third, anim_record, anim_loader);
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, third, anim_loader, anim_record);
}

/* The computer's Ground Shave Rolling's roll's end: cornered, the end (its hits' count 0xF); at the hit
   frame 3, the bounce back (vel_x 0x200 back, slowing by 8, vel_y 0xA00, gravity 0x80), in the air; else
   the opponent's last hit cleared and, at a hit frame that ends it, the substate again (its hits' count
   1). Then the projectiles, the friction and the animation (with its sound). 'loader_facing' loader facing word,
   also the launched effect type (the original's D2). 'spare_record' record word handed to the frame sound (the
   original's A0). 'anim_loader' animation loader entry, also the launched projectile (the original's A4).
   'opponent_ref' the opponent's record, then the animation record the frame sound leaves (the original's A0). */
void blanka::cpu_ground_shave_rolling_roll_end(ram_ptr<struct player> self, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader, ram_ref<struct player> opponent_ref)
{
	bool zero = false;

	const uint8_t cornered = (uint8_t)(self->facing + 1u);
	const uint8_t cornered_flag = self->cornered_flag;
	cycles((cornered != cornered_flag) ? 38 : 36);
	if (cornered == cornered_flag)
	{
		self->substate = SHAVE_RECOVER;
		self->blanka.backstep_rolling_strength_limit = 0xFu;
		cycles(48);
		return;
	}
	const uint8_t frame = self->blanka.backstep_rolling_press_timer;
	cycles((frame == 3u) ? 26 : 24);
	if (frame == 3u)
	{
		self->substate = SHAVE_BOUNCE;
		self->air_state = 1u;
		self->vel_x = -0x200;
		self->vel_y = 0xA00;
		self->accel_x = -8;
		self->accel_y = 0x80;
		const uint8_t facing = self->facing;
		cycles((facing != 0u) ? 118 : 116);
		if (facing == 0u)
		{
			self->vel_x = 0u - self->vel_x;
			self->accel_x = 0u - self->accel_x;
			cycles(32);
		}
	}
	else
	{
		opponent_ref = pointer_to((int16_t)self->opponent);
		opponent_ref->hit_id_last = 0u;
		cycles(46);
		blanka(self).cpu_frame_select(frame_word, loader_facing, sound_third, opponent_ref.address, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			self->substate = SHAVE_ROLL_END;
			self->blanka.backstep_rolling_strength_limit = 1u;
			cycles(42);
		}
	}
	cycles(18);
	blanka(self).cpu_projectile_periodic(loader_facing, opponent_ref.address, anim_loader);
	cycles(18);
	apply_friction(self);
	cycles(10);
	anim::advance_frame_sound(self, frame_word, loader_facing, sound_third, anim_loader, opponent_ref.address);
}

/* The computer's Ground Shave Rolling's hit frames, as the human's (frame_select) on its own fields (the
   hit in rolling_attack_motion_step, the frame in backstep_rolling_press_timer, blanka_cpu_frame_select_table).
   'frame_word' the frame word the animation advance leaves (the dispatch table's entry on the way) (the original's
   D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on the way (the original's
   D2). 'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   animation advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void blanka::cpu_frame_select(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	const uint8_t hit_landed = my.rolling_attack_motion_step;
	cycles((hit_landed == 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		my.rolling_attack_motion_step = 0u;
		player->anim_frames_left = 1u;
		cycles(50);
		{ uint32_t scratch = 0; anim::advance_frame_sound(player, frame_word, loader_facing, sound_third, anim_loader, anim_record); }
		const uint16_t frame = my.backstep_rolling_press_timer;
		my.backstep_rolling_press_timer++;
		set_low_word(frame_word, blanka_cpu_frame_select_table[frame & 0x7FFFu]);
		cycles(64);
		switch ((uint16_t)(frame * 2u))
		{
		case 0:
		case 2:
			break;
		case 4:
			p_zero = hit_frame_override();
			return;
		case 6:
			p_zero = hit_frame_last();
			return;
		default:
			invalid_jump(blanka_cpu_frame_select_table_ADDRESS + (int16_t)frame_word);
		}
	}
	p_zero = hit_frame_next();
}

/* The computer's Ground Shave Rolling's segment, as the human's (segment_countdown) on its own fields
   (cpu_segment_timer, cpu_segment). 'frame_word' frame word, left holding the roll animation group on a new segment
   (the original's D1). 'third' third sound word, left holding the frame times eight on a new segment (the original's
   D3). 'anim_record' animation record the next segment leaves (the original's A0). */
void blanka::cpu_segment_countdown(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = my.cpu_segment_timer;
	my.cpu_segment_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		cycles(16);
	else
	{
		const uint8_t segment = my.cpu_segment;
		cycles((segment == 2u) ? 26 : 24);
		if (segment == 2u)
			cycles(16);
		else
			cpu_segment_next(frame_word, loader_facing, third, anim_record, anim_loader);
	}
}

/* The computer's Ground Shave Rolling's next segment, as the human's (segment_next) on its own fields and
   tables (blanka_cpu_segment_next_data, ..._vel_x, ..._accel_x). 'frame_word' frame word, left holding the roll
   animation group (the original's D1). 'third' third sound word, left holding the frame times eight (the original's
   D3). 'new_record' left holding the new segment's animation record (the original's A0). */
void blanka::cpu_segment_next(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &new_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	uint32_t anim_index = (uint8_t)(my.cpu_segment + 1u);
	const uint16_t frame_x8 = (uint16_t)((player->anim_frame & 0xFu) << 3);
	frame_word = 0x5Au;
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	const uint32_t anim_record = player->anim_ptr;
	player->anim_frames_left = ANIM_RECORD(anim_record)->duration;
	player->anim_frame = ANIM_RECORD(anim_record)->frame;
	const uint8_t segment = my.cpu_segment;
	my.cpu_segment++;
	my.cpu_segment_timer = blanka_cpu_segment_next_data[segment];
	const uint8_t segment_x4 = (uint8_t)(segment << 2);
	player->vel_x = blanka_cpu_segment_next_vel_x[segment_x4 / 2u];
	player->accel_x = blanka_cpu_segment_next_accel_x[segment_x4 / 2u];
	cycles(242);
	set_low_word(third, frame_x8);
	new_record = anim_record;
}

/* The computer's Ground Shave Rolling's projectiles, as the human's (projectile_periodic) on its own
   fields (backstep_rolling_charge_timer, backstep_rolling_motion_step), every fourth frame. 'launched_variant' the
   variant of the effect launched, in its low byte (the original's D2). 'list_top' the object free list's new top the
   allocation leaves (the original's A0). */
void blanka::cpu_projectile_periodic(uint32_t &launched_variant, uint32_t &list_top, uint32_t &p_object)
{
	uint8_t effect_type = (uint8_t)launched_variant;

	const uint8_t timer = my.backstep_rolling_charge_timer;
	my.backstep_rolling_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		cycles(16);
	else
	{
		my.backstep_rolling_charge_timer = 4u;
		my.backstep_rolling_motion_step += 2u;
		const uint8_t type = my.backstep_rolling_motion_step;
		cycles((type != 0x1Cu) ? 58 : 56);
		if (type == 0x1Cu)
		{
			my.backstep_rolling_motion_step = 0x14u;
			cycles(16);
		}
		effect_type = my.backstep_rolling_motion_step;
		cycles(24);
		{ uint32_t scratch = 0; projectile_launch(effect_type, player, list_top, p_object); }
	}
	set_low_byte(launched_variant, effect_type);
}

/* The computer's hop: with a move variant the hop away (0x0AB07A), else the hop forward (0x0AAFC8), by its
   substate, as the human's back and forward hops (their recoveries the computer's). 'frame_word' frame word handed
   to the hop's substate (the original's D1). 'loader_facing' loader facing word handed to the hop's substate (the
   original's D2). 'third' third sound word handed to the hop's landing or recovery (the original's D3).
   'anim_loader' animation loader entry handed to the hop's substate (the original's A4). */
void blanka::cpu_hop(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t variant = p_player->cpu_move_variant;
	cycles((variant != 0u) ? 22 : 24);
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	if (variant != 0u)
	{
		set_low_word(frame_word, blanka_cpu_phase_8_substate_table[(int16_t)substate / 2]);
		cycles(40);
		switch ((int16_t)substate)
		{
		case HOP_START:
			anim_loader = blanka(p_player).hop_start(3u, frame_word, loader_facing, anim_record);
			return;
		case HOP_TAKEOFF:
			blanka(p_player).back_hop_takeoff(frame_word, anim_record);
			return;
		case HOP_AIR:
			blanka(p_player).back_hop_fall(frame_word, loader_facing, anim_record, anim_loader);
			return;
		case HOP_LAND:
			blanka(p_player).back_hop_land(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case HOP_RECOVER:
			hop_recover(blanka_cpu_neutral_pick, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(blanka_cpu_phase_8_substate_table_ADDRESS + (int16_t)frame_word);
		}
	}
	else
	{
		set_low_word(frame_word, blanka_cpu_hop_table[(int16_t)substate / 2]);
		cycles(40);
		switch ((int16_t)substate)
		{
		case HOP_START:
			anim_loader = blanka(p_player).hop_start(0u, frame_word, loader_facing, anim_record);
			return;
		case HOP_TAKEOFF:
			blanka(p_player).forward_hop_takeoff(frame_word, anim_record);
			return;
		case HOP_AIR:
			blanka(p_player).forward_hop_rise(frame_word, loader_facing, anim_record, anim_loader);
			return;
		case HOP_LAND:
			blanka(p_player).forward_hop_land(frame_word, loader_facing, third, anim_record, anim_loader);
			return;
		case HOP_RECOVER:
			cpu_advance_or_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(blanka_cpu_hop_table_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* The computer's Backstep Rolling's start (blanka_cpu_backstep_rolling's substate 0): steps on, 7 to the super
   meter, no hit yet, its roll's index (0x10 + its button, in vertical_rolling_press_window), the hop's
   motion by the button (blanka_cpu_backstep_rolling_start_data, ...) mirrored by the facing, animation group 0x58
   at the button halved. 'frame_word' frame word, left holding the roll animation group (the original's D1). */
uint32_t blanka::cpu_backstep_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	my.rolling_attack_motion_step = 0u;
	const uint16_t button = player->action_anim_sel;
	my.vertical_rolling_press_window = 0x10u;
	my.vertical_rolling_press_window += button;
	const uint16_t button_x4 = (uint16_t)((uint32_t)button << 2);
	player->vel_x = blanka_cpu_backstep_rolling_start_data[button_x4 / 2u];
	player->accel_x = blanka_cpu_phase_4_start_accel_x[button_x4 / 2u];
	player->vel_y = blanka_cpu_phase_4_start_vel_y[button_x4 / 2u];
	player->accel_y = blanka_cpu_phase_4_start_accel_y[button_x4 / 2u];
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 192 : 190);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 0x58u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Backstep Rolling's hop back (the computer's substate 2, and the human's: the original has it
   twice): the animation runs; at a frame's start steps on, in the air, the frame's flags cleared. 'frame_word' the
   frame word the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes
   on to (the original's A0). */
void blanka::backstep_rolling_hop(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->anim_frame &= 0xFF00u;
		cycles(48);
	}
	cycles(16);
}

/* The Backstep Rolling's hop's landing (the computer's substate 4, and the human's: the original has it
   twice): the animation runs at the frames' starts; the friction, and falling onto the floor steps on, on
   the ground, and ends the frame. 'frame_word' the frame word the animation's advance leaves, or the floor gap (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void blanka::backstep_rolling_hop_land(uint32_t &frame_word, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame == 0u)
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
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(58);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The computer's Backstep Rolling's roll takeoff (its substate 6): the animation runs; at a frame's start
   steps on with the roll's motion by the button (blanka_cpu_phase_4_sub_6_data, ...) mirrored by the
   facing, in the air. 'frame_word' the frame word the animation's advance leaves (the original's D1). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void blanka::cpu_backstep_rolling_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame != 0u)
	{
		player->substate += 2u;
		const uint16_t button_x4 = (uint16_t)((uint32_t)player->action_anim_sel << 2);
		player->vel_x = blanka_cpu_phase_4_sub_6_data[button_x4 / 2u];
		player->accel_x = blanka_cpu_phase_4_takeoff_6_accel_x[button_x4 / 2u];
		player->vel_y = blanka_cpu_phase_4_takeoff_6_vel_y[button_x4 / 2u];
		player->accel_y = blanka_cpu_phase_4_takeoff_6_accel_y[button_x4 / 2u];
		const uint8_t facing = player->facing;
		cycles((facing != 0u) ? 160 : 158);
		if (facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->air_state = 1u;
		player->anim_frame &= 0xFF00u;
		cycles(32);
	}
	cycles(16);
}

/* The computer's Backstep Rolling's roll (its substate 8), as the human's (backstep_rolling_land) on its
   own hit flag (rolling_attack_motion_step), bouncing off at any frame flags, and ending in
   blanka_cpu_roll_recover. 'push_flags' ground gap the floor clamp leaves, then the word handed to the stand
   request (the original's D1). 'push_scratch' push scratch word handed to the frame sound or stand request (the
   original's D3). 'anim_record' animation record the advance or stand request leaves (the original's A0). */
void blanka::cpu_backstep_rolling_land(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t hit_landed = player->blanka.rolling_attack_motion_step;
	cycles((hit_landed == 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		const uint8_t frame_flags = (uint8_t)(player->anim_frame >> 8u);
		cycles((frame_flags != 0u) ? 22 : 20);
		if (frame_flags != 0u)
		{
			player->substate = BACKSTEP_ROLL_LAND;
			player->blanka.rolling_attack_motion_step = 0u;
			player->vel_x = 0x200;
			player->vel_y = 0x480;
			player->accel_x = 4;
			player->accel_y = 0x50;
			player->pos_x_frac = 0u;
			player->pos_y_frac = 0u;
			const uint8_t facing = player->facing;
			cycles((facing == 0u) ? 150 : 148);
			if (facing != 0u)
			{
				player->vel_x = 0u - player->vel_x;
				player->accel_x = 0u - player->accel_x;
				cycles(32);
			}
			cycles(16);
			p_player = player;
			return;
		}
		player->blanka.rolling_attack_motion_step = 0u;
		cycles(16);
	}
	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, push_flags, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(26);
			p_player = player;
			blanka_cpu_roll_recover(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance_frame_sound(player, push_flags, push_amount, push_scratch, anim_loader, anim_record);
	p_player = player;
}

/* The computer's Vertical Rolling (0x0AB2EC) by its substate, as the human's: its start, the rise, the
   fall, the recovery (blanka_cpu_roll_recover), the bounce off a hit. 'push_flags' word handed to the roll's
   substate and the stand request (the original's D1). 'push_scratch' push scratch word handed to the roll's substate
   (the original's D3). */
void blanka::cpu_vertical_rolling(uint16_t action_phase, uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(push_flags, blanka_cpu_vertical_rolling_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case VERTICAL_START:
		blanka(p_player).cpu_vertical_rolling_start(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case VERTICAL_RISE:
		blanka(p_player).cpu_vertical_rolling_rise(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case VERTICAL_FALL:
		blanka(p_player).cpu_vertical_rolling_fall(push_flags, anim_record);
		return;
	case VERTICAL_RECOVER:
		blanka_cpu_roll_recover(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case VERTICAL_BOUNCE:
		cpu_vertical_rolling_bounce(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_vertical_rolling_table_ADDRESS + (int16_t)push_flags);
	}
}

/* The computer's Vertical Rolling's start: steps on, 7 to the super meter, no hit yet, animation group
   0x56 at the button halved, its roll's index (8 + the button, in vertical_rolling_press_window), its
   motion by the button (the table at 0x0AB390), in the air; with the heavy button his roar (0x7B, the
   second player's 0x151, panned by the facing). 'frame_word' frame word, left holding the
   roll animation group (the original's D1). 'loader_facing' loader facing word of the roll animation (the original's
   D2). 'push_scratch' word the sound request saves and restores (the original's D3). 'motion_ptr' left pointing at
   the button's motion data (the original's A0). 'anim_loader' animation loader entry the roll animation leaves (the
   original's A4). */
void blanka::cpu_vertical_rolling_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &motion_ptr, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	my.rolling_attack_motion_step = 0u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(frame_word, 0x56u);
	cycles(62);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
	const uint16_t button = player->action_anim_sel;
	my.vertical_rolling_press_window = 8u;
	my.vertical_rolling_press_window += button;
	const uint32_t motion = 0xAB390u + (uint16_t)((uint32_t)button << 2);
	player->vel_x = DATA16(motion);
	player->accel_x = DATA16(motion + 2u);
	player->vel_y = DATA16(motion + 4u);
	player->accel_y = DATA16(motion + 6u);
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 172 : 170);
	if (facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->air_state = 1u;
	const uint8_t button_again = player->action_anim_sel;
	cycles((button_again != HEAVY) ? 42 : 40);
	if (button_again != HEAVY)
	{
		cycles(16);
		motion_ptr = motion;
		return;
	}
	cycles(18);
	sound_req_save(frame_word, loader_facing, push_scratch, 0u, anim_loader);
	uint16_t sound_id = 0x7Bu;
	const uint8_t index = player->index;
	cycles((index == 0u) ? 30 : 28);
	if (index != 0u)
	{
		sound_id = 0x151u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	const uint8_t facing_2 = player->facing;
	cycles((facing_2 == 0u) ? 34 : 32);
	if (facing_2 != 0u)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	const uint32_t third = 0x3400098u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	cycles(10);
	sound_request_restore(frame_word, loader_facing, push_scratch, ignored_2, anim_loader);
	motion_ptr = motion;
}

/* The computer's Vertical Rolling rising: a hit (its rolling_attack_motion_step) bounces him off (the
   bounce's substate, vel_x 0x200 back, vel_y 0xA00, gravity 0x80, the sub-pixels cleared); else the
   friction, and once the x velocity turns past zero steps on, drifting back (vel_x 0x380 back, slowing by
   0x18), falling (gravity 0x70) with animation group 0x56 at 3 + the button halved; until then the
   animation runs (with its sound). 'frame_word' frame word the advance leaves, or the fall animation group (the
   original's D1). 'push_scratch' word handed to the frame sound (the original's D3). 'anim_record' animation record
   the advance or new animation leaves (the original's A0). */
void blanka::cpu_vertical_rolling_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	const uint8_t hit_landed = my.rolling_attack_motion_step;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		player->substate = VERTICAL_BOUNCE;
		player->vel_x = 0x200;
		player->vel_y = 0xA00;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x_frac = 0u;
		player->pos_y_frac = 0u;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 134 : 132);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		cycles(16);
		return;
	}
	cycles(18);
	apply_friction(player);
	bool turned = false;
	const uint16_t accel_x = player->accel_x;
	cycles((int16_t)accel_x >= 0 ? 22 : 20);
	if ((int16_t)accel_x >= 0)
	{
		const uint16_t vel_x = player->vel_x;
		cycles((int16_t)vel_x >= 0 ? 22 : 20);
		turned = (int16_t)vel_x < 0;
	}
	else
	{
		const uint16_t vel_x = player->vel_x;
		cycles((int16_t)vel_x < 0 ? 22 : 20);
		turned = (int16_t)vel_x >= 0;
		if (turned)
			cycles(10);
	}
	if (turned)
	{
		player->substate += 2u;
		player->vel_x = 0x380;
		player->accel_x = 0x18;
		const uint8_t facing = player->facing;
		cycles((facing == 0u) ? 70 : 68);
		if (facing != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		player->vel_y = 0;
		player->accel_y = 0x70;
		uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
		set_low_word(frame_word, 0x56u);
		cycles(78);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(10);
	anim::advance_frame_sound(player, frame_word, loader_facing, push_scratch, anim_loader, anim_record);
}

/* The computer's Vertical Rolling falling: the animation runs until a frame's start; then the friction,
   the x velocity stopped once it no longer points back, and on the floor steps on to the recovery. 'frame_word' the
   frame word the animation's advance leaves, or the floor gap (the original's D1). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void blanka::cpu_vertical_rolling_fall(uint32_t &frame_word, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(18);
	apply_friction(player);
	uint32_t ahead = (uint16_t)player->vel_x;
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 34 : 32);
	if (facing == 0u)
	{
		ahead = (uint16_t)(0u - ahead);
		cycles(4);
	}
	cycles((int16_t)ahead < 0 ? 14 : 12);
	if ((int16_t)ahead >= 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(32);
	}
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, ahead, anim_record);
		set_low_word(frame_word, ahead);
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ahead, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, ahead, anim_record);
		set_low_word(frame_word, ahead);
		return;
	}
	player->substate += 2u;
	cycles(32);
	set_low_word(frame_word, ahead);
}

/* The computer's Vertical Rolling's bounce off a hit, as the human's (vertical_rolling_bounce), ending in
   blanka_cpu_roll_recover. 'push_flags' ground gap the floor clamp leaves, then the word handed to the stand
   request (the original's D1). 'push_scratch' push scratch word handed to the frame sound or stand request (the
   original's D3). 'anim_record' animation record the advance or stand request leaves (the original's A0). */
void blanka::cpu_vertical_rolling_bounce(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, push_flags, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate = VERTICAL_RECOVER;
		cycles(26);
		p_player = player;
		blanka_cpu_roll_recover(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	anim::advance_frame_sound(player, push_flags, push_amount, push_scratch, anim_loader, anim_record);
	p_player = player;
}

/* The computer's Rolling Attack (0x0AB4BE) by its substate, as the human's: its start, the takeoff, the
   roll, the bounce back, the end (blanka_cpu_roll_recover). 'push_flags' word handed to the roll's substate and
   the stand request (the original's D1). 'push_scratch' push scratch word handed to the roll's substate (the
   original's D3). */
void blanka::cpu_rolling_attack(uint16_t action_phase, uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(push_flags, blanka_cpu_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case ROLLING_START:
		anim_loader = blanka(p_player).cpu_rolling_attack_start(push_flags, push_amount, push_scratch, anim_record);
		return;
	case ROLLING_TAKEOFF:
		blanka(p_player).cpu_rolling_attack_takeoff(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case ROLLING_ROLL:
		cpu_rolling_attack_roll(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ROLLING_BOUNCE:
		blanka(p_player).roll_land(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case ROLLING_RECOVER:
		blanka_cpu_roll_recover(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_kick_table_ADDRESS + (int16_t)push_flags);
	}
}

/* The computer's Rolling Attack's start: steps on, 7 to the super meter, its reach 0x40, no hit yet,
   animation group 0x50 at the button halved, its roll's index (the button, in
   vertical_rolling_press_window); with the heavy button his roar (0x7B, the second player's 0x151, panned
   by the facing); its speed by the button (blanka_cpu_kick_start_data) mirrored by the facing; then the
   takeoff. 'frame_word' frame word, left holding the roll's x velocity (the original's D1). 'loader_facing' loader
   facing word of the roll animation (the original's D2). 'push_scratch' word the sound request saves and restores
   (the original's D3). 'anim_loader' animation loader entry the roll animation leaves (the original's A4). */
uint32_t blanka::cpu_rolling_attack_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint32_t vel_x = frame_word;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	player->reach_override_on = 1u;
	player->reach_override = 0x40u;
	my.rolling_attack_motion_step = 0u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(vel_x, 0x50u);
	cycles(94);
	set_animation(player, anim_index, vel_x, loader_facing, anim_record, anim_loader, negative);
	my.vertical_rolling_press_window = 0u;
	my.vertical_rolling_press_window += player->action_anim_sel;
	const uint8_t button = player->action_anim_sel;
	cycles((button != HEAVY) ? 74 : 72);
	if (button == HEAVY)
	{
		cycles(18);
		sound_req_save(vel_x, loader_facing, push_scratch, 0u, anim_loader);
		uint16_t sound_id = 0x7Bu;
		const uint8_t index = player->index;
		cycles((index == 0u) ? 30 : 28);
		if (index != 0u)
		{
			sound_id = 0x151u;
			cycles(8);
		}
		uint32_t sound_pan = 0x62010u;
		const uint8_t facing_2 = player->facing;
		cycles((facing_2 == 0u) ? 34 : 32);
		if (facing_2 != 0u)
		{
			sound_pan = 0x50010u;
			cycles(12);
		}
		const uint32_t third = 0x3400098u;
		cycles(30);
		sound_req_post(sound_id, sound_pan, third, anim_loader);
		cycles(18);
		sound_request_restore(vel_x, loader_facing, push_scratch, ignored, anim_loader);
	}
	set_low_word(vel_x, blanka_cpu_kick_start_data[player->action_anim_sel / 2u]);
	const uint8_t facing = player->facing;
	cycles((facing != 0u) ? 52 : 50);
	if (facing == 0u)
	{
		set_low_word(vel_x, 0u - vel_x);
		cycles(4);
	}
	player->vel_x = vel_x;
	player->pos_y_frac = 0u;
	cycles(28);
	frame_word = vel_x;
	cpu_rolling_attack_takeoff(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
	return anim_loader;
}

/* The computer's Rolling Attack's takeoff: steps on, in the air, not rising, the roll's length by the
   button (blanka_cpu_kick_sub_2_data, in rolling_attack_press_timer); a hit already bounces him off, else
   the animation runs (with its sound) and he moves. 'loader_facing' loader facing word handed to the frame sound
   (the original's D2). 'push_scratch' word handed to the frame sound (the original's D3). 'anim_loader' animation
   loader entry the frame sound keeps (the original's A4). */
void blanka::cpu_rolling_attack_takeoff(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->air_state = 1u;
	player->vel_y = 0;
	my.rolling_attack_press_timer = blanka_cpu_kick_sub_2_data[player->action_anim_sel >> 1];
	const uint8_t hit_landed = my.rolling_attack_motion_step;
	cycles((hit_landed != 0u) ? 116 : 118);
	if (hit_landed != 0u)
	{
		cpu_roll_bounce();
		return;
	}
	cycles(18);
	{ uint32_t scratch = 0; anim::advance_frame_sound(player, frame_slot, loader_facing, push_scratch, anim_loader, anim_record); }
	cycles(10);
	apply_velocity(player);
}

/* The computer's Rolling Attack's roll, as the human's (rolling_attack_roll) on its own fields, ending in
   blanka_cpu_roll_recover. 'push_flags' wall contact flags, then the word handed to the frame sound or stand
   request (the original's D1). 'push_scratch' push scratch word handed to the frame sound or stand request (the
   original's D3). 'anim_record' animation record the advance or stand request leaves (the original's A0). */
void blanka::cpu_rolling_attack_roll(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	const uint8_t hit_landed = player->blanka.rolling_attack_motion_step;
	cycles((hit_landed != 0u) ? 22 : 20);
	if (hit_landed != 0u)
	{
		blanka(player).cpu_roll_bounce();
		p_player = player;
		return;
	}
	set_low_byte(push_flags, player->cornered_flag);
	push_flags = push_flags | player->wall_contact;
	const uint8_t at_wall = (player->facing + 1u) & push_flags;
	cycles((at_wall != 0u) ? 54 : 52);
	if (at_wall == 0u)
	{
		const uint16_t pushed = collision_push_flag;
		cycles((pushed != 0u) ? 22 : 20);
		if (pushed == 0u)
		{
			const uint8_t timer = player->blanka.rolling_attack_press_timer;
			player->blanka.rolling_attack_press_timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 28);
			if (timer != 1u)
			{
				cycles(18);
				anim::advance_frame_sound(player, push_flags, push_amount, push_scratch, anim_loader, anim_record);
				cycles(10);
				apply_velocity(player);
				p_player = player;
				return;
			}
		}
	}
	player->substate = ROLLING_RECOVER;
	cycles(26);
	p_player = player;
	blanka_cpu_roll_recover(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's Rolling Attack's bounce off a hit, as the human's (roll_bounce), its roll's index in
   vertical_rolling_press_window. */
void blanka::cpu_roll_bounce(void)
{
	player->vel_x = 0x200;
	player->vel_y = 0xA00;
	player->accel_x = 0;
	player->accel_y = 0x80;
	player->pos_x_frac = 0u;
	player->pos_y_frac = 0u;
	player->substate = ROLLING_BOUNCE;
	my.vertical_rolling_press_window++;
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 150 : 148);
	if (facing != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The computer's roll's landing pose (from blanka_cpu_roll_recover), as the human's
   (roll_land_pose) on its own fields (the hit in rolling_attack_motion_step, the length by the
   roll's index in vertical_rolling_press_window, player_stand_request_pose_data). 'frame_word' frame word, also the
   landing sound word and animation group (the original's D1). 'loader_facing' loader facing word, also the landing
   sound's pan (the original's D2). 'anim_record' animation record the advance or new animation leaves (the
   original's A0). 'anim_loader' animation loader entry the landing animation leaves (the original's A4). */
void blanka::cpu_roll_land_pose(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	const uint8_t variant = player->state_variant;
	cycles((variant != 0u) ? 22 : 20);
	if (variant == 0u)
	{
		player->state_variant += 2u;
		cycles(34);
		sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
		player->vel_x = 0;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		my.rolling_attack_motion_step = 0u;
		player->air_state = 0u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((player_stand_request_pose_data[my.vertical_rolling_press_window] & 0xFFu) << 8u);
		set_low_word(frame_word, 0x56u);
		uint32_t anim_index = 6u;
		bool negative = false;
		cycles(168);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
	const uint16_t anim_frame = player->anim_frame;
	cycles((anim_frame != 0u) ? 22 : 20);
	if (anim_frame == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, anim_record);
		p_zero = false;
		cycles(20);
		return;
	}
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	const uint8_t left = timer - 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((left & 0xFFu) << 8u);
	cycles((timer != 1u) ? 30 : 28);
	if (timer == 1u)
	{
		player->state_variant = 0u;
		cycles(20);
	}
	cycles(16);
	p_zero = timer == 1u;
}

/* The computer's Electric Thunder (0x0AB6CA) by its substate: its start, the discharge, its end. 'push_flags' word
   handed to the thunder's substate (the original's D1). 'push_amount' word handed to the thunder's substate (the
   original's D2). 'push_scratch' word handed to the thunder's substate (the original's D3). 'anim_loader' animation
   loader entry handed to the thunder's substate (the original's A4). */
void blanka::cpu_electric_thunder(uint16_t action_phase, uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(push_flags, blanka_cpu_electric_thunder_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case CPU_THUNDER_START:
		blanka(p_player).cpu_electric_thunder_start(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	case CPU_THUNDER_DISCHARGE:
		cpu_electric_thunder_discharge(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THUNDER_END:
		cpu_electric_thunder_end(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_electric_thunder_table_ADDRESS + (int16_t)push_flags);
	}
}

/* The computer's Electric Thunder's start: steps on, 5 to the super meter, the crackle's timer 1 (its
   rolling_attack_motion_window), its crackle (0x55, the second player's 0x11D, panned by his x), its
   length (its move variant, in rolling_attack_charge_timer) and animation group 0x52 at the button
   halved. 'frame_word' word the sound request saves, left holding the thunder animation group (the original's D1).
   'loader_facing' sound pan from x, then the loader facing of the thunder animation (the original's D2).
   'push_scratch' word the sound request saves, cleared for the voice (the original's D3). 'anim_loader' animation
   loader entry the thunder animation leaves (the original's A4). */
void blanka::cpu_electric_thunder_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t group_word = 0, ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	cycles(38);
	super_meter_add(5u);
	my.rolling_attack_motion_window = 1u;
	cycles(34);
	sound_req_save(frame_word, loader_facing, push_scratch, 0u, anim_loader);
	cycles(22);
	loader_facing = sound_pan_from_x(address_of(player));
	uint16_t sound_id = 0x55u;
	const uint8_t index = player->index;
	cycles((index == 0u) ? 30 : 28);
	if (index != 0u)
	{
		sound_id = 0x11Du;
		cycles(8);
	}
	push_scratch = 0u;
	cycles(22);
	sound_req_post(sound_id, loader_facing, push_scratch, anim_loader);
	cycles(18);
	sound_request_restore(group_word, loader_facing, push_scratch, ignored, ignored_2);
	my.rolling_attack_charge_timer = player->cpu_move_variant;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(group_word, 0x52u);
	cycles(58);
	frame_word = group_word;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The computer's Electric Thunder's crackle, as the human's (electric_thunder_pulse) on its own timer
   (rolling_attack_motion_window). 'frame_word' frame word the advance leaves, also the pulse sound word (the
   original's D1). */
void blanka::cpu_electric_thunder_pulse(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t timer = my.rolling_attack_motion_window;
	my.rolling_attack_motion_window = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.rolling_attack_motion_window = 8u;
		frame_word = 0x11D0055u;
		cycles(46);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The computer's Electric Thunder's discharge: facing the latched side; at its length's end the AI's
   attack and projectile requests cleared and the computer's neutral stand; after the round's end steps
   on to its end (its length 0x14); then the crackle. 'push_amount' word handed to the pulse or CPU stand (the
   original's D2). 'push_scratch' word handed to the pulse or CPU stand (the original's D3). 'anim_loader' animation
   loader entry the pulse or CPU stand leaves (the original's A4). */
void blanka::cpu_electric_thunder_discharge(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).cpu_facing_latch_sync();
	const uint8_t timer = player->blanka.rolling_attack_charge_timer;
	player->blanka.rolling_attack_charge_timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 28);
	if (timer == 1u)
	{
		cycles(10);
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner == 0u) ? 22 : 20);
	if (winner != 0u)
	{
		player->substate += 2u;
		player->blanka.rolling_attack_charge_timer = 0x14u;
		cycles(32);
	}
	cycles(10);
	blanka(player).cpu_electric_thunder_pulse(push_flags, push_amount, push_scratch, anim_record, anim_loader);
}

/* The computer's Electric Thunder's end: facing the latched side; until its length is out, the crackle;
   then the AI's attack and projectile requests cleared and the computer's neutral stand. 'push_amount' word handed
   to the pulse or CPU stand (the original's D2). 'push_scratch' word handed to the pulse or CPU stand (the
   original's D3). 'anim_loader' animation loader entry the pulse or CPU stand leaves (the original's A4). */
void blanka::cpu_electric_thunder_end(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).cpu_facing_latch_sync();
	const uint8_t timer = player->blanka.rolling_attack_charge_timer;
	player->blanka.rolling_attack_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		blanka(player).cpu_electric_thunder_pulse(push_flags, push_amount, push_scratch, anim_record, anim_loader);
		return;
	}
	cycles(10);
	player->ai_attack_active = 0u;
	player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}
