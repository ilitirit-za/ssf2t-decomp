/**
 *    Name:        characters/old/old_zangief.cpp
 *    Description: Zangief as the earlier version (the old roster) has him, as the class old_zangief on the
 *                 player record: his attacks' starts, the motions of his special moves (the Double Lariat's
 *                 and the Quick Double Lariat's three buttons, the Spinning Pile Driver's and the 360 kick's
 *                 spins) and their commits, his reversal, his normals and throws (the holds, the punch leap,
 *                 the kick throw, the air throws) and the special moves themselves (the two lariats, the
 *                 Spinning Pile Driver with its miss's second try, the 360 kick's Atomic Suplex and its run's
 *                 Flying Power Bomb)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The new Zangief (characters/zangief.cpp) is mostly the same moves with newer numbers. The buttons:
 *    LIGHT_PUNCH, MEDIUM_PUNCH, HEAVY_PUNCH, PUNCHES, LIGHT_KICK, MEDIUM_KICK, HEAVY_KICK, KICKS. An attack's
 *    button (action_anim_sel): STRENGTH_LIGHT, STRENGTH_MEDIUM, STRENGTH_HEAVY (0, 2, 4); the spin moves'
 *    strengths count 0, 1, 2.
 */
#include "game.h"

/* The I bank's attack start: on an attack button's edge, the hold timer's low byte cleared, the attack counted
   in attacks_started, action mode ACTION_STAND and, by the action phase, stand_punch_pick (with the stick as
   read) or stand_kick_pick. p_zero set where there was no edge, else as the pick leaves it. 'picked_strength'
   the attack's picked strength, then the jump table's offset (the original's D1). */
void old_zangief::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.hold_timer &= 0xFF00u;
	attacks_started++;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_zangief_input_edge_i_table[action_phase / 2u]);
	cycles(100);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_input_edge_i_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The J bank's attack start: on an attack button's edge, the hold timer's low byte cleared, the attack counted
   in attacks_started, action mode ACTION_CROUCH and, by the action phase, crouch_punch_pick or crouch_kick_pick.
   p_zero set where there was no edge, else as the pick leaves it. 'picked_strength' the attack's picked
   strength, then the jump table's offset (the original's D1). */
void old_zangief::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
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
	my.hold_timer &= 0xFF00u;
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_zangief_input_edge_j_table[action_phase / 2u]);
	cycles(100);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The K bank's attack start: on an attack button's edge, a jumping normal (action mode ACTION_JUMP), the
   punch's or the kick's by the action phase, counted in attacks_started (twice); a plain jump attack (the one
   the normal left my.plain_jump_attack set for) is a normal attack's state, and the result negative. p_zero set
   where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the jump table's
   offset (the original's D1). 'third' handed to the punch and kick picks (the original's D3). 'throw_reach'
   likewise (the original's D4). 'anim_record' likewise (the original's A0). 'anim_loader' likewise (the
   original's A4). */
void old_zangief::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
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
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, old_zangief_input_edge_k_table[action_phase / 2u]);
	cycles(108);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(old_zangief_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	/* (counted twice, as the original does) */
	attacks_started++;
	cycles((my.plain_jump_attack != 0u) ? 38 : 36);
	if (my.plain_jump_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		cycles(40);
		p_negative = true;
		return;
	}
	cycles(20);
	p_negative = false;
}

/* Reads the special moves' motions each frame: the reversal commit latch cleared, then the Double Lariat's three
   punches, the Quick Double Lariat's three kicks, the Spinning Pile Driver's spin, then the 360 kick's spin by
   its step (my.flying_power_bomb_motion_step). 'strength_table' strength table handed to the motion checks, as
   the Spinning Pile Driver's leaves it for the 360 kick's (the original's A0). 'work_word' working word the
   motion checks leave behind (the original's D1). 'third' third value threaded through the motion checks (the
   original's D3). 'kicks' word whose low half takes the spin direction the motion checks leave (the original's
   D4). 'kept_pointer' pointer kept across the motion checks (the original's A4). */
void old_zangief::motion_driver(uint32_t strength_table, uint32_t &work_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kicks, uint32_t &kept_pointer)
{
	uint32_t work = work_word;
	uint32_t other_way_dir = kicks;

	player->reversal_commit_latch = 0u;
	cycles(34);
	punch_triple(work, sound_pan, third, strength_table, kept_pointer);
	cycles(18);
	kick_triple(work, sound_pan, third, strength_table, kept_pointer);
	cycles(18);
	spinning_pile_driver_motion(work, sound_pan, third, other_way_dir, strength_table, kept_pointer);
	cycles(10);
	/* the 360 kick's spin (sound_pan the direction held) */
	const spin_motion spin = flying_power_bomb_spin();
	const uint16_t step = my.flying_power_bomb_motion_step;
	set_low_word(work, old_zangief_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SPIN_FIRST_DIR:
		spin_first_dir(spin, work, sound_pan);
		break;
	case SPIN_SECOND_DIR:
		spin_second_dir(spin, old_zangief_spin_dir_b_data, old_zangief_spin_dir_b_flying_power_bomb_first_dir_data, work, sound_pan, third, other_way_dir);
		break;
	case SPIN_THIRD_DIR:
		sound_pan = spin_next_dir(spin, old_zangief_spin_dir_c_data, work, sound_pan);
		break;
	case SPIN_LAST_DIR:
		/* the last direction reads the kick at once, the window counting up from 0 */
		if (spin_last_dir(spin, old_zangief_spin_last_dir_data, sound_pan))
			flying_power_bomb_strength_pick(strength_table, work, sound_pan, third, other_way_dir, kept_pointer);
		break;
	case SPIN_BUTTON:
		flying_power_bomb_strength_pick(strength_table, work, sound_pan, third, other_way_dir, kept_pointer);
		break;
	default:
		invalid_jump(old_zangief_motion_driver_table_ADDRESS + (int16_t)work);
	}
	work_word = work;
	set_low_word(kicks, other_way_dir);
}

/* The Double Lariat's motion: the three punches pressed together, kept as the reversal to try and, where
   action_hold_plain lets the action go, committed; else with the reversal flag set the reversal commit latch. */
void old_zangief::punch_triple(uint32_t &held, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & PUNCHES;
	cycles((pressed != PUNCHES) ? 54 : 52);
	if (pressed == PUNCHES)
	{
		/* (no test of the commit latch here, unlike the kicks') */
		player->reversal_id = DOUBLE_LARIAT;
		player->reversal_strength = 0u;
		cycles(50);
		bool released = false;
		held = action_hold_plain(released);
		cycles(released ? 10 : 8);
		if (released)
		{
			held = lariat_commit(DOUBLE_LARIAT, sound_pan, third, strength_table, kept_pointer);
			return;
		}
		cycles((player->reversal_flag == 0u) ? 22 : 24);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
}

/* Commits a lariat (special DOUBLE_LARIAT or QUICK_DOUBLE_LARIAT): the special move's state, its substate and
   variant cleared, the attack flag set, the difficulty event, the lariat timer cleared, its sound (0x157/0x81)
   and the special id. The original has it twice, one for each. Hands back the lariat's sound request (the
   original's D1). */
uint32_t old_zangief::lariat_commit(uint8_t special, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(98);
	uint32_t ignored = 0, scratch = 0;
	difficulty_event(ignored, scratch, strength_table);
	my.lariat_timer = 0u;
	uint32_t sound_id = 0x1570081u;
	cycles(46);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	my.special_id = special;
	cycles(40);
	return sound_id;
}

/* The Quick Double Lariat's motion: the three kicks pressed together, kept as the reversal to try (unless the
   Double Lariat's latched this frame) and, where action_hold_plain lets the action go, committed; else with the
   reversal flag set (and the latch clear) the reversal commit latch. */
void old_zangief::kick_triple(uint32_t &held, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & KICKS;
	cycles((pressed != KICKS) ? 54 : 52);
	if (pressed == KICKS)
	{
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			player->reversal_id = QUICK_DOUBLE_LARIAT;
			player->reversal_strength = 0u;
			cycles(32);
		}
		bool released = false;
		cycles(18);
		held = action_hold_plain(released);
		cycles(released ? 10 : 8);
		if (released)
		{
			held = lariat_commit(QUICK_DOUBLE_LARIAT, sound_pan, third, strength_table, kept_pointer);
			return;
		}
		cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
		if (player->reversal_commit_latch == 0u)
		{
			cycles((player->reversal_flag == 0u) ? 22 : 24);
			if (player->reversal_flag != 0u)
			{
				player->reversal_commit_latch = 1u;
				cycles(16);
			}
		}
	}
	cycles(16);
}

/* The reversal check (char_dispatch_e_reversal_entry's): with the reversal flag set and the move's buttons let
   go (action_hold_plain), commits the special move the reversal id names. Hands back p_zero set (and D0 = 0)
   when none is. 'committed' whether a reversal committed (the original's D0). 'scratch' hold scratch, then the
   jump-table word (the original's D1). 'kept_pointer' pointer kept across the reversal handlers (the original's
   A4). */
