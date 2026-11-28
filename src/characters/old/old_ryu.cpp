/**
 *    Name:        characters/old/old_ryu.cpp
 *    Description: the old Ryu's and the old Ken's code (the earlier versions' roster, one module for the
 *                 two): the commands of their special moves (Tatsumaki Senpukyaku, Shoryuken, Hadouken,
 *                 the old Ryu's Shakunetsu Hadouken) and their commits, their normals and throw, and the
 *                 special moves themselves (their attack starts, command driver, reversals and standing
 *                 normals' picks: characters/old/old_ryu_ken.cpp)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* After a fireball, the frames its recovery lasts (speed_select_timer's high byte) by the strength
   (action_anim_sel), from the old Ryu's Hadouken's table, his Shakunetsu Hadouken's (special_id) or the old
   Ken's (the tables at 0x09838E). Hands back the table's address (A0). */
uint32_t old_ryu::special_param_pick(uint8_t special_id)
{
	const uint16_t strength_index = (uint16_t)player->action_anim_sel >> 1;
	uint32_t table = old_ryu_special_param_pick_data_2_ADDRESS;
	cycles(special_id != SHAKUNETSU_HADOUKEN ? 50 : 48);
	if (special_id == SHAKUNETSU_HADOUKEN)
	{
		table = old_ryu_special_param_pick_data_3_ADDRESS;
		cycles(8);
	}
	cycles((player->character == CHAR_RYU) ? 22 : 20);
	if (player->character != CHAR_RYU)
	{
		table = old_ryu_special_param_pick_data_4_ADDRESS;
		cycles(8);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((DATA8(table + strength_index) & 0xFFu) << 8u);
	cycles(38);
	return table;
}

/* A motion's window, counted down at each of its steps after the first: where it runs out (it was 1) the
   motion starts over (its step 0). Hands back true then. 'open_cycles' what the test charges where it goes
   on: 24, 28 at the last step of the Shakunetsu Hadouken. (The original's copies in each step; as
   ryu::motion_window_out.) */
bool old_ryu::motion_window_out(uint8_t &step, uint8_t &window, uint32_t open_cycles)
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

/* A direction step of a motion (as ryu::motion_direction, without the bonus): with the stick at
   'direction' (curr_input_facing's low four bits: BACK, FORWARD, DOWN, DOWN_BACK, DOWN_FORWARD) the motion
   moves on, with a new window from 'windows' at random; on another direction its first step ('first')
   starts over, the others wait (within their window). 'rng_taps' the random number's taps as rng leaves
   them (the Hadouken's keeps them) (the original's D1). */
void old_ryu::motion_direction(uint8_t &step, uint8_t &window, uint8_t direction, const uint8_t *windows, bool first, uint32_t &rng_taps)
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
	cycles(46);
}

/* Whether a motion's button ('button' in D1's low word) is newly pressed (input_edge) or else newly
   released (input_newly_released), the buttons in p_buttons. At the motion's last step ('last') the
   original tests the release the other way (10 cycles where none was released, 8 where one was). As
   ryu::motion_button_in. 'button_word' the motion's button, in its low word (the original's D1). */
bool old_ryu::motion_button_in(uint16_t button, bool last, uint32_t &button_word, uint32_t &p_buttons)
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

/* A motion's last direction with its button (as ryu::motion_direction_button): within its window, the
   stick at 'direction' moves the motion on (a window of 0xC for its last step) and its button, pressed or
   released, completes it now. Hands back true then, with the buttons in p_buttons. 'button_word' the
   motion's button, in its low word (the original's D1). */
bool old_ryu::motion_direction_button(uint8_t &step, uint8_t &window, uint8_t direction, uint16_t button, uint32_t &button_word, uint32_t &p_buttons)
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

/* A motion's last step (as ryu::motion_button): within its window, its button pressed or released
   completes it. Hands back true then, with the buttons in p_buttons. 'open_cycles' as motion_window_out's.
   'button_word' the motion's button, in its low word (the original's D1). */
bool old_ryu::motion_button(uint8_t &step, uint8_t &window, uint16_t button, uint32_t open_cycles, uint32_t &button_word, uint32_t &p_buttons)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	set_low_word(button_word, button);
	cycles(26);
	return motion_button_in(button, true, button_word, p_buttons);
}

/* The strength of the button in 'buttons': light for 'light', medium for 'medium', else heavy (as
   ryu::strength_from_buttons). */
uint32_t old_ryu::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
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

