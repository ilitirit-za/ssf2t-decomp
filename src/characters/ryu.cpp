/**
 *    Name:        characters/ryu.cpp
 *    Description: Ryu's own code: his attack starts, the commands of his five special moves (Hadouken,
 *                 Tatsumaki Senpukyaku, Shoryuken, Shakunetsu Hadouken, Shinku Hadouken) and the moves
 *                 themselves, his normals, his win pose and the CPU's Ryu (its normals and its Tatsumaki)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    21-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (char_dispatch_i_predicate row 0, the dc.l at 0x07B15E): on an attack
   button's edge, a standing normal by the action phase (ryu_stand_punch for a punch, ryu_stand_kick for
   a kick), counted in attacks_started. p_zero set where there was no edge, else clear. 'picked_strength' the
   attack's picked strength, then the dispatch entry (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ryu::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, ryu_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		ryu_stand_punch(curr_input_facing, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		ryu_stand_kick(curr_input_facing, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(ryu_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start (char_dispatch_j_predicate row 0, the dc.l at 0x07B206): on an attack
   button's edge, a crouching normal, its step half its strength, with its sound; a light one may be
   repeated on its button (0x10 for a punch, 0x100 for a kick: normal_plain_animate). p_zero set
   where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound's first word
   (the original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void ryu::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	player->action_mode = ACTION_CROUCH;
	my.light_attack = 0u;
	cycles((player->action_anim_sel != STRENGTH_LIGHT) ? 54 : 52);
	if (player->action_anim_sel == STRENGTH_LIGHT)
	{
		my.light_attack = 1u;
		my.attack_button_high = 0u;
		my.attack_button_low = 0x10u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 54 : 52);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button_high = 1u;
			my.attack_button_low = 0u;
			cycles(16);
		}
	}
	/* (the strength into the low byte of what attack_edge_decode left in D0, the word halved: bit 8 of D0
	   goes into the step's top bit) */
	const uint32_t step = (uint16_t)((decoded & ~0xFFu) | player->action_anim_sel) >> 1;
	player->action_step = step;
	my.far_action_step = step;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	cycles(78);
	sound_req_variant((uint8_t)step, player, picked_strength, sound_pan, third, kept_pointer);
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start (char_dispatch_k_predicate row 0, the dc.l at 0x07B2AE): on an attack
   button's edge, a jumping normal: its step the strength (the next one for a jump with a way), animation
   0x48 (0x4A for a kick), and its sound. p_zero set where there was no edge, else clear; p_negative clear.
   'picked_strength' the attack's picked strength, then the animation group and the sound's first word (the
   original's D1). 'loader_facing' the animation loader's facing word, the sound's pan (the original's D2). 'third'
   the sound request's third longword (the original's D3). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader entry, the sound request's kept pointer (the original's A4). */
void ryu::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.light_attack = 0u;
	player->action_mode = ACTION_JUMP;
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0) ? 74 : 72);
	if (player->vel_x != 0)
	{
		player->action_step++;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(picked_strength, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 42 : 40);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(picked_strength, 0x4Au);
		cycles(8);
	}
	cycles(18);
	set_animation(player, anim_index, picked_strength, loader_facing, anim_record, anim_loader, p_negative);
	/* (the sound's variant: the strength into the low byte of what set_animation left, the word halved) */
	const uint8_t sound_variant = (uint8_t)((uint16_t)((anim_index & ~0xFFu) | player->action_anim_sel) >> 1);
	cycles(38);
	sound_req_variant(sound_variant, player, picked_strength, loader_facing, third, anim_loader);
	attacks_started++;
	cycles(44);
	p_negative = false;
}

/* Runs the commands of his five special moves, each a machine of its own, every frame
   (char_dispatch_h_reaction row 0, the dc.l at 0x07B0B4), the reversal latch cleared first. 'motion_word' the motion word the last motion leaves, handed back (the original's
   D1). */
uint32_t ryu::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = tatsumaki_motion(motion_word);
	cycles(18);
	motion_word = shinku_hadouken_motion(motion_word);
	cycles(18);
	motion_word = shoryuken_motion(motion_word);
	cycles(18);
	motion_word = shakunetsu_hadouken_motion(motion_word);
	cycles(10);
	return hadouken_motion(motion_word);
}

/* A reversal (char_dispatch_e_reversal_entry row 0, the dc.l at 0x078710): the special move a command
   published (reversal_id, at reversal_strength), where action_hold_plain releases the current action
   (action_hold for the Shinku Hadouken), goes ahead as the command would have made it. p_zero clear where it went
   ahead, else set. 'committed' 1 once the move is committed, 0 when none went ahead (the original's D0). 'scratch'
   the hold test's answer, then the special's jump offset (the original's D1). 'strength_table' left
   at the computer strength table by the difficulty event (the original's A0). */
void ryu::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	bool released = p_zero;    /* (the hold test's zero flag: set where the action may be released) */

	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	const uint8_t reversal_id = player->reversal_id;
	cycles((reversal_id != SHINKU_HADOUKEN) ? 26 : 24);
	cycles(18);
	if (reversal_id != SHINKU_HADOUKEN)
		scratch = action_hold_plain(released);
	else
		scratch = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	if (reversal_id == SHINKU_HADOUKEN)
		cycles(10);
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	scratch = ryu_reversal_entry_e_table[special_id / 2u];
	cycles(64);
	switch (special_id)
	{
	case HADOUKEN:
		my.hadouken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.hadouken_motion_step, 2u, committed, scratch, strength_table, p_zero);
		return;
	case TATSUMAKI:
		my.tatsumaki_strength = player->reversal_strength;
		my.tatsumaki_in_air = 0u;
		cycles(36);
		special_commit(my.tatsumaki_motion_step, 6u, committed, scratch, strength_table, p_zero);
		return;
	case SHORYUKEN:
		my.shoryuken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.shoryuken_motion_step, 7u, committed, scratch, strength_table, p_zero);
		return;
	case SHAKUNETSU_HADOUKEN:
		my.shakunetsu_hadouken_strength = player->reversal_strength;
		cycles(20);
		committed = shakunetsu_hadouken_commit(scratch, strength_table, p_zero);
		return;
	case SHINKU_HADOUKEN:
		my.shinku_hadouken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.shinku_hadouken_motion_step, 0u, committed, scratch, strength_table, p_zero);
		return;
	default:
		invalid_jump(ryu_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* A motion's window, counted down at each of its steps after the first: where it runs out (it was 1) the
   motion starts over (its step 0). Hands back true then. 'open_cycles' what the test charges where it goes
   on: 24, 28 at the last step of the Shinku and Shakunetsu Hadouken. */
bool ryu::motion_window_out(uint8_t &step, uint8_t &window, uint32_t open_cycles)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : open_cycles);
	if (left == 1u)
	{
		step = 0u;
		cycles(32);
		return true;
	}
	return false;
}

/* A direction step of a motion (all but its first within its window): with the stick at 'direction'
   (curr_input_facing's low four bits: BACK, FORWARD, DOWN, DOWN_BACK, DOWN_FORWARD) the motion
   moves on, with a new window from 'windows' at random, plus 'bonus'; on another direction its first step
   starts over, the others wait. 'rng_taps' the random number's taps as rng leaves them (the Hadouken's keeps
   them) (the original's D1). */
void ryu::motion_direction(uint8_t &step, uint8_t &window, uint8_t direction, const uint8_t *windows, uint8_t bonus, bool first, uint32_t &rng_taps)
{
	if (!first && motion_window_out(step, window, 24u))
		return;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		if (first)
		{
			step = 0u;
			cycles(32);
		}
		else
			cycles(16);
		return;
	}
	step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	if (bonus != 0u)
	{
		window += bonus;
		cycles(62);
	}
	else
		cycles(46);
}

/* Whether a motion's button ('button' in D1's low word) is newly pressed (input_edge) or else newly
   released (input_newly_released), the buttons in p_buttons. At the motion's last step ('last') the
   original tests the release the other way (10 cycles where none was released, 8 where one was). 'button_word' the
   motion's button, in its low word (the original's D1). */
bool ryu::motion_button_in(uint16_t button, bool last, uint32_t &button_word, uint32_t &p_buttons)
{
	bool zero = false;

	input_edge((uint16_t)button_word, p_buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return true;
	set_low_word(button_word, button);
	cycles(26);
	input_newly_released((uint16_t)button_word, p_buttons, zero);
	if (last)
		cycles(zero ? 10 : 8);
	else
		cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return false;
	}
	return true;
}

/* A motion's last direction with its button: within its window, the stick at 'direction' moves the motion
   on (a window of 0xC for its last step) and its button, pressed or released, completes it now. Hands back
   true then, with the buttons in p_buttons. 'button_word' the motion's button, in its low word (the
   original's D1). */
bool ryu::motion_direction_button(uint8_t &step, uint8_t &window, uint8_t direction, uint16_t button, uint32_t &button_word, uint32_t &p_buttons)
{
	if (motion_window_out(step, window, 24u))
		return false;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return false;
	}
	step += 2u;
	window = 0xCu;
	set_low_word(button_word, button);
	cycles(58);
	return motion_button_in(button, false, button_word, p_buttons);
}

