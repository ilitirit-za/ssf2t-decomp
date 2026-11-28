/**
 *    Name:        characters/old/old_ryu_ken.cpp
 *    Description: the old Ryu's and the old Ken's (the earlier versions' roster) attack starts, the driver
 *                 of their commands, their reversals and the picks of their standing normals (the rest of
 *                 their code: characters/old/old_ryu.cpp)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The I bank's attack start (as ryu::input_edge_i): on an attack button's edge, a standing normal by the
   action phase (stand_punch for a punch, stand_kick for a kick), counted in attacks_started. p_zero set
   where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch
   entry (the original's D1). */
void old_ryu_ken::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, old_ryu_ken_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(old_ryu_ken_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start, a copy of ryu::input_edge_j (the same C, at its own addresses): on an attack
   button's edge, a crouching normal, its step half its strength, with its sound; a light one may be
   repeated on its button (LIGHT_PUNCH, LIGHT_KICK: old_ryu::normal_plain_animate). p_zero set where there
   was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound's first word (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound
   request (the original's A4). */
void old_ryu_ken::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
		my.attack_button_low = LIGHT_PUNCH;
		cycles((player->action_phase == ATTACK_PUNCH) ? 54 : 52);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button_high = LIGHT_KICK >> 8;
			my.attack_button_low = 0u;
			cycles(16);
		}
	}
	/* (the strength into the low byte of what attack_edge_decode left in D0, the word halved) */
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

/* The K bank's attack start (as ryu::input_edge_k, with its own charges): on an attack button's edge, a
   jumping normal: its step the strength (the next one for a jump with a way), animation 0x48 (0x4A for a
   kick), and its sound. p_zero set where there was no edge, else clear; p_negative clear.
   'picked_strength' the attack's picked strength, then the animation group and the sound's first word (the
   original's D1). 'loader_facing' the animation loader's facing word, the sound's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader entry, the sound request's kept pointer (the original's
   A4). */
void old_ryu_ken::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	set_low_word(picked_strength, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(picked_strength, 0x4Au);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, picked_strength, loader_facing, anim_record, anim_loader, p_negative);
	/* (the sound's variant: the strength into the low byte of what set_animation left, the word halved) */
	const uint8_t sound_variant = (uint8_t)((uint16_t)((anim_index & ~0xFFu) | player->action_anim_sel) >> 1);
	cycles(38);
	sound_req_variant(sound_variant, player, picked_strength, loader_facing, third, anim_loader);
	attacks_started++;
	cycles(44);
	p_negative = false;
}

/* Runs the commands of their special moves every frame (as ryu::motion_driver), the reversal latch
   cleared first: the Tatsumaki's, the Shoryuken's, the Shakunetsu Hadouken's (the old Ryu's only), each a
   machine of its own (in struct old_ryu), and then the Hadouken's, whose machine the original has at the
   driver's end. 'motion_word' the motion word the last motion leaves, then the Hadouken's step's table entry
   and what its step leaves, handed back (the original's D1). */