/* A completed command's reversal and its button (the Shoryuken's, the Hadouken's and the Shakunetsu
   Hadouken's; as ryu::reversal_publish_held): notes the strength (p_strength) in 'pending', publishes the
   move as the reversal (reversal_id 'id', unless the reversal latch is set), and hands back whether
   action_hold_plain releases the current action: the move goes ahead then. 'p_strength' the strength, then
   the hold test's answer (the original's D1). */
bool old_ryu::reversal_publish_held(uint8_t &pending, uint8_t id, uint32_t &p_strength)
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

/* Where a completed command's button is not held so (as ryu::reversal_latch_arm): a pending reversal
   (reversal_flag) sets the reversal latch, unless it is set already. */
void old_ryu::reversal_latch_arm(void)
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

/* Commits a special move (as ryu::special_commit, without the super meter): the special-move state, its
   command's motion over ('motion_step'), substate and variant cleared, an attack started (the attack flag,
   attacks_started, the difficulty's event). p_zero clear: the move went ahead. The Tatsumaki's, the
   Shoryuken's, the Hadouken's and the Shakunetsu Hadouken's (the original's four copies). 'committed' 1 once
   the move is committed (the original's D0). 'scratch' a scratch word the difficulty event keeps the low word
   of (the original's D1). 'strength_table' left at the computer strength table by the difficulty event (the
   original's A0). */