/* A motion's last step: within its window, its button pressed or released completes it. Hands back true
   then, with the buttons in p_buttons. 'open_cycles' as motion_window_out's. 'button_word'
   the motion's button, in its low word (the original's D1). */
bool ryu::motion_button(uint8_t &step, uint8_t &window, uint16_t button, uint32_t open_cycles, uint32_t &button_word, uint32_t &p_buttons)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	set_low_word(button_word, button);
	cycles(26);
	return motion_button_in(button, true, button_word, p_buttons);
}

/* The strength of the button in 'buttons': light for 'light', medium for 'medium', else heavy. */
uint32_t ryu::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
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
   action_hold_plain releases the current action (action_hold for the Shinku Hadouken, 'super'): the move
   goes ahead then. 'p_strength' the strength, then the hold test's answer (the original's D1). */
bool ryu::reversal_publish_held(uint8_t &pending, uint8_t id, bool super, uint32_t &p_strength)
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
   latch, unless it is set already. */
void ryu::reversal_latch_arm(void)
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

/* Commits a special move: the special-move state, its command's motion over ('motion_step'), substate and
   variant cleared, an attack started (attacks_started, the difficulty's event) and 'meter' into the super
   meter (none for the Shinku Hadouken, 0). p_zero clear: the move went ahead. The Hadouken's,
   the Tatsumaki's and the Shoryuken's, and the Shinku Hadouken's without the meter (the original's four
   copies). 'committed' 1 once the move is committed (the original's D0). 'scratch' a scratch word the difficulty
   event keeps the low word of (the original's D1). 'strength_table' left at the computer strength table by the
   difficulty event (the original's A0). */