uint32_t old_ryu_ken::motion_driver(uint32_t motion_word)
{
	old_ryu ryu(player);

	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = ryu.tatsumaki_motion(motion_word);
	cycles(18);
	motion_word = ryu.shoryuken_motion(motion_word);
	cycles((player->character != CHAR_RYU) ? 22 : 24);
	if (player->character == CHAR_RYU)
	{
		cycles(18);
		motion_word = ryu.shakunetsu_hadouken_motion(motion_word);
		cycles(10);
	}
	/* the Hadouken's command (down, down-forward, forward, then a punch) */
	const uint8_t step = my.hadouken_motion_step;
	uint32_t buttons = 0;
	set_low_word(motion_word, old_ryu_ken_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		ryu.motion_direction(ryu.my.hadouken_motion_step, ryu.my.hadouken_motion_window, old_ryu::DOWN, old_ryu_motion_windows, true, motion_word);
		return motion_word;
	case 2:
		ryu.motion_direction(ryu.my.hadouken_motion_step, ryu.my.hadouken_motion_window, old_ryu::DOWN_FORWARD, old_ryu_motion_windows, false, motion_word);
		return motion_word;
	case 4:    /* forward, and a punch */
		if (!ryu.motion_direction_button(ryu.my.hadouken_motion_step, ryu.my.hadouken_motion_window, old_ryu::FORWARD, old_ryu::PUNCHES, motion_word, buttons))
			return motion_word;
		return ryu.hadouken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!ryu.motion_button(ryu.my.hadouken_motion_step, ryu.my.hadouken_motion_window, old_ryu::PUNCHES, 24u, motion_word, buttons))
			return motion_word;
		return ryu.hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(old_ryu_ken_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* A reversal (char_dispatch_e_reversal_entry; as ryu::reversal_entry_e): the special move a command
   published (reversal_id, at reversal_strength), where action_hold_plain releases the current action, goes
   ahead as the command would have made it. p_zero clear where it went ahead, else set. 'committed' 1 once
   the move is committed, 0 when none went ahead (the original's D0). 'scratch' the hold test's answer, then
   the special's jump offset (the original's D1). 'strength_table' left at the computer strength table by the
   difficulty event (the original's A0). */
void old_ryu_ken::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	cycles(18);
	scratch = action_hold_plain(released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	old_ryu ryu(player);
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	scratch = old_ryu_ken_reversal_entry_e_table[special_id / 2u];
	cycles(64);
	switch (special_id)
	{
	case old_ryu::HADOUKEN:
		my.hadouken_strength = player->reversal_strength;
		cycles(20);
		ryu.special_commit(ryu.my.hadouken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case old_ryu::TATSUMAKI:
		my.tatsumaki_strength = player->reversal_strength;
		my.tatsumaki_in_air = 0u;
		cycles(36);
		ryu.special_commit(ryu.my.tatsumaki_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case old_ryu::SHORYUKEN:
		my.shoryuken_strength = player->reversal_strength;
		cycles(20);
		ryu.special_commit(ryu.my.shoryuken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case old_ryu::SHAKUNETSU_HADOUKEN:
		my.shakunetsu_hadouken_strength = player->reversal_strength;
		cycles(20);
		ryu.special_commit(ryu.my.shakunetsu_hadouken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	default:
		invalid_jump(old_ryu_ken_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* A standing punch, by its strength (action_anim_sel). 'sound_id' the strength's dispatch entry, then the
   sound request's first word, kept across it (the original's D1). 'curr_input' the stick and buttons as
   input_edge_i read them. */
void old_ryu_ken::stand_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;

	set_low_word(sound_id, old_ryu_ken_stand_punch_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_punch_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:    /* steps 3 and 2 by 0x1F */
		stand_normal_pick(curr_input, MEDIUM_PUNCH, 3u, 0x1Fu, 0u, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:     /* steps 5 and 4 by 0x29 */
		stand_normal_pick(curr_input, HEAVY_PUNCH, 5u, 0x29u, 0u, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_ryu_ken_stand_punch_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The light standing punch, a copy of ken::action_anim_sel_ken_a_light (the same C, at its own
   addresses): step 1, step 0 nearer than 0x19 (and then not to be repeated), with its sound; repeated on the
   light punch from 0x19 on. 'sound_id' the sound request's first word, kept across it (the original's D1).
   'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the
   original's A4). */
void old_ryu_ken::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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
   ('other_when_far') or else below it; with its sound (as ken::normal_step_by_gap). 'sound_id' the sound
   request's first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across
   it (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the
   caller's pointer kept across the sound request (the original's A4). */
void old_ryu_ken::normal_step_by_gap(uint8_t first, uint8_t other, uint16_t range, bool other_when_far, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The medium and heavy standing punches and the heavy standing kick (the original's three copies, but for
   their numbers; as ken::punch_normal_pick): its button noted ('button'); with left or right held
   (curr_input bits 0 and 1), a throw ('throw_kind': 0 a punch's, 1 a kick's) where throw_attempt_grounded
   makes one (step STEP_THROW); otherwise step 'far_step', the one before it nearer than 'range', with its
   sound ('sound_variant'). 'curr_input' the stick and buttons as input_edge_i read them. */
void old_ryu_ken::stand_normal_pick(uint8_t curr_input, uint16_t button, uint8_t far_step, uint16_t range, uint32_t throw_kind, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = button >> 8;
	my.attack_button_low = button;
	my.far_action_step = far_step;
	my.far_range_high = 0u;
	my.far_range_low = range;
	const uint16_t way = curr_input & 3u;
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = throw_kind;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = old_ryu::STEP_THROW;
			cycles(32);
			return;
		}
	}
	normal_step_by_gap(far_step, far_step - 1u, range, false, sound_variant, sound_id, sound_pan, third, kept_pointer);
}

/* A standing kick, by its strength (action_anim_sel). 'sound_id' the strength's dispatch entry, then the
   sound request's first word, kept across it (the original's D1). 'curr_input' the stick and buttons as
   input_edge_i read them. */
void old_ryu_ken::stand_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;

	set_low_word(sound_id, old_ryu_ken_stand_kick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_kick_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		stand_kick_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:     /* steps 5 and 4 by 0x28 */
		stand_normal_pick(curr_input, HEAVY_KICK, 5u, 0x28u, 1u, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(old_ryu_ken_stand_kick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The light standing kick, a copy of ken::action_anim_sel_ken_b_light (the same C, at its own addresses):
   step 0, step 1 unless the gap is 0, with its sound; repeated on the light kick at any gap. 'sound_id' the
   sound request's first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept
   across it (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void old_ryu_ken::stand_kick_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The medium standing kick: with left or right held (curr_input bits 0 and 1), a kick's throw where
   throw_attempt_grounded makes one (step STEP_THROW); otherwise step 2, step 3 unless the gap is 0, with its
   sound. 'curr_input' the stick and buttons as input_edge_i read them. */
void old_ryu_ken::stand_kick_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = MEDIUM_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 3u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	const uint16_t way = curr_input & 3u;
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
			player->action_step = old_ryu::STEP_THROW;
			cycles(32);
			return;
		}
	}
	normal_step_by_gap(2u, 3u, 1u, true, 1u, sound_id, sound_pan, third, kept_pointer);    /* (a gap of 1 or more: not 0) */
}