void old_zangief::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 24);
	if (player->reversal_flag != 0u)
	{
		cycles(18);
		scratch = action_hold_plain(p_zero);
		cycles((!p_zero) ? 10 : 12);
		if (p_zero)
		{
			my.special_id = player->reversal_id;
			scratch = old_zangief_reversal_entry_e_table[my.special_id / 2u];
			cycles(64);
			switch (my.special_id)
			{
			case DOUBLE_LARIAT:
			case QUICK_DOUBLE_LARIAT:
				lariat_reversal(my.special_id, committed, scratch, sound_pan, third, strength_table, kept_pointer, p_zero);
				break;
			case FLYING_POWER_BOMB:
				flying_power_bomb_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
				break;
			case SPINNING_PILE_DRIVER:
				spinning_pile_driver_reversal(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
				break;
			default:
				invalid_jump(old_zangief_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
			}
			return;
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* A lariat as the reversal (special DOUBLE_LARIAT or QUICK_DOUBLE_LARIAT): commits it and hands back D0 = 1,
   not zero. The original has it twice. 'committed' set to 1: the reversal committed (the original's D0).
   'sound_id' takes the lariat sound request (the original's D1). */
void old_zangief::lariat_reversal(uint8_t special, uint32_t &committed, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(18);
	sound_id = lariat_commit(special, sound_pan, third, strength_table, kept_pointer);
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The 360 kick as the reversal: its strength from the reversal's, its throw tried (the box by the strength,
   table 0x09DA56): caught, the Atomic Suplex committed (flying_power_bomb_commit), else the Flying Power Bomb's
   run (flying_power_bomb_miss). Hands back D0 = 1, not zero. 'committed' throw kind for the attempt, then 1:
   the reversal committed (the original's D0). 'scratch' the throw try's sound word, then the difficulty event's
   scratch (the original's D1). 'strength_table' set to the strength throw table's address (the original's A0). */
void old_zangief::flying_power_bomb_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	strength_table = old_zangief_flying_power_bomb_strength_data_ADDRESS;
	my.flying_power_bomb_strength = player->reversal_strength;
	committed = old_zangief_flying_power_bomb_strength_data[my.flying_power_bomb_strength];
	cycles(80);
	throw_attempt_grounded(committed, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(18);
		flying_power_bomb_commit(scratch, strength_table);
	}
	else
	{
		cycles(18);
		flying_power_bomb_miss();
		cycles(10);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The Spinning Pile Driver's motion (a circle, then a punch): runs its step. 'work_word' working word the motion
   step leaves behind (the original's D1). 'held_direction' direction the spin steps leave in the low byte (the
   original's D2). 'one_way_dir' one spin direction (the original's D3). 'other_way_dir' other spin direction (the
   original's D4). 'strength_table' handed to the throw and the commit, which may leave it (the original's A0). */
void old_zangief::spinning_pile_driver_motion(uint32_t &work_word, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const spin_motion spin = spinning_pile_driver_spin();
	const uint16_t step = my.spinning_pile_driver_motion_step;
	set_low_word(work_word, old_zangief_spinning_pile_driver_motion_table[step / 2u]);
	cycles(44);
	uint32_t rng_taps = 0;    /* (the random draw's taps not handed back, unlike the 360 kick's) */
	switch (step)
	{
	case SPIN_FIRST_DIR:
		spin_first_dir(spin, work_word, held_direction);
		break;
	case SPIN_SECOND_DIR:
		spin_second_dir(spin, old_zangief_spin_second_dir_data,
			old_zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data, rng_taps, held_direction, one_way_dir, other_way_dir);
		break;
	case SPIN_THIRD_DIR:
		held_direction = spin_next_dir(spin, old_zangief_spin_next_dir_data, rng_taps, held_direction);
		break;
	case SPIN_LAST_DIR:
		/* the last direction reads the punch at once, the window counting up from 0 */
		if (spin_last_dir(spin, old_zangief_spinning_pile_driver_motion_6_data, held_direction))
			spinning_pile_driver_strength_pick(work_word, held_direction, one_way_dir, other_way_dir, strength_table, kept_pointer);
		break;
	case SPIN_BUTTON:
		spinning_pile_driver_strength_pick(work_word, held_direction, one_way_dir, other_way_dir, strength_table, kept_pointer);
		break;
	default:
		invalid_jump(old_zangief_spinning_pile_driver_motion_table_ADDRESS + (int16_t)work_word);
	}
}

/* The spin motions' records: the Spinning Pile Driver's and the 360 kick's. */
old_zangief::spin_motion old_zangief::spinning_pile_driver_spin(void)
{
	return { my.spinning_pile_driver_motion_step, my.spinning_pile_driver_first_dir, my.spinning_pile_driver_window,
		old_zangief_spinning_pile_driver_motion_windows };
}

old_zangief::spin_motion old_zangief::flying_power_bomb_spin(void)
{
	return { my.flying_power_bomb_motion_step, my.flying_power_bomb_first_dir, my.flying_power_bomb_window, old_zangief_spin_windows };
}

/* Opens a spin's random window for its next step. 'rng_taps' the random number's taps as rng leaves them (the
   original's D1). */
void old_zangief::spin_window_open(const spin_motion &spin, uint32_t &rng_taps)
{
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	spin.window = spin.windows[random & 0x1Fu];
	cycles(46);
}

/* A spin's first step: the first direction held (of the four) picks where the circle starts (the rotation:
   0, 2, 4 or 6), and opens a random window for the next; nothing held, the step stays at its start. The
   original has it twice, one for each spin. 'rotation_out' rotation the first direction starts the spin at (the
   original's D1). 'held_direction' takes the direction read in its low byte (the original's D2). */
void old_zangief::spin_first_dir(const spin_motion &spin, uint32_t &rotation_out, uint32_t &held_direction)
{
	/* (the stick as read, not by facing) */
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		spin.step = 0u;
		cycles(36);
		set_low_byte(held_direction, direction);
		return;
	}
	uint32_t rotation = 0u;
	cycles((direction == 1u) ? 22 : 20);
	if (direction != 1u)
	{
		rotation = 2u;
		cycles((direction == 2u) ? 22 : 20);
		if (direction != 2u)
		{
			rotation = 4u;
			cycles((direction == 8u) ? 22 : 20);
			if (direction != 8u)
			{
				rotation = 6u;
				cycles((direction == 4u) ? 22 : 20);
				if (direction != 4u)
				{
					cycles(16);
					rotation_out = rotation;
					set_low_byte(held_direction, direction);
					return;
				}
			}
		}
	}
	spin.step += 2u;
	spin.rotation = rotation;
	cycles(38);
	spin_window_open(spin, rotation);
	rotation_out = rotation;
	set_low_byte(held_direction, direction);
}

/* A spin's second step: within the window, the next direction one way round or the other (the tables'
   entries for the rotation); the way it goes (the rotation's low bit) is kept for the rest, and a new window
   opens; the window run out, the motion starts again. The original has it twice. 'rng_taps' takes the random
   draw's taps in its low word when a window opens (the original's D1). 'held_direction' the stick direction
   read, in its low byte (the original's D2). 'one_way_dir' the direction the spin's one way expects, in its low
   byte (the original's D3). 'other_way_dir' the direction the spin's other way expects, in its low byte (the
   original's D4). */
void old_zangief::spin_second_dir(const spin_motion &spin, const uint8_t *one_way_dirs, const uint8_t *other_way_dirs, uint32_t &rng_taps, uint32_t &held_direction, uint32_t &one_way_dir, uint32_t &other_way_dir)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		spin.step = 0u;
		cycles(20);
		cycles(16);
		return;
	}
	/* (the stick as read, not by facing) */
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		set_low_byte(held_direction, direction);
		return;
	}
	const uint16_t rotation = spin.rotation;
	const uint8_t one_way = one_way_dirs[rotation];
	const uint8_t other_way = other_way_dirs[rotation];
	uint8_t the_other_way = 0u;
	cycles((direction == one_way) ? 58 : 56);
	if (direction != one_way)
	{
		the_other_way = 1u;
		cycles((direction != other_way) ? 18 : 16);
		if (direction != other_way)
		{
			cycles(16);
			set_low_byte(held_direction, direction);
			set_low_byte(one_way_dir, one_way);
			set_low_byte(other_way_dir, other_way);
			return;
		}
	}
	spin.step += 2u;
	spin.rotation += the_other_way;
	cycles(50);
	uint32_t taps = 0;
	spin_window_open(spin, taps);
	set_low_word(rng_taps, taps);
	set_low_byte(held_direction, direction);
	set_low_byte(one_way_dir, one_way);
	set_low_byte(other_way_dir, other_way);
}

/* A spin's third step: within the window, the next direction round, the one the table holds for the
   rotation, opens the next window. The original has it twice. 'rng_taps' takes the random draw's taps in its
   low word when a window opens (the original's D1). Hands back held_direction with the stick direction read in
   its low byte (the original's D2). */
uint32_t old_zangief::spin_next_dir(const spin_motion &spin, const uint8_t *next_dirs, uint32_t &rng_taps, uint32_t held_direction)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		spin.step = 0u;
		cycles(20);
		cycles(16);
		return held_direction;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	set_low_byte(held_direction, direction);
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		return held_direction;
	}
	const uint8_t next_dir = next_dirs[spin.rotation];
	cycles((direction != next_dir) ? 40 : 38);
	if (direction != next_dir)
	{
		cycles(16);
		return held_direction;
	}
	spin.step += 2u;
	cycles(26);
	uint32_t taps = 0;
	spin_window_open(spin, taps);
	set_low_word(rng_taps, taps);
	return held_direction;
}

/* A spin's last direction: within the window, it closes the circle and leaves the button's window at 0 (true:
   the caller reads the button at once). The original has it twice. 'held_direction' the stick direction read,
   in its low byte (the original's D2). */
bool old_zangief::spin_last_dir(const spin_motion &spin, const uint8_t *last_dirs, uint32_t &held_direction)
{
	const uint8_t window = spin.window;
	spin.window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		spin.step = 0u;
		cycles(20);
		cycles(16);
		return false;
	}
	const uint8_t direction = (uint8_t)player->curr_input & 0xFu;
	set_low_byte(held_direction, direction);
	cycles((direction == 0u) ? 30 : 28);
	if (direction == 0u)
	{
		cycles(16);
		return false;
	}
	const uint8_t last_dir = last_dirs[spin.rotation];
	cycles((direction != last_dir) ? 40 : 42);
	if (direction != last_dir)
	{
		cycles(16);
		return false;
	}
	spin.step += 2u;
	spin.window = 0u;
	cycles(42);
	return true;
}

/* Counts a spin's button window up after the circle: at 0xE the motion starts again. */
void old_zangief::spin_button_window_tick(const spin_motion &spin)
{
	spin.window++;
	cycles((spin.window >= 0xEu) ? 42 : 44);
	if (spin.window >= 0xEu)
	{
		spin.step = 0u;
		cycles(36);
	}
	else
		cycles(20);
}

/* A spin's button after the circle (the Spinning Pile Driver's punch, the 360 kick's kick), pressed or let go:
   the light one (light_bit) at any time of the window, the medium one (light_bit << 1) only within its first
   0xA frames, the heavy one (light_bit << 2) within its first 8 (the window counts up); a medium pressed late
   is a heavy. Hands back the strength (0, 1, 2), or -1 when none counts. The original has it twice.
   'button_word' the buttons tested, in its low word (the original's D1). */
int old_zangief::spin_button_strength(const spin_motion &spin, uint16_t light_bit, uint32_t &button_word)
{
	bool none = false;
	uint32_t buttons = 0;

	set_low_word(button_word, light_bit * 7u);
	cycles(26);
	input_edge((uint16_t)button_word, buttons, none);
	cycles((!none) ? 10 : 8);
	if (none)
	{
		cycles(18);
		input_newly_released((uint16_t)button_word, buttons, none);
		cycles(none ? 10 : 8);
		if (none)
		{
			spin_button_window_tick(spin);
			return -1;
		}
	}
	cycles((buttons & light_bit) != 0u ? 24 : 22);
	if ((buttons & light_bit) != 0u)
		return 0;
	cycles((spin.window > 0xAu) ? 30 : 28);
	if (spin.window <= 0xAu)
	{
		cycles((buttons & (light_bit << 1)) != 0u ? 20 : 18);
		if ((buttons & (light_bit << 1)) != 0u)
			return 1;
	}
	/* the heavy one */
	cycles((spin.window > 8u) ? 30 : 28);
	if (spin.window > 8u)
	{
		cycles(20);
		return -1;
	}
	cycles((buttons & (light_bit << 2)) != 0u ? 20 : 18);
	if ((buttons & (light_bit << 2)) == 0u)
	{
		spin_button_window_tick(spin);
		return -1;
	}
	return 2;
}

/* The Spinning Pile Driver's punch (spin_button_strength): kept as the reversal to try (unless latched, with
   the window left) and, where action_hold_plain lets the action go, its throw tried (the box by the strength,
   table 0x09D7C8, the window left kept): caught, the pile driver committed, else its miss (the grab window).
   'button_word' button word the strength read and hold check use, then the throw try's sound word (the
   original's D1). 'strength_table' handed to the throw and left by the difficulty event (the original's A0). */
void old_zangief::spinning_pile_driver_strength_pick(uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer)
{
	const int strength = spin_button_strength(spinning_pile_driver_spin(), LIGHT_PUNCH, button_word);
	if (strength < 0)
		return;
	my.spinning_pile_driver_strength_pending = (uint8_t)strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = SPINNING_PILE_DRIVER;
		player->reversal_strength = (uint8_t)strength;
		my.grab_window_snapshot = my.spinning_pile_driver_window;
		cycles(48);
	}
	bool released = false;
	cycles(18);
	button_word = action_hold_plain(released);
	cycles((!released) ? 10 : 12);
	if (released)
	{
		uint32_t throw_box = old_zangief_grab_throw_id[strength];
		my.grab_throw_id = throw_box;
		my.grab_strength = my.spinning_pile_driver_strength_pending;
		my.grab_window_left = my.spinning_pile_driver_window;
		cycles(88);
		bool missed = true;    /* (set, as action_hold_plain left the flag the throw is handed) */
		throw_attempt_grounded(throw_box, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (missed)
			spinning_pile_driver_miss();
		else
			spinning_pile_driver_commit(button_word, strength_table);
		return;
	}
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
	cycles(20);
}

/* Commits the Spinning Pile Driver (its throw connected): the special move's state with the pending strength,
   my.grab_connected clear (the throw itself), my.whiff_input_forward by the stick (right not held), the motion
   started again, the attack flag set, immune to throws, the difficulty event. 'scratch' what difficulty_event
   leaves in D1 (the original's D1). 'strength_table' the strength table difficulty_event may leave (the
   original's A0). */
void old_zangief::spinning_pile_driver_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.whiff_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 80 : 78);
	if ((input & 1u) == 0u)
	{
		my.whiff_input_forward = 1u;
		cycles(16);
	}
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.spinning_pile_driver_strength_pending;
	my.spinning_pile_driver_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(166);
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
}

/* Commits the Spinning Pile Driver's miss (its throw did not connect): the special move's state with
   my.grab_connected set (the grab window, during which another punch tries the throw again: punch_throw_check),
   my.grab_input_forward by the stick, the window left from the motion's, the pending strength, the motion
   started again. */
void old_zangief::spinning_pile_driver_miss(void)
{
	my.grab_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 48 : 46);
	if ((input & 1u) == 0u)
	{
		my.grab_input_forward = 1u;
		cycles(16);
	}
	my.grab_quick = 0u;
	my.grab_window_left = my.spinning_pile_driver_window;
	my.grab_connected = 1u;
	my.grab_caught = 0u;
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.spinning_pile_driver_strength_pending;
	my.spinning_pile_driver_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	attacks_started++;
	cycles(204);
}

/* The Spinning Pile Driver as the reversal: its strength from the reversal's, its throw tried (the box by the
   strength, table 0x09D7C8): caught, the pile driver committed, else its miss (with the window it was kept
   with). Hands back D0 = 1, not zero. 'committed' set to 1: the reversal committed (the original's D0).
   'scratch' the throw try's sound word, then the difficulty event's scratch (the original's D1).
   'strength_table' set to the grab throw table's address (the original's A0). */
void old_zangief::spinning_pile_driver_reversal(uint32_t &committed, uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	strength_table = old_zangief_grab_throw_id_ADDRESS;
	my.spinning_pile_driver_strength = player->reversal_strength;
	uint32_t throw_box = old_zangief_grab_throw_id[my.spinning_pile_driver_strength];
	my.grab_throw_id = throw_box;
	my.grab_strength = my.spinning_pile_driver_strength;
	cycles(112);
	throw_attempt_grounded(throw_box, scratch, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (!p_zero)
	{
		cycles(18);
		spinning_pile_driver_commit(scratch, strength_table);
	}
	else
	{
		cycles(18);
		spinning_pile_driver_miss();
		my.grab_window_left = my.grab_window_snapshot;
		cycles(30);
	}
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* The 360 kick's kick (spin_button_strength): kept as the reversal to try (unless latched) and, where
   action_hold_plain lets the action go, its throw tried (the box by the strength, table 0x09DA56): caught, the
   Atomic Suplex committed (flying_power_bomb_commit), else the Flying Power Bomb's run (flying_power_bomb_miss).
   'saved_pointer' handed to the throw (the original's A0). 'button_word' button word the strength read and hold
   check use, then the throw try's sound word (the original's D1). */
void old_zangief::flying_power_bomb_strength_pick(uint32_t saved_pointer, uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &kept_pointer)
{
	const int strength = spin_button_strength(flying_power_bomb_spin(), LIGHT_KICK, button_word);
	if (strength < 0)
		return;
	my.flying_power_bomb_strength_pending = (uint8_t)strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FLYING_POWER_BOMB;
		player->reversal_strength = (uint8_t)strength;
		cycles(28);
	}
	bool released = false;
	cycles(18);
	button_word = action_hold_plain(released);
	cycles((!released) ? 10 : 12);
	if (released)
	{
		uint32_t throw_box = old_zangief_flying_power_bomb_strength_data[strength];
		cycles(36);
		bool missed = true;    /* (set, as action_hold_plain left the flag the throw is handed) */
		throw_attempt_grounded(throw_box, button_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 12);
		if (missed)
			flying_power_bomb_miss();
		else
		{
			uint32_t ignored = 0;
			flying_power_bomb_commit(button_word, ignored);
		}
		return;
	}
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
	cycles(20);
}

/* Commits the 360 kick's throw, the Atomic Suplex: my.fab_input_forward by the stick (right not held),
   my.grab_connected clear, the special move's state with the pending strength, the motion started again, the
   attack flag set, immune to throws, the difficulty event. 'scratch' what difficulty_event leaves in D1 (the
   original's D1). 'strength_table' the strength table difficulty_event may leave (the original's A0). */
void old_zangief::flying_power_bomb_commit(uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t ignored = 0;

	my.fab_input_forward = 0u;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) != 0u ? 48 : 46);
	if ((input & 1u) == 0u)
	{
		my.fab_input_forward = 1u;
		cycles(16);
	}
	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.special_id = FLYING_POWER_BOMB;
	player->state = PLAYER_SPECIAL_MOVE;
	my.flying_power_bomb_strength = my.flying_power_bomb_strength_pending;
	my.flying_power_bomb_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	attacks_started++;
	cycles(198);
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
}