void old_ryu::special_commit(uint8_t &motion_step, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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

/* The Tatsumaki Senpukyaku's command (down, down-back, back, then a kick), by its step (the table at
   0x098444), the first of the machines old_ryu_ken::motion_driver runs (reversal id 2). 'motion_word' the
   motion's working word: the step's table entry, then the button tested (the original's D1). */
uint32_t old_ryu::tatsumaki_motion(uint32_t motion_word)
{
	const uint8_t step = my.tatsumaki_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, old_ryu_tatsumaki_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN, old_ryu_button_mash_poll_windows, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN_BACK, old_ryu_button_mash_poll_windows, false, ignored);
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
		invalid_jump(old_ryu_tatsumaki_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Tatsumaki's command completed: its strength by the kick (light, medium, else heavy), soon enough for
   it (the window left at least its table's entry for the strength). In the air (the old Ryu's only from
   0x38 up) it goes ahead where action_hold_mode0_human releases the current action; on the ground it is
   published as the reversal (whether or not the reversal latch is set) and goes ahead where
   action_hold_plain releases it, else a pending reversal sets the reversal latch. Hands back the strength,
   the hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t old_ryu::tatsumaki_strength_pick(uint16_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)old_ryu_tatsumaki_strength_pick_data[strength / 2u];
	cycles((my.tatsumaki_motion_window < needed) ? 36 : 34);
	if (my.tatsumaki_motion_window < needed)
	{
		cycles(16);
		return strength;
	}

	/* the move goes ahead, from the air or the ground (the original's three copies) */
	const auto commit = [&](uint8_t in_air)
	{
		uint32_t committed = 0, strength_table = 0;
		bool zero = false;
		my.tatsumaki_in_air = in_air;
		my.special_id = TATSUMAKI;
		my.tatsumaki_strength = my.tatsumaki_strength_pending;
		cycles(62);
		special_commit(my.tatsumaki_motion_step, committed, strength, strength_table, zero);
	};

	bool released = false;
	my.tatsumaki_strength_pending = strength;
	cycles((player->air_state != 0u) ? 34 : 32);
	if (player->air_state != 0u)
	{
		cycles((player->character != CHAR_RYU) ? 22 : 20);
		if (player->character == CHAR_RYU)
		{
			cycles(((uint16_t)player->pos_y < 0x38u) ? 26 : 24);
			if ((uint16_t)player->pos_y < 0x38u)
			{
				cycles(16);
				return strength;
			}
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

	player->reversal_id = TATSUMAKI;
	player->reversal_strength = strength;
	cycles(46);
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		commit(0u);
		return strength;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return strength;
}

/* The Shoryuken's command (forward, down, down-forward, then a punch), by its step (the table at 0x0985CA;
   reversal id 4). 'motion_word' the motion's working word: the step's table entry, then the button tested
   (the original's D1). */
uint32_t old_ryu::shoryuken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shoryuken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, old_ryu_shoryuken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, FORWARD, old_ryu_dir_seq_poll_windows, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, DOWN, old_ryu_dir_seq_poll_windows, false, ignored);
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
		invalid_jump(old_ryu_shoryuken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shoryuken's command completed: its strength by the punch (light, medium, else heavy), soon enough for
   it; published as the reversal, it goes ahead where action_hold_plain releases the current action, else
   the reversal latch is armed. Hands back the strength, the hold test's answer, or the scratch word the
   difficulty event leaves (the original's D1). */
uint32_t old_ryu::shoryuken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_ryu_shoryuken_strength_pick_data[strength / 2u];
	cycles((my.shoryuken_motion_window < needed) ? 36 : 34);
	if (my.shoryuken_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	if (!reversal_publish_held(my.shoryuken_strength_pending, SHORYUKEN, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHORYUKEN;
	my.shoryuken_strength = my.shoryuken_strength_pending;
	cycles(46);
	special_commit(my.shoryuken_motion_step, committed, strength, strength_table, zero);
	return strength;
}

/* The Hadouken's command completed (its machine is old_ryu_ken::motion_driver's end): its strength by the
   punch (light, medium, else heavy), soon enough for it and with none of his projectiles out; published as
   the reversal, it goes ahead where action_hold_plain releases the current action, else the reversal latch
   is armed. Hands back the strength, the hold test's answer, or the scratch word the difficulty event
   leaves (the original's D1). */
uint32_t old_ryu::hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_ryu_hadouken_strength_pick_data[strength / 2u];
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
	if (!reversal_publish_held(my.hadouken_strength_pending, HADOUKEN, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = HADOUKEN;
	my.hadouken_strength = my.hadouken_strength_pending;
	cycles(46);
	special_commit(my.hadouken_motion_step, committed, strength, strength_table, zero);
	return strength;
}

/* The old Ryu's Shakunetsu Hadouken's command (a half circle from back to forward, then a punch), by its
   step (the table at 0x098880; reversal id 6). Its last step's window test charges 28 cycles where the
   window is left, where the other steps charge 24: as the original has it. 'motion_word' the motion's
   working word: the step's table entry, then the button tested (the original's D1). */
uint32_t old_ryu::shakunetsu_hadouken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shakunetsu_hadouken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, old_ryu_shakunetsu_hadouken_motion_dispatch_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, BACK, old_ryu_shakunetsu_hadouken_motion_windows, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN_BACK, old_ryu_shakunetsu_hadouken_motion_windows, false, ignored);
		return motion_word;
	case 4:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN, old_ryu_shakunetsu_hadouken_motion_windows, false, ignored);
		return motion_word;
	case 6:
		motion_direction(my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, DOWN_FORWARD, old_ryu_shakunetsu_hadouken_motion_windows, false, ignored);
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
		invalid_jump(old_ryu_shakunetsu_hadouken_motion_dispatch_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shakunetsu Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon
   enough for it (old_ryu_tatsumaki_strength_pick_4_data, its table despite the name) and with none of his
   projectiles out; published as the reversal, it goes ahead where action_hold_plain releases the current
   action, else the reversal latch is armed. Hands back the strength, the hold test's answer, or the scratch
   word the difficulty event leaves (the original's D1). */
uint32_t old_ryu::shakunetsu_hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)old_ryu_tatsumaki_strength_pick_4_data[strength / 2u];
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
	if (!reversal_publish_held(my.shakunetsu_hadouken_strength_pending, SHAKUNETSU_HADOUKEN, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHAKUNETSU_HADOUKEN;
	my.shakunetsu_hadouken_strength = my.shakunetsu_hadouken_strength_pending;
	cycles(46);
	special_commit(my.shakunetsu_hadouken_motion_step, committed, strength, strength_table, zero);
	return strength;
}

/* Their normal attack's state (the table at 0x098C7A; as ryu::normal_state, without the jumping entry):
   while the hit freeze lasts, counts it down; otherwise runs the normal by the action mode: standing
   (normal_stand) or crouching (normal_crouch). 'state_index' the register whose high byte the table index
   keeps (the original's D0). 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_ryu::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_ryu_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase (as ryu::normal_stand): a punch (normal_stand_punch), or a kick
   (old_ryu_normal_step, shared). 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the
   original's D4). */
void old_ryu::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_ryu_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		old_ryu_normal_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step: steps 0 to 5 the plain normals, 6 the throw (as
   ryu::normal_stand_punch, without the forward punches). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers
   leave (the original's D4). */
void old_ryu::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_ryu_normal_stand_punch_table[(int16_t)step_x2 / 2]);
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
		invalid_jump(old_ryu_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching normal by its action step (steps 0 to 2; as ryu::normal_crouch): each a plain normal.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void old_ryu::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_ryu_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_ryu_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The throw, step 6 (a standing punch's or kick's; as ryu::throw_step), by its substate: its start, its
   hit, and the turn back to neutral (player_flip_and_return_neutral; the original has its own copy).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'throw_reach' the throw reach the throw helpers leave, then the hit's damage (the original's D4). */
void old_ryu::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ryu_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = old_ryu(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		old_ryu(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_END:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_ryu_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw's start (as ryu::throw_start): turned around unless back is held, its animation (group 0x40,
   0x42 for a kick, by the step). 'group_out' hands back the animation group in its low word (the original's
   D1). 'loader_facing' the loader's facing byte (low byte) (the original's D2). Returns the animation loader's
   address (the original's A4). */
uint32_t old_ryu::throw_start(uint32_t &group_out, uint32_t &loader_facing)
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

/* The throw's hit (as ryu::throw_hit, but for the old Ken's sound): at an animation frame whose low byte is
   negative, its sound (0x63 the old Ryu's, 0x68 the old Ken's; the frame's low byte cleared); at another set
   one, the hit on the opponent (hit_apply, reaction 0xB toward him); animates. 'frame_word' the sound
   request's first word, the attacker's facing, then the frame word the advance leaves (the original's D1).
   'loader_facing' the sound pan, then the hit class (the original's D2). 'frames_left' the sound request's
   third longword (the original's D3). 'damage' the hit's damage (the original's D4). 'anim_loader' the
   animation loader entry, kept across the sound request and the hit (the original's A4). */
void old_ryu::throw_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &damage, uint32_t &anim_loader)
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
		cycles((player->character == CHAR_RYU) ? 34 : 32);
		if (player->character != CHAR_RYU)
		{
			frame_word = 0x13E0068u;
			cycles(12);
		}
		set_low_word(frames_left, 0x80u);
		cycles(26);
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

/* A plain normal by its substate (as ryu::normal_plain): its start and its animation. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_ryu::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ryu_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)substate)
	{
	case NORMAL_START:
		anim_loader = old_ryu(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start, a copy of ken::normal_plain_start (the same C, at its own addresses): its
   animation group by the action mode and phase, noted in normal_anim_group, at its step. 'state_index' the
   register whose high byte the table index keeps (the original's D0). 'group_out' hands back the animation
   group in its low word (the original's D1). 'loader_facing' the loader's facing byte (low byte) (the
   original's D2). Returns the animation loader's address (the original's A4). */
uint32_t old_ryu::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = old_ryu_normal_step_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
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

/* A plain normal's animation, a copy of ryu::normal_plain_animate (the same C, at its own addresses): at
   its end back to neutral; at a frame whose low byte is set, a light one whose button (attack_button_high
   and _low) is newly pressed starts again where player_stand_checks lets it (counted, the opponent's byte
   0x4A cleared, its sound, the far step from far_range on), or else the player goes to his neutral pose's
   handler (for a light kick, the punches taken out of the input); else it animates. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void old_ryu::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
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
	cycles((player->old_ryu.light_attack == 0u) ? 22 : 20);
	if (player->old_ryu.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->old_ryu.attack_button_high << 8u) | player->old_ryu.attack_button_low);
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
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);    /* (the opponent's byte 0x4A) */
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, player->old_ryu.normal_anim_group);
		const uint16_t far_range = (((uint32_t)player->old_ryu.far_range_high << 8u) | player->old_ryu.far_range_low);
		cycles((player->x_gap < far_range) ? 46 : 44);
		if (far_range <= player->x_gap)
		{
			player->action_step = player->old_ryu.far_action_step;
			cycles(20);
		}
		uint32_t anim_index = player->action_step;
		cycles(30);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		player->anim_frames_left++;
		cycles(32);
		return;
	}
	const uint16_t button = (((uint32_t)player->old_ryu.attack_button_high << 8u) | player->old_ryu.attack_button_low);
	cycles((button != LIGHT_KICK) ? 26 : 24);
	if (button == LIGHT_KICK)
	{
		player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(30);
	}
	cycles(12);
	/* the neutral pose's handler (neutral_handlers at 0x078858) */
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

/* The old Ryu's and the old Ken's special-move state (player_arm_special's rows 17 and 21 of
   char_dispatch_f_reversal_state, one module; as ryu::special_move_state): the move by its special_id (the
   Shakunetsu Hadouken runs the Hadouken's code); while the hit freeze lasts, it counts it down. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void old_ryu::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_ryu.special_id);
	set_low_word(frame_word, old_ryu_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)special_id)
	{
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
		invalid_jump(old_ryu_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A voice of theirs (as ryu::voice_post, but by the character): sound 'sound_ryu' for the old Ryu,
   'sound_ken' for the old Ken ('sound_ryu_p2' and 'sound_ken_p2' for player 2), panned by the facing, with
   'third' (sound_req_post) for 'kept_pointer'. 'ken_p2_cycles' what the second player's character test
   charges for the old Ken: 32 for the Hadouken's voice, 28 for the others (the original's three copies, as
   it has them). */
void old_ryu::voice_post(uint16_t sound_ryu, uint16_t sound_ken, uint16_t sound_ryu_p2, uint16_t sound_ken_p2, uint32_t ken_p2_cycles, uint32_t third, uint32_t kept_pointer)
{
	uint16_t sound_id = sound_ryu;
	cycles((player->character == CHAR_RYU) ? 34 : 32);
	if (player->character != CHAR_RYU)
	{
		sound_id = sound_ken;
		cycles(12);
	}
	cycles((player->index == PLAYER_1) ? 22 : 20);
	if (player->index != PLAYER_1)
	{
		sound_id = sound_ryu_p2;
		cycles((player->character == CHAR_RYU) ? 30 : ken_p2_cycles);
		if (player->character != CHAR_RYU)
		{
			sound_id = sound_ken_p2;
			cycles(8);
		}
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

/* The Hadouken, and the Shakunetsu Hadouken, by its substate (as ryu::hadouken): its start, the fireball,
   and the recovery. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'anim_loader' the animation loader entry, handed back, or the fireball (the
   original's A4). */
void old_ryu::hadouken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ryu_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HADOUKEN_START:
		old_ryu(p_player).hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case HADOUKEN_FIREBALL:
		old_ryu(p_player).hadouken_projectile(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case HADOUKEN_RECOVER:
		hadouken_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hadouken's start: its animation (group 0x4C) by its strength, 3 further for the Shakunetsu
   Hadouken. 'anim_group' the animation group handed to set_animation (the original's D1). */
void old_ryu::hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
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

/* The Hadouken's fireball (as ryu::hadouken_projectile): animates until the animation's end, then moves on
   and launches it where one is free (the old Ken's Hadouken, type 0x00; the old Ryu's, type 0x05,
   spawn_param 1; his Shakunetsu Hadouken's: spawn_param 0xFF, of its own strength), owned by him, with its
   voice; either way the recovery's time by the move and the strength (special_param_pick). 'frame_word' the
   frame word the animation advance leaves, the sound request's first word kept across it (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way, then the special id
   (the original's D2). 'third' the sound request's third longword, as the restore leaves it (the original's
   D3). 'anim_record' the animation record, then the recovery table special_param_pick picks (the original's
   A0). 'p_object' the fireball where one was allocated (the original's A4). */
void old_ryu::hadouken_projectile(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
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
		object->obj_type = PROJ_HADOUKEN_00;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = my.hadouken_strength;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		object->spawn_param = 0u;
		cycles((player->character != CHAR_RYU) ? 174 : 172);
		if (player->character == CHAR_RYU)
		{
			object->obj_type = PROJ_RYU_HADOUKEN_05;
			object->spawn_param = 1u;
			cycles((my.special_id != SHAKUNETSU_HADOUKEN) ? 58 : 56);
			if (my.special_id == SHAKUNETSU_HADOUKEN)
			{
				object->spawn_param = 0xFFu;
				object->variant = my.shakunetsu_hadouken_strength;
				cycles(36);
			}
		}
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		voice_post(0x61u, 0x66u, 0x137u, 0x13Cu, 32u, 0x1500078u, address_of(object));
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

/* The Hadouken's recovery, a copy of chun::kikoken_recover (the same C, at its own addresses; as
   ryu::hadouken_recover): animates while its time (speed_select_timer's high byte, special_param_pick's)
   counts down, then back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared
   for the return to neutral (the original's D2). */
void old_ryu::hadouken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The Shoryuken by its substate (as ryu::shoryuken): its start, the lift-off, the rise, the fall to the
   floor, the landing and its end. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound pan on the way (the original's D2). 'frames_left' the third register the helpers below leave (the
   original's D3). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_ryu::shoryuken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ryu_shoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYUKEN_START:
		anim_record = old_ryu(p_player).shoryuken_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case SHORYUKEN_LIFT_OFF:
		old_ryu(p_player).shoryuken_lift_off(frame_word, anim_record, anim_loader);
		return;
	case SHORYUKEN_RISE:
		old_ryu(p_player).shoryuken_rise(frame_word, anim_record, anim_loader);
		return;
	case SHORYUKEN_FALL:
		old_ryu(p_player).shoryuken_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUKEN_LANDED:
		anim::high_byte_advance_or_variant_clear(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYUKEN_END:
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_shoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shoryuken's start: its voice, its motion by its strength from the old Ryu's or the old Ken's table
   (a speed and an acceleration each way, four words a strength), and its animation (group 0x4E).
   'anim_group' the sound request's first word, then the animation group (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'third' the
   sound request's third longword, as the restore leaves it (the original's D3). 'anim_loader' the animation
   loader entry, the caller's pointer kept across the voice (the original's A4). Returns the animation record
   (the original's A0). */
uint32_t old_ryu::shoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	voice_post(0x60u, 0x65u, 0x136u, 0x13Bu, 28u, 0x1800054u, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	uint32_t motions = old_ryu_shoryuken_start_data_2_ADDRESS;
	cycles((player->character == CHAR_RYU) ? 30 : 28);
	if (player->character != CHAR_RYU)
	{
		motions = old_ryu_shoryuken_start_data_3_ADDRESS;
		cycles(8);
	}
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.shoryuken_strength << 2);
	player->vel_x = DATA16(motions + strength_x4);
	player->accel_x = DATA16(motions + 2u + strength_x4);
	player->vel_y = DATA16(motions + 4u + strength_x4);
	player->accel_y = DATA16(motions + 6u + strength_x4);
	uint32_t anim_index = ((strength_x4 & ~0xFFu) | my.shoryuken_strength) >> 1;
	anim_group = 0x4Eu;
	bool negative = false;
	cycles(148);
	uint32_t anim_record = motions;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_record;
}

/* After the Shoryuken's animation's advance: the old Ken's heavy one trails images of him
   (spawn_player_trail_50). The lift-off's, the rise's and the fall's (the original's three copies). */
void old_ryu::shoryuken_trail(uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->character == CHAR_RYU) ? 22 : 20);
	if (player->character != CHAR_RYU)
	{
		cycles((my.shoryuken_strength != STRENGTH_HEAVY) ? 26 : 24);
		if (my.shoryuken_strength == STRENGTH_HEAVY)
		{
			cycles(12);
			spawn_player_trail_50(player, anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* The Shoryuken's lift-off: at a frame whose low byte is clear, it moves on, in the air; animates (and its
   trail). 'frame_slot' the frame word the animation advance leaves (the original's D1). 'anim_loader' the
   animation loader entry (the original's A4). */
void old_ryu::shoryuken_lift_off(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Shoryuken's rise (as ryu::shoryuken_rise, with its trail): moving (integrate_motion; facing
   left with its x motion turned for it) until its x speed goes negative, then straight up from there;
   animates. 'frame_slot' the frame word the animation advance leaves (the original's D1). 'anim_loader' the
   animation loader entry (the original's A4). */
void old_ryu::shoryuken_rise(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(66);
		anim::advance(player, frame_slot, anim_record);
		cycles(10);
		shoryuken_trail(anim_record, anim_loader);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		integrate_motion(player);    /* (the original has its own copy) */
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		integrate_motion(player);    /* (the original has its own copy) */
		cycles(10);
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Shoryuken's fall (as ryu::shoryuken_fall, with the old Ken's landing and the trail): moving, and
   falling, until it is on the floor (floor_clamp), then landed with its sound (the old Ken's own landing
   animation, 3 further by the strength); the old Ryu's animates only on frames whose low byte is clear.
   'frame_word' the floor gap floor_clamp leaves, the sound's first word, then the animation group or the frame
   word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the
   way (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the
   animation loader entry (the original's A4). */
void old_ryu::shoryuken_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool landed = false;

	cycles(18);
	integrate_motion(player);    /* (the original has its own copy) */
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles((!airborne) ? 10 : 8);
		if (!airborne)
		{
			landed = true;
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
		}
	}
	cycles((player->character != CHAR_RYU) ? 22 : 20);
	if (landed)
	{
		if (player->character != CHAR_RYU)
		{
			uint32_t anim_index = (uint8_t)((my.shoryuken_strength >> 1) + 3u);
			bool negative = false;
			frame_word = 0x4Eu;
			cycles(46);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	else if (player->character == CHAR_RYU)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			cycles(16);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Tatsumaki Senpukyaku by its substate (as ryu::tatsumaki, with its own charges): from the ground (its
   start, the rise, the spin, the landing), or in the air (its start, the spin until it lands, the
   recovery). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the third register the helpers below leave (the original's D3). */
void old_ryu::tatsumaki(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->old_ryu.tatsumaki_in_air == 0u) ? 22 : 24);
	if (p_player->old_ryu.tatsumaki_in_air != 0u)
	{
		cycles(22);
		const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, old_ryu_tatsumaki_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_TATSUMAKI_START:
			frame_word = old_ryu(p_player).air_tatsumaki_start(substate, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSUMAKI_SPIN:
			old_ryu(p_player).air_tatsumaki_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSUMAKI_RECOVER:
			air_tatsumaki_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(old_ryu_tatsumaki_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_ryu_tatsumaki_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TATSUMAKI_START:
		old_ryu(p_player).tatsumaki_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_RISE:
		old_ryu(p_player).tatsumaki_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case TATSUMAKI_SPIN:
		old_ryu(p_player).tatsumaki_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_LAND:
		tatsumaki_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_ryu_tatsumaki_substate_table_ADDRESS + (int16_t)frame_word);
	}
}

/* An air Tatsumaki's push (as ryu::air_tatsumaki_push): 'push' forward (backward facing left), turned where
   he already moves the other way. Hands back the push, as a word. */
uint32_t old_ryu::air_tatsumaki_push(uint32_t push)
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

/* The air Tatsumaki's start: its frames and the descent cleared; rising, and from 0x50 up, it falls slower
   (0x20); falling, no push, else its push by its strength (air_tatsumaki_push); its spins by its strength
   (speed_select_timer's high byte: half the strength, 2 more for the old Ken), friction, its voice and its
   animation (5 further by its strength, group 0x50). 'strength_index' the register whose high byte the
   substate keeps, then the strength (the original's D0). 'loader_facing' the facing byte the animation
   loader leaves, the sound pan on the way (the original's D2). Hands back the animation group, as
   set_animation leaves it (the original's D1). */
uint32_t old_ryu::air_tatsumaki_start(uint16_t strength_index, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.tatsumaki_frames = 0u;
	my.tatsumaki_descending = 0u;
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
	bool negative = false;    /* (the sign of the x speed the push tests, which set_animation reads) */
	cycles(player->vel_y < 0 ? 26 : 24);
	if (player->vel_y >= 0)
	{
		strength_index = my.tatsumaki_strength;
		push = air_tatsumaki_push(TABLE16(old_ryu_tatsumaki_start_data, strength_index));
		negative = player->vel_x < 0;
	}
	player->vel_x += push;
	const uint16_t strength = (uint16_t)((strength_index & ~0xFFu) | my.tatsumaki_strength);
	uint8_t spins = (uint8_t)strength >> 1;
	cycles((player->character == CHAR_RYU) ? 62 : 60);
	if (player->character != CHAR_RYU)
	{
		spins = (uint8_t)(spins + 2u);
		cycles(4);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins & 0xFFu) << 8u);
	cycles(30);
	apply_friction(player);
	cycles(18);
	tatsumaki_voice(strength, anim_loader, loader_facing, kept_third);
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 5u);
	uint32_t anim_group = 0x50u;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* An air Tatsumaki's spin until it lands, a copy of ken::air_tatsumaki_spin (the same C, at its own
   addresses; as ryu::air_tatsumaki_spin): on the floor (floor_clamp), it lands (the throw lockout at random,
   animation 9 of group 0x50, its sound); else it animates, and at each animation's end its spin's sound,
   and with its spins counted out (speed_select_timer's high byte, below 0) it descends (falling at 0x50,
   animation 8); the frames counted. 'frame_word' the floor gap, the sound's first word, the animation group,
   then the frame word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void old_ryu::air_tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
	cycles((my.tatsumaki_descending != 0u) ? 22 : 20);
	if (my.tatsumaki_descending == 0u)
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
				my.tatsumaki_descending = 1u;
				uint32_t anim_index = 8u;
				bool negative = false;
				frame_word = 0x50u;
				cycles(50);
				set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				return;
			}
		}
	}
	my.tatsumaki_frames++;
	cycles(32);
}

/* The air Tatsumaki's recovery, a copy of ken::air_tatsumaki_recover (the same C, at its own addresses; as
   ryu::air_tatsumaki_recover): its sound while it spun fewer than 0x1A frames; animates, back to neutral at
   the animation's end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). */
void old_ryu::air_tatsumaki_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)p_player->old_ryu.tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)p_player->old_ryu.tatsumaki_frames < 0x1A)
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

/* The Tatsumaki's start from the ground (as ryu::tatsumaki_start, with its own charges): its voice, its
   spins by its strength (speed_select_timer's high byte: half the strength, 2 more for the old Ken), its
   push forward by its strength (the table, mirrored facing left), its jump (0x400 up, falling at 0x60, in
   the air) and its animation (0 of group 0x50). 'anim_group' the voice's first word, then the animation group
   (the original's D1). 'kept_third' the sound request's third longword, left at the voice's (the original's
   D3). 'anim_loader' the animation loader entry, the caller's pointer kept across the voice (the original's
   A4). */
void old_ryu::tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	tatsumaki_voice(anim_group, anim_loader, loader_facing, kept_third);
	const uint8_t strength = my.tatsumaki_strength;
	uint8_t spins = strength >> 1;
	cycles((player->character == CHAR_RYU) ? 46 : 44);
	if (player->character != CHAR_RYU)
	{
		spins += 2u;
		cycles(4);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins & 0xFFu) << 8u);
	player->vel_x = old_ryu_tatsumaki_start_b_vel_x[(int16_t)(int8_t)strength / 2];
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

/* The Tatsumaki's rise (as ryu::tatsumaki_rise): moving until it falls (its y speed negative), then the
   spin's animation (2 further by its strength, group 0x50). 'work' the frame word the animation advance
   leaves, or the spin's animation group (the original's D1). 'anim_record' the animation record the advance
   goes on to (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void old_ryu::tatsumaki_rise(uint32_t &work, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	integrate_motion(player);    /* (the original has its own copy) */
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 2u);
	uint32_t new_loader = 0;
	bool negative = false;
	work = 0x50u;
	cycles(54);
	set_animation(player, anim_index, work, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Tatsumaki's spin, a copy of ken::tatsumaki_spin (the same C, at its own addresses; as
   ryu::tatsumaki_spin): at each animation's end its spin's sound, and with its spins counted out (below 0)
   it moves on (animation 1 of group 0x50); else moves forward (its x speed, no y) and animates. 'work' the
   frame word the animation advance leaves, the sound's first word on the way (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation
   loader entry, handed back (the original's A4). */
void old_ryu::tatsumaki_spin(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		work = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, work, loader_facing, third, anim_loader);
		const uint8_t spins_left = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins_left & 0xFFu) << 8u);
		cycles((int8_t)spins_left >= 0 ? 26 : 24);
		if ((int8_t)spins_left < 0)
		{
			player->substate += 2u;
			uint32_t anim_index = 1u;
			bool negative = false;
			work = 0x50u;
			cycles(34);
			set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	/* (the x speed added to the position and its fraction, a 16.16 sum) */
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(74);
	anim::advance(player, work, anim_record);
}

/* The Tatsumaki's landing (as ryu::tatsumaki_land): moving until it is on the floor (floor_clamp),
   animating; there, on the ground, the throw lockout at random, and back to neutral
   (player_return_to_neutral). 'work' the floor gap, the random taps, then the frame word (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, cleared for the return to neutral (the
   original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void old_ryu::tatsumaki_land(uint32_t &work, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	integrate_motion(player);    /* (the original has its own copy) */
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, work, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(work, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(54);
	loader_facing = 0u;
	p_player = player;
	player_return_to_neutral(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's voice (as ryu::tatsumaki_voice, but by the character): sound 0x62 (0x67 for the old Ken;
   0x138 and 0x13D for player 2), panned by the facing, between a save and a restore of the sound registers.
   'frame_word' the sound request's first word, saved (the original's D1). 'kept_pointer' the caller's pointer,
   saved (the original's A4). 'kept_value' the sound pan, saved and restored (the original's D2). 'kept_third'
   the sound request's third longword, left at the voice's (the original's D3). */
void old_ryu::tatsumaki_voice(uint32_t frame_word, uint32_t kept_pointer, uint32_t &kept_value, uint32_t &kept_third)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	sound_req_save(frame_word, kept_value, kept_third, 0u, kept_pointer);
	const uint32_t third = 0x180004Cu;
	voice_post(0x62u, 0x67u, 0x138u, 0x13Du, 28u, third, kept_pointer);
	cycles(10);
	kept_third = third;
	sound_request_restore(ignored, kept_value, kept_third, ignored_2, ignored_3);
}