void ryu::special_commit(uint8_t &motion_step, uint8_t meter, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	if (meter != 0u)
	{
		cycles(22);
		super_meter_add(meter);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Tatsumaki Senpukyaku's command (down, down-back, back, then a kick), the first of the five machines
   motion_driver runs (reversal id 2). 'motion_word' the motion's working word: the step's table entry, then the
   button tested (the original's D1). */
uint32_t ryu::tatsumaki_motion(uint32_t motion_word)
{
	const uint8_t step = my.tatsumaki_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ryu_tatsumaki_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN, ryu_tatsumaki_motion_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN_BACK, ryu_tatsumaki_motion_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* back, and a kick */
		if (!motion_direction_button(my.tatsumaki_motion_step, my.tatsumaki_motion_window, BACK, KICKS, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	case 6:    /* a kick */
		if (!motion_button(my.tatsumaki_motion_step, my.tatsumaki_motion_window, KICKS, 24u, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	default:
		invalid_jump(ryu_tatsumaki_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Tatsumaki's command completed: its strength by the kick (light, medium, else heavy), soon enough for it (the
   window left at least its table's entry for the strength). In the air from 0x38 up it goes ahead where
   action_hold_mode0_human releases the current action; on the ground it is published as the reversal and goes ahead
   where action_hold_plain releases it, else the reversal latch is armed. Hands back the strength, the hold test's
   answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t ryu::tatsumaki_strength_pick(uint16_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)ryu_tatsumaki_strength_pick_data[strength / 2u];
	cycles((my.tatsumaki_motion_window < needed) ? 36 : 34);
	if (my.tatsumaki_motion_window < needed)
	{
		cycles(16);
		return strength;
	}

	/* the move goes ahead, from the air or the ground (the original's two copies) */
	const auto commit = [&](uint8_t in_air)
	{
		uint32_t committed = 0, strength_table = 0;
		bool zero = false;
		my.tatsumaki_in_air = in_air;
		my.special_id = TATSUMAKI;
		my.tatsumaki_strength = my.tatsumaki_strength_pending;
		cycles(62);
		special_commit(my.tatsumaki_motion_step, 6u, committed, strength, strength_table, zero);
	};

	bool released = false;
	my.tatsumaki_strength_pending = strength;
	cycles((player->air_state != 0u) ? 34 : 32);
	if (player->air_state != 0u)
	{
		cycles(((uint16_t)player->pos_y < 0x38u) ? 26 : 24);
		if ((uint16_t)player->pos_y < 0x38u)
		{
			cycles(16);
			return strength;
		}
		cycles(18);
		strength = action_hold_mode0_human(released);
		cycles(released ? 10 : 8);
		if (!released)
		{
			cycles(16);
			return strength;
		}
		commit(1u);
		return strength;
	}

	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = TATSUMAKI;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		commit(0u);
		return strength;
	}
	reversal_latch_arm();
	return strength;
}

/* The Shoryuken's command (forward, down, down-forward, then a punch), the third of the five machines
   motion_driver runs (reversal id 4). 'motion_word' the motion's working word: the step's table entry, then the
   button tested (the original's D1). */
uint32_t ryu::shoryuken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shoryuken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ryu_shoryuken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, FORWARD, ryu_shoryuken_motion_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, DOWN, ryu_shoryuken_motion_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* down-forward, and a punch */
		if (!motion_direction_button(my.shoryuken_motion_step, my.shoryuken_motion_window, DOWN_FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return shoryuken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(my.shoryuken_motion_step, my.shoryuken_motion_window, PUNCHES, 24u, motion_word, buttons))
			return motion_word;
		return shoryuken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ryu_shoryuken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shoryuken's command completed: its strength by the punch (light, medium, else heavy), soon enough for it;
   published as the reversal, it goes ahead where action_hold_plain releases the current action, else the reversal
   latch is armed. Hands back the strength, the hold test's answer, or the scratch word the difficulty event leaves
   (the original's D1). */
uint32_t ryu::shoryuken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)ryu_shoryuken_strength_pick_data[strength / 2u];
	cycles((my.shoryuken_motion_window < needed) ? 36 : 34);
	if (my.shoryuken_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	if (!reversal_publish_held(my.shoryuken_strength_pending, SHORYUKEN, false, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHORYUKEN;
	my.shoryuken_strength = my.shoryuken_strength_pending;
	cycles(46);
	special_commit(my.shoryuken_motion_step, 7u, committed, strength, strength_table, zero);
	return strength;
}

/* The Shinku Hadouken's command (two quarter circles forward, then a punch), the second of the five
   machines motion_driver runs, while reaction_gate lets it (reversal id 8). Its windows are 8 longer. 'motion_word'
   the motion's working word: the step's table entry, then the button tested (the original's D1). */
uint32_t ryu::shinku_hadouken_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 12);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.shinku_hadouken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ryu_shinku_hadouken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, DOWN, ryu_shinku_hadouken_motion_windows, 8u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, DOWN_FORWARD, ryu_shinku_hadouken_motion_windows, 8u, false, ignored);
		return motion_word;
	case 4:
		motion_direction(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, FORWARD, ryu_shinku_hadouken_motion_windows, 8u, false, ignored);
		return motion_word;
	case 6:
		motion_direction(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, DOWN, ryu_shinku_hadouken_motion_windows, 8u, false, ignored);
		return motion_word;
	case 8:
		motion_direction(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, DOWN_FORWARD, ryu_shinku_hadouken_motion_windows, 8u, false, ignored);
		return motion_word;
	case 10:    /* forward, and a punch */
		if (!motion_direction_button(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return shinku_hadouken_strength_pick((uint8_t)buttons);
	case 12:    /* a punch */
		if (!motion_button(my.shinku_hadouken_motion_step, my.shinku_hadouken_motion_window, PUNCHES, 28u, motion_word, buttons))
			return motion_word;
		return shinku_hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ryu_shinku_hadouken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shinku Hadouken's command completed: heavy whatever the punch, with 2 or more of its window left and no
   fireball of his out; published as the reversal, it goes ahead where action_hold releases the current action, else
   the reversal latch is armed. Hands back the strength, the hold test's answer, or the scratch word the difficulty
   event leaves (the original's D1). */
uint32_t ryu::shinku_hadouken_strength_pick(uint8_t buttons)
{
	strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);    /* (tested as the others' are; heavy whichever) */
	uint32_t strength = STRENGTH_HEAVY;
	cycles((my.shinku_hadouken_motion_window < 2u) ? 30 : 28);
	if (my.shinku_hadouken_motion_window < 2u)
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
	if (!reversal_publish_held(my.shinku_hadouken_strength_pending, SHINKU_HADOUKEN, true, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHINKU_HADOUKEN;
	my.shinku_hadouken_strength = my.shinku_hadouken_strength_pending;
	cycles(46);
	special_commit(my.shinku_hadouken_motion_step, 0u, committed, strength, strength_table, zero);
	return strength;
}

/* The Hadouken's command (down, down-forward, forward, then a punch), the fifth and last of the five
   machines motion_driver runs (reversal id 0). Its direction steps keep the D1 rng leaves. 'motion_word' the
   motion's working word: the step's table entry, the random taps, then the button tested (the original's D1). */
uint32_t ryu::hadouken_motion(uint32_t motion_word)
{
	const uint8_t step = my.hadouken_motion_step;
	uint32_t buttons = 0;

	set_low_word(motion_word, ryu_hadouken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.hadouken_motion_step, my.hadouken_motion_window, DOWN, ryu_hadouken_motion_windows, 0u, true, motion_word);
		return motion_word;
	case 2:
		motion_direction(my.hadouken_motion_step, my.hadouken_motion_window, DOWN_FORWARD, ryu_hadouken_motion_windows, 0u, false, motion_word);
		return motion_word;
	case 4:    /* forward, and a punch */
		if (!motion_direction_button(my.hadouken_motion_step, my.hadouken_motion_window, FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return hadouken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(my.hadouken_motion_step, my.hadouken_motion_window, PUNCHES, 24u, motion_word, buttons))
			return motion_word;
		return hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ryu_hadouken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon enough for it and
   with no fireball of his out; published as the reversal, it goes ahead where action_hold_plain releases the current
   action, else the reversal latch is armed. Hands back the strength, the hold test's answer, or the scratch word the
   difficulty event leaves (the original's D1). */
uint32_t ryu::hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)ryu_hadouken_strength_pick_data[strength / 2u];
	cycles((my.hadouken_motion_window < needed) ? 36 : 34);
	if (my.hadouken_motion_window < needed)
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
	if (!reversal_publish_held(my.hadouken_strength_pending, HADOUKEN, false, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = HADOUKEN;
	my.hadouken_strength = my.hadouken_strength_pending;
	cycles(46);
	special_commit(my.hadouken_motion_step, 2u, committed, strength, strength_table, zero);
	return strength;
}

/* The Shakunetsu Hadouken's command (a half circle from back to forward, then a punch), the fourth of the
   five machines motion_driver runs (reversal id 6). 'motion_word' the motion's working word: the step's table entry,
   then the button tested (the original's D1). */
uint32_t ryu::shakunetsu_hadouken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shakunetsu_hadouken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ryu_shakunetsu_hadouken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, BACK, ryu_shakunetsu_hadouken_motion_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN_BACK, ryu_shakunetsu_hadouken_motion_windows, 0u, false, ignored);
		return motion_word;
	case 4:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN, ryu_shakunetsu_hadouken_motion_windows, 0u, false, ignored);
		return motion_word;
	case 6:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN_FORWARD, ryu_shakunetsu_hadouken_motion_windows, 0u, false, ignored);
		return motion_word;
	case 8:    /* forward, and a punch */
		if (!motion_direction_button(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return shakunetsu_hadouken_strength_pick((uint8_t)buttons);
	case 10:    /* a punch */
		if (!motion_button(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, PUNCHES, 28u, motion_word, buttons))
			return motion_word;
		return shakunetsu_hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ryu_shakunetsu_hadouken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shakunetsu Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon enough
   for it (by the table named after the Tatsumaki) and with no fireball of his out; published as the reversal, it
   goes ahead where action_hold_plain releases the current action, else the reversal latch is armed. Hands back the
   strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t ryu::shakunetsu_hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)ryu_tatsumaki_strength_pick_4_data[strength / 2u];
	cycles((my.shakunetsu_hadouken_motion_window < needed) ? 36 : 34);
	if (my.shakunetsu_hadouken_motion_window < needed)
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
	if (!reversal_publish_held(my.shakunetsu_hadouken_strength_pending, SHAKUNETSU_HADOUKEN, false, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t strength_table = 0;
	bool zero = false;
	my.special_id = SHAKUNETSU_HADOUKEN;
	my.shakunetsu_hadouken_strength = my.shakunetsu_hadouken_strength_pending;
	cycles(46);
	shakunetsu_hadouken_commit(strength, strength_table, zero);
	return strength;
}

/* Commits the Shakunetsu Hadouken as special_commit does, 2 into the super meter before the difficulty's event.
   p_zero clear: the move went ahead. Hands back 1, the move committed (the original's D0). 'scratch' a scratch word
   the difficulty event keeps the low word of (the original's D1). 'strength_table' left at the computer strength
   table by the difficulty event (the original's A0). */
uint32_t ryu::shakunetsu_hadouken_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	my.shakunetsu_hadouken_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(118);
	super_meter_add(2u);
	cycles(18);
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* A standing light punch (entry 0 of ryu_stand_punch's table at 0x0800A2; Ken has the same,
   ken::action_anim_sel_ken_a_light): step 1, step 0 nearer than 0x19 (and then not to be repeated), with its sound;
   repeated on the light punch from 0x19 on. 'sound_id' the sound request's first word, kept across it (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void ryu::action_anim_sel_ryu_a_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.attack_button_high = 0u;
	my.attack_button_low = LIGHT_PUNCH;
	my.far_action_step = 1u;
	my.far_range_high = 0u;
	my.far_range_low = 0x19u;
	player->action_step = 1u;
	cycles((player->x_gap >= 0x19u) ? 106 : 104);
	if (player->x_gap < 0x19u)
	{
		my.light_attack = 0u;
		player->action_step = 0u;
		cycles(32);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A normal's step by the distance to the opponent: 'first', or 'other' where the gap is 'range' or more
   ('other_when_far') or else below it; with its sound (as ken::normal_step_by_gap). 'sound_id' the sound request's
   first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ryu::normal_step_by_gap(uint8_t first, uint8_t other, uint16_t range, bool other_when_far, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = first;
	const bool other_step = other_when_far ? (player->x_gap >= range) : (player->x_gap < range);
	cycles(other_step ? 40 : 42);
	if (other_step)
	{
		player->action_step = other;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium or heavy punch (entries 2 and 4 of ryu_stand_punch's table: the original's two
   copies, but for their numbers): its button noted ('button'); with back or forward held, a throw where
   throw_attempt_grounded makes one (step 6), else with forward held step 'forward_step'; otherwise step
   'far_step', the one before it nearer than 'range'. Each but the throw with its sound ('sound_variant').
   'curr_input_facing' the stick and buttons as the caller read them. */
void ryu::punch_normal_pick(uint8_t curr_input_facing, uint16_t button, uint8_t far_step, uint16_t range, uint8_t forward_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = 0u;
	my.attack_button_low = button;
	my.far_action_step = far_step;
	my.far_range_high = 0u;
	my.far_range_low = range;
	const uint16_t way = curr_input_facing & (BACK | FORWARD);
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 0u;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = 6u;    /* the throw */
			cycles(32);
			return;
		}
		const bool forward = (player->curr_input_facing & FORWARD) != 0u;
		cycles(forward ? 28 : 30);
		if (forward)
		{
			player->action_step = forward_step;
			cycles(26);
			cycles(14);
			sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
			return;
		}
	}
	normal_step_by_gap(far_step, far_step - 1u, range, false, sound_variant, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium punch (entry 2 of ryu_stand_punch's table): steps 3 and 2 by 0x1F,
   forward 7. */
void ryu::action_anim_sel_ryu_a_medium(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_normal_pick(curr_input_facing, MEDIUM_PUNCH, 3u, 0x1Fu, 7u, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* A standing heavy punch (entry 4 of ryu_stand_punch's table): steps 5 and 4 by 0x29,
   forward 8. */
void ryu::action_anim_sel_ryu_a_heavy(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_normal_pick(curr_input_facing, HEAVY_PUNCH, 5u, 0x29u, 8u, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* A standing light kick (entry 0 of ryu_stand_kick's table at 0x08019A; Ken has the same,
   ken::action_anim_sel_ken_b_light): step 0, step 1 unless the gap is 0, with its sound; repeated on the light
   kick at any gap. 'sound_id' the sound request's first word, kept across it (the original's D1). 'sound_pan' the
   sound request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void ryu::action_anim_sel_ryu_b_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.attack_button_high = LIGHT_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 1u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	player->action_step = 0u;
	cycles((player->x_gap == 0u) ? 106 : 104);
	if (player->x_gap != 0u)
	{
		player->action_step = 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium kick (entry 2 of ryu_stand_kick's table): with back or forward held, a throw
   where throw_attempt_grounded makes one (step 6, set before it tries); otherwise step 2, step 3 unless the gap is
   0, with its sound. 'curr_input_facing' the stick and buttons as the caller read them. */
void ryu::action_anim_sel_ryu_b_medium(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = MEDIUM_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 3u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	const uint16_t way = curr_input_facing & (BACK | FORWARD);
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 1u;
		bool no_throw = false;
		player->action_step = STEP_THROW;
		cycles(38);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			cycles(16);
			return;
		}
	}
	normal_step_by_gap(2u, 3u, 1u, true, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* A standing heavy kick (entry 4 of ryu_stand_kick's table): with back or forward held, a throw
   where throw_attempt_grounded makes one (step 6); otherwise step 5, step 4 nearer than 0x38, with its sound. (Its
   far range is noted as 0x28, though it tests 0x38.) 'curr_input_facing' the stick and buttons as the caller read
   them. */
void ryu::action_anim_sel_ryu_b_heavy(uint8_t curr_input_facing, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = HEAVY_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 5u;
	my.far_range_high = 0u;
	my.far_range_low = 0x28u;
	const uint16_t way = curr_input_facing & (BACK | FORWARD);
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 1u;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = STEP_THROW;
			cycles(32);
			return;
		}
	}
	normal_step_by_gap(5u, 4u, 0x38u, false, 2u, sound_id, sound_pan, third, kept_pointer);
}

/* The normal attack's state (char_dispatch_c_action row 0, the dc.l at 0x078E18; ken::normal_state is his):
   while the hit freeze lasts, counts it down; otherwise runs the normal by the action mode: standing
   (normal_stand), crouching (normal_crouch), jumping (nothing here). 'state_index' the register whose high byte the
   table index keeps (the original's D0). 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ryu::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, ryu_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:    /* (entry 4 at 0x080304: nothing) */
		cycles(16);
		return;
	default:
		invalid_jump(ryu_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase (the table at 0x080318; as ken::normal_stand): a punch or a kick.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ryu::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ryu_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (the table at 0x08032A): steps 0 to 5 the plain normals, 6 the throw, 7 and 8
   the forward medium and heavy punches. 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ryu::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ryu_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * STEP_FORWARD_MEDIUM_PUNCH:
	case 2 * STEP_FORWARD_HEAVY_PUNCH:
		forward_punch(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_THROW:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing kick by its action step (its table): steps 0 to 5 the plain normals, 6 the throw. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void ryu::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ryu_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * STEP_THROW:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching normal by its action step (the table at 0x080366, steps 0 to 2; as ken::normal_crouch): each a
   plain normal. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ryu::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ryu_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(ryu_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The forward punches, steps 7 and 8 (entries 0xE and 0x10 of normal_stand_punch's table), by their substate (the
   table at 0x080378): their start, the wind-up, the dash with its objects, and the end. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte
   the animation loader leaves, or the variant of the object launched (the original's D2). 'frames_left' the third
   register the helpers below leave (the original's D3). 'throw_reach' the throw reach the throw helpers leave (the
   original's D4). 'anim_loader' the animation loader entry, or the object launched (the original's A4). */
void ryu::forward_punch(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_forward_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FORWARD_PUNCH_START:
		anim_loader = ryu(p_player).forward_punch_start(frame_word, loader_facing);
		return;
	case FORWARD_PUNCH_WIND_UP:
		frame_word = ryu(p_player).forward_punch_wind_up(frame_word);
		return;
	case FORWARD_PUNCH_DASH:
		ryu(p_player).forward_punch_dash(frame_word, loader_facing, anim_loader);
		return;
	case FORWARD_PUNCH_END:
		anim::advance_or_return_neutral_c(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_forward_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The forward punch's start: its dash forward (0x600 slowing by 0xC0 for step 7, 0xB20 by 0xF0 for step 8) and its
   animation (group 0x40, by the step). 'group_out' hands back the animation group in its low word (the original's
   D1). 'loader_facing' the loader's facing byte (low byte) (the original's D2). Returns the animation loader's
   address (the original's A4). */
uint32_t ryu::forward_punch_start(uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	my.object_launch_timer = 0u;
	my.object_launch_alternate = 0u;
	player->vel_x = 0x600;
	player->accel_x = 0xC0;
	cycles((player->action_step == STEP_FORWARD_MEDIUM_PUNCH) ? 106 : 104);
	if (player->action_step != STEP_FORWARD_MEDIUM_PUNCH)
	{
		player->vel_x = 0xB20;
		player->accel_x = 0xF0;
		cycles(32);
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->vel_y = 0;
	player->accel_y = 0;
	uint32_t anim_group = 0x40u;
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(62);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The forward punch's wind-up: animates, moving on at an animation frame whose low byte is set. 'frame_word' the
   frame word the animation advance leaves, handed back (the original's D1). */
uint32_t ryu::forward_punch_wind_up(uint32_t frame_word)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		cycles(16);
	}
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The forward punch's dash: slows by friction, moving on once it no longer goes forward; launches its objects
   (forward_punch_object) and animates. (Facing right and still going forward, it charges 10 more.) 'frame_word' the
   frame word of the record the animation left (the original's D1). 'launched_variant' the variant of the object
   launched (the original's D2). 'launched_object' the object launched (the original's A4). */
void ryu::forward_punch_dash(uint32_t &frame_word, uint32_t &launched_variant, uint32_t &launched_object)
{
	const auto launch_and_animate = [&] {
		uint32_t ignored = 0;
		cycles(18);
		forward_punch_object(launched_variant, launched_object);
		cycles(10);
		anim::advance(player, frame_word, ignored);
	};

	cycles(18);
	apply_friction(player);
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		cycles(player->vel_x < 0 ? 22 : 20);
		if (player->vel_x >= 0)
		{
			player->substate += 2u;
			cycles(16);
		}
	}
	else
	{
		cycles(player->vel_x < 0 ? 22 : 20);
		if (player->vel_x < 0)
		{
			player->substate += 2u;
			cycles(16);
		}
		else
		{
			cycles(10);
		}
	}
	launch_and_animate();
}

/* The forward punch's objects: one every sixth frame (its timer from 5), of variant 0x1C for step 7 and 0x20 for
   step 8, every other one 2 more (projectile_launch). 'launched_variant' the variant of the object launched (the
   original's D2). 'launched_object' the object as projectile_launch leaves it (the original's A4). */
void ryu::forward_punch_object(uint32_t &launched_variant, uint32_t &launched_object)
{
	cycles((my.object_launch_timer != 0u) ? 22 : 20);
	if (my.object_launch_timer != 0u)
	{
		my.object_launch_timer--;
		cycles(32);
		return;
	}
	my.object_launch_timer = 5u;
	uint8_t variant = 0x1Cu;
	cycles((player->action_step == STEP_FORWARD_MEDIUM_PUNCH) ? 54 : 52);
	if (player->action_step != STEP_FORWARD_MEDIUM_PUNCH)
	{
		variant = 0x20u;
		cycles(8);
	}
	my.object_launch_alternate ^= 1u;
	cycles((my.object_launch_alternate == 0u) ? 42 : 40);
	if (my.object_launch_alternate != 0u)
	{
		variant = (uint8_t)(variant + 2u);
		cycles(4);
	}
	uint32_t free_list_top = 0, unused = 0;
	cycles(12);
	projectile_launch(variant, player, free_list_top, launched_object);
	launched_variant = variant;
}

/* The throw, step 6 (entry 0xC of normal_stand_punch's and normal_stand_kick's tables; as ken::throw_step), by its
   substate (the table at 0x080454): its start, its hit, and the turn back to neutral. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave, then the hit's damage (the original's D4). */
void ryu::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = ryu(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		ryu(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_END:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw's start (as ken::throw_start): turned around unless back is held, its animation (group 0x40, 0x42
   for a kick, by the step). 'group_out' hands back the animation group in its low word (the original's D1).
   'loader_facing' the loader's facing byte (low byte) (the original's D2). Returns the animation loader's address
   (the original's A4). */
uint32_t ryu::throw_start(uint32_t &group_out, uint32_t &loader_facing)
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
	uint32_t anim_group = 0x40u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x42u;
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The throw's hit (as ken::throw_hit, but for its sound): at an animation frame whose low byte is negative, its
   sound (the frame's low byte cleared); at another set one, the hit on the opponent (hit_apply, reaction 0xB toward
   him); animates. 'frame_word' the sound request's first word, the attacker's facing, then the frame word the
   advance leaves (the original's D1). 'loader_facing' the sound pan, then the hit class (the original's D2).
   'frames_left' the sound request's third longword (the original's D3). 'damage' the hit's damage (the original's
   D4). 'anim_loader' the animation loader entry, kept across the sound request and the hit (the original's A4). */
void ryu::throw_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &damage, uint32_t &anim_loader)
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
		frame_word = 0x1390063u;
		set_low_word(frames_left, 0x80u);
		cycles(38);
		sound_req_by_facing(player, frame_word, loader_facing, frames_left, anim_loader);
		player->anim_frame &= 0xFF00u;
		cycles(16);
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	loader_facing = 0xBu;
	cycles(62);
	hit_apply(0u, frame_word, loader_facing, damage, ignored, anim_loader);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* A plain normal by its substate (the table at 0x0804E6): its start and its animation. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void ryu::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = ryu(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: its animation group by the action mode and phase (the table at 0x08050C), noted in
   normal_anim_group, at its step. ken::normal_plain_start is a copy (the same C, at its own addresses). 'state_index' the
   register whose high byte the table index keeps (the original's D0). 'group_out' hands back the animation group in
   its low word (the original's D1). 'loader_facing' the loader's facing byte (low byte) (the original's D2).
   Returns the animation loader's address (the original's A4). */
uint32_t ryu::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = ryu_normal_plain_action_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral; at a frame whose low byte is set, a light one
   whose button (attack_button_high and _low) is newly pressed starts again where player_stand_checks lets it (counted,
   the opponent's byte 0x4A cleared, its sound, the far step from far_range on), or else the player goes to
   his neutral pose's handler (for a light kick, the punches taken out of the input); else it animates.
   ken::normal_plain_animate is a copy (the same C, at its own addresses). 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void ryu::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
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
	cycles((player->ryu.light_attack == 0u) ? 22 : 20);
	if (player->ryu.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->ryu.attack_button_high << 8u) | player->ryu.attack_button_low);
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool allowed = player_methods(player).player_stand_checks();
	cycles(allowed ? 10 : 8);
	if (allowed)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, player->ryu.normal_anim_group);
		const uint16_t far_range = (((uint32_t)player->ryu.far_range_high << 8u) | player->ryu.far_range_low);
		cycles((player->x_gap < far_range) ? 46 : 44);
		if (far_range <= player->x_gap)
		{
			player->action_step = player->ryu.far_action_step;
			cycles(20);
		}
		uint32_t anim_index = player->action_step;
		cycles(30);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		player->anim_frames_left++;
		cycles(32);
		return;
	}
	const uint16_t button = (((uint32_t)player->ryu.attack_button_high << 8u) | player->ryu.attack_button_low);
	cycles((button != LIGHT_KICK) ? 26 : 24);
	if (button == LIGHT_KICK)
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

/* The special-move state (0x0C), entered from player_arm_special: the move by its special_id (the
   Shakunetsu Hadouken runs the Hadouken's code); while the hit freeze lasts, it counts it down. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void ryu::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->ryu.special_id);
	set_low_word(frame_word, ryu_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case SHINKU_HADOUKEN:
		shinku_hadouken(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HADOUKEN:
	case SHAKUNETSU_HADOUKEN:
		hadouken(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SHORYUKEN:
		shoryuken(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TATSUMAKI:
		tatsumaki(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shinku Hadouken by its substate (the table at 0x0805C2): its start, the super's start, the wait for the button's
   release (the shared code's; the original has its own copies for Ryu), the fireball, and its end. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the
   facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'frames_left' the third
   register the helpers below leave (the original's D3). 'anim_loader' the animation loader entry, handed back (the
   original's A4). */
void ryu::shinku_hadouken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_shinku_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHINKU_START:
		shinku_hadouken_start((uint8_t)substate, p_player, frame_word, loader_facing, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case SHINKU_SUPER_START:
		shinku_hadouken_super_start(p_player, frame_word, loader_facing, frames_left, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case SHINKU_WAIT_RELEASE:
		shinku_hadouken_wait_release(p_player);    /* (the original has its own copy) */
		return;
	case SHINKU_FIREBALL:
		ryu(p_player).shinku_hadouken_projectile(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHINKU_END:
		anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(ryu_shinku_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A fireball's voice: sound 'sound_p1' for player 1 ('sound_p2' for player 2), panned by his facing, with
   'third' (sound_req_post) for the object 'kept_pointer'. Between the original's sound_req_save and
   sound_request_restore, the same in its four places. */
void ryu::voice_post(uint16_t sound_p1, uint16_t sound_p2, uint32_t third, uint32_t kept_pointer)
{
	uint16_t sound_id = sound_p1;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = sound_p2;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
}

/* The Shinku Hadouken's fireball: animates, and at animation frame 2 moves on and launches it (type 0x08,
   of his Shinku Hadouken's strength, owned by him) with its voice. 'frame_word' the frame word the animation
   advance leaves, the sound request's first word kept across it (the original's D1). 'anim_record' the animation
   record the advance goes on to, then the free list's top the allocation leaves (the original's A0). 'p_object' the
   fireball where one was allocated (the original's A4). */
void ryu::shinku_hadouken_projectile(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		cycles(16);
	}
	else
	{
		player->substate += 2u;
		bool none_free = false;
		cycles(34);
		obj4_alloc(anim_record, object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (none_free)
		{
			cycles(16);
		}
		else
		{
			object->active = 1u;
			object->obj_type = PROJ_SHINKU_HADOUKEN_08;
			object->variant = my.shinku_hadouken_strength;
			object->pos_x = player->pos_x;
			object->pos_y = player->pos_y;
			object->facing = player->facing;
			object->owner = address_of(player);
			player->owned_object_ptr = address_of(object);
			cycles(154);
			sound_req_save(frame_word, sound_pan, third, 0u, address_of(object));
			voice_post(0x61u, 0x137u, 0x1500078u, address_of(object));
			uint32_t ignored = 0;
			cycles(10);
			sound_request_restore(frame_word, sound_pan, third, ignored, object.address);
		}
	}
	p_object = object;
}

/* The Hadouken, and the Shakunetsu Hadouken, by its substate (the table at 0x08069A): its start, the
   fireball, and the recovery. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the
   way (the original's D1). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::hadouken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HADOUKEN_START:
		ryu(p_player).hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case HADOUKEN_FIREBALL:
		ryu(p_player).hadouken_projectile(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case HADOUKEN_RECOVER:
		hadouken_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hadouken's start: its animation (group 0x4C) by its strength, 3 further for the Shakunetsu
   Hadouken. 'anim_group' the animation group handed to set_animation (the original's D1). */
void ryu::hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.hadouken_strength >> 1;
	cycles((my.special_id == HADOUKEN) ? 58 : 56);
	if (my.special_id != HADOUKEN)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	anim_group = 0x4Cu;
	cycles(14);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Hadouken's fireball: animates until the animation's end, then moves on and launches it (type 0x05,
   of his Hadouken's strength; the Shakunetsu Hadouken's: spawn_param 0xFF, of its own strength), owned by
   him, with its voice; either way the recovery's time by the move and the strength (special_param_pick).
   'frame_word' the frame word the animation advance leaves, the sound request's first word kept across it (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way, then the
   special id (the original's D2). 'anim_record' the animation record, then the recovery table special_param_pick
   picks (the original's A0). 'p_object' the fireball where one was allocated (the original's A4). */
void ryu::hadouken_projectile(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_RYU_HADOUKEN_05;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		object->variant = my.hadouken_strength;
		cycles((my.special_id != SHAKUNETSU_HADOUKEN) ? 162 : 160);
		if (my.special_id == SHAKUNETSU_HADOUKEN)
		{
			object->spawn_param = 0xFFu;
			object->variant = my.shakunetsu_hadouken_strength;
			cycles(36);
		}
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		voice_post(0x61u, 0x137u, 0x1500078u, address_of(object));
		uint32_t ignored = 0;
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored, object.address);
	}
	set_low_byte(loader_facing, my.special_id);
	cycles(32);
	anim_record = special_param_pick((uint8_t)loader_facing);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* The Hadouken's recovery: animates while its time (speed_select_timer's high byte, special_param_pick's)
   counts down, then back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared for the return
   to neutral (the original's D2). */
void ryu::hadouken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The Shoryuken by its substate (the table at 0x080768): its start, the lift-off (rising_move_lift_off; the original
   has its own copy for Ryu), the rise, the fall to the floor, the landing and its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'frames_left' the third register the helpers
   below leave (the original's D3). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::shoryuken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_shoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYUKEN_START:
		ryu(p_player).shoryuken_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUKEN_LIFT_OFF:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYUKEN_RISE:
		ryu(p_player).shoryuken_rise(frame_word, anim_record);
		return;
	case SHORYUKEN_FALL:
		ryu(p_player).shoryuken_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUKEN_LANDED:
		anim::high_byte_advance_or_variant_clear(p_player, frame_word, anim_record);
		return;
	case SHORYUKEN_END:
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_shoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shoryuken's start: its voice, its motion by its strength (the four tables) and its animation (group
   0x4E). 'anim_group' the sound request's first word, then the animation group (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'third' the sound
   request's third longword, left at the voice's (the original's D3). 'anim_loader' the animation loader entry, the
   caller's pointer kept across the voice (the original's A4). */
void ryu::shoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	third = 0x1800054u;
	voice_post(0x60u, 0x136u, third, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.shoryuken_strength << 2);
	player->vel_x = ryu_shoryuken_start_data[strength_x4 / 2u];
	player->accel_x = ryu_shoryuken_start_accel_x[strength_x4 / 2u];
	player->vel_y = ryu_shoryuken_start_vel_y[strength_x4 / 2u];
	player->accel_y = ryu_shoryuken_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = ((strength_x4 & ~0xFFu) | my.shoryuken_strength) >> 1;
	anim_group = 0x4Eu;
	cycles(156);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Shoryuken's rise: moving (move_integrate_a9_cf0, of which the original has a copy here; facing
   left with its x motion turned for it) until its x speed goes negative, then straight up from there;
   animates. 'frame_word' the frame word of the record the animation left (the original's D1). 'anim_record' the
   animation record reached (the original's A0). */
void ryu::shoryuken_rise(uint32_t &frame_word, uint32_t &anim_record)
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
		move_integrate_a9_cf0();
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		move_integrate_a9_cf0();
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Shoryuken's fall: moving, and falling, until it is on the floor (floor_clamp), then landed with its
   sound; animates on frames whose low byte is clear. 'frame_word' the floor gap floor_clamp leaves, the sound's
   first word, then the frame word (the original's D1). */
void ryu::shoryuken_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	move_integrate_a9_cf0();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles(!airborne ? 10 : 8);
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
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The Tatsumaki Senpukyaku by its substate: in the air (the table at 0x08089E: its start, the spin until
   it lands, the recovery), or from the ground (the table at 0x0809C0: its start, the rise, the spin, the
   landing). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'frames_left' the third register the helpers below leave (the original's D3). */
void ryu::tatsumaki(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->ryu.tatsumaki_in_air == 0u) ? 22 : 24);
	if (p_player->ryu.tatsumaki_in_air != 0u)
	{
		const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, ryu_tatsumaki_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_TATSUMAKI_START:
			frame_word = air_tatsumaki_start(substate, loader_facing, frames_left, anim_record, anim_loader, p_player);
			return;
		case AIR_TATSUMAKI_SPIN:
			ryu(p_player).air_tatsumaki_spin(p_player->ryu.tatsumaki_descending, p_player->ryu.tatsumaki_frames, frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSUMAKI_RECOVER:
			air_tatsumaki_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(ryu_tatsumaki_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_tatsumaki_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TATSUMAKI_START:
		ryu(p_player).tatsumaki_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_RISE:
		ryu(p_player).tatsumaki_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case TATSUMAKI_SPIN:
		ryu(p_player).tatsumaki_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_LAND:
		tatsumaki_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_tatsumaki_substate_table_ADDRESS + (int16_t)frame_word);
	}
}

/* An air Tatsumaki's push: 'push' forward (backward facing left), turned where he already moves the
   other way. Hands back the push, as a word. The air Tatsumaki's start and the CPU's share it. */
uint32_t ryu::air_tatsumaki_push(uint32_t push)
{
	cycles((player->facing != FACING_LEFT) ? 60 : 58);
	if (player->facing != FACING_LEFT)
	{
		cycles((player->vel_x == 0) ? 22 : 20);
		if (player->vel_x != 0)
		{
			cycles((player->vel_x >= 0) ? 10 : 8);
			if (player->vel_x < 0)
			{
				push = (uint16_t)(0u - push);
				cycles(4);
			}
		}
	}
	else
	{
		push = (uint16_t)(0u - push);
		cycles((player->vel_x == 0) ? 26 : 24);
		if (player->vel_x != 0)
		{
			cycles((player->vel_x < 0) ? 10 : 8);
			if (player->vel_x >= 0)
			{
				push = (uint16_t)(0u - push);
				cycles(14);
			}
		}
	}
	return push;
}

/* The air Tatsumaki's start: rising, and from 0x50 up, it falls slower (0x20); falling, no push, else its
   push by its strength (air_tatsumaki_push); its spins by its strength (speed_select_timer's high byte),
   friction, its voice, its animation (group 0x50) and the opponent's state's step. 'strength_index' the register
   whose high byte the substate keeps, then the strength (the original's D0). 'anim_record' the animation record
   the advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's
   A4). Hands back the animation group, as opponent_block_check leaves it (the original's D1). */
uint32_t ryu::air_tatsumaki_start(uint16_t strength_index, uint32_t &loader_facing, uint32_t &cleared, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	player->ryu.tatsumaki_frames = 0u;
	player->ryu.tatsumaki_descending = 0u;
	cycles(player->vel_y < 0 ? 70 : 68);
	if (player->vel_y >= 0)
	{
		cycles(((uint16_t)player->pos_y < 0x50u) ? 26 : 24);
		if ((uint16_t)player->pos_y >= 0x50u)
		{
			player->accel_y = 0x20;
			cycles(16);
		}
	}
	uint32_t push = 0u;
	cycles(player->vel_y < 0 ? 26 : 24);
	if (player->vel_y >= 0)
	{
		strength_index = player->ryu.tatsumaki_strength;
		push = ryu(player).air_tatsumaki_push(TABLE16(ryu_tatsumaki_start_data, strength_index));
	}
	player->vel_x += push;
	const uint16_t strength = (uint16_t)((strength_index & ~0xFFu) | player->ryu.tatsumaki_strength);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)strength >> 1 & 0xFFu) << 8u);
	cycles(70);
	apply_friction(player);
	cycles(18);
	ryu(player).tatsumaki_voice(strength, anim_loader, loader_facing, cleared);
	uint32_t anim_index = (uint8_t)((player->ryu.tatsumaki_strength >> 1) + 5u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	uint32_t group_word = anim_group;
	p_player = player;
	opponent_block_check(group_word, loader_facing, cleared, anim_loader, anim_record, p_player);
	return group_word;
}

/* An air Tatsumaki's spin until it lands: on the floor (floor_clamp), it lands (the throw lockout at
   random, animation 9 of group 0x50, its sound); else it animates, and at each animation's end its spin's
   sound, and with its spins counted out ('spins_left', speed_select_timer's high byte, below 0) it
   descends (falling at 0x50, animation 8); the frames counted. The air Tatsumaki's and the CPU's (the
   original's two copies, but for their fields: 'descending', 'frames'). 'frame_word' the floor gap, the sound's
   first word, the animation group, then the frame word (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::air_tatsumaki_spin(uint8_t &descending, uint8_t &frames, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			uint32_t rng_taps = 0;
			bool zero = false;
			const uint32_t random = rng(rng_taps, zero);
			player->throw_lockout = throw_lockout_frames[random & 0xFu];
			frame_word = 0x50u;
			uint32_t anim_index = 9u;
			bool negative = false;
			cycles(68);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((descending != 0u) ? 22 : 20);
	if (descending == 0u)
	{
		cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
		if ((int16_t)player->anim_frame < 0)
		{
			frame_word = 0x1040048u;
			cycles(30);
			sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
			const uint8_t spins_left = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins_left & 0xFFu) << 8u);
			cycles((int8_t)spins_left >= 0 ? 26 : 24);
			if ((int8_t)spins_left < 0)
			{
				player->accel_y = 0x50;
				descending = 1u;
				uint32_t anim_index = 8u;
				bool negative = false;
				frame_word = 0x50u;
				cycles(50);
				set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				return;
			}
		}
	}
	frames++;
	cycles(32);
}

/* The air Tatsumaki's recovery: its sound while it spun fewer than 0x1A frames; animates, back to neutral
   at the animation's end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). */
void ryu::air_tatsumaki_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)p_player->ryu.tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)p_player->ryu.tatsumaki_frames < 0x1A)
	{
		cycles(18);
		sound_req_by_player_index(p_player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's start from the ground: its voice, its spins by its strength (speed_select_timer's high
   byte: half the strength, 2 more but for the light one), its push forward by its strength (the table),
   its jump (0x400 up, falling at 0x60, in the air) and its animation (0 of group 0x50). 'anim_group' the voice's
   strength, then the animation group (the original's D1). 'third' the sound request's third longword, left at the
   voice's (the original's D3). 'anim_loader' the animation loader entry, the caller's pointer kept across the voice
   (the original's A4). */
void ryu::tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	tatsumaki_voice(anim_group, anim_loader, loader_facing, third);
	const uint8_t strength = my.tatsumaki_strength;
	uint8_t spins = strength >> 1;
	cycles((strength == STRENGTH_LIGHT) ? 46 : 44);
	if (strength != STRENGTH_LIGHT)
	{
		spins += 2u;
		cycles(4);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins & 0xFFu) << 8u);
	player->vel_x = ryu_tatsumaki_start_b_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 76 : 74);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x400;
	player->accel_y = 0x60;
	player->pos_y_frac = 0u;
	player->air_state = 1u;
	uint32_t anim_index = 0u;
	bool negative = false;
	anim_group = 0x50u;
	cycles(82);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Tatsumaki's rise: moving until it falls (its y speed negative), then the spin's animation (2 further
   by its strength, group 0x50). 'frame_word' the frame word the animation advance leaves, or the spin's animation
   group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void ryu::tatsumaki_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	move_integrate_a9_cf0();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 2u);
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0x50u;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Tatsumaki's spin: at each animation's end its spin's sound, and with its spins counted out (below
   0) it moves on (animation 1 of group 0x50); else moves forward (its x speed, no y) and animates. A copy
   of Ken's (ken::tatsumaki_spin, his and the CPU's; the same C, at its own addresses). 'frame_word' the frame
   word the animation advance leaves, the sound's first word on the way (the original's D1). 'loader_facing' the
   facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed
   back (the original's A4). */
void ryu::tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		frame_word = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		const uint8_t spins_left = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins_left & 0xFFu) << 8u);
		cycles((int8_t)spins_left >= 0 ? 26 : 24);
		if ((int8_t)spins_left < 0)
		{
			player->substate += 2u;
			uint32_t anim_index = 1u;
			bool negative = false;
			frame_word = 0x50u;
			cycles(34);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(74);
	anim::advance(player, frame_word, anim_record);
}

/* The Tatsumaki's landing: moving until it is on the floor (floor_clamp), animating; there, on the
   ground, the throw lockout at random, and back to neutral. 'frame_word' the floor gap, the random taps, then the
   frame word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared for the
   return to neutral (the original's D2). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void ryu::tatsumaki_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	ryu(player).move_integrate_a9_cf0();
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(54);
	loader_facing = 0u;
	p_player = player;
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's voice: sound 0x62 (0x138 for player 2), panned by his facing, between a save and a
   restore of the sound registers. 'strength' the sound request's first word, saved (the original's D1).
   'kept_pointer' the caller's pointer, saved (the original's A4). 'sound_third' the sound request's third longword,
   left at the voice's (the original's D3). */
void ryu::tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &sound_pan, uint32_t &sound_third)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	sound_req_save(strength, sound_pan, sound_third, 0u, kept_pointer);
	const uint32_t third = 0x180004Cu;
	voice_post(0x62u, 0x138u, third, kept_pointer);
	cycles(10);
	sound_third = third;
	sound_request_restore(ignored, sound_pan, sound_third, ignored_2, ignored_3);
}

/* His win pose (char_dispatch_g_substate5 row 0) by its state variant (the table at 0x080ADC): its start,
   then its animation (anim::advance_keep_frame_word, of which the original has a copy here). 'state_index' the
   register whose high byte the table index keeps (the original's D0). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves (the original's D2). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void ryu::win_pose(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t state_variant = (uint16_t)((state_index & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, ryu_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case WIN_POSE_START:
		win_pose_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case WIN_POSE_ANIMATE:
		anim::advance_keep_frame_word(player, frame_word, anim_record);
		return;
	default:
		invalid_jump(ryu_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* One of his two win poses at random: animation 1 where the bit of 'mask' a random number picks is set,
   else 0. */
uint32_t ryu::win_pose_pick(uint32_t mask)
{
	uint32_t rng_taps = 0;
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) != 0u)
	{
		cycles(4);
		return 1u;
	}
	return 0u;
}

/* The win pose's start, once the slowdown is over: the knockdown latched, facing as latched, the win pose
   begun, and its animation (group 0x52) at random by a mask of the rounds won (0x1082 for his first, else
   0xEF7D); in the linked game by 0x5555, or the second where linked_pose_forced. 'anim_group' the animation group
   handed to set_animation (the original's D1). 'pose_mask' the win poses' mask, then the facing byte the animation
   loader leaves (the original's D2). */
void ryu::win_pose_start(uint32_t &anim_group, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((slowdown != 0u) ? 22 : 20);
	if (slowdown != 0u)
	{
		cycles(16);
		return;
	}
	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	player->facing = player->facing_latch;
	win_pose_begun = 1u;
	set_low_word(pose_mask, 0x5555u);
	uint32_t anim_index = 0u;
	cycles((net_link_active == 0u) ? 98 : 96);
	if (net_link_active == 0u)
	{
		set_low_word(pose_mask, 0x1082u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEF7Du);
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
	anim_group = 0x52u;
	bool negative = false;
	cycles(14);
	set_animation(player, anim_index, anim_group, pose_mask, anim_record, anim_loader, negative);
}

/* A special move's recovery time (speed_select_timer's high byte) by its strength (action_anim_sel) from
   its table: the Hadouken's (0x0981A2), the Shakunetsu Hadouken's or the Shinku Hadouken's. Hands back the
   table's address (the original's A0). */
uint32_t ryu::special_param_pick(uint8_t special_id)
{
	const uint16_t index = player->action_anim_sel >> 1;
	uint32_t table = ryu_special_param_pick_data_2_ADDRESS;
	cycles(special_id != SHAKUNETSU_HADOUKEN ? 50 : 48);
	if (special_id == SHAKUNETSU_HADOUKEN)
	{
		table = ryu_special_param_pick_data_3_ADDRESS;
		cycles(8);
	}
	cycles(special_id != SHINKU_HADOUKEN ? 18 : 16);
	if (special_id == SHINKU_HADOUKEN)
	{
		table = ryu_special_param_pick_data_4_ADDRESS;
		cycles(8);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((DATA8(table + index) & 0xFFu) << 8u);
	cycles(38);
	return table;
}

/* The CPU's Ryu's moves (0x0A9252-0x0A99F2, the only code the region 0x0A067E-0x0A9A04 runs): while the hit
   freeze lasts it counts it down, a hit landed; else ryu_cpu_attack. */
void ryu::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		ryu_cpu_attack(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	p_player->hitfreeze_counter--;
	p_player->ryu.hit_landed = 1u;
	cycles(48);
}

/* The CPU's light punch (entry 0 of ryu_cpu_stand_punch's table at 0x0A9298) by its substate (its
   table): its start (cpu_light_punch_start, of which the original has a copy here), then
   ryu_cpu_normal_animate. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'third' the sound request's third longword (the original's D3). 'overlap_flag' the push
   overlap flag the CPU helpers leave (the original's D4). */
void ryu::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_punch_start(p_player, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium punch (entry 2 of ryu_cpu_stand_punch's table) by its substate (the table at
   0x0A9314): its start, ryu_cpu_normal_animate, the throw (the turn, the hit, the flip back), the dash
   punch (its dash, the punch, the slowing, the end). The original has copies of player_turn_flip_start
   and friction_heading_advance here. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the original's D4). */
void ryu::cpu_punch_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_punch_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ryu(p_player).cpu_punch_medium_start(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		player_methods(p_player).ryu_cpu_throw_hit(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		player_flip_and_pick(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_DASH_START:
		ryu(p_player).cpu_dash();
		return;
	case CPU_DASH_PUNCH:
		anim::advance_step_at_frame_nonzero(p_player, frame_word, anim_record);
		return;
	case CPU_DASH_SLOW:
		friction_heading_advance(p_player);
		return;
	case CPU_DASH_END:
	case 20:    /* (the word past the table's end, its code's, leads here too) */
		cpu_dash_end(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_punch_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A CPU normal's step by the distance: 'near_step', the next one at 'range' or more from the opponent. */
void ryu::cpu_step_by_gap(uint8_t near_step, uint16_t range)
{
	player->substate += 2u;
	player->action_step = near_step;
	cycles((player->x_gap < range) ? 58 : 56);
	if (player->x_gap >= range)
	{
		player->action_step = near_step + 1u;
		cycles(16);
	}
}

/* A CPU normal's animation (group 'anim_group') at its step, with its sound (variant 1). 'sound_id' the animation
   group, then the sound request's first word kept across it (the original's D1). 'third' the sound request's third
   longword (the original's D3). Hands back the animation loader entry (the original's A4). */
uint32_t ryu::cpu_normal_animate(uint16_t anim_group, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	set_low_word(sound_id, anim_group);
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, sound_id, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, sound_id, loader_facing, third, anim_loader);
	return anim_loader;
}

/* A CPU medium or heavy normal's start: unless it tries a throw, its step by the distance ('near_step',
   the next from 'range') and its animation; trying one, the throw where throw_attempt_grounded makes one
   (STEP_THROW, turned: player_turn_flip_start), else the dash punch (step 'dash_step', CPU_DASH_START) or, with
   none (0), as without the try. The medium and heavy punch's and the heavy kick's (the original's three
   copies, but for their numbers). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the
   way (the original's D2). 'anim_record' the animation record set_animation leaves (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::cpu_normal_start(uint8_t near_step, uint16_t range, uint8_t dash_step, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		cpu_step_by_gap(near_step, range);
		anim_loader = cpu_normal_animate(0x40u, sound_id, loader_facing, third, anim_record);
		return;
	}
	uint32_t throw_move = 0u;
	bool no_throw = false;
	cycles(22);
	throw_attempt_grounded(throw_move, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 8);
	if (!no_throw)
	{
		player->substate = CPU_THROW_TURN;
		player->action_step = STEP_THROW;
		cycles(42);
		anim_loader = player_turn_flip_start(player, sound_id, loader_facing, anim_record);
		return;
	}
	if (dash_step == 0u)
	{
		cpu_step_by_gap(near_step, range);
		anim_loader = cpu_normal_animate(0x40u, sound_id, loader_facing, third, anim_record);
		return;
	}
	player->substate = CPU_DASH_START;
	player->action_step = dash_step;
	cycles(42);
	anim_loader = cpu_normal_animate(0x40u, sound_id, loader_facing, third, anim_record);
}

/* The CPU's medium punch's start: steps 2 and 3 by 0x1F, the dash punch the forward medium punch's step.
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record set_animation leaves (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ryu::cpu_punch_medium_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cpu_normal_start(2u, 0x1Fu, STEP_FORWARD_MEDIUM_PUNCH, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader);
}

/* The dash punch's dash: 0x600 forward slowing by 0xC0 for the medium punch's step (0x780 for the heavy's), no
   y motion. */
void ryu::cpu_dash(void)
{
	player->substate += 2u;
	player->vel_x = 0x600;
	player->accel_x = 0xC0;
	cycles((player->action_step == STEP_FORWARD_MEDIUM_PUNCH) ? 74 : 72);
	if (player->action_step != STEP_FORWARD_MEDIUM_PUNCH)
	{
		player->vel_x = 0x780;
		player->accel_x = 0xC0;
		cycles(32);
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->vel_y = 0;
	player->accel_y = 0;
	cycles(48);
}

/* The dash punch's end: animates, and at the animation's end lets the CPU pick a neutral action for Ryu
   (player_neutral_anim_step's, with cpu_neutral_pick_ryu and its own charges). 'loader_facing' the facing byte the
   animation loader leaves, cleared for the neutral pick (the original's D2). */
void ryu::cpu_dash_end(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		loader_facing = 0u;
		cpu_neutral_pick_ryu(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The CPU's heavy punch (entry 4 of ryu_cpu_stand_punch's table) by its substate (the table at
   0x0A9476): as the medium punch, with its own start. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the
   original's D4). */
void ryu::cpu_punch_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ryu(p_player).cpu_punch_heavy_start(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		player_methods(p_player).ryu_cpu_throw_hit(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		player_flip_and_pick(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_DASH_START:
		ryu(p_player).cpu_dash();
		return;
	case CPU_DASH_PUNCH:
		anim::advance_step_at_frame_nonzero(p_player, frame_word, anim_record);
		return;
	case CPU_DASH_SLOW:
		friction_heading_advance(p_player);
		return;
	case CPU_DASH_END:
		cpu_dash_end(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_punch_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's heavy punch's start: steps 4 and 5 by 0x29, the dash punch the forward heavy punch's step.
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record set_animation leaves (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ryu::cpu_punch_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cpu_normal_start(4u, 0x29u, STEP_FORWARD_HEAVY_PUNCH, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader);
}

/* The CPU's light kick (entry 0 of ryu_cpu_stand_kick's table at 0x0A94EA) by its substate (its
   table): its start (cpu_light_kick_start), then ryu_cpu_normal_animate. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third longword (the
   original's D3). 'overlap_flag' the push overlap flag the CPU helpers leave (the original's D4). */
void ryu::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_kick_start(p_player, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium kick (entry 2 of ryu_cpu_stand_kick's table) by its substate (the table at
   0x0A9534): its start, ryu_cpu_normal_animate, the throw, and the leaping kick (its leap, the kick, its
   hit, the landing, the turn back). The original has a copy of player_flip_and_pick here (CPU_LEAP_TURN).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'damage' the hit's damage, the push overlap flag the CPU helpers leave (the original's D4). 'anim_record' the
   animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back
   (the original's A4). */
void ryu::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ryu(p_player).cpu_kick_medium_start(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		player_methods(p_player).ryu_cpu_throw_hit(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
	case CPU_LEAP_TURN:
		player_flip_and_pick(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case CPU_LEAP_START:
		ryu(p_player).cpu_leap(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_LEAP_KICK:
		anim::advance_step_at_frame_zero(p_player, frame_word, anim_record);
		return;
	case CPU_LEAP_HIT:
		ryu(p_player).cpu_leap_hit(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_LEAP_LAND:
		ryu(p_player).cpu_leap_land(frame_word, anim_record, anim_loader);
		return;
	default:
		invalid_jump(ryu_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium kick's start: unless it tries a throw, step 2, step 3 at any gap, animation group 0x42; trying
   one, the throw where throw_attempt_grounded makes one (STEP_THROW, turned), else as without the try.
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record set_animation leaves (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ryu::cpu_kick_medium_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 1u;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->substate = CPU_THROW_TURN;
			player->action_step = STEP_THROW;
			cycles(42);
			anim_loader = player_turn_flip_start(player, sound_id, loader_facing, anim_record);
			return;
		}
	}
	player->substate += 2u;
	player->action_step = 2u;
	cycles((player->x_gap == 0u) ? 54 : 52);
	if (player->x_gap != 0u)
	{
		player->action_step = 3u;
		cycles(16);
	}
	anim_loader = cpu_normal_animate(0x42u, sound_id, loader_facing, third, anim_record);
}

/* The leaping kick's leap: turned (from facing_saved), 0x480 forward and 0x200 up, falling at 0x20, its
   animation (group 0x42). 'anim_group' the animation group handed to set_animation (the original's D1). */
void ryu::cpu_leap(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->facing = player->facing_saved;
	player->facing ^= 1u;
	player->vel_x = 0x480;
	player->accel_x = 0;
	cycles((player->facing == FACING_LEFT) ? 110 : 108);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x200;
	player->accel_y = 0x20;
	uint32_t anim_index = player->action_step;
	bool negative = false;
	anim_group = 0x42u;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The leaping kick's hit: moving, and falling to the floor; at an animation frame whose low byte is
   negative its sound (the frame's low byte cleared), at another set one the hit on the opponent
   (hit_apply, reaction 0xD toward him); animates. 'frame_word' the floor gap, the sound's first word, the attacker's
   facing, then the frame word (the original's D1). 'loader_facing' the sound pan, then the hit class (the original's
   D2). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   advance goes on to (the original's A0). */
void ryu::cpu_leap_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(18);
	move_integrate_a9_cf0();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool zero = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, zero);
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(((int8_t)frame < 0) ? 10 : 8);
	if ((int8_t)frame < 0)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x13E0068u;
		set_low_word(third, 0x80u);
		cycles(54);
		sound_req_object_panned(address_of(player), frame_word, loader_facing, third, effect_object);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	loader_facing = 0xDu;
	cycles(62);
	hit_apply(0u, frame_word, loader_facing, damage, anim_record, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The leaping kick's landing: moving, and falling until it is on the floor (floor_clamp), then moves on
   with an object 0x36 (camera_shake_spawn_8_frames). 'floor_gap' the ground gap floor_clamp hands back, in its low word
   (the original's D1). 'free_list_top' the camera shake pool's new stack pointer (the original's A0). 'shake_object'
   the camera shake object spawned (the original's A4). */
void ryu::cpu_leap_land(uint32_t &floor_gap, uint32_t &free_list_top, uint32_t &shake_object)
{
	uint32_t ground_gap = floor_gap;

	cycles(18);
	move_integrate_a9_cf0();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool in_air = false;
		cycles(18);
		floor_clamp(player, ignored, ground_gap, in_air);
		cycles(in_air ? 10 : 8);
		if (!in_air)
		{
			player->substate += 2u;
			cycles(36);
			camera_shake_spawn_8_frames(free_list_top, shake_object);
		}
	}
	cycles(16);
	set_low_word(floor_gap, ground_gap);
}

/* The CPU's heavy kick (entry 4 of ryu_cpu_stand_kick's table) by its substate (the table at
   0x0A9660): as the medium kick, with its own start. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ryu(p_player).cpu_kick_heavy_start(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		player_methods(p_player).ryu_cpu_throw_hit(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
	case CPU_LEAP_TURN:
		player_flip_and_pick(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case CPU_LEAP_START:
		ryu(p_player).cpu_leap(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_LEAP_KICK:
		anim::advance_step_at_frame_zero(p_player, frame_word, anim_record);
		return;
	case CPU_LEAP_HIT:
		ryu(p_player).cpu_leap_hit(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case CPU_LEAP_LAND:
		ryu(p_player).cpu_leap_land(frame_word, anim_record, anim_loader);
		return;
	default:
		invalid_jump(ryu_cpu_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's heavy kick's start: steps 4 and 5 by 0x29, and no dash. 'loader_facing' the facing byte the animation
   loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record set_animation
   leaves (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ryu::cpu_kick_heavy_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cpu_normal_start(4u, 0x29u, 0u, sound_id, loader_facing, third, throw_reach, anim_record, anim_loader);
}

/* The CPU's crouching normal's start (entry 0 of ryu_cpu_crouch's table at 0x0A96C8): its step half
   its strength, with its sound, its animation (group 0x44, 0x46 for a kick), and animates. 'frame_word' the step,
   the sound request's first word, then the frame word the advance leaves (the original's D1). 'third' the sound
   request's third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void ryu::cpu_crouch_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	set_low_byte(frame_word, player->action_anim_sel >> 1);
	player->action_step = frame_word;
	cycles(74);
	sound_req_variant((uint8_t)frame_word, player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x44u;
	cycles((player->action_phase == 0u) ? 26 : 24);
	if (player->action_phase != 0u)
	{
		anim_group = 0x46u;
		cycles(4);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	frame_word = anim_group;
	anim::advance(player, frame_word, anim_record);
}

/* The CPU's Tatsumaki's start (entry 0 of ryu_cpu_air_tatsumaki's table at 0x0A9AAA): 6 into the super
   meter, then as the air Tatsumaki's start (rising from 0x50 up it falls slower, 0x30; its push, spins
   and animation by action_anim_sel, its table's; ryu_tatsumaki_voice for its voice). 'third' the sound
   request's third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, the caller's pointer kept across the voice (the
   original's A4). Hands back the animation group, as opponent_block_check leaves it (the original's D1). */
uint32_t ryu::cpu_tatsumaki_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	cycles(38);
	player_methods(player).super_meter_add(6u);
	player->ryu.cpu_tatsumaki_frames = 0u;
	player->ryu.cpu_tatsumaki_descending = 0u;
	cycles(player->vel_y < 0 ? 54 : 52);
	if (player->vel_y >= 0)
	{
		cycles(((uint16_t)player->pos_y < 0x50u) ? 26 : 24);
		if ((uint16_t)player->pos_y >= 0x50u)
		{
			player->accel_y = 0x30;
			cycles(16);
		}
	}
	uint32_t push = 0u;
	cycles(player->vel_y < 0 ? 26 : 24);
	if (player->vel_y >= 0)
	{
		const uint16_t action_anim_sel = player->action_anim_sel;
		push = ryu(player).air_tatsumaki_push(TABLE16(stand_action_phase_6_start_data, action_anim_sel));
	}
	player->vel_x += push;
	const uint16_t strength = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((strength >> 1 & 0xFFu) << 8u);
	cycles(82);
	apply_friction(player);
	cycles(18);
	player_methods(player).ryu_tatsumaki_voice(strength, anim_loader, loader_facing, third);
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 5u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	uint32_t group_word = anim_group;
	p_player = player;
	opponent_block_check(group_word, loader_facing, third, anim_loader, anim_record, p_player);
	return group_word;
}

/* The CPU's Tatsumaki's recovery: its sound while it spun fewer than 0x1A frames; animates, and at the
   animation's end, its defence and special cleared, lets the CPU pick a neutral action. 'loader_facing' the facing
   byte the animation loader leaves, cleared for the neutral pick (the original's D2). */
void ryu::cpu_tatsumaki_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((int8_t)player->ryu.cpu_tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)player->ryu.cpu_tatsumaki_frames < 0x1A)
	{
		cycles(18);
		sound_req_by_player_index(player, frame_slot, loader_facing, push_scratch, kept_pointer);
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		p_player = player;
		return;
	}
	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(42);
	p_player = player;
	cpu_neutral_pick_ryu(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, kept_pointer, p_player);
}