/* Commits the 360 kick's miss (its throw did not connect): the special move's state with my.grab_connected set
   (the Flying Power Bomb's run at the opponent, nothing caught yet), the pending strength, the motion started
   again. */
void old_zangief::flying_power_bomb_miss(void)
{
	my.grab_connected = 1u;
	my.grab_caught = 0u;
	my.special_id = FLYING_POWER_BOMB;
	player->state = PLAYER_SPECIAL_MOVE;
	my.flying_power_bomb_strength = my.flying_power_bomb_strength_pending;
	my.flying_power_bomb_motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	attacks_started++;
	cycles(168);
}

/* The standing punch: the light's, the medium's or the heavy's by the action_anim_sel. 'sound_id' jump-table
   word, then what the strength handlers leave (the original's D1). */
void old_zangief::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_zangief_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		stand_punch_light(sound_id, sound_pan, third, kept_pointer, p_zero);
		break;
	case STRENGTH_MEDIUM:
		stand_punch_medium(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case STRENGTH_HEAVY:
		stand_punch_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light punch: its sound, the far step (1) or within 0x28 the near one (0), and the chain's
   record (the hold timer's low byte 1, the near range 0x28, the button LIGHT_PUNCH). p_zero clear. 'sound_id'
   sound request word (the original's D1). 'sound_pan' sound pan threaded to the request (the original's D2).
   'third' third value threaded to the request (the original's D3). 'kept_pointer' pointer kept across the
   request (the original's A4). */
void old_zangief::stand_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 1u;
	cycles((player->x_gap > 0x28u) ? 42 : 40);
	if (player->x_gap <= 0x28u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	set_low_byte(my.hold_timer, 1u);
	my.near_range = 0x28u;
	my.near_action_step = 0u;
	my.far_action_step = 1u;
	my.attack_button = LIGHT_PUNCH;
	cycles(100);
	p_zero = false;
}

/* The standing medium punch: with the stick left or right (curr_input & 3), the throw (box 0), the punch leap
   (STAND_PUNCH_LEAP) when it connects; else the punch (its sound, step 2). p_zero clear. */
void old_zangief::stand_punch_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		uint32_t throw_box = 0u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		cycles(p_zero ? 10 : 8);
		if (!p_zero)
		{
			player->action_step = STAND_PUNCH_LEAP;
			cycles(36);
			return;
		}
	}
	cycles(22);
	sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 2u;
	cycles(36);
	p_zero = false;
}

/* The standing heavy punch: with the stick left or right (curr_input & 3), the throw (box 3), its hold
   (HOLD_PUNCH, STAND_PUNCH_THROW) when it connects; else the punch (its sound, step 3). p_zero clear. */
void old_zangief::stand_punch_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways != 0u)
	{
		uint32_t throw_box = 3u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		cycles(p_zero ? 10 : 8);
		if (!p_zero)
		{
			my.hold_move = HOLD_PUNCH;
			player->action_step = STAND_PUNCH_THROW;
			cycles(52);
			return;
		}
	}
	cycles(22);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 3u;
	cycles(36);
	p_zero = false;
}

/* The standing kick: the light's, the medium's (both the shared ones: the original has its own copies) or the
   heavy's by the action_anim_sel. 'sound_id' jump-table word, then what the strength handlers leave (the
   original's D1). */
void old_zangief::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, old_zangief_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		zangief_stand_kick_light(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copy) */
		break;
	case STRENGTH_MEDIUM:
		zangief_stand_kick_medium(curr_input, player, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);    /* (the original has its own copy) */
		break;
	case STRENGTH_HEAVY:
		stand_kick_heavy(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing heavy kick without its throw: its sound, step 4, within 0x38 step 5. The original has it twice,
   in stand_kick_heavy. 'sound_id' sound request word (the original's D1). 'sound_pan' sound pan threaded to the
   request (the original's D2). 'third' third value threaded to the request (the original's D3). 'kept_pointer'
   pointer kept across the request (the original's A4). */
void old_zangief::heavy_kick_start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(22);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 4u;
	cycles((player->x_gap > 0x38u) ? 42 : 40);
	if (player->x_gap <= 0x38u)
	{
		player->action_step = 5u;
		cycles(16);
	}
	cycles(20);
}

/* The standing heavy kick: with the stick left or right (curr_input & 3), the throw (box 1), its hold
   (HOLD_KICK, STAND_KICK_PUNCH_THROW, my.hold_timer 0xB4) when it connects; else, and without, the kick
   (heavy_kick_start). p_zero clear. */
void old_zangief::stand_kick_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool missed = p_zero;

	const uint16_t sideways = curr_input & 3u;
	cycles((sideways == 0u) ? 18 : 16);
	if (sideways == 0u)
		heavy_kick_start(sound_id, sound_pan, third, kept_pointer);
	else
	{
		uint32_t throw_box = 1u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, missed);
		cycles(missed ? 10 : 8);
		if (missed)
			heavy_kick_start(sound_id, sound_pan, third, kept_pointer);
		else
		{
			my.hold_move = HOLD_KICK;
			my.hold_timer = 0xB4u;
			player->action_step = STAND_KICK_PUNCH_THROW;
			cycles(68);
		}
	}
	p_zero = false;
}

/* The crouching punch: the light's, the medium's or the heavy's by the action_anim_sel. 'work_word' jump-table
   word, then what the strength handlers leave (the original's D1). */
void old_zangief::crouch_punch_pick(uint8_t curr_input, uint32_t &work_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(work_word, old_zangief_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		crouch_punch_light(work_word, sound_pan, third, kept_pointer, p_zero);
		break;
	case STRENGTH_MEDIUM:
		crouch_punch_or_throw(1u, curr_input, work_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	case STRENGTH_HEAVY:
		crouch_punch_or_throw(2u, curr_input, work_word, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_stand_kick_pick_table_ADDRESS + (int16_t)work_word);
	}
}

/* The crouching light punch: its sound, step 0, and the chain's record (the hold timer's low byte 1, the near
   range 0, both steps 0, the button LIGHT_PUNCH). p_zero clear. 'sound_id' sound request word (the original's
   D1). 'sound_pan' sound pan threaded to the request (the original's D2). 'third' third value threaded to the
   request (the original's D3). 'kept_pointer' pointer kept across the request (the original's A4). */
void old_zangief::crouch_punch_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = 0u;
	set_low_byte(my.hold_timer, 1u);
	my.near_range = 0u;
	my.near_action_step = 0u;
	my.far_action_step = 0u;
	my.attack_button = LIGHT_PUNCH;
	cycles(116);
	p_zero = false;
}

/* The crouching medium or heavy punch (strength 1 or 2): with the stick left, right or down (curr_input & 7),
   the throw (box 8), its hold (HOLD_CROUCH_PUNCH, CROUCH_PUNCH_THROW) when it connects; else the punch (its
   sound and step by the strength). p_zero clear. The original has it twice, one for each. */
void old_zangief::crouch_punch_or_throw(uint8_t strength, uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint16_t stick = curr_input & 7u;
	cycles((stick == 0u) ? 18 : 16);
	if (stick != 0u)
	{
		uint32_t throw_box = 8u;
		cycles(22);
		throw_attempt_grounded(throw_box, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		cycles(p_zero ? 10 : 8);
		if (!p_zero)
		{
			my.hold_move = HOLD_CROUCH_PUNCH;
			player->action_step = CROUCH_PUNCH_THROW;
			cycles(52);
			return;
		}
	}
	cycles(22);
	sound_req_variant(strength, player, sound_id, sound_pan, third, kept_pointer);
	player->action_step = strength;
	cycles(36);
	p_zero = false;
}

/* The crouching kick: its sound and step by the strength (action_anim_sel / 2); the light one keeps the
   chain's record (the near range 0, both steps 0, the button LIGHT_KICK). p_zero clear. 'sound_id' sound request
   word (the original's D1). 'sound_pan' sound pan threaded to the request (the original's D2). 'third' third
   value threaded to the request (the original's D3). 'kept_pointer' pointer kept across the request (the
   original's A4). */
void old_zangief::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = (uint8_t)(uint16_t)((int16_t)player->action_anim_sel >> 1);
	cycles(42);
	sound_req_variant(strength, player, sound_id, sound_pan, third, kept_pointer);
	my.hold_timer &= 0xFF00u;
	const uint8_t step = (uint8_t)((int8_t)player->action_anim_sel >> 1);
	player->action_step = step;
	cycles((step == 0u) ? 58 : 56);
	if (step != 0u)
	{
		cycles(20);
		p_zero = false;
		return;
	}
	my.hold_timer &= 0xFF00u;
	my.near_range = 0u;
	my.near_action_step = 0u;
	my.far_action_step = 0u;
	my.attack_button = LIGHT_KICK;
	cycles(100);
	p_zero = false;
}

/* The jumping punch: the hold timer's low byte cleared, the light's, the medium's or the heavy's by the
   action_anim_sel, then its animation (group 0x48, by the step). 'anim_group' jump-table word, then the
   animation group set (the original's D1). 'third' third value threaded to the strength handlers (the
   original's D3). 'throw_reach' reach value threaded to the air throw's try (the original's D4). 'anim_record'
   animation record threaded to the throw's try and the animation set (the original's A0). 'anim_loader' kept
   pointer in; takes the animation loader set (the original's A4). */
