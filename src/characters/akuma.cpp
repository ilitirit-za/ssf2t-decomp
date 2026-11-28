/**
 *    Name:        characters/akuma.cpp
 *    Description: Akuma's own code, as the class akuma on the player record: his choice as the last
 *                 opponent, his normals (standing, crouching, jumping, the throw and the chained normal),
 *                 his special moves' motions and their states (Gou Hadouken on the ground and in the air,
 *                 Shakunetsu Hadouken, Goshoryuken, Tatsumaki Zankukyaku on the ground and in the air,
 *                 Ashura Senku), and the CPU's versions of his moves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Picks the last opponent of the player in front (player 1, or player 2 when player 2 is the human one):
   from an ending's select (ending_select_1) Akuma when the player may meet him and akuma_request asks for
   him, M. Bison otherwise; else Akuma when the rounds took under 0x5DD (total_round_time) or the score is
   0x1200000 or more, unless the debug switch B 0x80 refuses him (M. Bison). Akuma is Ryu's character with
   char_akuma set and portrait 0xA; meeting him sets the player's win streak to 0xB and akuma_eligible. */
void akuma::setup(void)
{
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	ram_ptr<struct player> opponent = pointer_to(0xFFFF884Eu);
	const uint8_t player_2_human = players[1]->formerly_human | players[1]->human_controlled;
	cycles((player_2_human == 0u) ? 50 : 48);
	if (player_2_human != 0u)
	{
		player = pointer_to(0xFFFF884Eu);
		opponent = pointer_to(0xFFFF844Eu);
		cycles(16);
	}
	opponent->char_akuma = 0u;
	opponent->character = CHAR_RYU;

	cycles((ending_select_1 == 0u) ? 54 : 52);
	if (ending_select_1 != 0u)
	{
		cycles((player->akuma_eligible == 0u) ? 22 : 20);
		if (player->akuma_eligible != 0u)
		{
			cycles((akuma_request == 0u) ? 22 : 20);
			if (akuma_request != 0u)
			{
				akuma_request = 0u;
				opponent->char_akuma = 1u;
				opponent->colour = 0xAu;
				cycles(64);
				return;
			}
		}
		opponent->character = CHAR_DICTATOR;
		cycles(32);
		return;
	}

	/* (the original has this end twice: after the time's test and after the score's) */
	const auto meet_unless_debug = [&] {
		cycles((debug_mode == 0u) ? 22 : 20);
		if (debug_mode != 0u)
		{
			cycles((debug_switches_b & 0x80u) != 0u ? 26 : 24);
			if ((debug_switches_b & 0x80u) != 0u)
			{
				opponent->character = CHAR_DICTATOR;
				cycles(32);
				return;
			}
		}
		player->versus_win_streak = 0xBu;
		player->akuma_eligible = 1u;
		opponent->char_akuma = 1u;
		opponent->colour = 0xAu;
		cycles(88);
	};

	cycles((total_round_time < 0x5DDu) ? 26 : 24);
	if (total_round_time < 0x5DDu)
	{
		meet_unless_debug();
		return;
	}
	cycles((player->score < 0x1200000u) ? 34 : 32);
	if (player->score < 0x1200000u)
	{
		opponent->character = CHAR_DICTATOR;
		cycles(32);
		return;
	}
	meet_unless_debug();
}

/* Sets the special's parameter (speed_select_timer's high byte) by its strength (action_anim_sel / 2) from
   the table 0x0981CA, the Shakunetsu Hadouken's or the Ashura Senku's. Hands back the table's address. */