void old_zangief::jump_punch_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	my.hold_timer &= 0xFF00u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_zangief_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_punch_light(anim_loader, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_punch_medium(curr_input, anim_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_punch_heavy(curr_input, anim_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(old_zangief_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	uint32_t new_loader = 0;
	bool negative = false;
	set_low_word(anim_group, 0x48u);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, new_loader, negative);
	cycles(20);
	anim_loader = new_loader;
}

/* The jumping light punch: its sound, step 0, or 7 in a jump forward or back. 'kept_pointer' pointer kept
   across the sound request (the original's A4). 'sound_id' sound request word (the original's D1).
   'loader_facing' loader facing, used as the sound pan (the original's D2). 'third' third value threaded to the
   request (the original's D3). */
void old_zangief::jump_punch_light(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
	player->action_step = 0u;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = 7u;
		cycles(16);
	}
	cycles(16);
}

/* An air throw's try (the medium and heavy punch's, box 6, and kick's, box 9): away from the ground (by
   player_ground_proximity_test_30) and with the stick held (curr_input & 7), the throw; when it connects, a
   plain jump attack (my.plain_jump_attack) of the step given (true). The original has it four times.
   'sound_id' takes the throw's sound word (the original's D1). 'loader_facing' threaded to the throw's try (the
   original's D2). 'third' likewise (the original's D3). 'throw_reach' likewise (the original's D4).
   'anim_record' likewise (the original's A0). */
bool old_zangief::jump_throw_try(uint8_t curr_input, uint32_t throw_box, uint8_t throw_step, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	bool zero = player_ground_proximity_test_30(player);
	cycles(zero ? 10 : 8);
	if (zero)
		return false;
	const uint16_t stick = curr_input & 7u;
	cycles((stick == 0u) ? 18 : 16);
	if (stick == 0u)
		return false;
	bool negative = false;
	cycles(22);
	sound_id = throw_attempt_air_ok(throw_box, loader_facing, third, throw_reach, anim_record, kept_pointer, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
		return false;
	my.plain_jump_attack = 1u;
	player->action_step = throw_step;
	cycles(48);
	return true;
}

/* The jumping medium punch: the throw (jump_throw_try, box 6, step 9); else in a jump forward or back step 1
   with its sound, straight up step 2, or with the stick not up step 8 with its sound. 'anim_record' animation
   record handed to the throw's try (the original's A0). 'sound_id' sound request word (the original's D1).
   'loader_facing' loader facing, used as the sound pan (the original's D2). 'third' third value threaded to the
   requests (the original's D3). 'throw_reach' reach value threaded to the throw's try (the original's D4). */
void old_zangief::jump_punch_medium(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (jump_throw_try(curr_input, 6u, 9u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
		return;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((player->vel_x != 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 1u;
		cycles(32);
		return;
	}
	player->action_step = 2u;
	cycles(((input & 8u) != 0u) ? 34 : 32);
	if ((input & 8u) == 0u)
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 8u;
		cycles(16);
	}
	cycles(16);
}

/* The jumping heavy punch: the throw (jump_throw_try, box 6, step 9); else in a jump forward or back step 6,
   with the stick not down step 5 with its sound; straight up step 4, with the stick not up step 3 with its
   sound. 'anim_record' animation record handed to the throw's try (the original's A0). 'sound_id' sound request
   word (the original's D1). 'loader_facing' loader facing, used as the sound pan (the original's D2). 'third'
   third value threaded to the requests (the original's D3). 'throw_reach' reach value threaded to the throw's
   try (the original's D4). */
void old_zangief::jump_punch_heavy(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (jump_throw_try(curr_input, 6u, 9u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
		return;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((player->vel_x != 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		player->action_step = 6u;
		cycles(((input & 4u) != 0u) ? 34 : 32);
		if ((input & 4u) == 0u)
		{
			cycles(22);
			sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
			player->action_step = 5u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	player->action_step = 4u;
	cycles(((input & 8u) != 0u) ? 34 : 32);
	if ((input & 8u) == 0u)
	{
		cycles(22);
		sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 3u;
		cycles(16);
	}
	cycles(16);
}

/* The jumping kick: the light's, the medium's or the heavy's by the action_anim_sel, then its animation (group
   0x4A, by the step). 'anim_group' jump-table word, then the animation group set (the original's D1). 'third'
   third value threaded to the strength handlers (the original's D3). 'throw_reach' reach value threaded to the
   air throw's try (the original's D4). 'anim_record' animation record threaded to the throw's try and the
   animation set (the original's A0). 'anim_loader' kept pointer in; takes the animation loader set (the
   original's A4). */
void old_zangief::jump_kick_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, old_zangief_jump_kick_pick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_kick_light(anim_loader, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_kick_medium(curr_input, anim_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_kick_heavy(curr_input, anim_record, anim_loader, anim_group, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(old_zangief_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	uint32_t new_loader = 0;
	bool negative = false;
	set_low_word(anim_group, 0x4Au);
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, new_loader, negative);
	cycles(20);
	anim_loader = new_loader;
}

/* The jumping light or medium kick's step after its sound: base_step straight up; in a jump forward or back
   base_step + 3, with the stick down base_step + 6. The original has it twice. */
void old_zangief::jump_kick_step(uint8_t base_step)
{
	player->action_step = base_step;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = base_step + 3u;
		const uint16_t down = player->curr_input & 4u;
		cycles((down == 0u) ? 46 : 44);
		if (down != 0u)
		{
			player->action_step = base_step + 6u;
			cycles(16);
		}
	}
	cycles(16);
}

/* The jumping light kick: its sound, its step (jump_kick_step from 0). 'kept_pointer' pointer kept across the
   sound request (the original's A4). 'sound_id' sound request word (the original's D1). 'loader_facing' loader
   facing, used as the sound pan (the original's D2). 'third' third value threaded to the request (the
   original's D3). */
void old_zangief::jump_kick_light(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	cycles(22);
	sound_req_variant(0u, player, sound_id, loader_facing, third, kept_pointer);
	jump_kick_step(0u);
}

/* The jumping medium kick: the throw (jump_throw_try, box 9, step 8); else its sound, its step (jump_kick_step
   from 1). 'anim_record' animation record handed to the throw's try (the original's A0). 'sound_id' sound
   request word (the original's D1). 'loader_facing' loader facing, used as the sound pan (the original's D2).
   'third' third value threaded to the requests (the original's D3). 'throw_reach' reach value threaded to the
   throw's try (the original's D4). */
void old_zangief::jump_kick_medium(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (!jump_throw_try(curr_input, 9u, 8u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
	{
		cycles(22);
		sound_req_variant(1u, player, sound_id, loader_facing, third, kept_pointer);
		jump_kick_step(1u);
	}
}

/* The jumping heavy kick: the throw (jump_throw_try, box 9, step 8); else its sound, step 2, or 5 in a jump
   forward or back. 'anim_record' animation record handed to the throw's try (the original's A0). 'sound_id'
   sound request word (the original's D1). 'loader_facing' loader facing, used as the sound pan (the original's
   D2). 'third' third value threaded to the requests (the original's D3). 'throw_reach' reach value threaded to
   the throw's try (the original's D4). */
void old_zangief::jump_kick_heavy(uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	if (!jump_throw_try(curr_input, 9u, 8u, sound_id, loader_facing, third, throw_reach, anim_record, kept_pointer))
	{
		cycles(22);
		sound_req_variant(2u, player, sound_id, loader_facing, third, kept_pointer);
		player->action_step = 2u;
		cycles((player->vel_x == 0u) ? 38 : 36);
		if (player->vel_x != 0u)
		{
			player->action_step = 5u;
			cycles(16);
		}
		cycles(16);
	}
}

/* The normal attack's state (the player's state dispatch reaches it): while the hit freeze lasts, counts it
   down; otherwise runs the normal by the action mode: standing (normal_stand), crouching (normal_crouch),
   jumping (normal_jump). 'char_x4' the register whose high byte the table index keeps (the original's
   D0). 'frame_word' jump-table word, then what the mode handlers leave (the original's D1). */
void old_zangief::normal_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, old_zangief_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		normal_jump(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal, by the action phase: the punch's (normal_stand_punch) or the kick's
   (normal_stand_kick). 'action_mode' the word whose high byte the table index keeps (the original's D0).
   'frame_word' jump-table word, then what the phase handlers leave (the original's D1). */
void old_zangief::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_zangief_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch, by its action step (the table is read by the step times two): the plain normals (steps 0
   to 3), the hold (STAND_PUNCH_THROW), the leap (STAND_PUNCH_LEAP). 'frame_word' jump-table word, then what the
   step handlers leave (the original's D1). */
void old_zangief::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_zangief_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 0:
	case 2:
	case 4:
	case 6:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STAND_PUNCH_THROW:
		hold_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STAND_PUNCH_LEAP:
		punch_leap(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal (the standing, crouching and kicking ones without a step of their own), by its substate: its
   start, then its animation (with the light punch's and kick's chain on a new press). 'frame_word' jump-table
   word, then what the substate handlers leave (the original's D1). 'throw_reach' reach value threaded to the
   animate step (the original's D4). */
void old_zangief::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const int16_t substate = (int16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_normal_plain_table[substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = old_zangief(p_player).normal_plain_start(frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: the next substate, and the animation of the action's mode and phase (the group,
   table 0x09DFD8) at its step. 'group_word' the animation's group in its low word, handed back (the original's
   D1). 'loader_facing' the facing byte the animation's prologue leaves (the original's D2). Returns the
   animation loader's address (the original's A4). */
uint32_t old_zangief::normal_plain_start(uint32_t &group_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
	uint32_t anim_group = old_zangief_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u];
	uint32_t anim_index = player->action_step;
	cycles(84);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral. With the hold's timer set (the light punch's and
   kick's), on a frame past the first, a new press of the attack's button chains it again (the stand checks
   passing): counted, its sound, the opponent's byte 0x4A cleared, the step by the range (the near step within
   my.near_range), its animation again; with the checks failing the neutral pose's handler ends it (a light
   kick's press taking the punches out of the input). Else the animation steps on. 'frame_word' frame word the
   animation advance and set work in (the original's D1). 'throw_reach' reach value threaded to the neutral
   handlers (the original's D4). */
void old_zangief::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->old_zangief.hold_timer == 0u) ? 22 : 20);
	if ((uint8_t)player->old_zangief.hold_timer == 0u)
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
	const uint16_t pressed = ~player->prev_input & player->curr_input & player->old_zangief.attack_button;
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool standing = player_methods(player).player_stand_checks();
	cycles(standing ? 10 : 8);
	if (standing)
	{
		const uint8_t sound_variant = (uint8_t)(uint16_t)((int16_t)player->action_phase >> 1);
		cycles(42);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		attacks_started++;
		mem_write8(AT32(player->opponent, -2) + 0x4Au, 0u);
		player->action_step = player->old_zangief.far_action_step;
		const uint16_t x_gap = player->x_gap;
		const uint16_t near_range = player->old_zangief.near_range;
		cycles((near_range <= x_gap) ? 102 : 104);
		if (x_gap < near_range)
		{
			player->action_step = player->old_zangief.near_action_step;
			cycles(30);
		}
		const uint8_t mode_x2 = (uint8_t)(player->action_mode * 2u);
		set_low_word(frame_word, old_zangief_anim_group[(uint8_t)(mode_x2 + player->action_phase) / 2u]);
		uint32_t anim_index = player->action_step;
		bool negative = false;
		cycles(68);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		p_player = player;
		return;
	}
	cycles((player->old_zangief.attack_button != LIGHT_KICK) ? 26 : 24);
	if (player->old_zangief.attack_button == LIGHT_KICK)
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

/* A hold (the standing heavy punch's, the standing heavy kick's and the crouching punches'; the throw by
   my.hold_move), by its substate: its start, the mashing, the recovery. 'frame_word' jump-table word, then what
   the substate handlers leave (the original's D1). */
void old_zangief::hold_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const int16_t substate = (int16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_hold_throw_table[substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HOLD_START:
		anim_loader = old_zangief(p_player).hold_start(frame_word, loader_facing);
		return;
	case HOLD_MASH:
		old_zangief(p_player).hold_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case HOLD_RECOVER:
		hold_recover(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_hold_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hold's start: the next substate, the opponent's mashing armed and timed (by my.hold_move's entries: the
   mash counts, the damage class), the hold's time, its animation (the group by my.hold_move, at the step).
   'frame_word' takes the animation group in its low word (the original's D1). Returns the animation loader's
   address (the original's A4). */
uint32_t old_zangief::hold_start(uint32_t &frame_word, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	const uint8_t opponent_mash = old_zangief_normal_action_stand_punch_action_step_a_start_mash_counter[(int16_t)my.hold_move];
	cycles(60);
	mash_arm_opponent(opponent_mash);
	const uint8_t mash_count = old_zangief_normal_action_stand_punch_action_step_a_start_hold_move_mash_counter[(int16_t)my.hold_move];
	uint32_t damage_class = old_zangief_normal_action_stand_punch_action_step_a_start_pending_damage_class[(int16_t)my.hold_move];
	cycles(70);
	ignored = mash_timer(mash_count, damage_class);
	const uint16_t hold_move_x2 = (uint16_t)(my.hold_move * 2u);
	my.hold_timer = old_zangief_normal_action_stand_punch_action_step_a_start_hold_timer[(int16_t)hold_move_x2 / 2];
	uint32_t anim_group = old_zangief_normal_action_stand_punch_action_step_a_start_anim_group[(int16_t)hold_move_x2 / 2];
	uint32_t anim_index = player->action_step;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, ignored_2, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The hold's mashing: at the end of its time, or with the opponent mashed free, the opponent's reaction (by the
   facing) and on to the recovery (0x10 frames). Else, the player's mash speeding the animation, on each new
   frame the hold's hit (my.hold_move's entries: its damage, its push away by the facing; HOLD_KICK's effect);
   with hit_apply_ko's zero flag clear on to the recovery, else the next frame (HOLD_PUNCH's and
   HOLD_CROUCH_PUNCH's with a sound, 0x15A/0x84 and 0x157/0x81). 'frame_word' working word: facing, sound
   request, frame advance (the original's D1). 'loader_facing' loader facing; takes the knockdown data byte (the
   original's D2). 'frames_left' frames value; takes the hold move's hit data (the original's D3). 'throw_reach'
   reach value; takes the hold move's x offset (the original's D4). 'anim_loader' animation loader threaded to
   the mash and hit routines (the original's A4). */
void old_zangief::hold_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint16_t timer = my.hold_timer;
	my.hold_timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	bool ended = timer == 1u;
	if (!ended)
	{
		cycles(18);
		mash_tick_opponent(player, frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
		cycles((!zero) ? 10 : 8);
		ended = !zero;
	}
	if (ended)
	{
		set_low_byte(frame_word, player->facing);
		cycles(30);
		hit_apply_reaction((uint8_t)frame_word);
		player->substate += 2u;
		my.hold_timer = 0x10u;
		cycles(48);
		return;
	}
	cycles(18);
	mash_tick_self(frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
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
		return;
	}
	player->anim_frame &= 0xFF00u;
	const uint16_t hold_move = my.hold_move;
	set_low_byte(loader_facing, old_zangief_hold_mash_data_5[(int16_t)hold_move]);
	frames_left = old_zangief_hold_mash_data[(int16_t)hold_move];
	set_low_word(throw_reach, (uint16_t)(int8_t)old_zangief_hold_mash_data_2[(int16_t)hold_move]);
	const uint16_t offset_y = (uint16_t)(int8_t)old_zangief_hold_mash_data_3[(int16_t)hold_move];
	const uint32_t sounds = PROGRAM32(old_zangief_hold_mash_data_4_ADDRESS + (int16_t)((uint32_t)hold_move << 2));
	cycles((player->facing == FACING_LEFT) ? 146 : 144);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	cycles((my.hold_move != HOLD_KICK) ? 22 : 20);
	if (my.hold_move == HOLD_KICK)
	{
		cycles(20);
		{ uint32_t scratch = 0; spawn_throw_mash_effect((uint16_t)address_of(player), ignored, anim_loader); }
	}
	cycles(18);
	frame_word = hit_apply_ko(offset_y, sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->substate += 2u;
		my.hold_timer = 0x10u;
		cycles(48);
		return;
	}
	cycles((my.hold_move == HOLD_KICK) ? 22 : 20);
	if (my.hold_move == HOLD_KICK)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	frame_word = 0x15A0084u;
	cycles((my.hold_move == HOLD_PUNCH) ? 38 : 36);
	if (my.hold_move != HOLD_PUNCH)
	{
		frame_word = 0x1570081u;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, ignored);
}

/* The hold's recovery: at the end of its time, back to neutral. */
void old_zangief::hold_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const uint16_t timer = p_player->old_zangief.hold_timer;
	p_player->old_zangief.hold_timer = timer - 1u;
	cycles((timer != 1u) ? 30 : 28);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The standing medium punch's leap (STAND_PUNCH_LEAP: a jump that lands on the opponent), by its substate.
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). 'frames_left' frames
   value threaded to the substate handlers (the original's D3). */
void old_zangief::punch_leap(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_punch_leap_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LEAP_START:
		old_zangief(p_player).punch_leap_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case LEAP_TAKE_OFF:
		frame_word = old_zangief(p_player).punch_leap_take_off(frame_word);
		return;
	case LEAP_HIT:
		old_zangief(p_player).punch_leap_hit(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case LEAP_BOUNCE:
		frame_word = old_zangief(p_player).punch_leap_bounce(frame_word);
		return;
	case LEAP_LAND:
		punch_leap_land(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_punch_leap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The leap's start: the next substate, its animation (group 0x40, at the step), its sound (0x15A/0x84). 'sound_id'
   takes the leap sound request (the original's D1). 'loader_facing' loader facing for the animation set, then the
   sound pan (the original's D2). 'anim_loader' takes the animation loader set (the original's A4). */
void old_zangief::punch_leap_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step;
	uint32_t anim_group = 0x40u;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x15A0084u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The leap's take-off, on its animation's marked frame: the jump's speed (x 0x200, y 0x600, gravity 0x48), x negated
   without the stick's bit 0 (curr_input, not by the facing). 'frame_word' frame word for the animation advance, handed
   back (the original's D1). */
uint32_t old_zangief::punch_leap_take_off(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		my.leap_frame_reached = 0u;
		player->vel_x = 0x200;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x48;
		const uint8_t input = (uint8_t)player->curr_input;
		cycles((input & 1u) != 0u ? 128 : 126);
		if ((input & 1u) == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(16);
	return frame_word;
}

/* The leap in the air: the animation up to its frame 2 (my.leap_frame_reached); falling onto the floor, the
   hit: both players frozen 0xC frames, the animation's frame 2 if not yet reached, the damage (0x1180050, the
   push 0x10 away by the facing), and the camera's shake. 'frame_word' frame word for the advance and floor clamp;
   takes the attacker facing (the original's D1). 'hit_class' takes the hit class in its low byte (the original's
   D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x
   offset, mirrored by facing (the original's D4). 'effect_object' object the hit and effect spawn leave (the
   original's A4). */
void old_zangief::punch_leap_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles((my.leap_frame_reached != 0u) ? 22 : 20);
	if (my.leap_frame_reached == 0u)
	{
		cycles(18);
		anim::advance(player, frame_word, ignored);
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			my.leap_frame_reached = 1u;
			cycles(16);
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored_2, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->hitfreeze_counter = 0xCu;
			mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's freeze) */
			cycles((my.leap_frame_reached != 0u) ? 82 : 80);
			if (my.leap_frame_reached == 0u)
			{
				player->anim_frames_left = 1u;
				cycles(34);
				anim::advance(player, ignored_3, ignored);
			}
			player->facing_latch = player->facing;
			frame_word = player->facing;
			set_low_byte(hit_class, 0xBu);
			set_low_byte(effect_variant, 2u);
			const uint32_t damage = 0x1180050u;
			set_low_word(offset_x, 0xFFF0u);
			cycles((player->facing == FACING_LEFT) ? 94 : 92);
			if (player->facing != FACING_LEFT)
			{
				set_low_word(offset_x, 0u - offset_x);
				cycles(4);
			}
			cycles(26);
			hit_apply_damage(2u, 0u, damage, frame_word, hit_class, effect_variant, offset_x, ignored, effect_object);
			cycles(12);
			camera_shake_spawn_8_frames(ignored, effect_object);
			return;
		}
	}
	cycles(16);
}

/* The leap's bounce off the opponent: the next substate, the animation's next frame, a small hop back (x
   0x280 away from the facing, y 0x280). 'frame_word' frame word for the animation advance, handed back (the
   original's D1). */
uint32_t old_zangief::punch_leap_bounce(uint32_t frame_word)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_word, ignored);
	player->vel_x = 0x280;
	player->vel_y = 0x280;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(16);
	return frame_word;
}

/* The leap's landing: falling onto the floor, back to neutral. 'frame_word' frame word for the floor clamp and
   return to neutral (the original's D1). */
void old_zangief::punch_leap_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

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
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* A standing kick, by its action step (the table is read by the step times two): the plain normals (steps 0 to 5), the
   hold (STAND_KICK_PUNCH_THROW), the kick throw (STAND_KICK_THROW). 'frame_word' jump-table word, then what the step
   handlers leave (the original's D1). */
void old_zangief::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_zangief_normal_stand_kick_table[(int16_t)step_x2 / 2]);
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
	case 2 * STAND_KICK_PUNCH_THROW:
		hold_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STAND_KICK_THROW:
		kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw (STAND_KICK_THROW: the opponent carried up and slammed), by its substate. 'frame_word' jump-table
   word, then what the substate handlers leave (the original's D1). 'frames_left' and 'throw_reach' handed to the
   substate handlers (the original's D3 and D4). */
void old_zangief::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		old_zangief(p_player).kick_throw_start(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case KICK_THROW_LEAP:
		frame_word = old_zangief(p_player).kick_throw_leap(frame_word);
		return;
	case KICK_THROW_LAND:
		frame_word = old_zangief(p_player).kick_throw_land(frame_word);
		return;
	case KICK_THROW_SLAM:
		frame_word = old_zangief(p_player).kick_throw_slam(loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case KICK_THROW_WAIT:
		frame_word = old_zangief(p_player).kick_throw_wait(frame_word);
		return;
	case KICK_THROW_END:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_zangief_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's start: the next substate, its animation (group 0x42, 9), its sound (0x158/0x82). 'sound_id' takes
   the throw sound request (the original's D1). 'loader_facing' loader facing for the animation set, then the sound
   pan (the original's D2). 'anim_loader' takes the animation loader set (the original's A4). */
void old_zangief::kick_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	uint32_t anim_index = 9u;
	uint32_t anim_group = 0x42u;
	cycles(50);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1580082u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The kick throw's leap, on its animation's marked frame: the jump's speed (x 0xA0, y 0x600, gravity 0x80)
   from 0x27 up and 0xC along x, both x turned facing right (away from the facing, as punch_leap_bounce).
   'frame_word' frame word for the animation advance, handed back (the original's D1). */
uint32_t old_zangief::kick_throw_leap(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->vel_x = 0xA0;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		player->pos_x += 0xCu;
		player->pos_y += 0x27u;
		cycles((player->facing == FACING_LEFT) ? 142 : 140);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->pos_x -= 0x18u;
			cycles(36);
		}
	}
	cycles(16);
	return frame_word;
}

/* Advances the animation on its frame's end. 'frame_word' frame word for the animation advance, handed back (the
   original's D1). */
uint32_t old_zangief::anim_advance_on_frame_end(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return frame_word;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The kick throw in the air: falling onto the floor, the next substate and the animation's next frame;
   else the animation on its frame's end. 'frame_word' frame word for the floor clamp and advance, handed back (the
   original's D1). */
uint32_t old_zangief::kick_throw_land(uint32_t frame_word)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
		return anim_advance_on_frame_end(frame_word);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		player->anim_frames_left = 1u;
		cycles(42);
		anim::advance(player, frame_word, ignored_2);
		return frame_word;
	}
	return anim_advance_on_frame_end(frame_word);
}

/* The kick throw's slam: both players frozen 0xC frames, the damage (0x1180050, the push 0x77 by the
   facing), a wait of 0x14 frames (in the high byte of speed_select_timer) and the camera's shake. Returns the
   slam's attacker facing, the facing's back (the original's D1). 'hit_class' takes the hit class in its low byte
   (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3). 'offset_x'
   takes the hit x offset, mirrored by facing (the original's D4). 'effect_object' object the hit and effect spawn
   leave (the original's A4). */
uint32_t old_zangief::kick_throw_slam(uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	mem_write8((int16_t)player->opponent + 0x47u, 0xCu);    /* (the opponent's freeze) */
	player->facing_latch = player->facing;
	uint32_t attacker_facing = player->facing ^ 1u;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	const uint32_t damage = 0x1180050u;
	set_low_word(offset_x, 0x77u);
	cycles((player->facing == FACING_LEFT) ? 162 : 160);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	hit_apply_damage(0u, 0u, damage, attacker_facing, hit_class, effect_variant, offset_x, ignored, effect_object);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x1400u;
	cycles(28);
	camera_shake_spawn_8_frames(ignored, effect_object);
	return attacker_facing;
}

/* The kick throw's wait: at its end, the next substate and the animation's next frame. 'frame_word' frame word for
   the animation advance, handed back (the original's D1). */
uint32_t old_zangief::kick_throw_wait(uint32_t frame_word)
{
	uint32_t ignored = 0;

	const uint8_t wait = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((wait - 1u) & 0xFFu) << 8u);
	cycles((wait != 1u) ? 26 : 24);
	if (wait != 1u)
	{
		cycles(16);
		return frame_word;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* A crouching normal, by its action phase: the punch's or the kick's. 'frame_word' jump-table word, then what the
   phase handlers leave (the original's D1). */
void old_zangief::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_zangief_normal_crouch_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch, by its action step (read by the step times two): the plain normals (0 to 2), the
   hold (CROUCH_PUNCH_THROW). 'frame_word' jump-table word, then what the step handlers leave (the original's D1). */
void old_zangief::normal_crouch_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_zangief_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * CROUCH_PUNCH_THROW:
		hold_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching kick, by its action step (read by the step times two): all plain normals. 'frame_word' jump-table
   word, then what the plain normal leaves (the original's D1). 'throw_reach' reach value threaded to the plain
   normal (the original's D4). */
void old_zangief::normal_crouch_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, old_zangief_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(old_zangief_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* A jumping normal (only an air throw that caught makes it one), by its action phase: the punch's air throw or the
   kick's. 'frame_word' jump-table word, then what the phase handlers leave (the original's D1). */
void old_zangief::normal_jump(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, old_zangief_normal_jump_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		punch_air_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		kick_air_throw(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_normal_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jumping punch's throw (the air throw), by its substate: its start, the fall to the slam, the landing,
   the recovery. 'frame_word' jump-table word, then what the substate handlers leave (the original's D1).
   'loader_facing' loader facing threaded to the substate handlers (the original's D2). 'frames_left' frames value
   threaded to the substate handlers (the original's D3). 'throw_reach' reach value threaded to the substate handlers
   (the original's D4). 'anim_loader' animation loader threaded to the substate handlers (the original's A4). */
void old_zangief::punch_air_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_punch_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		old_zangief(p_player).punch_air_throw_start();
		return;
	case AIR_THROW_FALL:
		old_zangief(p_player).punch_air_throw_fall(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);    /* (the original has its own copy) */
		return;
	case AIR_THROW_RECOVER:
		loader_facing = air_throw_recover(frame_word, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_punch_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* An air throw's start: the next substate, facing right with the stick's bit 1 (curr_input), else left, frozen
   0xC frames. */
void old_zangief::air_throw_turn(void)
{
	player->substate += 2u;
	player->facing = FACING_RIGHT;
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 2u) != 0u ? 64 : 62);
	if ((input & 2u) == 0u)
	{
		player->facing = FACING_LEFT;
		cycles(16);
	}
	player->hitfreeze_counter = 0xCu;
}

/* The punch's air throw's start (air_throw_turn). */
void old_zangief::punch_air_throw_start(void)
{
	air_throw_turn();
	cycles(32);
}

/* The punch's air throw falling: on the animation's marked frame (in the air, or on the floor) the throw's
   hit (class 8) and the next substate. Landed before it, the landing's sound and, on the marked frame, the
   hit on the ground (class 4) to the recovery with the camera's shake. 'frame_word' frame word for the floor clamp
   and advance; takes the turned facing (the original's D1). 'hit_class' sound pan for the landing sound; takes the
   hit class byte (the original's D2). 'effect_object' kept pointer for the sound; object the hit and effect spawn
   leave (the original's A4). */
void old_zangief::punch_air_throw_fall(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t facing_latch = frame_word;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool in_air = (int16_t)player->vel_y >= 0;
	if (!in_air)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, facing_latch, zero); }
		cycles(zero ? 10 : 8);
		in_air = zero;
	}
	if (in_air)
	{
		cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame == 0u)
		{
			cycles(10);
			frame_word = facing_latch;
			anim::advance(player, frame_word, ignored_2);
			return;
		}
		player->substate += 2u;
		set_low_byte(facing_latch, player->facing);
		player->facing_latch = facing_latch;
		facing_latch = facing_latch ^ 1u;
		set_low_byte(hit_class, 0xEu);
		cycles(70);
		frame_word = facing_latch;
		hit_apply(8u, frame_word, hit_class, damage, ignored_2, effect_object);
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		player->air_state = 0u;
		cycles(34);
		sound_req_pair(player, facing_latch, hit_class, third, effect_object);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = facing_latch;
		anim::advance(player, frame_word, ignored_2);
		return;
	}
	player->substate = AIR_THROW_RECOVER;
	set_low_byte(facing_latch, player->facing);
	player->facing_latch = facing_latch;
	facing_latch = facing_latch ^ 1u;
	set_low_byte(hit_class, 0xCu);
	cycles(78);
	hit_apply(4u, facing_latch, hit_class, damage, ignored_2, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(ignored_2, effect_object);
	frame_word = facing_latch;
}

/* An air throw's recovery: turned round, back to neutral standing. 'frame_word' takes the turned facing, then what
   the neutral stand leaves (the original's D1). */
uint32_t old_zangief::air_throw_recover(uint32_t &frame_word, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	uint32_t facing = ((frame_word & ~0xFFu) | player->facing) ^ 1u;
	player->facing = facing;
	player->facing_latch = facing;
	cycles(56);
	frame_word = facing;
	p_player = player;
	human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	return loader_facing;
}

/* The jumping kick's throw (the other air throw), by its substate: its start, the fall to the slam, the
   landing, the recovery (back to neutral standing, not turned). 'frame_word' jump-table word, then what the
   substate handlers leave (the original's D1). */
void old_zangief::kick_air_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_kick_air_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		frame_word = old_zangief(p_player).kick_air_throw_start(loader_facing, frames_left, anim_loader);
		return;
	case AIR_THROW_FALL:
		old_zangief(p_player).kick_air_throw_fall(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case AIR_THROW_LAND:
		landing_clamp_pair_sound_b(p_player, frame_word, loader_facing, frames_left, anim_loader);    /* (the original has its own copy) */
		return;
	case AIR_THROW_RECOVER:
	{
		uint32_t stand_facing = 0, ignored = 0;
		cycles(12);
		human_neutral_stand(frame_word, stand_facing, frames_left, throw_reach, ignored, anim_loader, p_player.address);
		loader_facing = stand_facing;
		return;
	}
	default:
		invalid_jump(old_zangief_kick_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick's air throw's start (air_throw_turn), with its sound (0x157/0x81). Returns the sound request (the
   original's D1). */
uint32_t old_zangief::kick_air_throw_start(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	air_throw_turn();
	uint32_t sound_id = 0x1570081u;
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* The kick's air throw falling: on the animation's marked frame the throw's hit (class 6) and the next
   substate; landed before it, the landing's sound and, on the marked frame, the same hit to the recovery.
   'frame_word' frame word for the floor clamp and advance; takes the turned facing (the original's D1). 'hit_class'
   sound pan for the landing sound; takes the hit class byte (the original's D2). 'effect_object' kept pointer for
   the sound; object the hit leaves (the original's A4). */
void old_zangief::kick_air_throw_fall(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	uint32_t facing_latch = frame_word;
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	bool in_air = (int16_t)player->vel_y >= 0;
	if (!in_air)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, facing_latch, zero); }
		cycles(zero ? 10 : 8);
		in_air = zero;
	}
	if (!in_air)
	{
		cycles((player->air_state == 0u) ? 22 : 20);
		if (player->air_state != 0u)
		{
			player->air_state = 0u;
			cycles(34);
			sound_req_pair(player, facing_latch, hit_class, third, effect_object);
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		frame_word = facing_latch;
		anim::advance(player, frame_word, ignored_2);
		return;
	}
	if (in_air)
		player->substate += 2u;
	else
		player->substate = AIR_THROW_RECOVER;
	/* (the latch written after the facing's back, unlike the punch's) */
	facing_latch = ((facing_latch & ~0xFFu) | player->facing) ^ 1u;
	set_low_byte(hit_class, 0xCu);
	player->facing_latch = facing_latch;
	cycles(70);
	frame_word = facing_latch;
	hit_apply(6u, frame_word, hit_class, damage, ignored_2, effect_object);
}

/* The special move's state (player_arm_special's row 23 of char_dispatch_f_reversal_state): out of a hit's freeze,
   the special move my.special_id names. 'frame_word' jump-table word, then what the special handlers leave (the
   original's D1). */
void old_zangief::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->old_zangief.special_id);
	set_low_word(frame_word, old_zangief_special_move_state_table[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case DOUBLE_LARIAT:
		double_lariat(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case QUICK_DOUBLE_LARIAT:
		quick_double_lariat(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SPINNING_PILE_DRIVER:
		spinning_pile_driver(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLYING_POWER_BOMB:
		flying_power_bomb(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Double Lariat, by its substate: its start, then its spin. 'frame_word' jump-table word, then what the substate
   handlers leave (the original's D1). 'frames_left' frames value threaded to the spin step (the original's D3).
   'anim_loader' animation loader threaded to the substate handlers (the original's A4). */
void old_zangief::double_lariat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_double_lariat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LARIAT_START:
		old_zangief(p_player).double_lariat_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case LARIAT_SPIN:
		double_lariat_spin(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_double_lariat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A lariat's whirl effect: every 0x1C frames (my.lariat_timer) a new one (object 0x35). 'anim_loader' the
   effect object the spawn leaves (the original's A4). */
void old_zangief::lariat_effect(uint32_t anim_loader)
{
	uint32_t ignored = 0;

	cycles((my.lariat_timer != 0u) ? 38 : 36);
	if (my.lariat_timer == 0u)
	{
		my.lariat_timer = 0x1Cu;
		cycles(36);
		{ uint32_t scratch = 0; hit_spark_spawn_variant_2(player, ignored, anim_loader); }
	}
	my.lariat_timer--;
}

/* The Double Lariat's start: the next substate, its whirl's effect (lariat_effect), its time (0x3C frames, in
   the high byte of speed_select_timer), its animation (group 0x52, 0). 'frame_word' takes the animation group in its
   low word (the original's D1). 'anim_loader' lariat effect object, then the animation loader set (the original's
   A4). */
void old_zangief::double_lariat_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	lariat_effect(anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3C00u;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x52u;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* A lariat spinning on the spot: moved by the stick (walk_by_stick), off the floor a jump's end; else the
   floor clamp. 'frame_word' frame word for the floor clamp and jump entry (the original's D1). */
bool old_zangief::lariat_move(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	walk_by_stick();
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles(20);
	ignored = player_methods(player).pos_y_floor_clamp(zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return true;
	}
	return false;
}

/* The Double Lariat's spin (lariat_move): at the end of its time back to neutral; its sound every 0x10
   frames (0x104/0x48), the animation. 'frame_word' frame word for the move, advance and spin sound (the original's
   D1). 'loader_facing' loader facing threaded to the move, neutral and sound (the original's D2). 'frames_left'
   frames value threaded to the neutral return and sound (the original's D3). 'anim_record' animation record the move
   and advance use (the original's A0). 'anim_loader' animation loader threaded to the move, neutral and sound (the
   original's A4). */
void old_zangief::double_lariat_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	if (old_zangief(player).lariat_move(frame_word, loader_facing, anim_record, anim_loader))
	{
		p_player = player;
		return;
	}
	const uint8_t time = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((time - 1u) & 0xFFu) << 8u);
	cycles((time != 1u) ? 26 : 24);
	if (time == 1u)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t sixteenth = frame_number & 0xFu;
	cycles((sixteenth != 0u) ? 30 : 28);
	if (sixteenth == 0u)
	{
		frame_word = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* Moves 1.25 pixels left with the stick held left (bit 1 of curr_input), right with it held right (bit 0). The
   original has it twice, one for each lariat. */
void old_zangief::walk_by_stick(void)
{
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 2u) == 0u ? 32 : 30);
	if ((input & 2u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - 0x14000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(32);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + 0x14000u;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles(32);
	}
	cycles(16);
}

/* The Quick Double Lariat, by its substate: its start, then its spin. 'frame_word' jump-table word, then what the
   substate handlers leave (the original's D1). */
void old_zangief::quick_double_lariat(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, old_zangief_quick_double_lariat_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case LARIAT_START:
		old_zangief(p_player).quick_double_lariat_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case LARIAT_SPIN:
		quick_double_lariat_spin(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(old_zangief_quick_double_lariat_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Quick Double Lariat's start: the next substate, its whirl's effect (lariat_effect), its animation (group
   0x52, 1). 'frame_word' takes the animation group in its low word (the original's D1). 'anim_loader' lariat effect
   object, then the animation loader set (the original's A4). */
void old_zangief::quick_double_lariat_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	lariat_effect(anim_loader);
	uint32_t anim_index = 1u;
	uint32_t anim_group = 0x52u;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* The Quick Double Lariat's spin (lariat_move): at the animation's end back to neutral; its sound every 0x10
   frames, the animation. 'frame_word' frame word for the move, advance and spin sound (the original's D1).
   'anim_record' animation record the move and advance use (the original's A0). */
void old_zangief::quick_double_lariat_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	if (old_zangief(p_player).lariat_move(frame_word, loader_facing, anim_record, anim_loader))
		return;
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	const uint8_t sixteenth = frame_number & 0xFu;
	cycles((sixteenth != 0u) ? 30 : 28);
	if (sixteenth != 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(26);
	sound_req_variant(2u, p_player, frame_word, loader_facing, frames_left, anim_loader);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The Spinning Pile Driver: after its miss (my.grab_connected), a punch may try the throw again
   (punch_throw_check) until my.grab_quick; else the miss's grab at the air by its substate. After its
   throw, the leap with the opponent by its substate. 'frame_word' jump-table word, then what the substate handlers
   leave (the original's D1); the rest handed to the substate handlers. */
void old_zangief::spinning_pile_driver(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t work = frame_word;
	ram_ptr<struct player> player = p_player;

	cycles((player->old_zangief.grab_connected != 0u) ? 22 : 24);
	if (player->old_zangief.grab_connected != 0u)
	{
		cycles((player->old_zangief.grab_quick != 0u) ? 22 : 20);
		if (player->old_zangief.grab_quick == 0u)
		{
			bool zero = false;
			cycles(18);
			old_zangief(player).punch_throw_check(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, zero);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				cycles(16);
				frame_word = work;
				p_player = player;
				return;
			}
		}
		const uint16_t substate = player->substate;
		set_low_word(work, old_zangief_spinning_pile_driver_table[substate / 2u]);
		cycles(44);
		switch (substate)
		{
		case MISS_START:
			anim_loader = old_zangief(player).spinning_pile_driver_miss_start(work, loader_facing, anim_record);
			break;
		case MISS_HOLD:
			old_zangief(player).grab_miss_hold(work, anim_record);
			break;
		case MISS_END:
			{ uint32_t spare_record = 0; anim::advance_or_neutral(work, loader_facing, frames_left, throw_reach, anim_loader, anim_record, player); }    /* (the original has its own copy) */
			break;
		default:
			invalid_jump(old_zangief_spinning_pile_driver_table_ADDRESS + (int16_t)work);
		}
	}
	else
	{
		const uint16_t substate = (uint16_t)((special & ~0xFFu) | player->substate);
		set_low_word(work, old_zangief_spinning_pile_driver_table_2[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case SPD_START:
			old_zangief(player).spinning_pile_driver_start(work, loader_facing, frames_left, anim_record, anim_loader);
			break;
		case SPD_TAKE_OFF:
			old_zangief(player).spd_take_off(substate, work, anim_record);
			break;
		case SPD_RISE:
			old_zangief(player).throw_leap_rise(work, loader_facing, frames_left, anim_loader, anim_record);
			break;
		case SPD_FALL:
			old_zangief(player).spd_fall(work, loader_facing, frames_left, anim_loader, anim_record);
			break;
		case SPD_SLAM:
			spd_slam(player, work, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
			break;
		case SPD_BOUNCE:
			old_zangief(player).spd_bounce(work, anim_record);
			break;
		case SPD_LAND:
			spinning_pile_driver_land_recover(work, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
			break;
		default:
			invalid_jump(old_zangief_spinning_pile_driver_table_2_ADDRESS + (int16_t)work);
		}
	}
	frame_word = work;
	p_player = player;
}

/* The Spinning Pile Driver's start: the next substate, its animation (group 0x4C, 0), its sound
   (0x158/0x82). 'sound_id' takes the start sound request (the original's D1). 'loader_facing' loader facing for the
   animation set, then the sound pan (the original's D2). 'anim_loader' takes the animation loader set (the
   original's A4). */
void old_zangief::spinning_pile_driver_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = 0u;
	uint32_t anim_group = 0x4Cu;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x1580082u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The Spinning Pile Driver's take-off, on its animation's marked frame: in the air with the speed of its strength,
   backwards with my.whiff_input_forward. 'strength_high' word whose high byte goes with the strength (the
   original's D0). */
void old_zangief::spd_take_off(uint16_t strength_high, uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		const uint16_t strength_x8 = (uint16_t)((uint32_t)(uint16_t)((strength_high & ~0xFFu) | my.spinning_pile_driver_strength) << 3);
		player->vel_x = old_zangief_cpu_kick_takeoff_vel_x[(int16_t)strength_x8 / 2];
		player->accel_x = old_zangief_cpu_kick_takeoff_accel_x[(int16_t)strength_x8 / 2];
		player->vel_y = old_zangief_cpu_kick_takeoff_vel_y[(int16_t)strength_x8 / 2];
		player->accel_y = old_zangief_cpu_kick_takeoff_accel_y[(int16_t)strength_x8 / 2];
		cycles((my.whiff_input_forward == 0u) ? 166 : 164);
		if (my.whiff_input_forward != 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Spinning Pile Driver's leap rising: at the top the next substate and a heavier fall (gravity 0x90); the
   animation's sound frame, the animation. 'loader_facing', 'third' and 'anim_loader' handed to the frame sound check
   (the original's D2, D3 and A4). 'anim_record' the animation record the advance uses (the original's A0). */
void old_zangief::throw_leap_rise(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		player->vel_y = 0;
		player->accel_y = 0x90;
		cycles(48);
	}
	cycles(18);
	anim::frame_clear_sound_2(player, frame_slot, loader_facing, third, anim_loader);    /* (the original has its own copy) */
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Spinning Pile Driver falling: on the floor the next substate and the slam's animation (group 0x4C, 1); else
   the animation's sound frame, the animation. 'frame_word' frame word for the floor clamp and advance; takes the
   animation group (the original's D1). 'third' value threaded to the frame sound check (the original's D3). */
void old_zangief::spd_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	bool zero = false, negative = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		uint32_t anim_index = 1u;
		set_low_word(frame_word, 0x4Cu);
		cycles(38);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	cycles(18);
	anim::frame_clear_sound_2(player, frame_word, loader_facing, third, anim_loader);    /* (the original has its own copy) */
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Spinning Pile Driver's slam: both frozen 0xC frames (the opponent left in p_opponent), the damage (class 0xE,
   0x1180050, the damage rows and the sub-byte by the strength), a hop back (x 0x300 by the facing, y 0x800), the
   camera's shake. 'attacker_facing' takes the slam's attacker facing (the original's D1). 'hit_class' strength
   index, then the hit class byte (the original's D2). 'effect_variant' takes the strength as the hit effect variant
   (the original's D3). 'offset_x' takes a zero hit x offset (the original's D4). 'effect_object' object the hit and
   effect spawn leave (the original's A4). */
void old_zangief::spd_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	attacker_facing = player->facing;
	hit_class = (uint16_t)(player->old_zangief.spinning_pile_driver_strength * 2u);
	player->damage_variance_row = old_zangief_cpu_kick_hit_damage_variance_row[hit_class];
	player->damage_variance_row_hurt = old_zangief_cpu_kick_hit_damage_variance_row_hurt[hit_class];
	hit_class = hit_class >> 1;
	hit_class = (hit_class & ~0xFFu) | old_zangief_cpu_normal_e_phase_2_sub_8_data[hit_class];
	effect_variant = (effect_variant & ~0xFFu) | player->old_zangief.spinning_pile_driver_strength;
	offset_x &= ~0xFFFFu;
	cycles(220);
	player_methods(player).hit_apply_damage_bit6(0xEu, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x300;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The Spinning Pile Driver's bounce: the next substate, the animation's next frame. */
void old_zangief::spd_bounce(uint32_t &frame_slot, uint32_t &anim_record)
{
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_slot, anim_record);
}

/* The Spinning Pile Driver's landing: falling onto the floor, back to neutral. 'frame_word' frame word for the floor
   clamp and return to neutral (the original's D1). */
void old_zangief::spinning_pile_driver_land_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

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
			cycles(12);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* After the Spinning Pile Driver's miss, a punch pressed or released tries the throw again
   (punch_throw_light/_medium/_heavy by the strength); without one, the window's step (grab_window_tick).
   Hands back zero when the move goes on as the miss. 'button_word' punch button mask, then the jump-table word
   handed to the throw (the original's D1). 'strength_table' strength table threaded to the throw (the original's
   A0). */
void old_zangief::punch_throw_check(uint32_t &button_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	uint32_t buttons = 0;
	set_low_word(button_word, PUNCHES);
	cycles(26);
	input_edge((uint16_t)button_word, buttons, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (p_zero)
	{
		cycles(18);
		input_newly_released((uint16_t)button_word, buttons, p_zero);
		cycles((!p_zero) ? 10 : 8);
		if (p_zero)
		{
			p_zero = grab_window_tick();
			return;
		}
	}
	const uint32_t strength_x2 = (uint16_t)(my.grab_strength * 2u);
	button_word = old_zangief_punch_throw_check_table[strength_x2 / 2u];
	cycles(48);
	switch (strength_x2)
	{
	case STRENGTH_LIGHT:
		punch_throw_light((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	case STRENGTH_MEDIUM:
		punch_throw_medium((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	case STRENGTH_HEAVY:
		punch_throw_heavy((uint8_t)buttons, button_word, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
		break;
	default:
		invalid_jump(old_zangief_punch_throw_check_table_ADDRESS + (int16_t)button_word);
	}
}

/* Counts the miss's window up: at 0xE no more tries (my.grab_quick). Hands back true (zero). */
bool old_zangief::grab_window_tick(void)
{
	my.grab_window_left++;
	cycles((my.grab_window_left >= 0xEu) ? 42 : 40);
	if (my.grab_window_left >= 0xEu)
	{
		my.grab_quick = 1u;
		cycles(36);
		return true;
	}
	cycles(20);
	return true;
}

/* The light punch's try: with the light punch, the throw (throw_try); else the window's step. 'sound_id' value
   threaded to the throw attempt (the original's D1). 'strength_table' strength table threaded to the throw (the
   original's A0). */
void old_zangief::punch_throw_light(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((buttons & LIGHT_PUNCH) != 0u ? 20 : 18);
	if ((buttons & LIGHT_PUNCH) != 0u)
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	else
	{
		cycles(10);
		p_zero = grab_window_tick();
	}
}

/* The medium punch's try: past 0xA frames of the window no more tries (my.grab_quick); else with the medium
   punch the throw, without the window's step. 'sound_id' value threaded to the throw attempt (the original's D1).
   'strength_table' strength table threaded to the throw (the original's A0). */
void old_zangief::punch_throw_medium(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((my.grab_window_left > 0xAu) ? 26 : 24);
	if (my.grab_window_left > 0xAu)
	{
		my.grab_quick = 1u;
		p_zero = true;
		cycles(36);
		return;
	}
	cycles((buttons & MEDIUM_PUNCH) != 0u ? 20 : 18);
	if ((buttons & MEDIUM_PUNCH) != 0u)
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	else
	{
		cycles(10);
		p_zero = grab_window_tick();
	}
}

/* The heavy punch's try: past 8 frames of the window no more tries (my.grab_quick); else with the heavy
   punch the throw, without the window's step. 'sound_id' value threaded to the throw attempt (the original's D1).
   'strength_table' strength table threaded to the throw (the original's A0). */
void old_zangief::punch_throw_heavy(uint8_t buttons, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((my.grab_window_left > 8u) ? 26 : 24);
	if (my.grab_window_left > 8u)
	{
		my.grab_quick = 1u;
		p_zero = true;
		cycles(36);
		return;
	}
	cycles((buttons & HEAVY_PUNCH) == 0u ? 20 : 18);
	if ((buttons & HEAVY_PUNCH) == 0u)
		p_zero = grab_window_tick();
	else
		throw_try(sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
}

/* The throw tried again (my.grab_throw_id), unless in the air, hit this frame (life under its backup), with
   a hit landed, the round decided or a throw held; when it connects, the Spinning Pile Driver (the special
   move's state from its start, my.whiff_input_forward from the grab's, its strength from the grab's) and not
   zero. Else the window's step. 'sound_id' value threaded to the throw attempt and difficulty event (the original's
   D1). 'strength_table' strength table threaded to the throw and difficulty event (the original's A0). */
void old_zangief::throw_try(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &strength_table, uint32_t &kept_pointer, bool &p_zero)
{
	cycles((player->air_state != 0u) ? 22 : 20);
	if (player->air_state != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint16_t life = player->life;
	const uint16_t life_backup = player->life_backup;
	cycles((life != life_backup) ? 34 : 32);
	if (life != life_backup)
	{
		p_zero = grab_window_tick();
		return;
	}
	cycles((player->hit_landed != 0u) ? 22 : 20);
	if (player->hit_landed != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 20);
	if (winner != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	const uint8_t held = throw_hold_mask;
	cycles((held != 0u) ? 22 : 20);
	if (held != 0u)
	{
		p_zero = grab_window_tick();
		return;
	}
	uint32_t throw_move = my.grab_throw_id;
	cycles(30);
	throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, strength_table, kept_pointer, p_zero);
	cycles(p_zero ? 10 : 12);
	if (p_zero)
	{
		p_zero = grab_window_tick();
		return;
	}
	my.grab_connected = 0u;
	my.grab_caught = 0u;
	my.whiff_input_forward = my.grab_input_forward;
	my.special_id = SPINNING_PILE_DRIVER;
	player->state = PLAYER_SPECIAL_MOVE;
	my.spinning_pile_driver_strength = my.grab_strength;
	player->attack_flag = 1u;
	player->throw_immune = 1u;
	uint32_t ignored = 0;
	cycles(154);
	difficulty_event(ignored, sound_id, strength_table);
	attacks_started++;
	player->substate = 0u;
	player->state_variant = 0u;
	p_zero = false;
	cycles(68);
}

/* The miss's start: the next substate, its time by the strength, its animation (group 0x4C, 2). 'frame_word' takes
   the animation group in its low word (the original's D1). */
uint32_t old_zangief::spinning_pile_driver_miss_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	my.spinning_pile_driver_timer = old_zangief_spinning_pile_driver_sub_0_data[my.spinning_pile_driver_strength];
	uint32_t anim_index = 2u;
	uint32_t anim_group = 0x4Cu;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(72);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The miss's grab at the air held: on its animation's marked frame the time (my.spinning_pile_driver_timer)
   counted down, at its end the next substate and the animation's next frame. 'anim_record' the animation's record
   (the original's A0). */
void old_zangief::grab_miss_hold(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	const uint8_t time = my.spinning_pile_driver_timer;
	my.spinning_pile_driver_timer = time - 1u;
	cycles((time == 1u) ? 26 : 24);
	if (time != 1u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(32);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The 360 kick's special move (its strength, each the same: flying_power_bomb_by_grab). 'frame_word' jump-table
   word, then what the grab handler leaves (the original's D1). 'loader_facing' loader facing threaded to the grab
   handler (the original's D2). 'anim_record' animation record threaded to the grab handler (the original's A0).
   'anim_loader' animation loader threaded to the grab handler (the original's A4). */
void old_zangief::flying_power_bomb(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength_x2 = (uint16_t)((special & ~0xFFu) | (uint8_t)(p_player->old_zangief.flying_power_bomb_strength * 2u));
	set_low_word(frame_word, old_zangief_flying_power_bomb_table[(int16_t)strength_x2 / 2]);
	cycles(44);
	switch (strength_x2)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		break;
	default:
		invalid_jump(old_zangief_flying_power_bomb_table_ADDRESS + (int16_t)frame_word);
	}
	flying_power_bomb_by_grab(strength_x2, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The leap with the opponent caught in the run, its start: the next substate, its animation (group 0x50, 5), its
   sound (0x157/0x81). 'sound_id' takes the leap sound request (the original's D1). 'loader_facing' loader facing for
   the animation set, then the sound pan (the original's D2). 'anim_loader' takes the animation loader set (the
   original's A4). */
void old_zangief::caught_leap_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = 5u;
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x1570081u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The leap's take-off, on its animation's marked frame: 9 up and 7 ahead, in the air (x 0x360 towards the
   facing, y 0x640). 'frame_word' the frame word, then the take-off's step across (the original's D1). 'anim_record'
   the animation's record (the original's A0). */
void old_zangief::caught_leap_take_off(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->pos_y += 9u;
		frame_word = 7u;
		cycles((player->facing != FACING_LEFT) ? 66 : 64);
		if (player->facing == FACING_LEFT)
		{
			frame_word = (uint16_t)(0u - frame_word);
			cycles(4);
		}
		player->pos_x += frame_word;
		player->vel_x = 0x360;
		player->vel_y = 0x640;
		player->accel_x = 0xE;
		player->accel_y = 0x3C;
		cycles((player->facing != FACING_LEFT) ? 102 : 100);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The leap rising: down to y speed 0x280, the next substate, a heavier fall (0xA0), the animation's next frame.
   'frame_word' the frame word anim::advance hands back (the original's D1). 'anim_record' the animation's record
   (the original's A0). */
void old_zangief::caught_leap_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > 0x280 ? 26 : 24);
	if ((int16_t)player->vel_y > 0x280)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->accel_y = 0xA0;
	player->anim_frames_left = 1u;
	cycles(58);
	anim::advance(player, frame_word, anim_record);
}

/* The leap at its top: once falling, the next substate, the animation's next frame. 'frame_word' the frame word
   anim::advance hands back (the original's D1). 'anim_record' the animation's record (the original's A0). */
void old_zangief::caught_leap_top(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(42);
	anim::advance(player, frame_word, anim_record);
}

/* The leap falling: on the floor, the next substate. Hands back the ground gap. */
uint32_t old_zangief::caught_leap_fall(uint32_t ground_gap)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return ground_gap;
	}
	player->substate += 2u;
	cycles(32);
	return ground_gap;
}

/* The leap's slam: both frozen 0xC frames (the opponent left in p_opponent), the damage (class 2, 0x1180050,
   sub-byte 0x8C, the push 0x60 back by the facing), the camera's shake. Returns the slam's attacker facing (the
   original's D1). 'hit_class' takes the hit class in its low byte (the original's D2). 'effect_variant' takes the
   hit effect variant in its low byte (the original's D3). 'offset_x' takes the hit x offset, mirrored by facing (the
   original's D4). 'effect_object' object the hit and effect spawn leave (the original's A4). */
uint32_t old_zangief::caught_leap_slam(ram_ptr<struct player> player, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t attacker_facing = player->facing;
	set_low_byte(hit_class, 0x8Cu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFA0u);
	player->damage_variance_row = 0u;
	player->damage_variance_row_hurt = 1u;
	cycles((player->facing == FACING_LEFT) ? 212 : 210);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage_bit6(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
	return attacker_facing;
}

/* The leap's bounce off the slam: the next substate, a hop back (x 0x200, turned when the word of the facing and
   palette_override is not zero: a quirk of the original), the animation's next frame, then the landing's step at
   once. 'frame_slot' the frame word anim::advance hands back (the original's D1). 'anim_record' the animation's
   record (the original's A0). */
void old_zangief::caught_leap_bounce(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	player->substate += 2u;
	player->vel_x = 0x200;
	player->vel_y = 0x500;
	player->accel_x = 0;
	player->accel_y = 0x42;
	const uint16_t facing_word = (((uint32_t)player->facing << 8u) | player->palette_override);
	cycles((facing_word == 0u) ? 102 : 100);
	if (facing_word != 0u)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->anim_frames_left = 1u;
	cycles(34);
	anim::advance(player, frame_slot, anim_record);
	landing_clamp_pair_sound(player, frame_slot, sound_pan, third, anim_record, kept_pointer);    /* (the original has its own copy) */
}

/* The run's start: the next substate, its time, reach and speed by the strength (towards the facing), its
   animation (group 0x50, the strength + 2). 'strength_high' word whose high byte goes with the strength (the
   original's D0). 'frame_word' takes the animation group in its low word (the original's D1). */
uint32_t old_zangief::flying_power_bomb_run_start(uint16_t strength_high, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint16_t strength = (uint16_t)((strength_high & ~0xFFu) | my.flying_power_bomb_strength);
	my.flying_power_bomb_timer = old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_timer[(int16_t)strength];
	strength = (uint16_t)(strength * 2u);
	my.flying_power_bomb_reach = old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_reach[(int16_t)strength / 2];
	strength = (uint16_t)(strength * 2u);
	player->vel_x = old_zangief_flying_power_bomb_strength_0_start_vel_x[(int16_t)strength / 2];
	player->accel_x = old_zangief_flying_power_bomb_strength_0_start_accel_x[(int16_t)strength / 2];
	player->vel_y = 0;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 178 : 176);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = (uint8_t)(my.flying_power_bomb_strength + 2u);
	uint32_t anim_group = 0x50u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(34);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The run at the opponent: on its animation's marked frames the animation; else the floor clamp (off the floor, a
   jump's end) and the throw (the box by the strength): when it connects the catch (my.grab_caught, the leap from
   its start, the attack flag and throw immunity, the difficulty event, the leap's first step at once); else the run
   slowed to its reach stops (the next substate, the stop's animation, group 0x4C, 2). 'frame_word' frame word for
   the advance and throw; takes the speed and group (the original's D1). 'loader_facing' loader facing threaded to
   the throw, animation set and leap (the original's D2). 'anim_record' animation record the advance, throw and leap
   use (the original's A0). 'anim_loader' animation loader threaded to the throw, animation set and leap (the
   original's A4). */
void old_zangief::flying_power_bomb_approach(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(((uint8_t)p_player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(18);
	apply_friction(p_player);
	cycles(20);
	ignored = player_methods(p_player).pos_y_floor_clamp(zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		player_methods(p_player).jump_plain_clear_entry(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	uint32_t throw_kind = old_zangief_flying_power_bomb_move_state_99_0_sub_2_data[p_player->old_zangief.flying_power_bomb_strength];
	cycles(44);
	player_methods(p_player).throw_attempt_grounded(throw_kind, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		set_low_word(frame_word, (uint16_t)p_player->vel_x);
		cycles((p_player->facing != FACING_LEFT) ? 34 : 32);
		if (p_player->facing == FACING_LEFT)
		{
			set_low_word(frame_word, 0u - frame_word);
			cycles(4);
		}
		cycles((p_player->old_zangief.flying_power_bomb_reach <= (uint16_t)frame_word) ? 22 : 20);
		if (p_player->old_zangief.flying_power_bomb_reach <= (uint16_t)frame_word)
		{
			cycles(10);
			anim::advance(p_player, frame_word, anim_record);
			return;
		}
		p_player->substate += 2u;
		set_low_word(frame_word, 0x4Cu);
		uint32_t anim_index = 2u;
		bool negative = false;
		cycles(38);
		set_animation(p_player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	p_player->old_zangief.grab_caught = 1u;
	p_player->substate = 0u;
	p_player->attack_flag = 1u;
	p_player->throw_immune = 1u;
	cycles(82);
	difficulty_event(throw_kind, frame_word, anim_record);
	cycles(10);
	/* The table's index is the substate (0) over the word difficulty_event left in d0, so the switch
	   stays on the offset the table gives (each case's substate in its comment). */
	set_low_word(frame_word, old_zangief_flying_power_bomb_substate_table[(int16_t)((throw_kind & ~0xFFu) | p_player->substate) / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)frame_word)
	{
	case 0x12u:    /* CAUGHT_START */
		old_zangief(p_player).caught_leap_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case 0x2Au:    /* CAUGHT_TAKE_OFF */
		old_zangief(p_player).caught_leap_take_off(frame_word, anim_record);
		return;
	case 0x76u:    /* CAUGHT_RISE */
		old_zangief(p_player).caught_leap_rise(frame_word, anim_record);
		return;
	case 0x98u:    /* CAUGHT_TOP */
		old_zangief(p_player).caught_leap_top(frame_word, anim_record);
		return;
	case 0xB2u:    /* CAUGHT_FALL */
		frame_word = old_zangief(p_player).caught_leap_fall(frame_word);
		return;
	case 0xC2u:    /* CAUGHT_SLAM */
		frame_word = caught_leap_slam(p_player, loader_facing, third, throw_reach, anim_loader, anim_record);
		return;
	case 0x122u:    /* CAUGHT_BOUNCE */
		old_zangief(p_player).caught_leap_bounce(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case 0x150u:    /* CAUGHT_LAND */
		landing_clamp_pair_sound(p_player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case 0x17Eu:    /* CAUGHT_END */
		anim::advance_then_neutral_on_sign(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(old_zangief_flying_power_bomb_substate_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The run's stop: slowed to a stop (no turning back), on its animation's marked frame the time
   (my.flying_power_bomb_timer) counted down, at its end the next substate and the animation's next frame. Returns
   the speed across, then the frame word the advance left (the original's D1). 'anim_record' the animation's record
   (the original's A0). */
uint32_t old_zangief::run_stop(uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	uint32_t speed = (uint16_t)player->vel_x;
	cycles((player->facing != FACING_LEFT) ? 34 : 32);
	if (player->facing == FACING_LEFT)
	{
		speed = (uint16_t)(0u - speed);
		cycles(4);
	}
	cycles((int16_t)speed >= 0 ? 14 : 12);
	if ((int16_t)speed < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		cycles(32);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, speed, anim_record);
		return speed;
	}
	const uint8_t time = my.flying_power_bomb_timer;
	my.flying_power_bomb_timer = time - 1u;
	cycles((time == 1u) ? 26 : 24);
	if (time != 1u)
	{
		cycles(16);
		return speed;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(32);
	cycles(10);
	anim::advance(player, speed, anim_record);
	return speed;
}

/* The 360 kick's state: after its miss (my.grab_connected) the run by its substate, or once it caught the
   opponent (my.grab_caught) the leap (the Flying Power Bomb); after its throw the Atomic Suplex by its substate.
   'frame_word' jump-table word, then what the substate handlers leave (the original's D1). 'loader_facing' loader
   facing threaded to the substate handlers (the original's D2). 'anim_record' animation record threaded to the
   substate handlers (the original's A0). 'anim_loader' animation loader threaded to the substate handlers (the
   original's A4). */
void old_zangief::flying_power_bomb_by_grab(uint16_t strength_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->old_zangief.grab_connected != 0u) ? 22 : 24);
	if (p_player->old_zangief.grab_connected != 0u)
	{
		cycles((p_player->old_zangief.grab_caught != 0u) ? 22 : 24);
		if (p_player->old_zangief.grab_caught != 0u)
		{
			const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
			set_low_word(frame_word, old_zangief_flying_power_bomb_substate_table[(int16_t)substate / 2]);
			cycles(40);
			switch (substate)
			{
			case CAUGHT_START:
				old_zangief(p_player).caught_leap_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
				return;
			case CAUGHT_TAKE_OFF:
				old_zangief(p_player).caught_leap_take_off(frame_word, anim_record);
				return;
			case CAUGHT_RISE:
				old_zangief(p_player).caught_leap_rise(frame_word, anim_record);
				return;
			case CAUGHT_TOP:
				old_zangief(p_player).caught_leap_top(frame_word, anim_record);
				return;
			case CAUGHT_FALL:
				frame_word = old_zangief(p_player).caught_leap_fall(frame_word);
				return;
			case CAUGHT_SLAM:
				frame_word = caught_leap_slam(p_player, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
				return;
			case CAUGHT_BOUNCE:
				old_zangief(p_player).caught_leap_bounce(frame_word, loader_facing, frames_left, anim_record, anim_loader);
				return;
			case CAUGHT_LAND:
				landing_clamp_pair_sound(p_player, frame_word, loader_facing, frames_left, anim_record, anim_loader);    /* (the original has its own copy) */
				return;
			case CAUGHT_END:
				anim::advance_then_neutral_on_sign(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);    /* (the original has its own copy) */
				return;
			default:
				invalid_jump(old_zangief_flying_power_bomb_substate_table_ADDRESS + (int16_t)frame_word);
			}
		}
		else
		{
			const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
			set_low_word(frame_word, old_zangief_flying_power_bomb_by_grab_table[(int16_t)substate / 2]);
			cycles(40);
			switch (substate)
			{
			case RUN_START:
				anim_loader = old_zangief(p_player).flying_power_bomb_run_start(substate, frame_word, loader_facing, anim_record);
				return;
			case RUN_APPROACH:
				flying_power_bomb_approach(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
				return;
			case RUN_STOP:
				frame_word = old_zangief(p_player).run_stop(anim_record);
				return;
			case RUN_END:
				anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
				return;
			default:
				invalid_jump(old_zangief_flying_power_bomb_by_grab_table_ADDRESS + (int16_t)frame_word);
			}
		}
	}
	else
	{
		const uint16_t substate = (uint16_t)((strength_x2 & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, old_zangief_flying_power_bomb_by_grab_table_2[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case SUPLEX_START:
			anim_loader = old_zangief(p_player).atomic_suplex_start((uint8_t)substate, frame_word, loader_facing, anim_record);    /* (the substate, 0, is the animation's step) */
			return;
		case SUPLEX_GRAB:
			old_zangief(p_player).atomic_suplex_grab(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
			return;
		case SUPLEX_HOLD:
			old_zangief(p_player).atomic_suplex_hold(frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case SUPLEX_TAKE_OFF:
			old_zangief(p_player).atomic_suplex_take_off(frame_word, anim_record);
			return;
		case SUPLEX_RISE:
			old_zangief(p_player).atomic_suplex_rise(frame_word, anim_record);
			return;
		case SUPLEX_TOP:
			old_zangief(p_player).atomic_suplex_top(frame_word, anim_record);
			return;
		case SUPLEX_FALL:
			old_zangief(p_player).atomic_suplex_fall(frame_word, anim_record);
			return;
		case SUPLEX_SLAM:
			atomic_suplex_slam(p_player, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record);
			return;
		case SUPLEX_SLAM_LAND:
			anim_loader = old_zangief(p_player).atomic_suplex_slam_land(frame_word, loader_facing, frames_left, anim_record);
			return;
		case SUPLEX_LAND:
			landing_clamp_pair_sound(p_player, frame_word, loader_facing, frames_left, anim_record, anim_loader);    /* (the original has its own copy) */
			return;
		case SUPLEX_END:
			anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
			return;
		default:
			invalid_jump(old_zangief_flying_power_bomb_by_grab_table_2_ADDRESS + (int16_t)frame_word);
		}
	}
}

/* The Atomic Suplex's start: the next substate, its animation (group 0x50, the index given, reset). 'frame_word'
   takes the animation group in its low word (the original's D1). */
uint32_t old_zangief::atomic_suplex_start(uint8_t anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	uint32_t anim_group = 0x50u;
	cycles(34);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The Atomic Suplex's grab, on its animation's marked frame: the next substate, the hit's effect (0x1180050, the
   push 0x64 back by the facing, the sub-byte by the strength), 2 freeze frames. 'hit_class' takes the strength's hit
   class (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the original's D3).
   'offset_x' takes the hit x offset, mirrored by facing (the original's D4). 'effect_object' object the hit effect
   leaves (the original's A4). */
void old_zangief::atomic_suplex_grab(uint32_t &frame_slot, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 24);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->anim_frame &= 0xFF00u;
	player->pending_damage_class = 0xFFu;
	const uint32_t strength = my.flying_power_bomb_strength;
	hit_class = old_zangief_flying_power_bomb_move_state_99_0_sub_2_b_data[strength];
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF9Cu);
	cycles((player->facing == FACING_LEFT) ? 136 : 134);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(18);
	frame_slot = hit_apply_effect(0u, 0x1180050u, hit_class, effect_variant, offset_x, anim_record, effect_object);
	player->hitfreeze_counter = 2u;
	cycles(32);
}

/* The Atomic Suplex's hold: the animation, the player placed by the opponent's frame; on its frame 2 the next
   substate, on the ground, the hold's sound (0x159/0x83). 'frame_word' frame word for the advance and placement;
   takes the sound (the original's D1). 'anim_record' animation record the advance and placement use (the original's
   A0). */
void old_zangief::atomic_suplex_hold(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_word, anim_record);    /* (the original has its own copy) */
		cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
		if ((uint8_t)player->anim_frame == 2u)
		{
			player->substate += 2u;
			player->pos_y = stage_ground_y;
			frame_word = 0x1590083u;
			cycles(66);
			sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		}
	}
	player->anim_frame &= 0xFF00u;
	cycles(32);
}

/* The Atomic Suplex's take-off, on its animation's marked frame: in the air with the speed of its strength,
   towards the facing. 'frame_word' the frame word, then the strength's table offset (the original's D1).
   'anim_record' the animation's record (the original's A0). */
void old_zangief::atomic_suplex_take_off(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		frame_word = (frame_word & ~0xFFu) | my.flying_power_bomb_strength;
		frame_word = (uint16_t)(frame_word << 3);
		player->vel_x = old_zangief_flying_power_bomb_strength_0_takeoff_vel_x[(int16_t)frame_word / 2];
		player->accel_x = old_zangief_flying_power_bomb_strength_0_takeoff_accel_x[(int16_t)frame_word / 2];
		player->vel_y = old_zangief_flying_power_bomb_strength_0_takeoff_vel_y[(int16_t)frame_word / 2];
		player->accel_y = old_zangief_flying_power_bomb_strength_0_takeoff_accel_y[(int16_t)frame_word / 2];
		cycles((player->facing != FACING_LEFT) ? 166 : 164);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
	}
	cycles(16);
}

/* The Atomic Suplex rising: down to y speed 0x4C0, the next substate, the animation's next frame and at once the
   top. */
void old_zangief::atomic_suplex_rise(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > 0x4C0 ? 26 : 24);
	if ((int16_t)player->vel_y > 0x4C0)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	cycles(50);
	anim::advance(player, frame_slot, anim_record);
	atomic_suplex_top(frame_slot, anim_record);
}

/* The Atomic Suplex at its top: down to y speed -0x80, the next substate, the animation's next frame and at once
   the fall. 'frame_word' takes the ground gap in its low word (the original's D1). */
void old_zangief::atomic_suplex_top(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y > -0x80 ? 26 : 24);
	if ((int16_t)player->vel_y > -0x80)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->anim_frames_left = 1u;
	uint32_t ignored = 0, ground_gap = 0;
	cycles(50);
	anim::advance(player, ignored, anim_record);
	atomic_suplex_fall(ground_gap, anim_record);
	set_low_word(frame_word, ground_gap);
}

/* The Atomic Suplex falling: the animation, on its marked frames the player placed by the opponent's frame; on the
   floor the next substate, on the ground. 'p_ground_gap' takes the ground gap in its low word (the original's D1).
   'anim_record' animation record the advance and placement use (the original's A0). */
void old_zangief::atomic_suplex_fall(uint32_t &p_ground_gap, uint32_t &anim_record)
{
	bool zero = false;
	uint32_t ground_gap = 0, ignored = 0, frame_word = 0;

	cycles(18);
	apply_friction(player);
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		zangief_player_place_from_opponent_frame(player, frame_word, anim_record);    /* (the original has its own copy) */
		player->anim_frame &= 0xFF00u;
		cycles(16);
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		player->air_state = 0u;
		cycles(32);
	}
	cycles(16);
	set_low_word(p_ground_gap, ground_gap);
}

/* The Atomic Suplex's slam: both frozen 0xC frames (the opponent left in p_opponent), the damage (class 2,
   0x1180050, the push 0x28 back by the facing, the sub-byte by the strength; quirk: the damage rows read by the
   strength, then written 0 and 0x11 over them), a hop back (x 0x300 by the facing, y 0x600), the camera's shake.
   'attacker_facing' takes the slam's attacker facing (the original's D1). 'hit_class' strength index, then the hit
   class byte (the original's D2). 'effect_variant' takes the hit effect variant in its low byte (the original's
   D3). 'offset_x' takes the hit x offset, mirrored by facing (the original's D4). 'effect_object' object the hit and
   effect spawn leave (the original's A4). */
void old_zangief::atomic_suplex_slam(ram_ptr<struct player> player, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &effect_object, ram_ref<struct player> p_opponent)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)player->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	attacker_facing = player->facing;
	hit_class = (uint16_t)(player->old_zangief.flying_power_bomb_strength * 2u);
	player->damage_variance_row = old_zangief_flying_power_bomb_move_state_99_0_sub_e_data[hit_class];
	player->damage_variance_row_hurt = old_zangief_flying_power_bomb_slam_damage_variance_row_hurt[hit_class];
	hit_class = hit_class >> 1;
	set_low_byte(hit_class, old_zangief_atomic_suplex_slam_data_2[hit_class]);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFD8u);
	player->damage_variance_row = 0u;
	player->damage_variance_row_hurt = 0x11u;
	cycles((player->facing == FACING_LEFT) ? 264 : 262);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(26);
	player_methods(player).hit_apply_damage_bit6(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, p_opponent.address, effect_object);
	player->vel_x = 0x300;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0x50;
	cycles((player->facing == FACING_LEFT) ? 86 : 84);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(12);
	camera_shake_spawn_8_frames(p_opponent.address, effect_object);
}

/* The slam's landing: the next substate, its animation (group 0x50, 1), and the landing's step at once. 'frame_word'
   takes the animation group, then the landing clamp's frame word (the original's D1). */
uint32_t old_zangief::atomic_suplex_slam_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->substate += 2u;
	set_low_word(frame_word, 0x50u);
	uint32_t anim_index = 1u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	landing_clamp_pair_sound(player, frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
	return anim_loader;
}