uint32_t akuma::special_param_pick(uint8_t special)
{
	const uint16_t strength = player->action_anim_sel >> 1;
	uint32_t table = akuma_special_param_pick_data_2_ADDRESS;
	cycles(special != SHAKUNETSU_HADOUKEN ? 50 : 48);
	if (special == SHAKUNETSU_HADOUKEN)
	{
		table = akuma_special_param_pick_data_3_ADDRESS;
		cycles(8);
	}
	cycles(special != ASHURA_SENKU ? 18 : 16);
	if (special == ASHURA_SENKU)
	{
		table = akuma_special_param_pick_data_4_ADDRESS;
		cycles(8);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((DATA8(table + strength) & 0xFFu) << 8u);
	cycles(38);
	return table;
}

/* The I bank's attack start (as ryu::input_edge_i, the stick read as it is, curr_input): on an attack button's
   edge, a standing normal by the action phase (stand_punch_pick for a punch, stand_kick_pick for a kick), counted
   in attacks_started. p_zero set where there was no edge, else clear. 'picked_strength' the attack's picked
   strength, then the dispatch entry (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw reach
   the throw helpers leave (the original's D4). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void akuma::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	set_low_word(picked_strength, akuma_input_edge_i_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(akuma_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start (a copy of ryu::input_edge_j, the same C at its own addresses): on an attack
   button's edge, a crouching normal, its step half its strength, the chain's far step and range cleared, with its
   sound; a light one may be repeated on its button (0x10 for a punch, 0x100 for a kick). p_zero set where there
   was no edge, else clear. 'picked_strength' the attack's picked strength, then the sound's first word (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void akuma::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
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
	cycles((player->action_anim_sel != LIGHT) ? 54 : 52);
	if (player->action_anim_sel == LIGHT)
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

/* The K bank's attack start: on an attack button's edge, a jumping normal: the punch's or the kick's step and
   animation (jump_punch_pick, jump_kick_pick), counted in attacks_started. p_zero set where there was no edge,
   else clear; p_negative set (and the state PLAYER_NORMAL_ATTACK) for a plain jump's attack, else clear.
   'picked_strength' the attack's picked strength, then the dispatch entry (the original's D1). 'loader_facing'
   the animation loader's facing word (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader
   entry (the original's A4). */
void akuma::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	my.plain_jump_attack = 0u;
	my.light_attack = 0u;
	player->action_mode = ACTION_JUMP;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, akuma_input_edge_k_table[action_phase / 2u]);
	cycles(112);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		anim_loader = jump_punch_pick(picked_strength, loader_facing, third, anim_record);
		break;
	case ATTACK_KICK:
		jump_kick_pick(picked_strength, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(akuma_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles((my.plain_jump_attack == 0u) ? 38 : 36);
	if (my.plain_jump_attack == 0u)
	{
		cycles(28);
		p_negative = false;
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	cycles(40);
	p_negative = true;
}

/* Runs the commands of his five special moves, each a machine of its own, every frame, the reversal latch
   cleared first: the Ashura Senku's, the Tatsumaki's, the Goshoryuken's, the Shakunetsu Hadouken's, and then
   the Gou Hadouken's (down, down-forward, forward, then a punch: reversal id GOU_HADOUKEN), whose machine the
   original has at the driver's end. 'motion_word' the motion word the last motion leaves, then the Gou
   Hadouken's step's table entry and its button, handed back (the original's D1). 'kicks' the Ashura Senku's
   kicks flag (the original's D4). */
uint32_t akuma::motion_driver(uint32_t motion_word, uint32_t &kicks)
{
	uint32_t buttons = 0;

	player->reversal_commit_latch = 0u;
	cycles(34);
	ashura_senku_motion(motion_word, kicks);
	cycles(18);
	motion_word = tatsumaki_motion(motion_word);
	cycles(18);
	motion_word = goshoryuken_motion(motion_word);
	cycles(18);
	motion_word = shakunetsu_hadouken_motion(motion_word);
	cycles(10);

	const uint8_t step = my.gou_hadouken_motion_step;
	set_low_word(motion_word, akuma_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_first(DOWN, my.gou_hadouken_motion_step, my.gou_hadouken_motion_window, akuma_motion_windows, motion_word);
		return motion_word;
	case 2:
		motion_next(DOWN_FORWARD, my.gou_hadouken_motion_step, my.gou_hadouken_motion_window, akuma_motion_windows, motion_word);
		return motion_word;
	case 4:    /* forward, and a punch */
		if (!motion_dir_and_button(FORWARD, PUNCHES, my.gou_hadouken_motion_step, my.gou_hadouken_motion_window, motion_word, buttons))
			return motion_word;
		return gou_hadouken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(PUNCHES, my.gou_hadouken_motion_step, my.gou_hadouken_motion_window, motion_word, buttons))
			return motion_word;
		return gou_hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(akuma_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* A reversal (char_dispatch_e_reversal_entry's row for Akuma; as ryu::reversal_entry_e): the special move a
   command published (reversal_id, at reversal_strength), where action_hold_plain releases the current action,
   goes ahead as the command would have made it. p_zero clear where it went ahead, else set. 'committed' 1 once
   the move is committed, 0 when none went ahead (the original's D0). 'scratch' the hold test's answer, the
   special's jump offset, then the difficulty event's scratch word (the original's D1). 'strength_table' left at
   the computer strength table by the difficulty event (the original's A0). */
void akuma::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	scratch = akuma_reversal_entry_e_table[special_id / 2u];
	cycles(64);
	switch (special_id)
	{
	case ASHURA_SENKU:
		my.ashura_senku_strength = player->reversal_strength;
		cycles(20);
		/* (the Ashura Senku's commit is the Goshoryuken's code: it clears the Goshoryuken's motion step) */
		special_commit(my.goshoryuken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case TATSUMAKI:
		my.tatsumaki_strength = player->reversal_strength;
		my.tatsumaki_in_air = 0u;
		cycles(36);
		special_commit(my.tatsumaki_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case GOSHORYUKEN:
		my.goshoryuken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.goshoryuken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case GOU_HADOUKEN:
		my.gou_hadouken_strength = player->reversal_strength;
		my.gou_hadouken_in_air = 0u;
		cycles(36);
		special_commit(my.gou_hadouken_motion_step, committed, scratch, strength_table, p_zero);
		return;
	case SHAKUNETSU_HADOUKEN:
		my.shakunetsu_hadouken_strength = player->reversal_strength;
		cycles(20);
		committed = shakunetsu_hadouken_commit(scratch, strength_table, p_zero);
		return;
	default:
		invalid_jump(akuma_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* The Ashura Senku's command, the first of the five machines motion_driver runs (reversal id ASHURA_SENKU),
   a step each frame by ashura_senku_motion_step: forward, down, down-forward (or back, down, down-back for the
   backward one), then the three punches or the three kicks at once. 'motion_word' the motion's working word: the
   step's table entry, the buttons' mask, then the commit's result (the original's D1). 'kicks' 1 for the kicks'
   version, 0 for the punches' (the original's D4). */
void akuma::ashura_senku_motion(uint32_t &motion_word, uint32_t &kicks)
{
	const uint8_t step = my.ashura_senku_motion_step;
	uint32_t ignored = 0;

	set_low_word(motion_word, akuma_move_dispatch_9e_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_word = ashura_senku_motion_start();
		return;
	case 2:
		motion_next(DOWN, my.ashura_senku_motion_step, my.ashura_senku_motion_window, akuma_ashura_senku_windows, ignored);
		return;
	case 4:
		ashura_senku_motion_diagonal(motion_word, kicks);
		return;
	case 6:
		ashura_senku_motion_buttons(motion_word, kicks);
		return;
	default:
		invalid_jump(akuma_move_dispatch_9e_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Ashura Senku's first step: forward starts the forward one (SENKU_FORWARD, down-forward expected third),
   back the backward one (SENKU_BACKWARD, down-back expected), with a random window; anything else keeps it at
   its start. Hands back the direction. */
uint32_t akuma::ashura_senku_motion_start(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing & 0xFu;
	uint32_t direction = SENKU_FORWARD;
	my.ashura_senku_expected_dir = DOWN_FORWARD;
	cycles((stick == FORWARD) ? 58 : 56);
	if (stick != FORWARD)
	{
		direction = SENKU_BACKWARD;
		my.ashura_senku_expected_dir = DOWN_BACK;
		cycles((stick != BACK) ? 38 : 36);
		if (stick != BACK)
		{
			my.ashura_senku_motion_step = 0u;
			cycles(32);
			return direction;
		}
	}
	my.ashura_senku_motion_step += 2u;
	my.ashura_senku_direction = direction;
	cycles(38);
	uint32_t ignored = 0;
	motion_window_pick(my.ashura_senku_motion_window, akuma_ashura_senku_windows, ignored);
	return direction;
}

/* The Ashura Senku's third step: within the window, the diagonal it expects, and the three punches (or kicks)
   at once already commit it. 'motion_word' the buttons' mask tested, then the commit's result (the original's
   D1). 'kicks' 1 for the kicks' version, 0 for the punches' (the original's D4). */
void akuma::ashura_senku_motion_diagonal(uint32_t &motion_word, uint32_t &kicks)
{
	if (motion_window_spent(my.ashura_senku_motion_window, my.ashura_senku_motion_step))
		return;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	const uint16_t expected = my.ashura_senku_expected_dir;
	cycles((stick != expected) ? 42 : 40);
	if (stick != expected)
	{
		cycles(16);
		return;
	}
	my.ashura_senku_motion_step += 2u;
	cycles(34);
	uint32_t ignored = 0;
	motion_window_pick(my.ashura_senku_motion_window, akuma_ashura_senku_windows, ignored);

	kicks = 0u;
	set_low_word(motion_word, PUNCHES);
	cycles(30);
	bool all = ashura_senku_buttons_check((uint16_t)motion_word);
	cycles(all ? 10 : 8);
	if (!all)
	{
		kicks = 1u;
		set_low_word(motion_word, KICKS);
		cycles(30);
		all = ashura_senku_buttons_check((uint16_t)motion_word);
		cycles(all ? 10 : 8);
		if (!all)
		{
			cycles(16);
			return;
		}
	}
	motion_word = ashura_senku_commit((uint8_t)kicks);
}

/* The Ashura Senku's last step: within the window, the three punches (or kicks) at once commit it.
   'motion_word' the buttons' mask tested, then the commit's result (the original's D1). 'kicks' 1 for the
   kicks' version, 0 for the punches' (the original's D4). */
void akuma::ashura_senku_motion_buttons(uint32_t &motion_word, uint32_t &kicks)
{
	if (motion_window_spent(my.ashura_senku_motion_window, my.ashura_senku_motion_step))
		return;
	kicks = 0u;
	set_low_word(motion_word, PUNCHES);
	cycles(30);
	bool all = ashura_senku_buttons_check((uint16_t)motion_word);
	cycles(all ? 10 : 8);
	if (!all)
	{
		kicks = 1u;
		set_low_word(motion_word, KICKS);
		cycles(30);
		all = ashura_senku_buttons_check((uint16_t)motion_word);
		cycles((!all) ? 10 : 8);    /* (the kicks' test charges the other way round from the punches', as the original does) */
		if (!all)
		{
			cycles(16);
			return;
		}
	}
	motion_word = ashura_senku_commit((uint8_t)kicks);
}

/* The Ashura Senku's command completed (kicks 1 for the kicks' one): its strength is its direction with the
   kicks' bit; published as the reversal (ASHURA_SENKU) unless one is latched, it goes ahead where
   action_hold_plain releases the current action, else the reversal latch is armed. (Its commit is the
   Goshoryuken's code, which clears the Goshoryuken's motion step.) Hands back the hold test's answer, or the
   scratch word the difficulty event leaves (the original's D1). */
uint32_t akuma::ashura_senku_commit(uint8_t kicks)
{
	my.ashura_senku_direction |= kicks;
	cycles((player->reversal_commit_latch != 0u) ? 38 : 36);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = ASHURA_SENKU;
		player->reversal_strength = my.ashura_senku_direction;
		cycles(36);
	}
	bool released = false;
	cycles(18);
	uint32_t scratch = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (!released)
	{
		reversal_latch_arm();
		return scratch;
	}
	my.special_id = ASHURA_SENKU;
	my.ashura_senku_strength = my.ashura_senku_direction;
	cycles(46);
	uint32_t ignored = 0, ignored_2 = 0;
	special_commit(my.goshoryuken_motion_step, ignored, scratch, ignored_2, released);
	return scratch;
}

/* Whether all three buttons of the mask were pressed this frame, or else all three released. */
bool akuma::ashura_senku_buttons_check(uint16_t mask)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & mask;
	bool all = pressed == mask;
	cycles(all ? 46 : 44);
	if (!all)
	{
		all = (uint16_t)(~player->curr_input & player->prev_input & mask) == mask;
		cycles(36);
	}
	cycles(16);
	return all;
}

/* A motion's window, counted down at each of its steps after the first: where it runs out (it was 1) the
   motion starts over (its step 0). Hands back true then. 'open_cycles' what the test charges where it goes on:
   24, 28 at the Shakunetsu Hadouken's last step. */
bool akuma::motion_window_spent(uint8_t &window, uint8_t &step, uint32_t open_cycles)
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

/* A random window (in frames) for a motion's next step, from its table of 32. 'rng_taps' the random number's taps
   as rng leaves them (the original's D1). */
void akuma::motion_window_pick(uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	cycles(18);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	cycles(46);
}

/* A motion's first step: the stick at the direction starts it, with a random window; anything else keeps
   it at its start. 'rng_taps' the random number's taps as rng leaves them (the original's D1). */
void akuma::motion_first(uint8_t direction, uint8_t &step, uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		step = 0u;
		cycles(32);
		return;
	}
	step += 2u;
	cycles(26);
	motion_window_pick(window, windows, rng_taps);
}

/* A motion's next step: within its window, the stick at the direction moves it on, with a new window.
   'rng_taps' the random number's taps as rng leaves them (the original's D1). */
void akuma::motion_next(uint8_t direction, uint8_t &step, uint8_t &window, const uint8_t *windows, uint32_t &rng_taps)
{
	if (motion_window_spent(window, step))
		return;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return;
	}
	step += 2u;
	cycles(26);
	motion_window_pick(window, windows, rng_taps);
}

/* A motion's last direction: within its window, the stick at the direction moves it on with a window of
   0xC frames, and a button of the mask pressed (or else released) this frame completes it: true, with the
   buttons ('p_buttons'). 'mask_word' the buttons' mask, left in its low word (the original's D1). */
bool akuma::motion_dir_and_button(uint8_t direction, uint16_t mask, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_buttons)
{
	if (motion_window_spent(window, step))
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
	set_low_word(mask_word, mask);
	cycles(58);
	bool none = false;
	input_edge((uint16_t)mask_word, p_buttons, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, mask);
		cycles(26);
		input_newly_released((uint16_t)mask_word, p_buttons, none);
		cycles((!none) ? 10 : 8);
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* A motion's button step: within its window, a button of the mask pressed (or else released) this frame
   completes it: true, with the buttons ('p_buttons'). 'mask_word' the buttons' mask, left in its low word (the
   original's D1). 'open_cycles' what the window test charges where the window still runs (motion_window_spent). */
bool akuma::motion_button(uint16_t mask, uint8_t &step, uint8_t &window, uint32_t &mask_word, uint32_t &p_buttons, uint32_t open_cycles)
{
	if (motion_window_spent(window, step, open_cycles))
		return false;
	set_low_word(mask_word, mask);
	cycles(26);
	bool none = false;
	input_edge((uint16_t)mask_word, p_buttons, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		set_low_word(mask_word, mask);
		cycles(26);
		input_newly_released((uint16_t)mask_word, p_buttons, none);
		cycles(none ? 10 : 8);    /* (the release test charges the other way round from the press test's, as the original does) */
		if (none)
		{
			cycles(16);
			return false;
		}
	}
	return true;
}

/* A special move's strength by its buttons: LIGHT with the light one's bit, MEDIUM with the medium one's, else
   HEAVY. */
uint32_t akuma::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
{
	cycles((buttons & light) != 0u ? 24 : 22);
	if ((buttons & light) != 0u)
		return LIGHT;
	cycles((buttons & medium) != 0u ? 24 : 22);
	if ((buttons & medium) != 0u)
		return MEDIUM;
	cycles(4);
	return HEAVY;
}

/* Whether the motion came too slowly for the strength: its window left under the strength's least. */
bool akuma::motion_too_slow(uint8_t window, const uint16_t *least_windows, uint32_t strength)
{
	const uint8_t least = (uint8_t)least_windows[strength / 2u];
	cycles((window < least) ? 36 : 34);
	return window < least;
}

/* Whether one of the player's projectiles is out (owned_object2_ptr or owned_object_ptr). */
bool akuma::projectile_out(void)
{
	cycles((player->owned_object2_ptr != 0u) ? 22 : 20);
	if (player->owned_object2_ptr != 0u)
		return true;
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	return player->owned_object_ptr != 0u;
}

/* Where a completed command's button is not held so: a pending reversal (reversal_flag) sets the reversal latch
   (reversal_commit_latch), unless it is set already. */
void akuma::reversal_latch_arm(void)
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
   variant cleared, an attack started (attacks_started, the difficulty's event). p_zero clear: the move went ahead.
   The Goshoryuken's (also the Ashura Senku's), the Tatsumaki's and the Gou Hadouken's (the original's three
   copies). 'committed' 1 once the move is committed (the original's D0). 'scratch' a scratch word the difficulty
   event keeps the low word of (the original's D1). 'strength_table' left at the computer strength table by the
   difficulty event (the original's A0). */
void akuma::special_commit(uint8_t &motion_step, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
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

/* Commits the Shakunetsu Hadouken: as special_commit, the Gou Hadouken's air flag cleared too. Hands back 1, the
   move committed (the original's D0). 'scratch' a scratch word the difficulty event keeps the low word of (the
   original's D1). 'strength_table' left at the computer strength table by the difficulty event (the original's
   A0). */
uint32_t akuma::shakunetsu_hadouken_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	my.gou_hadouken_in_air = 0u;
	my.shakunetsu_hadouken_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(130);
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* The Tatsumaki's command (down, down-back, back, then a kick), the second of the five machines motion_driver
   runs (reversal id TATSUMAKI). 'motion_word' the motion's working word: the step's table entry, then the button
   tested, or the strength pick's result, handed back (the original's D1). */
uint32_t akuma::tatsumaki_motion(uint32_t motion_word)
{
	const uint8_t step = my.tatsumaki_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, akuma_tatsumaki_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_first(DOWN, my.tatsumaki_motion_step, my.tatsumaki_motion_window, akuma_button_mash_poll_windows, ignored);
		return motion_word;
	case 2:
		motion_next(DOWN_BACK, my.tatsumaki_motion_step, my.tatsumaki_motion_window, akuma_button_mash_poll_windows, ignored);
		return motion_word;
	case 4:    /* back, and a kick */
		if (!motion_dir_and_button(BACK, KICKS, my.tatsumaki_motion_step, my.tatsumaki_motion_window, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	case 6:    /* a kick */
		if (!motion_button(KICKS, my.tatsumaki_motion_step, my.tatsumaki_motion_window, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	default:
		invalid_jump(akuma_tatsumaki_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Tatsumaki's command completed: its strength by the kick (light, medium, else heavy), soon enough for it (the
   window left at least its table's entry for the strength). In the air from 0x38 up it goes ahead where
   action_hold_mode0_human releases the current action; on the ground it is published as the reversal and goes
   ahead where action_hold_plain releases it, else the reversal latch is armed. Hands back the strength, the hold
   test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t akuma::tatsumaki_strength_pick(uint16_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_KICK, MEDIUM_KICK);
	if (motion_too_slow(my.tatsumaki_motion_window, akuma_tatsumaki_strength_pick_data, strength))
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
		special_commit(my.tatsumaki_motion_step, committed, strength, strength_table, zero);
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

/* The Goshoryuken's command (forward, down, down-forward, then a punch), the third of the five machines
   motion_driver runs (reversal id GOSHORYUKEN). 'motion_word' the motion's working word: the step's table entry,
   then the button tested, or the strength pick's result, handed back (the original's D1). */
uint32_t akuma::goshoryuken_motion(uint32_t motion_word)
{
	const uint8_t step = my.goshoryuken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, akuma_goshoryuken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_first(FORWARD, my.goshoryuken_motion_step, my.goshoryuken_motion_window, akuma_dir_seq_poll_windows, ignored);
		return motion_word;
	case 2:
		motion_next(DOWN, my.goshoryuken_motion_step, my.goshoryuken_motion_window, akuma_dir_seq_poll_windows, ignored);
		return motion_word;
	case 4:    /* down-forward, and a punch */
		if (!motion_dir_and_button(DOWN_FORWARD, PUNCHES, my.goshoryuken_motion_step, my.goshoryuken_motion_window, motion_word, buttons))
			return motion_word;
		return goshoryuken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(PUNCHES, my.goshoryuken_motion_step, my.goshoryuken_motion_window, motion_word, buttons))
			return motion_word;
		return goshoryuken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(akuma_goshoryuken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Goshoryuken's command completed: its strength by the punch (light, medium, else heavy), soon enough for it;
   published as the reversal, it goes ahead where action_hold_plain releases the current action, else the reversal
   latch is armed. Hands back the strength, the hold test's answer, or the scratch word the difficulty event leaves
   (the original's D1). */
uint32_t akuma::goshoryuken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	if (motion_too_slow(my.goshoryuken_motion_window, akuma_goshoryuken_strength_pick_data, strength))
	{
		cycles(16);
		return strength;
	}
	my.goshoryuken_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = GOSHORYUKEN;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (!released)
	{
		reversal_latch_arm();
		return strength;
	}
	my.special_id = GOSHORYUKEN;
	my.goshoryuken_strength = my.goshoryuken_strength_pending;
	cycles(46);
	uint32_t committed = 0, strength_table = 0;
	special_commit(my.goshoryuken_motion_step, committed, strength, strength_table, released);
	return strength;
}

/* The Gou Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon enough for it
   and with none of the player's projectiles out. In the air from 0x48 up it goes ahead where
   action_hold_mode0_human releases the current action; on the ground it is published as the reversal and goes
   ahead where action_hold_plain releases it, else the reversal latch is armed. Hands back the strength, the hold
   test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t akuma::gou_hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	if (motion_too_slow(my.gou_hadouken_motion_window, akuma_gou_hadouken_strength_pick_data, strength))
	{
		cycles(16);
		return strength;
	}
	if (projectile_out())
	{
		cycles(16);
		return strength;
	}

	/* the move goes ahead, from the air or the ground (the original's two copies) */
	const auto commit = [&](uint8_t in_air)
	{
		uint32_t committed = 0, strength_table = 0;
		bool zero = false;
		my.gou_hadouken_in_air = in_air;
		my.special_id = GOU_HADOUKEN;
		my.gou_hadouken_strength = my.gou_hadouken_strength_pending;
		cycles(62);
		special_commit(my.gou_hadouken_motion_step, committed, strength, strength_table, zero);
	};

	bool released = false;
	my.gou_hadouken_strength_pending = strength;
	cycles((player->air_state != 0u) ? 34 : 32);
	if (player->air_state != 0u)
	{
		cycles(((uint16_t)player->pos_y < 0x48u) ? 26 : 24);
		if ((uint16_t)player->pos_y < 0x48u)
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
		player->reversal_id = GOU_HADOUKEN;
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

/* The Shakunetsu Hadouken's command (back, down-back, down, down-forward, forward, then a punch), the fourth of the
   five machines motion_driver runs (reversal id SHAKUNETSU_HADOUKEN). 'motion_word' the motion's working word: the
   step's table entry, then the button tested, or the strength pick's result, handed back (the original's D1). */
uint32_t akuma::shakunetsu_hadouken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shakunetsu_hadouken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, akuma_shakunetsu_hadouken_motion_dispatch_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_first(BACK, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, akuma_shakunetsu_hadouken_motion_windows, ignored);
		return motion_word;
	case 2:
		motion_next(DOWN_BACK, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, akuma_shakunetsu_hadouken_motion_windows, ignored);
		return motion_word;
	case 4:
		motion_next(DOWN, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, akuma_shakunetsu_hadouken_motion_windows, ignored);
		return motion_word;
	case 6:
		motion_next(DOWN_FORWARD, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, akuma_shakunetsu_hadouken_motion_windows, ignored);
		return motion_word;
	case 8:    /* forward, and a punch */
		if (!motion_dir_and_button(FORWARD, PUNCHES, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, motion_word, buttons))
			return motion_word;
		return shakunetsu_hadouken_strength_pick((uint8_t)buttons);
	case 10:    /* a punch (a window still running charges 28 here: the original's) */
		if (!motion_button(PUNCHES, my.shakunetsu_hadouken_motion_step, my.shakunetsu_hadouken_motion_window, motion_word, buttons, 28u))
			return motion_word;
		return shakunetsu_hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(akuma_shakunetsu_hadouken_motion_dispatch_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shakunetsu Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon enough
   for it and with none of the player's projectiles out; published as the reversal, it goes ahead where
   action_hold_plain releases the current action, else the reversal latch is armed. Hands back the strength, the
   hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t akuma::shakunetsu_hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	if (motion_too_slow(my.shakunetsu_hadouken_motion_window, akuma_tatsumaki_strength_pick_4_data, strength))
	{
		cycles(16);
		return strength;
	}
	if (projectile_out())
	{
		cycles(16);
		return strength;
	}
	my.shakunetsu_hadouken_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SHAKUNETSU_HADOUKEN;
		player->reversal_strength = strength;
		cycles(28);
	}
	cycles(18);
	bool released = false;
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (!released)
	{
		reversal_latch_arm();
		return strength;
	}
	my.special_id = SHAKUNETSU_HADOUKEN;
	my.shakunetsu_hadouken_strength = my.shakunetsu_hadouken_strength_pending;
	cycles(46);
	uint32_t strength_table = 0;
	shakunetsu_hadouken_commit(strength, strength_table, released);
	return strength;
}

/* The standing punch by its strength (action_anim_sel). 'curr_input' the stick and buttons as the caller read them.
   'sound_id' the dispatch entry, the sound request's first word kept across it (the original's D1). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). */
void akuma::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, akuma_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		stand_punch_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case MEDIUM:
		stand_strong_pick(0u, MEDIUM_PUNCH, 3u, 0x1Fu, 0u, 1u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case HEAVY:
		stand_strong_pick(0u, HEAVY_PUNCH, 5u, 0x29u, 0u, 2u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(akuma_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light punch (a copy of ken::action_anim_sel_ken_a_light, the same C at its own addresses): the far
   step 1 (it chains on its own button, the light punch), nearer than 0x19 to the opponent the near step 0 (which
   does not chain); sound variant 0. 'sound_id' the sound request's first word, kept across it (the original's D1).
   'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's
   A4). */
void akuma::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* A standing medium or heavy normal (the original's three copies: the medium and heavy punches', a copy of
   ken::action_anim_sel_ken_a_medium, and the heavy kick's): the attack's buttons and the chain's far step and
   range noted; with back or forward held, a throw where throw_attempt_grounded makes one (throw_move 0 the punch's,
   1 the kick's), leaving the step STEP_THROW; otherwise the far step, nearer than the range the one before it
   (far_step - 1), with its sound variant. 'curr_input' the stick and buttons as the caller read them. 'throw_reach'
   the throw reach, only its low word handed back (the original's D4). */
void akuma::stand_strong_pick(uint8_t button_high, uint8_t button_low, uint8_t far_step, uint16_t far_range, uint32_t throw_move, uint8_t sound_variant, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	uint32_t reach = throw_reach;

	my.light_attack = 0u;
	my.attack_button_high = button_high;
	my.attack_button_low = button_low;
	my.far_action_step = far_step;
	my.far_range_high = 0u;
	my.far_range_low = (uint8_t)far_range;
	const uint16_t way = curr_input & 3u;    /* (left or right as the stick reads, not by the facing) */
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = STEP_THROW;
			cycles(32);
			set_low_word(throw_reach, reach);
			return;
		}
	}
	player->action_step = far_step;
	cycles((player->x_gap >= far_range) ? 42 : 40);
	if (player->x_gap < far_range)
	{
		player->action_step = far_step - 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
	set_low_word(throw_reach, reach);
}

/* The standing kick by its strength (action_anim_sel). 'curr_input' the stick and buttons as the caller read them.
   'sound_id' the dispatch entry, the sound request's first word kept across it (the original's D1). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). */
void akuma::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, akuma_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		stand_kick_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case MEDIUM:
		stand_kick_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case HEAVY:
		stand_strong_pick(HEAVY_KICK >> 8, 0u, 5u, 0x28u, 1u, 2u, curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(akuma_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light kick (a copy of ken::action_anim_sel_ken_b_light, the same C at its own addresses): it chains
   on its own button (the light kick), with the far step 1; the near step 0 at no gap, else 1; sound variant 0.
   'sound_id' the sound request's first word, kept across it (the original's D1). 'sound_pan' the sound request's
   pan, kept across it (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void akuma::stand_kick_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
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

/* The standing medium kick: its button (the medium kick) and the chain's far step 3 noted; with back or forward
   held, a throw where throw_attempt_grounded makes one (the step STEP_THROW, set before it tries); otherwise the
   step 2 at no gap, else 3, with sound variant 1. 'curr_input' the stick and buttons as the caller read them.
   'throw_reach' the throw reach, only its low word handed back (the original's D4). */
void akuma::stand_kick_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	uint32_t reach = throw_reach;

	my.light_attack = 0u;
	my.attack_button_high = MEDIUM_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 3u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	const uint16_t way = curr_input & 3u;    /* (left or right as the stick reads, not by the facing) */
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 1u;
		bool no_throw = false;
		player->action_step = STEP_THROW;
		cycles(38);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			cycles(16);
			set_low_word(throw_reach, reach);
			return;
		}
	}
	player->action_step = 2u;
	cycles((player->x_gap == 0u) ? 42 : 40);
	if (player->x_gap != 0u)
	{
		player->action_step = 3u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	set_low_word(throw_reach, reach);
}

/* The jumping punch: the step by its strength, one more when the jump moves sideways, its animation (group 0x48)
   and its sound (variant strength / 2). 'anim_group' the animation group handed to set_animation, then the sound
   request's first word (the original's D1). 'third' the sound request's third longword (the original's D3). Returns
   the animation loader entry set_animation leaves, kept across the sound request (the original's A4). */
uint32_t akuma::jump_punch_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0) ? 42 : 40);
	if (player->vel_x != 0)
	{
		player->action_step++;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	uint32_t anim_loader = 0;
	bool negative = false;
	set_low_word(anim_group, 0x48u);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	/* (the sound's variant: the strength / 2, in D0 as set_animation leaves it) */
	set_low_byte(anim_index, player->action_anim_sel);
	anim_index = (uint16_t)anim_index >> 1;
	cycles(30);
	sound_req_variant((uint8_t)anim_index, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The jumping kick: the step and the sound by its strength, its animation (group 0x4A). 'anim_group' the dispatch
   entry, the sound request's first word, then the animation group handed to set_animation (the original's D1).
   'third' the sound request's third longword (the original's D3). 'anim_loader' the caller's pointer, kept across
   the sound request; then the animation loader entry set_animation leaves (the original's A4). */
void akuma::jump_kick_pick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, akuma_jump_kick_pick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case LIGHT:
		jump_kick_step(0u, kept_pointer, anim_group, loader_facing, third);
		break;
	case MEDIUM:
		jump_kick_step(1u, kept_pointer, anim_group, loader_facing, third);
		break;
	case HEAVY:
		jump_kick_step(2u, kept_pointer, anim_group, loader_facing, third);
		break;
	default:
		invalid_jump(akuma_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	set_low_word(anim_group, 0x4Au);
	cycles(30);
	anim_loader = 0u;    /* (A4 as the decompiled C hands it on here) */
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* A jumping kick's step (the original's three copies, one per strength): 2 * strength, one more when the jump moves
   sideways; sound variant the strength. 'kept_pointer' the caller's pointer kept across the sound request (the
   original's A4). 'sound_id' the sound request's first word, kept across it (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void akuma::jump_kick_step(uint8_t strength, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = (uint8_t)(strength * 2u);
	cycles((player->vel_x == 0) ? 38 : 36);
	if (player->vel_x != 0)
	{
		player->action_step = (uint8_t)(strength * 2u + 1u);
		cycles(16);
	}
	cycles(14);
	sound_req_variant(strength, player, sound_id, loader_facing, third, kept_pointer);
}

/* The normal attack's state (player_states; as ryu::normal_state): while the hit freeze lasts, counts it down;
   otherwise runs the normal by the action mode: standing (normal_stand), crouching (normal_crouch), jumping
   (nothing here). 'char_x4' the register whose high byte the table index keeps (the original's D0). 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void akuma::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, akuma_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_JUMP:
		cycles(16);
		return;
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase: the punch (normal_stand_punch), the kick (the players' shared
   akuma_normal_step). 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void akuma::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, akuma_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		akuma_normal_step(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step: the throw (STEP_THROW), or the plain normal (steps 0 to 5). 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). */
void akuma::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, akuma_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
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
		invalid_jump(akuma_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching normal by its action step (steps 0 to 2): each a plain normal. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void akuma::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, akuma_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(akuma_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The throw, step STEP_THROW (as ryu::throw_step), by its substate: its start, its hit, and the turn back to
   neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'throw_reach' the throw reach the throw helpers leave, then the hit's damage (the original's D4). */
void akuma::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = akuma(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		akuma(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case THROW_END:
		/* (a copy of player_flip_and_return_neutral in the original) */
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw's start (as ryu::throw_start): turned around unless back is held, its animation (group 0x40, 0x42 for
   a kick, by the step). 'group_word' hands back the animation group in its low word (the original's D1).
   'loader_facing' the facing byte the animation loader may leave (the original's D2). Returns the animation
   loader's address (the original's A4). */
uint32_t akuma::throw_start(uint32_t &group_word, uint32_t &loader_facing)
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
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The throw's hit (as ryu::throw_hit, but for its sound): at an animation frame whose low byte is negative, its
   sound (0x77; the frame's low byte cleared); at another set one, the hit on the opponent (hit_apply, reaction 0xB
   toward him); animates. 'frame_word' the sound request's first word, the attacker's facing, then the frame word
   the advance leaves (the original's D1). 'loader_facing' the sound pan, then the hit class (the original's D2).
   'frames_left' the sound request's third longword (the original's D3). 'damage' the hit's damage (the original's
   D4). 'anim_loader' the animation loader entry, kept across the sound request and the hit (the original's A4). */
void akuma::throw_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	const bool marked = (int8_t)frame < 0;
	cycles(marked ? 10 : 8);
	if (marked)
	{
		frame_word = 0x14D0077u;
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

/* The plain normal by its substate: its start, then its animation (and chain). 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void akuma::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = akuma(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The plain normal's start (a copy of ken::normal_plain_start, the same C at its own addresses): its animation
   group by the action mode and phase (kept as normal_anim_group for a chain), its animation by the step.
   'state_index' the register whose high byte the table index keeps (the original's D0). 'group_word' hands back the
   animation group in its low word (the original's D1). 'loader_facing' the facing byte the animation loader may
   leave (the original's D2). Returns the animation loader's address (the original's A4). */
uint32_t akuma::normal_plain_start(uint16_t state_index, uint32_t &group_word, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = akuma_normal_step_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* The plain normal's animation (a copy of ryu::normal_plain_animate, the same C at its own addresses): to
   neutral when it ends; on a frame past 0 of a light attack, its own button pressed again chains it when
   the stand checks pass: the animation again (the far step at the range or beyond), its sound, the
   opponent's +0x4A cleared; when they fail, the neutral handler of the player's pose (a light kick's
   button taken out of the input first). 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void akuma::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	decltype(((struct player *)0)->akuma) &my = player->akuma;
	bool negative = false;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles((my.light_attack == 0u) ? 22 : 20);
	if (my.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	const uint16_t attack_buttons = ((uint32_t)my.attack_button_high << 8u) | my.attack_button_low;
	const uint16_t pressed = ~player->prev_input & player->curr_input & attack_buttons;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool chain = player_methods(player).player_stand_checks();
	cycles(chain ? 10 : 8);
	if (chain)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, my.normal_anim_group);
		const uint16_t x_gap = player->x_gap;
		const uint16_t far_range = ((uint32_t)my.far_range_high << 8u) | my.far_range_low;
		cycles((x_gap < far_range) ? 46 : 44);
		if (far_range <= x_gap)
		{
			player->action_step = my.far_action_step;
			cycles(20);
		}
		uint32_t anim_index = player->action_step;
		cycles(30);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		player->anim_frames_left++;
		cycles(32);
		return;
	}
	const uint16_t button = ((uint32_t)my.attack_button_high << 8u) | my.attack_button_low;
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

/* The special move's state (player_arm_special's row 16 of char_dispatch_f_reversal_state): outside the
   hit freeze, which it counts down, runs the move special_id says (the Shakunetsu Hadouken is the Gou
   Hadouken's code). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'frames_left' the third register the helpers below leave (the original's D3). */
void akuma::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->akuma.special_id);
	set_low_word(frame_word, akuma_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case ASHURA_SENKU:
		ashura_senku(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case GOU_HADOUKEN:
	case SHAKUNETSU_HADOUKEN:
		gou_hadouken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case GOSHORYUKEN:
		goshoryuken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TATSUMAKI:
		tatsumaki(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Ashura Senku by its substate. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'frames_left' the third register the helpers below leave (the original's D3).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::ashura_senku(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_ashura_senku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SENKU_START:
		akuma(p_player).senku_start((uint8_t)substate, 0x56u, frame_word, sound_pan, frames_left, anim_record, anim_loader);
		return;
	case SENKU_WINDUP:
		akuma(p_player).ashura_senku_windup(substate, frame_word, anim_record);
		return;
	case SENKU_GLIDE:
		akuma(p_player).senku_glide(p_player->akuma.ashura_senku_stop_speed);
		return;
	case SENKU_HOLD:
		akuma(p_player).ashura_senku_hold(frame_word, sound_pan, frames_left, anim_record, anim_loader);
		return;
	case SENKU_RECOVER:
		ashura_senku_recover(frame_word, sound_pan, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_ashura_senku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Ashura Senku's start (the player's, animation group 0x56, and the CPU's, 0x58: the original's two
   copies): the sprite trails on, the animation reset, its sound (0x18F) on the player's side. 'sound_id' the sound
   request's first word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound
   pan on the way (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader'
   the animation loader entry, handed back (the original's A4). */
void akuma::senku_start(uint8_t anim_index, uint32_t anim_group, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->sprite_trails = 1u;
	cycles(58);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	sound_id = 0x190018Fu;
	set_low_word(third, 0xA0u);
	cycles(30);
	sound_req_by_facing(player, sound_id, loader_facing, third, anim_loader);
}

/* The Ashura Senku's windup: while its animation's frame is not negative, the frame sets the sprite's x
   offset (from 0x10 on, backward); then the glide: airborne, a hold of 5 frames (speed_select_timer's
   high byte), its stop speed, speed and slowing by its strength, toward the facing. 'frame_word' the frame word
   the animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'state_index' the register whose high byte the table index keeps (the original's D0). */
void akuma::ashura_senku_windup(uint16_t state_index, uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	uint16_t offset = (uint16_t)((state_index & ~0xFFu) | frame);
	cycles((int8_t)frame < 0 ? 22 : 20);
	if ((int8_t)frame >= 0)
	{
		offset &= 0xFFu;
		cycles((offset < 0x10u) ? 26 : 24);
		if (offset >= 0x10u)
		{
			offset = (uint16_t)(0u - (offset - 0x10u));
			cycles(12);
		}
		player->draw_offset_x = offset;
		cycles(22);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->draw_offset_x = 0u;
	player->air_state = 1u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x500u;
	uint16_t index = (uint16_t)((offset & ~0xFFu) | my.ashura_senku_strength);
	index = (uint16_t)(index * 2u);
	my.ashura_senku_stop_speed = akuma_ashura_senku_glide_start_ashura_senku_stop_speed[(int16_t)index / 2];
	index = (uint16_t)(index * 2u);
	player->vel_x = akuma_ashura_senku_glide_start_vel_x[(int16_t)index / 2];
	player->accel_x = akuma_ashura_senku_glide_start_accel_x[(int16_t)index / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 204 : 202);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The Ashura Senku's glide (the player's and the CPU's: the original's two copies, each with its own stop
   speed): slows (apply_friction), and stops against the side of the stage it moves to (cornered_flag 1
   moving left, 2 right) or under the stop speed; faces its latched way. */
void akuma::senku_glide(const uint16_t &stop_speed)
{
	const auto stop = [&] {
		player->substate += 2u;
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(48);
		player->facing = player->facing_latch;
		cycles(36);
	};

	cycles(18);
	apply_friction(player);
	uint8_t side = 1u;
	cycles((player->vel_x < 0) ? 26 : 24);
	if (player->vel_x >= 0)
	{
		side = 2u;
		cycles(4);
	}
	cycles((side == player->cornered_flag) ? 22 : 20);
	if (side == player->cornered_flag)
	{
		stop();
		return;
	}
	uint16_t speed = player->vel_x;
	cycles((int16_t)speed >= 0 ? 22 : 20);
	if ((int16_t)speed < 0)
	{
		speed = (uint16_t)(0u - speed);
		cycles(4);
	}
	const uint16_t least = stop_speed;
	cycles((least <= speed) ? 22 : 20);
	if (least <= speed)
	{
		player->facing = player->facing_latch;
		cycles(36);
		return;
	}
	stop();
}

/* The Ashura Senku's hold: counts its frames down (speed_select_timer's high byte) facing its latched way;
   then lands (its sound) and animates on. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). */
void akuma::ashura_senku_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t left = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((left - 1u) & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		player->facing = player->facing_latch;
		cycles(36);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}

/* The Ashura Senku's recovery: animates to its end, then the sprite trails off and back to neutral. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the
   facing byte the animation loader leaves, the sound pan on the way (the original's D2). */
void akuma::ashura_senku_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->sprite_trails = 0u;
		cycles(26);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Gou Hadouken (and the Shakunetsu Hadouken) by its substate: on the ground, or the air one's. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::gou_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->akuma.gou_hadouken_in_air != 0u) ? 22 : 24);
	if (p_player->akuma.gou_hadouken_in_air == 0u)
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, akuma_gou_hadouken_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case HADOUKEN_START:
			akuma(p_player).hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
			return;
		case HADOUKEN_THROW:
			akuma(p_player).gou_hadouken_projectile(frame_word, loader_facing, sound_third, anim_record, anim_loader);
			return;
		case HADOUKEN_RECOVER:
			hadouken_recover(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(akuma_gou_hadouken_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_gou_hadouken_table_2[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_HADOUKEN_START:
		anim_loader = air_hadouken_start((uint8_t)substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, p_player);
		return;
	case AIR_HADOUKEN_THROW:
		air_hadouken_projectile(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case AIR_HADOUKEN_HOLD:
		akuma(p_player).air_hadouken_hold(frame_word, anim_record);
		return;
	case AIR_HADOUKEN_LAND:
		air_hadouken_land(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_gou_hadouken_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The ground fireball's start (the same steps as ryu::hadouken_start, through Akuma's view of the player
   record): its animation (group 0x4C) by the strength, 3 on for the Shakunetsu Hadouken. 'anim_group' the animation
   group handed to set_animation (the original's D1). */
void akuma::hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.gou_hadouken_strength >> 1;
	cycles((my.special_id == GOU_HADOUKEN) ? 58 : 56);
	if (my.special_id != GOU_HADOUKEN)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	anim_group = 0x4Cu;
	cycles(14);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The ground fireball's throw: when the animation's frame turns negative, the fireball (type 0x0B, its
   variant the strength; the Shakunetsu Hadouken's with spawn_param 0xFF and its own strength) at the
   player, owned by him, and its voice (0x93, 0x169 for player 2); then the special's parameter and the
   animation on. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing the loader left, the sound pan on the way, the special id handed back
   (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'p_object'
   the fireball's slot, as the original leaves A4. */
void akuma::gou_hadouken_projectile(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> fireball = p_object;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = fireball;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, fireball.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		fireball->active = 1u;
		fireball->obj_type = PROJ_GOU_HADOUKEN_0B;
		fireball->pos_x = player->pos_x;
		fireball->pos_y = player->pos_y;
		fireball->facing = player->facing;
		fireball->owner = address_of(player);
		player->owned_object_ptr = address_of(fireball);
		my.attack_button_high = player->human_controlled;
		fireball->variant = my.gou_hadouken_strength;
		cycles((my.special_id != SHAKUNETSU_HADOUKEN) ? 182 : 180);
		if (my.special_id == SHAKUNETSU_HADOUKEN)
		{
			fireball->spawn_param = 0xFFu;
			fireball->variant = my.shakunetsu_hadouken_strength;
			cycles(36);
		}
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(fireball));
		voice_post(0x93u, 0x169u, 0x1500078u, address_of(fireball));
		uint32_t ignored = 0;
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored, fireball.address);
	}
	set_low_byte(loader_facing, my.special_id);
	cycles(32);
	anim_record = special_param_pick((uint8_t)loader_facing);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = fireball;
}

/* The ground fireball's recovery (a copy of chun::kikoken_recover, the same C at its own addresses): counts
   its frames down (speed_select_timer's high byte) animating, then back to neutral. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). */
void akuma::hadouken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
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

/* The air fireball's start: its animation (group 0x54) reset, and the fall. 'anim_group' the animation group handed
   to set_animation (the original's D1). */
uint32_t akuma::air_hadouken_start(uint8_t anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	set_low_word(anim_group, 0x54u);
	cycles(42);
	uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	air_hadouken_fall(anim_group, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
	return anim_loader;
}

/* The air fireball's throw: animates and falls until the animation's frame is past 0; then the fireball
   (type 0x0A, its variant the strength) at the player, owned by him, the frame held at 2, and its sound
   (0x63) on the player's side. p_object the fireball's slot, as the original leaves A4. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte
   the animation loader leaves, the sound pan on the way (the original's D2). 'sound_third' the sound request's third
   longword (the original's D3). 'anim_record' the animation record the advance goes on to, the free list's top
   obj4_alloc leaves (the original's A0). */
void akuma::air_hadouken_projectile(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, ram_ref<struct object> p_object, ram_ref<struct player> p_player)
{
	ram_ptr<struct object> fireball = p_object;
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		air_hadouken_fall(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, p_object.address, p_player);
		return;
	}
	player->substate += 2u;
	player->anim_frame = (player->anim_frame & 0xFF00u) | 0x2u;
	bool none_free = false;
	cycles(50);
	obj4_alloc(anim_record, fireball.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		fireball->active = 1u;
		fireball->obj_type = PROJ_GOU_HADOUKEN_0A;
		fireball->variant = player->akuma.gou_hadouken_strength;
		fireball->pos_x = player->pos_x;
		fireball->pos_y = player->pos_y;
		fireball->facing = player->facing;
		fireball->owner = address_of(player);
		player->owned_object_ptr = address_of(fireball);
		cycles(136);
	}
	frame_word = 0x1390063u;
	set_low_word(sound_third, 0x80u);
	cycles(30);
	p_object = fireball;
	sound_req_by_facing(player, frame_word, loader_facing, sound_third, p_object.address);
}

/* The air fireball's hold: on any animation frame but 2 it moves on; animates. 'frame_word' the frame word the
   animation's advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). */
void akuma::air_hadouken_hold(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 2u)
	{
		player->substate += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The air fireball's landing (a copy of zangief::final_atomic_buster_land_recover, the same C at its own
   addresses): animates, and the fall. 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). */
void akuma::air_hadouken_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles(10);
	air_hadouken_fall(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
}

/* The air fireball's fall (the original has it in each of its three steps): moves (apply_friction), and
   coming down onto the floor goes back to neutral. 'ground_gap' the ground gap floor_clamp leaves, then the neutral
   state's frame word (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound
   request's pan on the way (the original's D2). 'sound_third' the sound request's third longword (the original's
   D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4). 'anim_record' the
   animation record the animation advance leaves (the original's A0). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void akuma::air_hadouken_fall(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, ground_gap, airborne);
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			cycles(12);
			player_return_to_neutral(ground_gap, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* The Goshoryuken by its substate: its start, the lift-off (rising_move_lift_off, which the original has again
   for Akuma), the rise, the fall to the floor, the landing and its end. 'special_id' the register whose high byte
   the substate keeps (the original's D0). 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan
   on the way (the original's D2). 'frames_left' the third register the helpers below leave (the original's D3).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void akuma::goshoryuken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_goshoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYU_START:
		akuma(p_player).goshoryuken_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYU_JUMP:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYU_RISE:
		akuma(p_player).goshoryuken_rise(frame_word, anim_record);
		return;
	case SHORYU_FALL:
		akuma(p_player).goshoryuken_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYU_LANDED:
		anim::high_byte_advance_or_variant_clear(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYU_END:
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_goshoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Goshoryuken's start: its voice (0x97, 0x16D for player 2), its motion by its strength (the four tables) and
   its animation (group 0x4E) by its strength. 'anim_group' the sound request's first word, then the animation group
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'third' the sound request's third longword, left at the voice's (the original's D3).
   'anim_loader' the animation loader entry, the caller's pointer kept across the voice (the original's A4). */
void akuma::goshoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	third = 0x1800054u;
	voice_post(0x97u, 0x16Du, third, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)my.goshoryuken_strength << 2);
	player->vel_x = akuma_goshoryuken_start_data[strength_x4 / 2u];
	player->accel_x = akuma_goshoryuken_start_accel_x[strength_x4 / 2u];
	player->vel_y = akuma_goshoryuken_start_vel_y[strength_x4 / 2u];
	player->accel_y = akuma_goshoryuken_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = ((strength_x4 & ~0xFFu) | my.goshoryuken_strength) >> 1;
	bool negative = false;
	anim_group = 0x4Eu;
	cycles(156);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Goshoryuken's rise: moves (move_integrate_a9220, with its x motion turned for it facing left) until its x
   speed goes negative, then stops sideways and moves on; animates. 'frame_word' the frame word the animation's
   advance leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void akuma::goshoryuken_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles((player->vel_x < 0) ? 22 : 20);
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
		move_integrate_a9220();
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		move_integrate_a9220();
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Goshoryuken's fall: moves; coming down onto the floor lands (its sound) and animates on; else animates on
   animation frame 0 only. 'frame_word' the floor gap floor_clamp leaves, the sound's first word, then the frame word
   (the original's D1). */
void akuma::goshoryuken_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	move_integrate_a9220();
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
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
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The Tatsumaki by its substate: in the air (its start, the spin until it lands, the recovery), or from the ground
   (its start, the rise, the spin, the landing). 'special_id' the register whose high byte the substate keeps (the
   original's D0). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the third register the helpers below leave (the original's D3). */
void akuma::tatsumaki(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->akuma.tatsumaki_in_air == 0u) ? 22 : 24);
	if (p_player->akuma.tatsumaki_in_air != 0u)
	{
		const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, akuma_tatsumaki_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_TATSU_START:
			frame_word = akuma(p_player).air_tatsumaki_start(substate, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSU_SPIN:
			akuma(p_player).air_tatsumaki_spin(p_player->akuma.tatsumaki_frames, p_player->akuma.tatsumaki_descending, frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSU_RECOVER:
			air_tatsumaki_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(akuma_tatsumaki_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_tatsumaki_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TATSU_START:
		akuma(p_player).tatsumaki_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSU_RISE:
		akuma(p_player).tatsumaki_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case TATSU_SPIN:
		/* (the spin, shared with the CPU's: the original has a copy of it here) */
		akuma(p_player).tatsumaki_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSU_LAND:
		tatsumaki_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_tatsumaki_substate_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air Tatsumaki's start: its spin's frames and descent cleared; rising, and from 0x50 up, it falls slower
   (accel_y 0x20); not rising, its push by its strength (forward, backward facing left, turned where he already moves
   the other way); its spins by its strength (speed_select_timer's high byte), friction, its voice, its animation
   (group 0x50, 7 further by its strength). 'strength_index' the register whose high byte the substate keeps, then
   the strength (the original's D0). 'loader_facing' the facing byte the animation loader leaves, the sound pan on
   the way (the original's D2). 'third' the voice's third longword, left at the voice's (the original's D3).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). Hands back the animation group (the original's D1). */
uint32_t akuma::air_tatsumaki_start(uint16_t strength_index, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.tatsumaki_frames = 0u;
	my.tatsumaki_descending = 0u;
	cycles((player->vel_y < 0) ? 70 : 68);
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
	cycles((player->vel_y < 0) ? 26 : 24);
	if (player->vel_y >= 0)
	{
		strength_index = my.tatsumaki_strength;
		push = TABLE16(akuma_tatsumaki_start_data, strength_index);
		cycles((player->facing != FACING_LEFT) ? 60 : 58);
		if (player->facing != FACING_LEFT)
		{
			const uint16_t vel_x = player->vel_x;
			const bool backward = vel_x >> 15;
			cycles((vel_x == 0u) ? 22 : 20);
			if (vel_x != 0u)
			{
				cycles((!backward) ? 10 : 8);
				if (backward)
				{
					push = (uint16_t)(0u - push);
					cycles(4);
				}
			}
		}
		else
		{
			push = (uint16_t)(0u - push);
			const uint16_t vel_x = player->vel_x;
			const bool backward = vel_x >> 15;
			cycles((vel_x == 0u) ? 26 : 24);
			if (vel_x != 0u)
			{
				cycles(backward ? 10 : 8);
				if (!backward)
				{
					push = (uint16_t)(0u - push);
					cycles(14);
				}
			}
		}
	}
	player->vel_x += push;
	const uint16_t strength = (uint16_t)((strength_index & ~0xFFu) | my.tatsumaki_strength);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)strength >> 1 & 0xFFu) << 8u);
	cycles(70);
	apply_friction(player);
	cycles(18);
	tatsumaki_voice(strength, anim_loader, loader_facing, third);
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 7u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The air Tatsumaki's spin until it lands (the player's and the CPU's: the original's two copies, but for their
   fields: 'frames', 'descending'): moves; on the floor (floor_clamp) it lands: the throw lockout at random, the
   landing's animation (0xB of group 0x50) and sound. In the air it animates, and at each animation's end (until it
   descends) its spin sound and one spin less (speed_select_timer's high byte): the spins spent, it descends
   (accel_y 0x50, animation 0xA). Counts its frames. 'frame_word' the floor gap, the sound's first word, the
   animation group, then the frame word (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to
   (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::air_tatsumaki_spin(uint8_t &frames, uint8_t &descending, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((player->vel_y >= 0) ? 22 : 20);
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
			uint32_t anim_index = 0xBu;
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
				uint32_t anim_index = 0xAu;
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

/* The air Tatsumaki's recovery (a copy of ken::air_tatsumaki_recover, the same C at its own addresses): its sound (by
   the player) while it spun fewer than 0x1A frames; animates, back to neutral at the animation's end. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void akuma::air_tatsumaki_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)p_player->akuma.tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)p_player->akuma.tatsumaki_frames < 0x1A)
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

/* The Tatsumaki's start from the ground: its voice, its spins by its strength (speed_select_timer's high byte:
   half the strength), its push forward by its strength (the table), its jump (0x400 up, falling at 0x60, in the
   air) and its animation (group 0x50) by its strength. 'anim_group' the voice's strength, then the animation group
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'third' the sound request's third longword, left at the voice's (the original's D3).
   'anim_loader' the animation loader entry, the caller's pointer kept across the voice (the original's A4). */
void akuma::tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	tatsumaki_voice(anim_group, anim_loader, loader_facing, third);
	const uint8_t strength = my.tatsumaki_strength;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((strength >> 1 & 0xFFu) << 8u);
	player->vel_x = akuma_tatsumaki_start_b_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 100 : 98);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x400;
	player->accel_y = 0x60;
	player->pos_y_frac = 0u;
	player->air_state = 1u;
	uint32_t anim_index = my.tatsumaki_strength >> 1;
	bool negative = false;
	anim_group = 0x50u;
	cycles(102);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Tatsumaki's rise: moves until it falls (its y speed negative), then the spin's animation (3 further by its
   strength, group 0x50). 'frame_word' the frame word the animation advance leaves, or the spin's animation group
   (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void akuma::tatsumaki_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	move_integrate_a9220();
	cycles((player->vel_y >= 0) ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 3u);
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0x50u;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Tatsumaki's landing: moves until it is on the floor (floor_clamp), animating; there, on the ground, the
   throw lockout at random, and back to neutral. 'frame_word' the floor gap, the random taps, then the frame word
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared for the return to
   neutral (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). */
void akuma::tatsumaki_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).move_integrate_a9220();
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(54);
	loader_facing = 0u;
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's voice: sound 0x81 (0x157 for player 2), panned by his facing, between a save and a restore of
   the sound registers. 'strength' the sound request's first word, saved (the original's D1). 'kept_pointer' the
   caller's pointer, saved (the original's A4). 'sound_pan' the caller's pan, saved and restored (the original's
   D2). 'sound_third' the sound request's third longword, left at the voice's (the original's D3). */
void akuma::tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &sound_pan, uint32_t &sound_third)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	sound_req_save(strength, sound_pan, sound_third, 0u, kept_pointer);
	sound_third = 0x180004Cu;
	voice_post(0x81u, 0x157u, sound_third, kept_pointer);
	cycles(10);
	sound_request_restore(ignored, sound_pan, sound_third, ignored_2, ignored_3);
}

/* A voice: sound 'sound_p1' for player 1 ('sound_p2' for player 2), panned by his facing, with 'third'
   (sound_req_post) for the object 'kept_pointer': the Gou Hadouken's, the Goshoryuken's and the Tatsumaki's voices
   (the player's and the CPU's). */
void akuma::voice_post(uint16_t sound_p1, uint16_t sound_p2, uint32_t third, uint32_t kept_pointer)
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

/* The CPU's move (cpu_ai): outside the hit freeze its stand action (akuma_cpu_attack); in it
   counts the freeze down and notes a hit landed (cpu_hit_landed). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void akuma::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter == 0u)
	{
		akuma_cpu_attack(char_x4, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	}
	player->hitfreeze_counter--;
	player->akuma.cpu_hit_landed = 1u;
	cycles(48);
}

/* The CPU's standing punch by its strength (action_anim_sel): light, medium or heavy (Ken's cpu_punch). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void akuma::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, akuma_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_punch_light(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_punch_medium(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_punch_heavy(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's standing light punch by its substate: its start (a copy of cpu_light_punch_start in the
   original), its animation. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
void akuma::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_punch_start(p_player, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's normal's animation (also the crouching one's, akuma_cpu_crouch; Ryu's and Ken's
   cpu_normal_animate in cpu_characters.cpp is the same code): when it ends, the CPU's neutral (cpu_neutral_pick);
   at a frame whose low byte is 0, or while ai_projectile_gate
   holds it, it animates; else the substate back to 0 and, by the CPU's stand checks, its neutral pose's action or
   its next stand action. 'push_scratch' the push
   scratch the CPU helpers leave (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::cpu_normal_animate(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cpu_neutral_pick(frame_slot, sound_pan, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	cycles(20);
	bool zero = false;
	player_methods(p_player).ai_projectile_gate(frame_slot, sound_pan, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->substate = 0u;
	cycles(36);
	uint32_t action_index = 0;
	player_methods(p_player).cpu_stand_checks(action_index, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_slot, sound_pan, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	akuma_cpu_attack((uint16_t)action_index, frame_slot, sound_pan, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The CPU's standing medium punch by its substate. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the
   original's D4). */
void akuma::cpu_punch_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_strong_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		akuma(p_player).cpu_strong_start(2u, 0x1Fu, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	default:
		cpu_strong_substate(substate, akuma_cpu_strong_substate_table_ADDRESS, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The CPU's standing medium or heavy normal's substates after its start (the original's four tables have
   them the same): its animation, the throw's turn, hit and end. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers
   leave (the original's D4). */
void akuma::cpu_strong_substate(uint16_t substate, uint32_t table_address, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	switch (substate)
	{
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		player_methods(p_player).akuma_cpu_throw_hit(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		/* (a copy of player_flip_and_pick in the original) */
		player_flip_and_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The CPU's standing medium or heavy normal's start (the original's three copies: the medium punch's, the
   heavy punch's, and the heavy kick's, which is the heavy punch's to the byte, its animation group 0x40
   and sound variant 1 too): without a throw try, or when none comes of it, the near step or from the far
   range on the far one (near_step + 1), its animation (group 0x40) and sound; a throw sets the substate
   CPU_THROW_TURN and step 6 and turns the player round (player_turn_flip_start). 'anim_group' the animation group
   handed to set_animation (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound pan on the way (the original's D2). 'overlap_flag' the overlap flag, its low word the throw reach handed
   back (the original's D4). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::cpu_strong_start(uint8_t near_step, uint16_t far_range, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t throw_reach = overlap_flag;

	const auto start = [&] {
		player->substate += 2u;
		player->action_step = near_step;
		cycles((player->x_gap < far_range) ? 58 : 56);
		if (player->x_gap >= far_range)
		{
			player->action_step = near_step + 1u;
			cycles(16);
		}
		set_low_word(anim_group, 0x40u);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
		set_low_word(overlap_flag, throw_reach);
	};

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		start();
		return;
	}
	uint32_t kind = 0u;
	bool no_throw = false;
	cycles(22);
	throw_attempt_grounded(kind, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 8);
	if (!no_throw)
	{
		player->substate = CPU_THROW_TURN;
		player->action_step = 6u;
		cycles(42);
		anim_loader = player_turn_flip_start(player, anim_group, loader_facing, anim_record);
		set_low_word(overlap_flag, throw_reach);
		return;
	}
	start();
}

/* The CPU's standing heavy punch by its substate. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the
   original's D4). */
void akuma::cpu_punch_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_stand_action_stand_punch_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		akuma(p_player).cpu_strong_start(4u, 0x29u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	default:
		cpu_strong_substate(substate, akuma_stand_action_stand_punch_heavy_table_ADDRESS, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The CPU's standing kick by its strength (action_anim_sel): light, medium or heavy (Ken's cpu_kick). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void akuma::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, akuma_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		cpu_kick_light(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's standing light kick by its substate: its start (a copy of cpu_light_kick_start in the
   original), its animation. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'third' the sound request's third longword (the original's D3). */
void akuma::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_kick_start(p_player, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_normal_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's standing medium kick by its substate. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the
   original's D4). */
void akuma::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_stand_action_stand_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		akuma(p_player).cpu_kick_medium_start(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	default:
		cpu_strong_substate(substate, akuma_stand_action_stand_kick_medium_table_ADDRESS, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The CPU's standing medium kick's start: without a throw try, or when none comes of it (the kick's), the
   step 2 at no gap, else 3, its animation (group 0x42) and sound; a throw sets the substate
   CPU_THROW_TURN and step 6 and turns the player round (player_turn_flip_start). 'anim_group' the animation group
   handed to set_animation (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound pan on the way (the original's D2). 'overlap_flag' the overlap flag, its low word the throw reach handed
   back (the original's D4). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::cpu_kick_medium_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t throw_reach = overlap_flag;

	const auto start = [&] {
		player->substate += 2u;
		player->action_step = 2u;
		cycles((player->x_gap == 0u) ? 54 : 52);
		if (player->x_gap != 0u)
		{
			player->action_step = 3u;
			cycles(16);
		}
		set_low_word(anim_group, 0x42u);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		cycles(14);
		sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
		set_low_word(overlap_flag, throw_reach);
	};

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		start();
		return;
	}
	uint32_t kind = 1u;
	bool no_throw = false;
	cycles(22);
	throw_attempt_grounded(kind, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, no_throw);
	cycles(no_throw ? 10 : 8);
	if (!no_throw)
	{
		player->substate = CPU_THROW_TURN;
		player->action_step = 6u;
		cycles(42);
		anim_loader = player_turn_flip_start(player, anim_group, loader_facing, anim_record);
		set_low_word(overlap_flag, throw_reach);
		return;
	}
	start();
}

/* The CPU's standing heavy kick by its substate. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'overlap_flag' the push overlap flag the CPU helpers leave (the
   original's D4). */
void akuma::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_stand_action_stand_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		akuma(p_player).cpu_strong_start(4u, 0x29u, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	default:
		cpu_strong_substate(substate, akuma_stand_action_stand_kick_heavy_table_ADDRESS, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The CPU's crouching normal's start (Ryu's cpu_crouch_start): its step half its strength, with its sound, its
   animation (group 0x44 for the punch's, 0x46 for the kick's), and animates. 'frame_word' the step, the sound
   request's first word, then the frame word the animation advance leaves (the original's D1). 'third' the sound request's third longword (the original's D3).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void akuma::cpu_crouch_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	set_low_byte(frame_word, player->action_anim_sel >> 1);
	player->action_step = frame_word;
	cycles(74);
	sound_req_variant((uint8_t)frame_word, player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x44u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 26 : 24);
	if (player->action_phase != ATTACK_PUNCH)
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

/* The CPU's Ashura Senku by its substate. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). */
void akuma::cpu_ashura_senku(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_ashura_senku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SENKU_START:
		akuma(p_player).senku_start((uint8_t)substate, 0x58u, frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SENKU_WINDUP:
		akuma(p_player).cpu_senku_windup(substate, frame_word, anim_record);
		return;
	case SENKU_GLIDE:
		akuma(p_player).senku_glide(p_player->akuma.cpu_ashura_senku_stop_speed);
		return;
	case SENKU_HOLD:
		akuma(p_player).cpu_senku_hold(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case SENKU_RECOVER:
		cpu_senku_recover(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_ashura_senku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ashura Senku's windup: as the player's (ashura_senku_windup), with its hold, stop speed, speed
   and slowing by the CPU's move variant (cpu_move_variant). 'frame_word' the frame word the animation's advance
   leaves (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'state_index' the register whose high byte the table index keeps (the original's D0). */
void akuma::cpu_senku_windup(uint16_t state_index, uint32_t &frame_word, uint32_t &anim_record)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((int8_t)frame < 0 ? 22 : 20);
	if ((int8_t)frame >= 0)
	{
		uint16_t offset = frame;
		cycles((offset < 0x10u) ? 26 : 24);
		if (offset >= 0x10u)
		{
			offset = (uint16_t)(0u - (offset - 0x10u));
			cycles(12);
		}
		player->draw_offset_x = offset;
		cycles(22);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->draw_offset_x = 0u;
	player->air_state = 1u;
	uint16_t index = (uint16_t)((state_index & ~0xFFu) | player->cpu_move_variant);
	my.cpu_ashura_senku_timer = akuma_stand_action_phase_a_animate_cpu_ashura_senku_timer[(int16_t)index];
	index = (uint16_t)(index * 2u);
	my.cpu_ashura_senku_stop_speed = akuma_stand_action_phase_a_animate_cpu_ashura_senku_stop_speed[(int16_t)index / 2];
	index = (uint16_t)(index * 2u);
	player->vel_x = akuma_stand_action_phase_a_animate_vel_x[(int16_t)index / 2];
	player->accel_x = akuma_stand_action_phase_a_animate_accel_x[(int16_t)index / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 210 : 208);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The CPU's Ashura Senku's hold: counts its frames down (cpu_ashura_senku_timer) facing its latched way;
   then lands (its sound) and animates on. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). */
void akuma::cpu_senku_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint8_t left = my.cpu_ashura_senku_timer;
	my.cpu_ashura_senku_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		player->facing = player->facing_latch;
		cycles(36);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frames_left = 1u;
	cycles(26);
	anim::advance(player, frame_word, anim_record);
}

/* The CPU's Ashura Senku's recovery: animates to its end, then the sprite trails off and the CPU's
   neutral. 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's
   D2). */
void akuma::cpu_senku_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->sprite_trails = 0u;
		cycles(26);
		loader_facing = 0u;
		cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The CPU's big fireball's throw (Ken's cpu_hadouken_fireball): when the animation's frame turns negative, the
   fireball (type 0x0C, its variant the strength, the CPU's human flag in obj_work_80; spawn_param 0xFF with a move
   variant, else 1) at the player, owned by him, and its voice (0x93, 0x169 for player 2) where there is room for it
   (obj4_alloc); then the special's parameter (the Shakunetsu Hadouken's with a move variant) and the animation on.
   'frame_word' the frame word the animation advance leaves, the sound request's first word kept across it (the
   original's D1). 'loader_facing' the facing the loader left, the special id handed back (the original's D2).
   'third' the sound request's third word kept across it (the original's D3). 'anim_record' the animation record
   the advance goes on to (the original's A0). 'p_object' the fireball's slot, as the original leaves A4. */
void akuma::cpu_hadouken_fireball(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	const uint32_t kept_facing = loader_facing;
	ram_ptr<struct object> fireball = p_object;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		loader_facing = kept_facing;
		p_object = fireball;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, fireball.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		fireball->active = 1u;
		fireball->obj_type = PROJ_AKUMA_PROJECTILE_0C;
		fireball->pos_x = player->pos_x;
		fireball->pos_y = player->pos_y;
		fireball->facing = player->facing;
		fireball->variant = player->action_anim_sel;
		fireball->obj_work_80 = player->human_controlled;
		fireball->owner = address_of(player);
		player->owned_object_ptr = address_of(fireball);
		/* (the original writes spawn_param twice) */
		fireball->spawn_param = 0u;
		fireball->spawn_param = 1u;
		cycles((player->cpu_move_variant == 0u) ? 210 : 208);
		if (player->cpu_move_variant != 0u)
		{
			fireball->spawn_param = 0xFFu;
			cycles(16);
		}
		cycles(18);
		sound_req_save(frame_word, kept_facing, third, 0u, address_of(fireball));
		voice_post(0x93u, 0x169u, 0x1500078u, address_of(fireball));
		uint32_t discarded_pan = 0, ignored = 0;
		cycles(18);
		sound_request_restore(frame_word, discarded_pan, third, ignored, fireball.address);
	}
	uint32_t special = GOU_HADOUKEN;
	cycles((player->cpu_move_variant == 0u) ? 26 : 24);
	if (player->cpu_move_variant != 0u)
	{
		special = SHAKUNETSU_HADOUKEN;
		cycles(4);
	}
	cycles(20);
	anim_record = special_param_pick((uint8_t)special);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	loader_facing = special;
	p_object = fireball;
}

/* The CPU's air fireball's throw (entry 2 of akuma_cpu_air_hadouken's table at 0x0B81C6): animates; on
   frame 0 the CPU's jump's landing check (akuma_cpu_jump_land_check); else the fireball (type 0x0A, its variant
   the strength) at the player, owned by him, the frame held at 2, and its sound (0x63, sound_req_by_facing).
   'frame_word' the frame word the animation advance leaves, the sound's first word on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'frames_left' handed to the landing check; the sound's third word (its low word 0x80) (the original's D3).
   'anim_record' the animation record the advance goes on to, the allocator's list top on the way (the original's
   A0). 'p_object' the fireball's slot, as the original leaves A4 (the landing check's animation loader). */
void akuma::cpu_air_hadouken_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, ram_ref<struct object> p_object, ram_ref<struct player> p_player)
{
	ram_ptr<struct object> fireball = p_object;
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
		akuma_cpu_jump_land_check(frame_word, loader_facing, frames_left, throw_reach, anim_record, fireball.address, player);
	else
	{
		player->substate += 2u;
		player->anim_frame = (player->anim_frame & 0xFF00u) | 0x2u;
		bool none_free = false;
		cycles(50);
		obj4_alloc(anim_record, fireball.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			fireball->active = 1u;
			fireball->obj_type = PROJ_GOU_HADOUKEN_0A;
			fireball->variant = player->action_anim_sel;
			fireball->pos_x = player->pos_x;
			fireball->pos_y = player->pos_y;
			fireball->facing = player->facing;
			fireball->owner = address_of(player);
			player->owned_object_ptr = address_of(fireball);
			cycles(136);
		}
		frame_word = 0x1390063u;
		set_low_word(frames_left, 0x80u);
		cycles(30);
		sound_req_by_facing(player, frame_word, loader_facing, frames_left, fireball.address);
	}
	p_object = fireball;
	p_player = player;
}

/* The CPU's second air fireball (entry 4 of akuma_cpu_air_hadouken's table): on frame 3 (else it
   animates), the frame back to 2, the fireball (type 0x0A, the strength's variant plus 6) at the player in his
   second slot (owned_object2_ptr), its sound (0x63, sound_req_by_facing), and animates. 'frame_word' the frame
   word the animation advance leaves, the sound's first word on the way (the original's D1). 'sound_pan' the
   sound's pan (the original's D2). 'frames_left' the sound's third word (its low word 0x80) (the original's D3).
   'anim_record' the animation record the advance goes on to, the allocator's list top on the way (the original's
   A0). 'p_object' the fireball's slot, as the original leaves A4. */
void akuma::cpu_air_hadouken_second_throw(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &frames_left, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> fireball = p_object;

	cycles(((uint8_t)player->anim_frame != 3u) ? 26 : 24);
	if ((uint8_t)player->anim_frame != 3u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = fireball;
		return;
	}
	player->anim_frame = (player->anim_frame & 0xFF00u) | 0x2u;
	player->substate += 2u;
	bool none_free = false;
	cycles(50);
	obj4_alloc(anim_record, fireball.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		fireball->active = 1u;
		fireball->obj_type = PROJ_GOU_HADOUKEN_0A;
		fireball->variant = player->action_anim_sel;
		fireball->variant += 6u;
		fireball->pos_x = player->pos_x;
		fireball->pos_y = player->pos_y;
		fireball->facing = player->facing;
		fireball->owner = address_of(player);
		player->owned_object2_ptr = address_of(fireball);
		cycles(152);
	}
	frame_word = 0x1390063u;
	set_low_word(frames_left, 0x80u);
	cycles(38);
	sound_req_by_facing(player, frame_word, sound_pan, frames_left, fireball.address);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = fireball;
}

/* The CPU's air fireball's landing (entry 6 of akuma_cpu_air_hadouken's table): animates, and the CPU's
   jump's landing check (akuma_cpu_jump_land_check). 'frame_word' the frame word the animation advance leaves, the
   floor gap on the way (the original's D1). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'player_address' the player record's address (the original's A6). */
void akuma::cpu_air_hadouken_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &player_address)
{
	cycles(18);
	anim::advance(pointer_to(player_address), frame_word, anim_record);
	cycles(10);
	akuma_cpu_jump_land_check(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player_address);
}

/* The CPU's Goshoryuken's leaving the ground (entry 2 of akuma_cpu_goshoryuken's table):
   rising_move_lift_off, of which the original has a copy here (the same C at its own addresses). */
void akuma::cpu_goshoryuken_takeoff(uint32_t &frame_slot, uint32_t &anim_record)
{
	rising_move_lift_off(player, frame_slot, anim_record);
}

/* The CPU's air Tatsumaki's start (entry 0 of akuma_cpu_air_tatsumaki's table at 0x0B83DA): as the
   player's (air_tatsumaki_start), with its y speed not negative and from a height of 0x50 up its y acceleration
   0x20; its push (its table's, by the strength, turned by the facing and the x speed's sign), spins and animation
   by the strength (action_anim_sel), its voice by akuma_tatsumaki_voice. 'strength_index' the substate
   word whose high byte the strength keeps, its low byte the strength when it pushes (the original's D0).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'kept_third' the sound request's third word, kept across the voice (the original's D3). 'anim_loader' the
   animation loader entry, the pointer kept across the voice (the original's A4). Hands back the animation group
   (the original's D1). */
uint32_t akuma::cpu_tatsumaki_start(uint16_t strength_index, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	my.cpu_tatsumaki_frames = 0u;
	my.cpu_tatsumaki_descending = 0u;
	cycles((player->vel_y < 0) ? 70 : 68);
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
	cycles((player->vel_y < 0) ? 26 : 24);
	if (player->vel_y >= 0)
	{
		strength_index = player->action_anim_sel;
		push = TABLE16(akuma_cpu_tatsumaki_start_0B83E0_data, strength_index);
		cycles((player->facing != FACING_LEFT) ? 60 : 58);
		if (player->facing != FACING_LEFT)
		{
			const uint16_t vel_x = player->vel_x;
			const bool backward = vel_x >> 15;
			cycles((vel_x == 0u) ? 22 : 20);
			if (vel_x != 0u)
			{
				cycles((!backward) ? 10 : 8);
				if (backward)
				{
					push = (uint16_t)(0u - push);
					cycles(4);
				}
			}
		}
		else
		{
			push = (uint16_t)(0u - push);
			const uint16_t vel_x = player->vel_x;
			const bool backward = vel_x >> 15;
			cycles((vel_x == 0u) ? 26 : 24);
			if (vel_x != 0u)
			{
				cycles(backward ? 10 : 8);
				if (!backward)
				{
					push = (uint16_t)(0u - push);
					cycles(14);
				}
			}
		}
	}
	player->vel_x += push;
	const uint16_t strength = (uint16_t)((strength_index & ~0xFFu) | player->action_anim_sel);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((uint8_t)strength >> 1 & 0xFFu) << 8u);
	cycles(82);
	apply_friction(player);
	cycles(18);
	akuma_tatsumaki_voice(strength, anim_loader, loader_facing, kept_third);
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 7u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	return anim_group;
}

/* The CPU's air Tatsumaki's spin until it lands (entry 2 of akuma_cpu_air_tatsumaki's table): the player's
   (air_tatsumaki_spin), with the CPU's frames and descent. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to
   (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::cpu_tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	air_tatsumaki_spin(my.cpu_tatsumaki_frames, my.cpu_tatsumaki_descending, frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The CPU's air Tatsumaki's recovery (entry 4 of akuma_cpu_air_tatsumaki's table): its sound (by the
   player) when it spun fewer than 0x1A frames; animates to its end, then its defence and special flags cleared
   and the CPU's neutral. 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way
   (the original's D2). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::cpu_tatsumaki_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((int8_t)player->akuma.cpu_tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)player->akuma.cpu_tatsumaki_frames < 0x1A)
	{
		cycles(18);
		sound_req_by_player_index(player, frame_slot, loader_facing, push_scratch, anim_loader);
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(42);
	cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The Tatsumaki's spin on the ground (entry 4 of akuma_cpu_tatsumaki's table at 0x0B8504, the CPU's, and
   the player's TATSU_SPIN: the original's two copies): at each animation's end its spin sound, and with its
   spins counted out (speed_select_timer's high byte, below 0) it moves on (animation 6 of group 0x50); else
   moves sideways by its x speed and animates. 'frame_word' the frame word the animation advance leaves, the
   sound's first word on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves,
   the sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void akuma::tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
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
			uint32_t anim_index = 6u;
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

/* The CPU's Tatsumaki's landing (entry 6 of akuma_cpu_tatsumaki's table): moves; on the floor
   (floor_clamp), a throw lockout picked at random and the CPU's neutral; else animates. 'frame_word' the floor
   gap, the random taps, then the frame word (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, cleared for the neutral pick (the original's D2). */
void akuma::cpu_tatsumaki_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).move_integrate();
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(52);
	loader_facing = 0u;
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}
