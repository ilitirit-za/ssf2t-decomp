/**
 *    Name:        players/ai.cpp
 *    Description: the CPU's AI (class ai on the player record): its level and weights, its blocks, jumps
 *                 and answers, the checks that ask for an answer and the threats it answers, the script
 *                 that drives it (phases, stages, entries, opcodes, commands and comparisons, the scan to
 *                 a test's end) and the retry asked for after a hit
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The script: each phase (ai_script_phase: 1 the main record, 2 the sub record, 3 a threat's answer, 4
 *    a request's answer) runs its record's entries. An entry (ai_script_byte) is a script byte with its
 *    opcode and operands (a step, a walk, an attack, the opcodes' waits); bytes with bit 7 are commands
 *    (tests with their ends and elses, phase and mode changes) run on the way.
 */
#include "game.h"
#include "game/program.h"

struct game_ai_seen_state &ai_seen(ram_ptr<struct player> player)
{
	return game_ai_seen[(address_of(player) & 0xFFFFFFu) == 0xFF844Eu ? 0 : 1];
}

/* What the computer player sees of its opponent, at the start of its turn: its attack flag, its being in the air,
   each of its projectiles (a new one begins again), and its being within the close reach box at the last turn's check
   (close_check marks that one itself); each with the board's frame it began. Nothing with no delay */
void ai_reaction_observe(ram_ptr<struct player> player)
{
	if (game_ai_reaction_delay <= 0)
		return;
	struct game_ai_seen_state &seen = ai_seen(player);
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint32_t now = (uint32_t)program_frames();
	const auto look = [now](uint8_t &was, uint32_t &since, bool on) {
		if (on && !was)
			since = now;
		was = on;
	};
	look(seen.attack, seen.attack_since, opponent->attack_flag != 0u || opponent->cpu_attack_flag != 0u);
	look(seen.air, seen.air_since, opponent->air_state != 0u);
	for (int slot = 0; slot < 2; slot++)
	{
		const uint16_t projectile = mem_read16((int16_t)player->opponent + (slot ? 0x2AEu : 0x1D4u));
		if (projectile != seen.projectile[slot])
			seen.projectile_since[slot] = now;
		seen.projectile[slot] = projectile;
	}
	if (!seen.close_seen)
		seen.close = 0u;
	seen.close_seen = 0u;
}

/* Whether what began at the board's frame 'since' is taken yet: always with no delay */
bool ai_reaction_taken(uint32_t since)
{
	return game_ai_reaction_delay <= 0 || (uint32_t)program_frames() - since >= (uint32_t)game_ai_reaction_delay;
}

/* Whether the opponent (player_2) is within this player's reach at the rank ai_reach_rank, the reach being
   ai_reach_data's word for the opponent's character (Akuma's as 0x10) and the rank. p_zero false when the
   two are closer than the opponent's body span + 0x10 (D1's low word that sum), or when the opponent is
   within the reach of this player's front edge (its body span ahead of it, when its obj_class is 0) on the
   side it faces; p_zero true otherwise. Past the first test, D1 is 1 when the opponent is at or right of
   the front edge (0 left of it) and D4 the front edge's x. 'front_side' 1 at or right of the front edge, 0 left; or
   the too-close limit (the original's D1). 'front_x' the front edge's x (the original's D4). */
void ai::reach(uint8_t ai_reach_rank, ram_ptr<struct player> player_2, uint32_t &front_side, uint32_t &front_x, bool &p_zero)
{
	const uint16_t gap = player_2->pos_x - player->pos_x;
	uint16_t distance = gap;
	cycles((int16_t)gap >= 0 ? 34 : 32);
	if ((int16_t)gap < 0)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	uint32_t too_close = front_side;
	set_low_word(too_close, player_2->body_span);
	set_low_word(too_close, too_close + 0x10u);
	cycles((distance < (uint16_t)too_close) ? 34 : 32);
	if (distance < (uint16_t)too_close)
	{
		cycles(20);
		front_side = too_close;
		p_zero = false;
		return;
	}

	uint16_t opponent = player_2->character;
	cycles((player_2->char_akuma == 0u) ? 38 : 36);
	if (player_2->char_akuma != 0u)
	{
		opponent = 0x10u;
		cycles(4);
	}
	const uint16_t reach = mem_read16(ai_reach_data[opponent & 0x3FFFu] + (uint16_t)((uint8_t)ai_reach_rank * 2u));

	uint32_t front = 0u;
	cycles((player->obj_class != 0u) ? 92 : 90);
	if (player->obj_class == 0u)
	{
		front = player->body_span;
		cycles(12);
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		front = (uint16_t)(0u - front);
		cycles(4);
	}
	front = (uint16_t)(front + player->pos_x);

	uint32_t right_of_front = 1u;
	const uint16_t front_gap = player_2->pos_x - front;
	uint16_t front_distance = front_gap;
	cycles((int16_t)front_gap >= 0 ? 42 : 40);
	if ((int16_t)front_gap < 0)
	{
		right_of_front = 0u;
		front_distance = (uint16_t)(0u - front_distance);
		cycles(8);
	}
	bool out_of_reach = true;
	cycles((reach < front_distance) ? 14 : 12);
	if (front_distance <= reach)
	{
		cycles((right_of_front != player->facing) ? 22 : 20);
		if (right_of_front == player->facing)
			out_of_reach = false;
	}
	cycles(20);
	front_side = right_of_front;
	front_x = front;
	p_zero = out_of_reach;
}

/* The CPU side's per-frame AI refresh, two calls and nothing else: level (0x0042B6) computes the AI level
   and action_weights (0x004250) rebuilds the eight action weights. 'new_level' the AI level computed (the original's
   D1). 'timer_rank' the timer's rank, its low word then the strength level (the original's D2). */
uint32_t ai::level_and_weights(uint32_t &new_level, uint32_t &timer_rank)
{
	cycles(18);
	level(new_level, timer_rank);
	cycles(18);
	const uint32_t count = action_weights(timer_rank);
	cycles(16);
	return count;
}

/* Rebuilds the eight action weights (player+0x1D8..+0x1DF) from the character's weight block (the offsets
   at 0x240092, Akuma's as 0x10): each the block's byte for the player's strength_level, plus a random jitter
   from the next 0x20 rows of the block, and 1 where the sum comes to 0 or less. D2's low word the strength
   level and the result 0xFFFF, as the loops leave them. 'strength_word' low word: the player's strength level (the
   original's D2). */
uint32_t ai::action_weights(uint32_t &strength_word)
{
	uint8_t character = player->character;
	cycles((player->char_akuma == 0u) ? 54 : 52);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(8);
	}
	uint32_t block = 0x240092u;
	block += (int16_t)DATA16(block + (int16_t)((int8_t)character * 2u));
	const uint16_t strength_level = player->strength_level;

	uint32_t weight = address_of(player) + 0x1D8u;
	uint16_t count = 7u;
	cycles(50);
	do
	{
		mem_write8(weight, DATA8(block + (int16_t)strength_level));
		block += 0x20u;
		count--;
		weight++;
		cycles((count != 0xFFFFu) ? 36 : 40);
	} while (count != 0xFFFFu);

	weight = address_of(player) + 0x1D8u;
	uint32_t jitters = 7u;
	cycles(12);
	do
	{
		uint32_t ignored = 0;
		bool zero = false;
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		const uint8_t sum = mem_read8(weight) + DATA8(block + (random & 0x1Fu));
		mem_write8(weight, sum);
		cycles((sum == 0u) ? 44 : 42);
		if (sum == 0u)
		{
			mem_write8(weight, 1u);
			cycles(12);
		}
		else
		{
			cycles(((int8_t)sum >= 0) ? 10 : 8);
			if ((int8_t)sum < 0)
			{
				mem_write8(weight, 1u);
				cycles(12);
			}
		}
		block += 0x20u;
		jitters = (uint16_t)(jitters - 1u);
		weight++;
		cycles((jitters != 0xFFFFu) ? 26 : 30);
	} while (jitters != 0xFFFFu);
	cycles(16);
	set_low_word(strength_word, strength_level);
	return jitters;
}

/* Computes the AI level, 0 to 7: 7 in the linked game without damage and in the ending's fight; otherwise
   the lower of its life's rank (the byte at 0x240000 for the life, 0x90 at most; 0 when the life is
   negative) and the time's (0 under 0x10 left on the round's timer, 1 to 7 from 0x10, 0x30, 0x40 ... 0x80).
   D1 the level and D2 the time's rank, as the original leaves them (unchanged on the two early ends). 'new_level'
   the AI level (the original's D1). 'timer_rank' the round timer's rank (the original's D2). */
void ai::level(uint32_t &new_level, uint32_t &timer_rank)
{
	cycles((linked_no_damage != 0u) ? 22 : 20);
	if (linked_no_damage != 0u)
	{
		player->ai_level = 7u;
		cycles(32);
		return;
	}
	cycles((ending_fight != 0u) ? 22 : 20);
	if (ending_fight != 0u)
	{
		player->ai_level = 7u;
		cycles(32);
		return;
	}

	uint32_t life_rank = 0u;
	uint16_t life = player->life;
	cycles((int16_t)life < 0 ? 38 : 36);
	if ((int16_t)life >= 0)
	{
		cycles((life < 0x91u) ? 18 : 16);
		if (life >= 0x91u)
		{
			life = 0x90u;
			cycles(8);
		}
		life_rank = (uint16_t)(int8_t)DATA8(0x240000u + (int16_t)life);
		cycles(18);
	}

	/* The original tests the timer against each step in turn. */
	static const uint8_t time_steps[7] = {0x10u, 0x30u, 0x40u, 0x50u, 0x60u, 0x70u, 0x80u};
	uint32_t time_rank = 0u;
	while (time_rank < 7u)
	{
		const bool below = round_timer < time_steps[time_rank];
		cycles(below ? 30 : 28);
		if (below)
			break;
		time_rank++;
	}
	if (time_rank == 7u)
		cycles(4);

	uint32_t level = life_rank;
	cycles((life_rank < time_rank) ? 14 : 12);
	if (time_rank <= life_rank)
	{
		level = time_rank;
		cycles(4);
	}
	player->ai_level = level;
	cycles(28);
	new_level = level;
	timer_rank = time_rank;
}

/* The CPU side's per-frame refresh, before it decides anything: copies the difficulty's strength level
   (cpu_strength_level) into the player record and refreshes the AI level and weights. In the linked game
   one side plays at strength 8 with the time pressure (time_pressure_update): player 1, or player 2 while
   the AI is frozen. */
uint32_t ai::frame_update(uint32_t &new_level, uint32_t &timer_rank)
{
	player->strength_level = cpu_strength_level;
	cycles((net_link_active != 0u) ? 42 : 40);
	if (net_link_active != 0u)
	{
		const bool frozen = ai_frozen != 0u;
		cycles(!frozen ? 22 : 20);
		const bool forced = !frozen ? (player->index == PLAYER_1) : (player->index != PLAYER_1);
		cycles(forced ? 20 : 22);
		if (forced)
		{
			player->strength_level = 8u;
			cycles(34);
			time_pressure_update();
		}
	}
	cycles(10);
	return level_and_weights(new_level, timer_rank);
}

/* Under 60 seconds left marks the computer pressed for time; under 30 drops its AI mode to 0 instead. */
void ai::time_pressure_update(void)
{
	cycles((round_timer < 0x3Cu) ? 26 : 24);
	if (round_timer >= 0x3Cu)
	{
		cycles(16);
		return;
	}
	cycles((round_timer < 0x1Eu) ? 26 : 24);
	if (round_timer < 0x1Eu)
	{
		player->ai_mode = 0u;
		cycles(32);
		return;
	}
	player->ai_time_pressure = 1u;
	cycles(32);
}

/* Sets the AI's script half (script_half_select) at the round's start: 1 past the first round, back to 0
   in the second when this side has already won one. */
void ai::round_state_selector(void)
{
	player->script_half_select = 0u;
	const uint16_t round = match_round;
	cycles((round == 0u) ? 38 : 36);
	if (round != 0u)
	{
		player->script_half_select = 1u;
		cycles((round != 1u) ? 34 : 32);
		if (round == 1u)
		{
			cycles((player->rounds_won == 0u) ? 22 : 20);
			if (player->rounds_won != 0u)
			{
				player->script_half_select = 0u;
				cycles(16);
			}
		}
	}
	cycles(16);
}

/* Clears the AI script's stage and substage; before phase 4, also clears ai_phase2_flagged when the
   script was installed at another level than the AI's present one. */
void ai::script_progress_reset(void)
{
	cycles((player->ai_script_phase >= 4u) ? 26 : 24);
	if (player->ai_script_phase < 4u)
	{
		const uint16_t ai_level = player->ai_level;
		cycles((player->script_install_level == ai_level) ? 34 : 32);
		if (player->script_install_level != ai_level)
		{
			player->ai_phase2_flagged = 0u;
			cycles(16);
		}
	}
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	cycles(48);
}

/* Re-arms the script at its first entry: in a phase, restores the decision scratch and the sub record's
   pc; with no phase running, the main record's. */
void ai::record_pc_restore(void)
{
	cycles((player->ai_script_phase != 0u) ? 22 : 20);
	if (player->ai_script_phase != 0u)
	{
		cycles(18);
		checks_restore();
		player->sub_action_record_pc = 1u;
		cycles(32);
		return;
	}
	player->action_record_pc = 1u;
	cycles(32);
}

/* Starts the script's phase 2 (saving the decision scratch) unless a phase is already running, clears
   ai_script_running and installs the scripts (script_install_both). */
uint32_t ai::script_begin_phase_2(uint32_t jump_word)
{
	cycles((player->ai_script_phase != 0u) ? 22 : 20);
	if (player->ai_script_phase == 0u)
	{
		player->ai_script_phase = 2u;
		cycles(34);
		checks_save();
	}
	player->ai_script_running = 0u;
	cycles(26);
	return script_install_both(jump_word);
}

/* Ends the script's phase: with none running, only re-arms the record (record_pc_restore); otherwise clears
   the timer's state, restores the decision scratch, leaves the phase (re-arming the main record unless
   ai_phase2_flagged) and gates the timer (phase_1_timer). 'jump_word' the word handed on to the timer gate and back
   (the original's D1). */
uint32_t ai::script_phase_end(uint32_t jump_word)
{
	cycles((player->ai_script_phase == 0u) ? 22 : 20);
	if (player->ai_script_phase == 0u)
	{
		record_pc_restore();
		return jump_word;
	}
	player->ai_timer_ready = 0u;
	player->ai_timer_count = 0u;
	player->ai_timer_cooldown = 0u;
	cycles(66);
	checks_restore();
	player->ai_script_phase = 0u;
	cycles((player->ai_phase2_flagged != 0u) ? 38 : 36);
	if (player->ai_phase2_flagged == 0u)
	{
		player->action_record_pc = 1u;
		cycles(16);
	}
	player->ai_phase2_flagged = 0u;
	cycles(26);
	uint32_t gate_mask = 0;
	phase_1_timer(jump_word, gate_mask);
	return jump_word;
}

/* Rolls the AI's random table at 0x242AD4 (strength_table_roll): on a hit begins phase 2, otherwise ends the
   phase. 'jump_word' the word the table roll takes as its taps and hands on (the original's D1). */
uint32_t ai::phase_a_probe(uint32_t jump_word)
{
	uint32_t rng_taps = jump_word;
	uint32_t table = 0x242AD4u, ignored = 0;
	bool zero = false;
	cycles(30);
	strength_table_roll(rng_taps, ignored, table, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return script_begin_phase_2(rng_taps);
	cycles(10);
	return script_phase_end(rng_taps);
}

/* Rolls the AI's random table at 0x244B54 (strength_table_roll): on a miss runs the phase logic
   (cpu_script_phase_logic), on a hit resets the script's progress. 'rng_taps' the taps the roll takes and hands on
   (the original's D1). 'phase_byte' the phase's byte, handed to
   cpu_script_phase_logic (the original's D6). */
uint32_t ai::phase_reset_probe(uint32_t rng_taps, uint8_t phase_byte)
{
	uint32_t table = 0x244B54u, ignored = 0;
	bool zero = false;
	cycles(30);
	strength_table_roll(rng_taps, ignored, table, zero);
	cycles(zero ? 10 : 12);
	if (zero)
		return cpu_script_phase_logic(rng_taps, phase_byte, player);
	cycles(10);
	script_progress_reset();
	return rng_taps;
}

/* The CPU's jump, each frame: counts down its attack delay (ai_attack_go at the end of it), applies the
   friction and, falling, lands (substate 4, animation 0xA) once it reaches the floor. Chun-Li and Vega on
   a wall jump (ai_wall_jump) high enough and moving, when the wall jump frames are spent, cling to the wall
   they touch or the corner they are in (substate 6, animation 0x4C, Vega's 0x50), facing away from it.
   Otherwise the animation advances. 'anim_group' the sound, then the animation group the jump's landing or cling
   starts (the original's D1). 'loader_facing' the loader's facing the animation start leaves (the original's D2).
   'anim_loader' the animation loader the sound and animation starts leave (the original's A4). 'anim_record' the
   animation record the advance and the animation starts leave. */
void ai::cpu_jump_count(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	const auto advance = [&] {
		cycles(10);
		anim::advance(player, anim_group, anim_record);
	};
	/* The original has the cling twice, for the wall and for the corner. */
	const auto cling = [&](uint8_t facing) {
		player->facing = facing;
		player->substate = 6u;
		player->wall_cling_frames = 6u;
		cycles(68);
		action_bytes_clear();
		cycles(18);
		sound_req_pair(player, anim_group, loader_facing, third, anim_loader);
		set_low_word(anim_group, 0x4Cu);
		cycles((player->character == CHAR_CHUN) ? 34 : 32);
		if (player->character != CHAR_CHUN)
		{
			set_low_word(anim_group, 0x50u);
			cycles(8);
		}
		cycles(10);
		anim_loader = set_animation_reset(facing, player, anim_group, loader_facing, anim_record);
	};

	const uint8_t delay = player->ai_attack_delay;
	cycles((delay == 0u) ? 22 : 20);
	if (delay != 0u)
	{
		const uint8_t counted = player->ai_attack_delay;
		player->ai_attack_delay = counted - 1u;
		cycles((counted != 1u) ? 26 : 24);
		if (counted == 1u)
		{
			player->ai_attack_go = 1u;
			cycles(16);
		}
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 24);
	if ((int16_t)player->vel_y >= 0)
		return advance();
	cycles(18);
	uint32_t anim_index = 0;
	bool airborne = false;
	{ uint32_t scratch = 0; floor_clamp(player, anim_index, anim_group, airborne); }
	cycles((!airborne) ? 10 : 12);
	if (!airborne)
	{
		cycles(20);
		player_field_clear();
		player->substate = 4u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
		player->air_state = 0u;
		player->ai_defense_flag = 0u;
		cycles(82);
		sound_req_pair(player, anim_group, loader_facing, third, anim_loader);
		set_low_word(anim_group, 0xAu);
		cycles(18);
		anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
		return;
	}
	cycles((player->ai_wall_jump == 0u) ? 22 : 24);
	if (player->ai_wall_jump == 0u)
		return advance();
	cycles((player->character == CHAR_CHUN) ? 26 : 24);
	if (player->character != CHAR_CHUN)
	{
		cycles((player->character != CHAR_CLAW) ? 26 : 24);
		if (player->character != CHAR_CLAW)
			return advance();
	}
	cycles((player->wall_jump_frames == 0u) ? 22 : 20);
	if (player->wall_jump_frames != 0u)
	{
		player->wall_jump_frames--;
		cycles(30);
		return advance();
	}
	cycles(((uint16_t)player->pos_y < 0x68u) ? 26 : 24);
	if ((uint16_t)player->pos_y < 0x68u)
		return advance();
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x == 0u)
		return advance();
	const uint8_t wall_contact = player->wall_contact;
	cycles((wall_contact != 0u) ? 22 : 20);
	if (wall_contact != 0u)
		return cling((uint8_t)(wall_contact - 1u));
	const uint8_t cornered = player->cornered_flag;
	cycles((cornered == 0u) ? 22 : 20);
	if (cornered == 0u)
		return advance();
	cling((uint8_t)(cornered - 1u));
}

/* Starts the block by the attack opcode (opcode_eq_one_predicate): opcode 1 a standing block (block_standing),
   any other a crouching one (block_crouching). 'frame_slot' the animation group the animation start leaves (the
   original's D1). 'frames_left' low word: the animation's frames left (the original's D3). */
void ai::block_by_opcode(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	const bool opcode_1 = opcode_eq_one_predicate();
	cycles((!opcode_1) ? 10 : 8);
	if (!opcode_1)
		block_crouching(frame_slot, loader_facing, frames_left, anim_record, anim_loader);
	else
		block_standing(frame_slot, loader_facing, frames_left, anim_record, anim_loader);
}

/* The two block starts' shared body (the original has it twice): sets the substate, starts the animation
   group anim_group at the present frame keeping its frames left, then decides (block_decision). D3's
   low word the frames left. 'frame_slot' the animation group the animation start leaves (the original's D1).
   'frames_left' low word: the animation's frames left (the original's D3). */
void ai::block_anim(uint8_t substate, uint32_t anim_group, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate = substate;
	uint32_t anim_index = (uint8_t)player->anim_frame;
	const uint16_t anim_frames_left = player->anim_frames_left;
	frame_slot = anim_group;
	cycles(66);
	bool negative = false;
	set_animation(player, anim_index, frame_slot, loader_facing, anim_record, anim_loader, negative);
	player->anim_frames_left = anim_frames_left;
	cycles(22);
	block_decision(frame_slot, loader_facing, anim_record, anim_loader);
	set_low_word(frames_left, anim_frames_left);
}

/* The standing block: substate 0, animation 0x12 (block_anim). 'frame_slot' the animation group the animation start
   leaves (the original's D1). 'frames_left' low word: the animation's frames left (the original's D3). */
void ai::block_standing(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	block_anim(0u, 0x12u, frame_slot, loader_facing, frames_left, anim_record, anim_loader);
}

/* The crouching block: substate 4, animation 0x16 (block_anim). 'frame_slot' the animation group the animation start
   leaves (the original's D1). 'frames_left' low word: the animation's frames left (the original's D3). */
void ai::block_crouching(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	block_anim(4u, 0x16u, frame_slot, loader_facing, frames_left, anim_record, anim_loader);
}

/* The decision while the block plays: with an attack active (ai_attack_active), the attack state (mode 2
   when the attack is committed, mode 0 otherwise); else, with the defense flag, the jump decision;
   otherwise nothing. 'frame_slot' the animation group the animation start leaves (the original's D1). 'anim_record'
   the jump's table row when it jumps, as the original leaves A0 (the original's A0). */
void ai::block_decision(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	const bool no_attack = attack_active_predicate();
	cycles((!no_attack) ? 10 : 12);
	if (!no_attack)
	{
		cycles((player->ai_attack_commit != 0u) ? 22 : 24);
		if (player->ai_attack_commit != 0u)
			attack_state_enter_mode_2();
		else
		{
			cycles(10);
			attack_state_setter();
		}
	}
	else
	{
		cycles(18);
		const bool no_defense = defense_predicate();
		cycles((!no_defense) ? 10 : 12);
		if (!no_defense)
			jump_decision_body(frame_slot, loader_facing, anim_record, anim_loader);
		else
			cycles(16);
	}
}

/* The CPU's blocks' (cpu_block_standing, cpu_block_stance_set, ...) copy of block_decision: the same code
   at its own address. 'frame_slot' the animation group the animation start leaves (the original's D1). 'anim_record'
   the jump's table row when it jumps, as the original leaves A0 (the original's A0). */
void ai::block_decision_cpu_block(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	block_decision(frame_slot, loader_facing, anim_record, anim_loader);
}

/* True when the AI's attack flag is clear (the original's Z flag of a `tst.b`). */
bool ai::attack_flag_predicate(void)
{
	const bool clear = player->ai_attack_flag == 0u;
	cycles(28);
	return clear;
}

/* True when the AI's attack opcode is 1. */
bool ai::opcode_eq_one_predicate(void)
{
	const bool equal = (uint8_t)(player->ai_attack_opcode - 1u) == 0u;
	cycles(32);
	return equal;
}

/* True when the player faces the way it latched (facing_latch). */
bool ai::facing_vs_latch_predicate(void)
{
	const bool equal = (uint8_t)(player->facing_latch - player->facing) == 0u;
	cycles(40);
	return equal;
}

/* True when the AI's defense flag is clear. */
bool ai::defense_predicate(void)
{
	const bool clear = player->ai_defense_flag == 0u;
	cycles(28);
	return clear;
}

/* True while the round has no winner (round_winner 0). */
bool ai::round_winner_predicate(void)
{
	const bool undecided = round_winner == 0u;
	cycles(28);
	return undecided;
}

/* At the round's end, puts the player in its result: a draw (round_winner negative) loses with pose 4,
   a round the other side won loses with pose 2 (PLAYER_LOSE), a round it won wins (PLAYER_WIN, pose 0);
   animation group 2 for the pose. 'anim_group' the animation group the pose starts (2) (the original's D1). */
void ai::round_result_setter(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->dizzy_suppress_pending = 0u;
	player->dizzy_suppress_b_pending = 0u;
	player->winlose_pose = 0u;
	uint8_t winlose_pose = 0;
	uint32_t state = 0;
	cycles((int8_t)round_winner < 0 ? 70 : 68);
	if ((int8_t)round_winner < 0)
	{
		winlose_pose = 4u;
		state = PLAYER_LOSE;
		cycles(8);
	}
	else
	{
		const uint8_t winner = round_winner;
		const uint8_t own_bit = shl32(1u, (int)(player->index & 7u));
		cycles((winner & own_bit) == 0u ? 34 : 32);
		if ((winner & own_bit) == 0u)
		{
			winlose_pose = 2u;
			state = PLAYER_LOSE;
			cycles(18);
		}
		else
		{
			winlose_pose = 0u;
			state = PLAYER_WIN;
			cycles(18);
		}
	}
	player->state = state;
	player->winlose_pose = winlose_pose;
	player->substate = 0u;
	player->state_variant = 0u;
	anim_group = 2u;
	cycles(74);
	anim_loader = set_animation_reset(winlose_pose, player, anim_group, loader_facing, anim_record);
}

/* True when the AI's attack is not committed (ai_attack_commit clear). */
bool ai::attack_commit_predicate(void)
{
	const bool clear = player->ai_attack_commit == 0u;
	cycles(28);
	return clear;
}

/* Puts the player in the block state (PLAYER_BLOCKING) at the animation index anim_index: crouching
   (substate 2, animation group 0x16) for attack opcode 2, standing (substate 0, group 0x12) otherwise. 'frame_slot'
   low word: the block's animation group (the original's D1). */
void ai::block_state_setter(uint8_t anim_index, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const bool crouching = player->ai_attack_opcode == 2u;
	cycles(crouching ? 26 : 24);
	player->state = PLAYER_BLOCKING;
	player->substate = crouching ? 2u : 0u;
	player->state_variant = 0u;
	uint32_t anim_group = crouching ? 0x16u : 0x12u;
	cycles(66);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(frame_slot, anim_group);
}

/* True when no AI attack is active (ai_attack_active clear). */
bool ai::attack_active_predicate(void)
{
	const bool clear = player->ai_attack_active == 0u;
	cycles(28);
	return clear;
}

/* Enters the attack state in action mode 0. */
void ai::attack_state_setter(void)
{
	cycles(14);
	attack_state_enter(0u);
}

/* Enters the attack state in action mode 2. */
void ai::attack_state_enter_mode_2(void)
{
	cycles(4);
	attack_state_enter(2u);
}

/* Puts the CPU player in the attack state (PLAYER_NORMAL_ATTACK) with its attack flag set, the action
   mode action_mode, and its answer taken and decision loop flagged. */
void ai::attack_state_enter(uint8_t action_mode)
{
	player->state = PLAYER_NORMAL_ATTACK;
	player->attack_flag = 1u;
	player->action_mode = action_mode;
	player->substate = 0u;
	player->state_variant = 0u;
	player->ai_answer_taken = 1u;
	player->ai_decision_loop_flag = 1u;
	cycles(124);
}

/* The first of the CPU's three shared decisions (0x07C9B6; shared_decision_b and _c are the others): turns
   to its latched facing, then takes the first that applies: the committed attack's answers
   (shared_decision_b), a requested answer (request_answer, request_answer_apply), an answer to a threat
   (threat_answer, threat_answer_apply), an active attack (the attack state in mode 0), the defense's jump,
   the attack flag's block; otherwise stands (cpu_neutral_stand), or with decision flag 2 lands
   (PLAYER_LANDING, animation group 0xC). 'frame_slot' the animation group the animation start leaves (the original's
   D1). 'loader_facing' the loader's facing the animation start leaves (the original's D2). */
void ai::shared_decision_a(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	const auto decide = [&] {
		player->facing = player->facing_latch;
		cycles(38);
		bool zero = ai(player).attack_commit_predicate();
		cycles((!zero) ? 10 : 8);
		if (!zero)
			return ai(player).shared_decision_b(frame_slot, loader_facing, anim_record, anim_loader);
		cycles(18);
		uint32_t answer = 0;
		ai(player).request_answer(answer, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
			return ai(player).request_answer_apply((uint8_t)answer, frame_slot, anim_record);
		cycles(18);
		ai(player).threat_answer(answer, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
			return ai(player).threat_answer_apply((uint8_t)answer, frame_slot, loader_facing, anim_record);
		cycles(18);
		zero = ai(player).attack_active_predicate();
		cycles((!zero) ? 10 : 8);
		if (!zero)
			return ai(player).attack_state_setter();
		cycles(18);
		zero = ai(player).defense_predicate();
		cycles((!zero) ? 10 : 12);
		if (!zero)
			return ai(player).jump_decision_body(frame_slot, loader_facing, anim_record, anim_loader);
		cycles(18);
		zero = ai(player).attack_flag_predicate();
		cycles((!zero) ? 10 : 12);
		if (!zero)
			return ai(player).block_state_setter((uint8_t)answer, frame_slot, loader_facing, anim_record, anim_loader);
		cycles((player->ai_decision_flags & 2u) == 0u ? 26 : 28);
		if ((player->ai_decision_flags & 2u) == 0u)
			return cpu_neutral_stand(frame_slot, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
		player->state = PLAYER_LANDING;
		player->substate = 0u;
		player->state_variant = 0u;
		set_low_word(frame_slot, 0xCu);
		cycles(66);
		anim_loader = set_animation_reset(answer, player, frame_slot, loader_facing, anim_record);
	};
	decide();
	p_player = player;
}

/* The tail shared_decision_b and _c share (the original has it twice): a requested answer, an answer to a
   threat, an active attack (the attack state in mode 2), the attack flag's block; otherwise the stance
   (state, substate, animation group anim_group, after stance_cycles). 'frame_slot' the animation group the animation
   start leaves (the original's D1). */
void ai::answer_or_stance(uint32_t state, uint8_t substate, uint32_t anim_group, int stance_cycles, uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t answer = 0;
	bool zero = false;
	request_answer(answer, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
		return request_answer_apply((uint8_t)answer, frame_slot, anim_record);
	cycles(18);
	threat_answer(answer, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
		return threat_answer_apply((uint8_t)answer, frame_slot, loader_facing, anim_record);
	cycles(18);
	zero = attack_active_predicate();
	cycles((!zero) ? 10 : 12);
	if (!zero)
		return attack_state_enter_mode_2();
	cycles(18);
	zero = attack_flag_predicate();
	cycles((!zero) ? 10 : 12);
	if (!zero)
		return block_state_setter((uint8_t)answer, frame_slot, loader_facing, anim_record, anim_loader);
	player->state = state;
	player->substate = substate;
	player->state_variant = 0u;
	frame_slot = anim_group;
	cycles(stance_cycles);
	anim_loader = set_animation_reset(answer, player, frame_slot, loader_facing, anim_record);
}

/* The second shared decision (0x07CA08): turns to its latched facing, then answer_or_stance with the
   landing's stance (PLAYER_LANDING, substate 2, animation group 0xE). 'frame_slot' the animation group the animation
   start leaves (the original's D1). */
void ai::shared_decision_b(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->facing = player->facing_latch;
	cycles(38);
	answer_or_stance(PLAYER_LANDING, 2u, 0xEu, 66, frame_slot, loader_facing, anim_record, anim_loader);
}

/* The third shared decision (0x07CA46): answer_or_stance with the crouch (PLAYER_CROUCHING, substate 0,
   animation group 4). 'frame_slot' the animation group the animation start leaves (the original's D1). */
void ai::shared_decision_c(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	answer_or_stance(PLAYER_CROUCHING, 0u, 4u, 68, frame_slot, loader_facing, anim_record, anim_loader);
}

/* The CPU's jump (0x07CA7E): the jump state, with its velocities and accelerations from the character's
   row of the jump table at 0x07B4F2 (Akuma's as 0x10) for the direction it moves (ai_move_velocity_x, its
   step index flipped when it faces right), the x ones negated when it faces right; then animation group 8.
   'frame_slot' low word: the jump's animation group (the original's D1). 'jump_row' the jump table row it read (the
   original's A0). */
void ai::jump_decision_body(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &jump_row, uint32_t &anim_loader)
{
	player->state = PLAYER_JUMPING;
	player->substate = 0u;
	player->state_variant = 0u;
	uint8_t character = player->character;
	cycles((player->char_akuma == 0u) ? 82 : 80);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	uint32_t row = 0x7B4F2u + (int16_t)((uint32_t)(int8_t)character << 5);
	uint16_t direction = (uint8_t)player->ai_move_velocity_x;
	cycles((player->facing == FACING_LEFT) ? 78 : 76);
	if (player->facing != FACING_LEFT)
	{
		direction ^= 1u;
		cycles(10);
	}
	player->step_index = (uint8_t)direction;
	const uint16_t entry = (uint16_t)((uint32_t)(int8_t)(direction ^ player->facing) << 3);
	player->vel_x = DATA16(row + (int16_t)entry);
	player->accel_x = DATA16(row + 2u + (int16_t)entry);
	player->vel_y = DATA16(row + 4u + (int16_t)entry);
	player->accel_y = DATA16(row + 6u + (int16_t)entry);
	cycles((player->facing == FACING_LEFT) ? 154 : 152);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 8u;
	cycles(18);
	/* The original hands set_animation_prologue the row's entry offset, left in D0, as the animation
	   index. */
	anim_loader = set_animation_prologue(entry, player, anim_group, loader_facing, row);
	set_low_word(frame_slot, anim_group);
	jump_row = row;
}

/* Phase 1 (ai_script_phase PHASE_1): its stage's step. 'jump_word' the jump table word the steps dispatch on and
   leave (the original's D1). */
void ai::phase1_body(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t stage = player->ai_script_stage;
	set_low_word(jump_word, ai_phase1_body_table[stage / 2u]);
	cycles(44);
	switch (stage)
	{
	case STAGE_BEGIN:
		work_pointer = phase1_stage_begin(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case STAGE_RUN:
		substage_table_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_phase1_body_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Phase 1's start: moves on to STAGE_RUN and reinstalls the script (script_reinstall); with nothing
   pending runs its script byte (phase 1's table), otherwise clears the pending flag, moves the stage on
   once more and runs it by phase 2's table. */
uint32_t ai::phase1_stage_begin(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	player->ai_script_stage += 2u;
	player->ai_answer_taken = 0u;
	cycles(50);
	uint32_t work_pointer = script_reinstall(jump_word, pick_scratch, limit_scratch, operand_scratch);
	cycles((player->ai_script_pending == 0u) ? 22 : 20);
	if (player->ai_script_pending == 0u)
	{
		substage_table_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return work_pointer;
	}
	player->ai_script_pending = 0u;
	player->ai_script_stage += 2u;
	cycles(42);
	script_byte_dispatch_a(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* Runs the step for the script's entry (ai_script_byte), read through table (each phase has its own,
   with the same entries): the script's opcodes, a step, a walk, the commit, a jumping attack, the two
   ground attacks, or the gated one. The original has this four times, at each table. 'jump_word' the jump table word
   the AI steps dispatch on and leave (the original's D1). 'pick_scratch' picks and counts the AI steps leave (the
   original's D2). 'limit_scratch' limits and scan values the AI steps leave (the original's D3). 'operand_scratch'
   operand and limit words the AI steps leave (the original's D4). 'work_pointer' the script, table or record pointer
   the AI steps leave (the original's A0). */
void ai::script_byte_run(const uint16_t *table, uint32_t table_address, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint16_t ai_script_byte = player->ai_script_byte;
	set_low_word(jump_word, table[ai_script_byte / 2u]);
	cycles(44);
	switch (ai_script_byte)
	{
	case SCRIPT_OPCODES:
		script_substage_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_STEP:
		step_substage_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_WALK:
		walk_substage_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_COMMIT:
		phase_restart_with_commit(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_JUMP_ATTACK:
		jump_attack_dispatch(ai_script_byte, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_ATTACK:
		punch_attack_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_KICK_ATTACK:
		kick_attack_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case SCRIPT_GATED:
		gated_attack_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(table_address + (int16_t)jump_word);
	}
}

/* The script byte's step by phase 1's table (0x07CB62). */
void ai::substage_table_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	script_byte_run(ai_substage_table_dispatch_table, ai_substage_table_dispatch_table_ADDRESS, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Phase 2 (ai_script_phase PHASE_2): its stage's step. 'jump_word' the jump table word the steps dispatch on and
   leave (the original's D1). */
void ai::phase2_body(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t stage = player->ai_script_stage;
	set_low_word(jump_word, ai_phase2_body_table[stage / 2u]);
	cycles(44);
	switch (stage)
	{
	case STAGE_BEGIN:
		work_pointer = phase2_stage_begin(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case STAGE_RUN:
		script_byte_dispatch_a(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_phase2_body_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Phase 2's start: as phase 1's (phase1_stage_begin) with the two tables the other way round. */
uint32_t ai::phase2_stage_begin(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	player->ai_script_stage += 2u;
	player->ai_answer_taken = 0u;
	cycles(50);
	uint32_t work_pointer = script_reinstall(jump_word, pick_scratch, limit_scratch, operand_scratch);
	cycles((player->ai_script_pending == 0u) ? 22 : 20);
	if (player->ai_script_pending == 0u)
	{
		script_byte_dispatch_a(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return work_pointer;
	}
	player->ai_script_pending = 0u;
	player->ai_script_stage += 2u;
	cycles(42);
	substage_table_dispatch(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* The script byte's step by phase 2's table (0x07CBAE). */
void ai::script_byte_dispatch_a(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	script_byte_run(ai_script_byte_dispatch_a_table, ai_script_byte_dispatch_a_table_ADDRESS, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Phase 3 (ai_script_phase PHASE_3): its stage's step. 'jump_word' the jump table word the steps dispatch on and
   leave (the original's D1). */
void ai::phase3_body(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t stage = player->ai_script_stage;
	set_low_word(jump_word, ai_phase3_body_table[stage / 2u]);
	cycles(44);
	switch (stage)
	{
	case STAGE_BEGIN:
		phase3_stage_begin(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case STAGE_RUN:
		script_byte_dispatch_b(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_phase3_body_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Phase 3's start: moves on to STAGE_RUN; at decision rank 0x10 or 4 only while the threat latch is set,
   otherwise always, reinstalls the script and runs its byte (phase 3's table), or leaves the phase
   (phase_reset_tail) when the script says so (ai_script_pending negative). At those ranks without the
   latch it leaves the phase at once. */
void ai::phase3_stage_begin(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	/* The original has this three times. */
	const auto reinstall_and_run = [&] {
		cycles(18);
		work_pointer = script_reinstall(jump_word, pick_scratch, limit_scratch, operand_scratch);
		cycles((int8_t)player->ai_script_pending < 0 ? 22 : 24);
		if ((int8_t)player->ai_script_pending < 0)
			work_pointer = phase_reset_tail(jump_word, pick_scratch, limit_scratch, operand_scratch);
		else
			script_byte_dispatch_b(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	};
	const auto if_latched = [&] {
		cycles((player->ai_threat_latch == 0u) ? 22 : 24);
		if (player->ai_threat_latch != 0u)
			reinstall_and_run();
		else
			work_pointer = phase_reset_tail(jump_word, pick_scratch, limit_scratch, operand_scratch);
	};

	player->ai_script_stage += 2u;
	cycles((player->ai_decision_rank == 0x10u) ? 42 : 40);
	if (player->ai_decision_rank == 0x10u)
		return if_latched();
	cycles((player->ai_decision_rank != 4u) ? 26 : 24);
	if (player->ai_decision_rank != 4u)
		return reinstall_and_run();
	if_latched();
}

/* The script byte's step by phase 3's table (0x07CC06). */
void ai::script_byte_dispatch_b(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	script_byte_run(ai_script_byte_dispatch_b_table, ai_script_byte_dispatch_b_table_ADDRESS, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Leaves a phase (0x07CC16) for the one saved (phase_leave) and runs that phase's step at once. 'jump_word' the jump
   table word the steps dispatch on and leave (the original's D1). */
uint32_t ai::phase_reset_tail(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	uint32_t work_pointer = phase_leave(jump_word);
	cycles(10);
	phase_body_run(44, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* Phase 4 (ai_script_phase PHASE_4): its stage's step. 'jump_word' the jump table word the steps dispatch on and
   leave (the original's D1). */
void ai::phase4_body(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t stage = player->ai_script_stage;
	set_low_word(jump_word, ai_phase4_body_table[stage / 2u]);
	cycles(44);
	switch (stage)
	{
	case STAGE_BEGIN:
		work_pointer = phase4_stage_begin(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case STAGE_RUN:
		script_byte_dispatch_c(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_phase4_body_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Phase 4's start: moves on to STAGE_RUN, reinstalls the script and runs its byte (phase 4's table), or
   leaves the phase when the script says so (ai_script_pending negative). */
uint32_t ai::phase4_stage_begin(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	player->ai_script_stage += 2u;
	cycles(34);
	uint32_t work_pointer = script_reinstall(jump_word, pick_scratch, limit_scratch, operand_scratch);
	cycles((int8_t)player->ai_script_pending < 0 ? 22 : 20);
	if ((int8_t)player->ai_script_pending < 0)
		work_pointer = phase_reset_tail(jump_word, pick_scratch, limit_scratch, operand_scratch);
	else
		script_byte_dispatch_c(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* The script byte's step by phase 4's table (0x07CC78). */
void ai::script_byte_dispatch_c(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	script_byte_run(ai_script_byte_dispatch_c_table, ai_script_byte_dispatch_c_table_ADDRESS, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Script byte 0, the script's opcodes: starts the next opcode (substage 0) or runs the armed one
   (substage 2). 'jump_word' the jump table word the steps dispatch on and leave (the original's D1). 'work_pointer'
   the script, table or record pointer the steps leave (the original's A0). */
void ai::script_substage_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint16_t ai_script_substage = player->ai_script_substage;
	set_low_word(jump_word, ai_script_substage_dispatch_table[ai_script_substage / 2u]);
	cycles(40);
	switch (ai_script_substage)
	{
	case OPCODE_START:
		script_opcode_start(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OPCODE_WAIT:
		script_opcode_arm(ai_script_substage, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_script_substage_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Starts the script's opcode (script_opcode): moves on to substage 2, clears the defense and attack flags,
   sets decision flag 2 and runs the opcode's start (the table at 0x07CCBA: its limits and countdown, then
   its wait armed at once). 'jump_word' the jump table word the steps dispatch on and leave (the original's D1).
   'work_pointer' the script, table or record pointer the steps leave (the original's A0). */
void ai::script_opcode_start(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_substage += 2u;
	player->ai_defense_flag = 0u;
	player->ai_attack_active = 0u;
	player->ai_attack_flag = 0u;
	player->ai_decision_flags |= 2u;
	const uint16_t script_opcode = player->script_opcode;
	set_low_word(jump_word, ai_script_opcode_start_table[script_opcode / 2u]);
	cycles(124);
	switch (script_opcode)
	{
	case OP_COUNTDOWN:
		work_pointer = op_countdown_start(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case OP_PROJECTILE_OUT:
	case OP_OPPONENT_FRAME_CLEAR:
		script_opcode_arm_branch(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OP_OPPONENT_AIRBORNE:
		op_opponent_airborne_start(script_opcode, player, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OP_GAP_COUNTDOWN:
		op_gap_countdown_start(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OP_DECISION_COUNTDOWN:
		op_decision_countdown_start(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OP_COUNTDOWN_SET:
		op_countdown_set_start(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case OP_OPPONENT_PROJECTILE:
		op_opponent_projectile_start(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_script_opcode_start_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Opcode OP_COUNTDOWN's start: the decision (its countdown) is the action weight (player+0x1D8..) the
   operand picks. The operand's sign extension stays in the high byte script_opcode_arm takes into its
   index, as in the original. 'work_pointer' the player's action weights it reads, as the original leaves A0 (the
   original's A0). */
uint32_t ai::op_countdown_start(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	const uint16_t weight = (uint16_t)(int8_t)player->script_operand2;
	uint32_t work_pointer = address_of(player) + 0x1D8u;
	player->ai_action_decision = mem_read8(work_pointer + (int16_t)weight);
	cycles(46);
	script_opcode_arm_branch(weight, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* Opcode OP_OPPONENT_AIRBORNE's start: the height limit is the operand + 0x28; with the opponent on the
   ground the phase restarts at once, otherwise the wait is armed. 'p_player' the opponent, handed to the steps
   (the original's A0). */
void ai::op_opponent_airborne_start(uint16_t script_opcode, ram_ptr<struct player> player_2, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, ram_ref<struct player> p_player)
{
	player_2->ai_script_y_limit = (player_2->ai_script_y_limit & 0xFF00u) | (player_2->script_operand2 & 0xFFu);
	player_2->ai_script_y_limit &= 0xFFu;
	player_2->ai_script_y_limit += 0x28u;
	p_player = pointer_to((int16_t)player_2->opponent);
	cycles((p_player->air_state == 0u) ? 94 : 96);
	/* (a port's reaction delay: in the air only once it has lasted) */
	if (p_player->air_state == 0u || !ai_reaction_taken(ai_seen(player_2).air_since))
	{
		ai(player_2).phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
		return;
	}
	ai(player_2).script_opcode_arm_branch(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
}

/* The two random starts' end (the original has it twice): the decision (its countdown) at random from
   the 0x20 bytes at 0x07CD00, then the wait is armed (with the pick in the index's high byte). 'jump_word' the
   random taps rng leaves, then the jump table word (the original's D1). */
void ai::decision_random(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	bool zero = false;
	const uint32_t pick = rng(jump_word, zero) & 0x1Fu;
	player->ai_action_decision = ai_op_gap_countdown_start_data[pick];
	cycles(30);
	script_opcode_arm_branch((uint16_t)pick, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Opcode OP_GAP_COUNTDOWN's start: the gap limit is the operand, the countdown random (decision_random). 'jump_word'
   the random taps, then the jump table word (the original's D1). */
void ai::op_gap_countdown_start(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_x_gap = (player->ai_script_x_gap & 0xFF00u) | (player->script_operand2 & 0xFFu);
	player->ai_script_x_gap &= 0xFFu;
	cycles(58);
	decision_random(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* The branch to script_opcode_arm the original has at two places (from the starts that leave D0's high
   byte in the opcode's index). 'jump_word' the jump table word the AI steps dispatch on and leave (the original's
   D1). 'pick_scratch' picks and counts the AI steps leave (the original's D2). 'limit_scratch' limits and scan
   values the AI steps leave (the original's D3). 'operand_scratch' operand and limit words the AI steps leave (the
   original's D4). 'work_pointer' the script, table or record pointer the AI steps leave (the original's A0).
   'index_high' high byte: added to the opcode's index (the original's D0). */
void ai::script_opcode_arm_branch(uint16_t index_high, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(10);
	script_opcode_arm(index_high, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Opcode OP_DECISION_COUNTDOWN's start: the gap and height limits are the two operands, the countdown
   random (decision_random). 'jump_word' the random taps, then the jump table word (the original's D1). */
void ai::op_decision_countdown_start(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_x_gap = (player->ai_script_x_gap & 0xFF00u) | (player->script_operand2 & 0xFFu);
	player->ai_script_x_gap &= 0xFFu;
	player->ai_script_y_limit = (player->ai_script_y_limit & 0xFF00u) | (player->script_operand3 & 0xFFu);
	player->ai_script_y_limit &= 0xFFu;
	cycles(90);
	cycles(18);
	decision_random(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Opcode OP_COUNTDOWN_SET's start: the countdown is the operand. 'jump_word' the jump table word the steps dispatch
   on and leave (the original's D1). 'work_pointer' the script, table or record pointer the steps leave (the
   original's A0). */
void ai::op_countdown_set_start(uint16_t script_opcode, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_action_decision = player->script_operand2;
	cycles(30);
	script_opcode_arm(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Opcode OP_OPPONENT_PROJECTILE's start: the gap limit is the operand. 'jump_word' the jump table word the steps
   dispatch on and leave (the original's D1). 'work_pointer' the script, table or record pointer the steps leave (the
   original's A0). */
void ai::op_opponent_projectile_start(uint16_t script_opcode, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_x_gap = (player->ai_script_x_gap & 0xFF00u) | (player->script_operand2 & 0xFFu);
	player->ai_script_x_gap &= 0xFFu;
	cycles(50);
	script_opcode_arm(script_opcode, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* The armed opcode's wait, each frame (the table at 0x07CD7E): each restarts the phase when its condition
   ends and, while it lasts, moves to phase 2 when the timer is ready (act_if_timer_ready). The opcode's
   index takes 'index_high's high byte (0 but from op_countdown_start's negative operands). 'index_high' high byte: added
   to the opcode's index (the original's D0). 'jump_word' the jump table word the steps dispatch on and leave (the
   original's D1). 'work_pointer' the script, table or record pointer the steps leave (the original's A0). */
void ai::script_opcode_arm(uint16_t index_high, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const int16_t opcode = (int16_t)((index_high & ~0xFFu) | player->script_opcode);
	set_low_word(jump_word, ai_script_opcode_arm_table[opcode / 2]);
	cycles(40);
	/* On the table's word, as the original: the index may carry d0's high byte (and an odd opcode would
	   share its even neighbour's entry). 0x10 is OP_COUNTDOWN's and OP_COUNTDOWN_SET's, 0x22
	   OP_PROJECTILE_OUT's, 0x3A OP_OPPONENT_AIRBORNE's, 0x62 OP_GAP_COUNTDOWN's, 0x80
	   OP_OPPONENT_FRAME_CLEAR's, 0xAA OP_DECISION_COUNTDOWN's, 0xDC OP_OPPONENT_PROJECTILE's. */
	switch ((uint32_t)(int16_t)jump_word)
	{
	case 0x10u:
		countdown_wait(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case 0x22u:
		cond_projectile_out(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case 0x3Au:
		cond_opponent_airborne(player, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case 0x62u:
		cond_gap_countdown(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case 0x80u:
		work_pointer = cond_opponent_frame_clear(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case 0xAAu:
		cond_decision_countdown(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case 0xDCu:
		cond_opponent_projectile(player, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_script_opcode_arm_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The waits' common end (the original has it in each): with the timer ready in phase 1 (timer_not_ready), moves
   to phase 2 (phase_set_2). 'jump_word' the jump table word the AI steps dispatch on and leave (the original's D1).
   'pick_scratch' picks and counts the AI steps leave (the original's D2). 'limit_scratch' limits and scan values the
   AI steps leave (the original's D3). 'operand_scratch' operand and limit words the AI steps leave (the original's
   D4). 'work_pointer' the script, table or record pointer the AI steps leave (the original's A0). */
void ai::act_if_timer_ready(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(18);
	const bool not_ready = timer_not_ready();
	cycles((!not_ready) ? 10 : 12);
	if (!not_ready)
		phase_set_2(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	else
		cycles(16);
}

/* Waits out the countdown (ai_action_decision): restarts the phase at its end. */
void ai::countdown_wait(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t countdown = player->ai_action_decision;
	player->ai_action_decision = countdown - 1u;
	cycles((countdown == 1u) ? 26 : 28);
	if (countdown == 1u)
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	else
		act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Waits while one of its projectiles is out: restarts the phase when none is. */
void ai::cond_projectile_out(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr == 0u)
	{
		cycles((player->owned_object2_ptr == 0u) ? 22 : 24);
		if (player->owned_object2_ptr == 0u)
		{
			phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
			return;
		}
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Waits while the opponent is in the air: restarts the phase once it is on the ground, or falling at or
   under the height limit (ai_script_y_limit). 'p_player' the opponent, handed to the steps (the original's
   A0). */
void ai::cond_opponent_airborne(ram_ptr<struct player> player_2, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, ram_ref<struct player> p_player)
{
	p_player = pointer_to((int16_t)player_2->opponent);
	cycles((p_player->air_state == 0u) ? 34 : 36);
	if (p_player->air_state == 0u)
	{
		ai(player_2).phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
		return;
	}
	cycles((int8_t)player_2->opponent_y_dir >= 0 ? 22 : 20);
	if ((int8_t)player_2->opponent_y_dir < 0)
	{
		const uint16_t y_limit = player_2->ai_script_y_limit;
		const uint16_t height = (uint16_t)p_player->pos_y;
		cycles((height <= y_limit) ? 34 : 36);
		if (height <= y_limit)
		{
			ai(player_2).phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
			return;
		}
	}
	ai(player_2).act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
}

/* Waits out the countdown while the gap is at least the gap limit (ai_script_x_gap): restarts the phase
   when it is not, or at the countdown's end. */
void ai::cond_gap_countdown(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint16_t x_gap = player->x_gap;
	const uint16_t x_gap_limit = player->ai_script_x_gap;
	cycles((x_gap < x_gap_limit) ? 34 : 36);
	if (x_gap < x_gap_limit)
	{
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	const uint8_t countdown = player->ai_action_decision;
	player->ai_action_decision = countdown - 1u;
	cycles((countdown == 1u) ? 26 : 28);
	if (countdown == 1u)
	{
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Waits while the opponent's animation frame has none of the three boxes at its record's bytes 8, 9 and
   0xA (vuln_box0..2): restarts the phase when it has one. A0 the opponent's animation record. 'opponent_record' the
   opponent's animation record it reads, left for the steps (the original's A0). */
uint32_t ai::cond_opponent_frame_clear(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	uint32_t opponent_record = mem_read32((int16_t)player->opponent + 0x1Au);
	const uint8_t box_0 = mem_read8(opponent_record + 8u);
	cycles((box_0 != 0u) ? 50 : 52);
	if (box_0 != 0u)
	{
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, opponent_record);
		return opponent_record;
	}
	const uint8_t box_1 = mem_read8(opponent_record + 9u);
	cycles((box_1 != 0u) ? 22 : 24);
	if (box_1 != 0u)
	{
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, opponent_record);
		return opponent_record;
	}
	const uint8_t box_2 = mem_read8(opponent_record + 0xAu);
	cycles((box_2 != 0u) ? 22 : 24);
	if (box_2 != 0u)
	{
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, opponent_record);
		return opponent_record;
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, opponent_record);
	return opponent_record;
}

/* Waits out the countdown: restarts the phase at its end, or when the gap is under the gap limit with the
   opponent falling and the word at A0+0xA (whatever A0 holds on entry, as the original reads it) at or
   under the height limit. 'work_pointer' the pointer the steps leave, whose word at +0xA is read as the height (the
   original's A0). */
void ai::cond_decision_countdown(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t countdown = player->ai_action_decision;
	player->ai_action_decision = countdown - 1u;
	cycles((countdown == 1u) ? 26 : 28);
	if (countdown == 1u)
	{
		cycles(10);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	const uint16_t x_gap = player->x_gap;
	const uint16_t x_gap_limit = player->ai_script_x_gap;
	cycles((x_gap_limit <= x_gap) ? 34 : 36);
	if (x_gap < x_gap_limit)
	{
		cycles((int8_t)player->opponent_y_dir >= 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir < 0)
		{
			const uint16_t y_limit = player->ai_script_y_limit;
			const uint16_t height = mem_read16(work_pointer + 0xAu);
			cycles((y_limit < height) ? 34 : 32);
			if (height <= y_limit)
			{
				cycles(10);
				phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
				return;
			}
		}
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Waits while the opponent has a projectile out at least the gap limit away (ai_script_x_gap): restarts
   the phase when it has none or it is closer. 'p_player' the opponent, then its projectile, handed to the
   steps (the original's A0). */
void ai::cond_opponent_projectile(ram_ptr<struct player> player_2, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, ram_ref<struct player> p_player)
{
	p_player = pointer_to((int16_t)player_2->opponent);
	uint16_t projectile = p_player->owned_object_ptr;
	cycles((projectile != 0u) ? 34 : 32);
	if (projectile == 0u)
	{
		projectile = p_player->owned_object2_ptr;
		cycles((projectile == 0u) ? 22 : 20);
		if (projectile == 0u)
		{
			cycles(10);
			ai(player_2).phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
			return;
		}
	}
	p_player = pointer_to((int16_t)projectile);
	const uint16_t gap = mem_read16(address_of(p_player) + 6u) - player_2->pos_x;
	uint16_t distance = gap;
	cycles((int16_t)gap >= 0 ? 38 : 36);
	if ((int16_t)gap < 0)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	const uint16_t x_gap_limit = player_2->ai_script_x_gap;
	cycles((x_gap_limit <= distance) ? 22 : 20);
	if (distance < x_gap_limit)
	{
		cycles(10);
		ai(player_2).phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
		return;
	}
	ai(player_2).act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, p_player.address);
}

/* Script byte 2, a step to a point: picks the point (substage 0), then steps to it (substage 2). 'jump_word' the
   jump table word the steps dispatch on and leave (the original's D1). */
void ai::step_substage_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t substage = player->ai_script_substage;
	set_low_word(jump_word, ai_step_substage_dispatch_table[substage / 2u]);
	cycles(40);
	switch (substage)
	{
	case STEP_PICK:
		work_pointer = step_pick(jump_word, pick_scratch, limit_scratch, operand_scratch);
		return;
	case STEP_MOVE:
		step_to_point(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_step_substage_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Picks the point to step to (ai_move_aim_x) from the opcode: its bit 7 a step back (ai_decision_flags 1
   to the right), its low nibble the distance: the byte at 0x07CF6A for it, or with bit 6 a random one of
   the 0x20 signed bytes at 0x07DF50 + 0x20 per nibble. Then steps (step_to_point). 'work_pointer' the distance
   table it reads, left for the steps (the original's A0). */
uint32_t ai::step_pick(uint32_t &rng_taps, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch)
{
	player->ai_script_substage += 2u;
	player->ai_attack_commit = 0u;
	player->ai_defense_flag = 0u;
	const uint16_t opcode = player->script_opcode;
	cycles((opcode & 0x40u) == 0u ? 80 : 78);
	if ((opcode & 0x40u) == 0u)
	{
		uint32_t work_pointer = ai_step_pick_data_2_ADDRESS;
		player->ai_decision_flags = 0u;
		cycles((int8_t)opcode >= 0 ? 38 : 36);
		if ((int8_t)opcode < 0)
		{
			player->ai_decision_flags = 1u;
			cycles(16);
		}
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing != FACING_LEFT)
		{
			player->ai_decision_flags ^= 1u;
			cycles(20);
		}
		uint16_t distance = DATA8(work_pointer + (uint16_t)(opcode & 0xFu));
		cycles((player->ai_decision_flags != 0u) ? 44 : 42);
		if (player->ai_decision_flags == 0u)
		{
			distance = (uint16_t)(0u - distance);
			cycles(4);
		}
		player->ai_move_aim_x = distance + player->pos_x;
		cycles(24);
		step_to_point(rng_taps, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return work_pointer;
	}
	player->ai_decision_flags = 0u;
	cycles((int8_t)opcode >= 0 ? 30 : 28);
	if ((int8_t)opcode < 0)
	{
		player->ai_decision_flags = 1u;
		cycles(16);
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		player->ai_decision_flags ^= 1u;
		cycles(20);
	}
	uint32_t work_pointer = 0x7DF50u + (uint16_t)((opcode & 0xFu) << 5);
	cycles(66);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	uint16_t distance = (uint16_t)(int8_t)DATA8(work_pointer + (random & 0x1Fu));
	cycles((player->ai_decision_flags != 0u) ? 48 : 46);
	if (player->ai_decision_flags == 0u)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	player->ai_move_aim_x = distance + player->pos_x;
	cycles(34);
	step_to_point(rng_taps, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	return work_pointer;
}

/* Steps to the point: restarts the phase once it is reached (aim_away_test), when pushed (collision
   push), or against the wall or in the corner on the side it heads to; otherwise moves to phase 2 when the
   timer is ready. Its tests' timings differ from walk_blocked_test's, which has the same tests. */
void ai::step_to_point(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(18);
	const bool not_reached = aim_away_test();
	cycles((!not_reached) ? 10 : 8);
	if (!not_reached)
	{
		cycles(10);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	cycles((collision_push_flag != 0u) ? 22 : 24);
	if (collision_push_flag != 0u)
	{
		cycles(10);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	const uint8_t cornered = player->cornered_flag;
	cycles((cornered != 0u) ? 22 : 24);
	if (cornered != 0u)
	{
		const uint8_t corner_side = cornered - 1u;
		cycles((corner_side != player->ai_decision_flags) ? 26 : 24);
		if (corner_side == player->ai_decision_flags)
		{
			cycles(10);
			phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
			return;
		}
	}
	else
	{
		const uint8_t wall_contact = player->wall_contact;
		cycles((wall_contact == 0u) ? 22 : 20);
		if (wall_contact != 0u)
		{
			const uint8_t wall_side = wall_contact - 1u;
			cycles((wall_side != player->ai_decision_flags) ? 26 : 24);
			if (wall_side == player->ai_decision_flags)
			{
				cycles(10);
				phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
				return;
			}
		}
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Script byte 4, a walk relative to the opponent: picks the walk (substage 0), walks (substage 2), or walks
   to a point the script gave (substage 4). 'jump_word' the jump table word the steps dispatch on and leave (the
   original's D1). 'pick_scratch' picks and counts the steps leave (the original's D2). 'work_pointer' the script,
   table or record pointer the steps leave (the original's A0). */
void ai::walk_substage_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t substage = player->ai_script_substage;
	set_low_word(jump_word, ai_walk_substage_dispatch_table[substage / 2u]);
	cycles(40);
	switch (substage)
	{
	case WALK_PICK:
		walk_pick(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case WALK_BY_OPPONENT:
		walk_by_opponent(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case WALK_TO_POINT:
		walk_to_point(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_walk_substage_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Picks the walk's distance from the opponent (ai_move_velocity_x): the operand, negated by the opcode's
   bit 7; with the opcode's bit 0 it walks to that point directly (substage 4, walk_to_point). With no
   operand, ai_walk_pick_data's word for the opcode (its bit 7 the sign), or with bit 6 for a random one of
   the 0x20 bytes at 0x07E050 + 0x20 per opcode's low bits (keeping the opcode's bit 7). Then sets the point
   (approach_point) and walks (walk_by_opponent). 'jump_word' the opcode, random taps, then the jump table word the
   steps leave (the original's D1). 'pick_scratch' low byte: the pick, then the opponent's facing latch (the
   original's D2). 'work_pointer' the random distance table, then the opponent, as the steps leave it (the original's
   A0). */
void ai::walk_pick(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_substage += 2u;
	player->ai_attack_commit = 0u;
	player->ai_defense_flag = 0u;
	const uint8_t operand = player->script_operand2;
	uint16_t distance = operand;
	cycles((operand == 0u) ? 74 : 72);
	if (operand == 0u)
	{
		uint16_t pick = player->script_opcode;
		cycles((pick & 0x40u) == 0u ? 32 : 30);
		if ((pick & 0x40u) != 0u)
		{
			set_low_byte(jump_word, pick);
			set_low_byte(pick_scratch, pick);
			jump_word = jump_word & ~0xFFC0u;
			set_low_word(jump_word, jump_word << 5);
			work_pointer = 0x7E050u + (uint16_t)jump_word;
			cycles(74);
			bool zero = false;
			const uint32_t random = rng(jump_word, zero) & 0x1Fu;
			pick = DATA8(work_pointer + random);
			cycles((int8_t)pick_scratch >= 0 ? 36 : 34);
			if ((int8_t)pick_scratch < 0)
			{
				pick = pick | 0x80u;
				cycles(8);
			}
		}
		set_low_byte(pick_scratch, pick);
		distance = ai_walk_pick_data[pick & 0x7Fu];
		cycles((int8_t)pick_scratch >= 0 ? 52 : 50);
		if ((int8_t)pick_scratch < 0)
		{
			distance = (uint16_t)(0u - distance);
			cycles(4);
		}
	}
	else
	{
		set_low_byte(jump_word, player->script_opcode);
		cycles((jump_word & 1u) == 0u ? 32 : 30);
		if ((jump_word & 1u) != 0u)
		{
			player->ai_script_substage += 2u;
			player->ai_move_velocity_x = distance;
			cycles((int8_t)jump_word >= 0 ? 42 : 44);
			if ((int8_t)jump_word >= 0)
				walk_to_point(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
			else
			{
				player->ai_move_velocity_x = 0u - player->ai_move_velocity_x;
				cycles(26);
				walk_to_point(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
			}
			return;
		}
		cycles((int8_t)jump_word >= 0 ? 14 : 12);
		if ((int8_t)jump_word < 0)
		{
			distance = (uint16_t)(0u - distance);
			cycles(4);
		}
		cycles(10);
	}
	player->ai_move_velocity_x = distance;
	cycles(30);
	uint32_t ignored = 0;
	const uint32_t right_of_it = approach_point(player, pick_scratch, ignored);
	player->ai_decision_flags = right_of_it;
	cycles(12);
	walk_by_opponent(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Walks to the point by the opponent (approach_point, again each frame): restarts the phase once it is
   reached (aim_away_test), otherwise walk_blocked_test. A0 the opponent. 'pick_scratch' low byte: the opponent's facing
   latch approach_point leaves (the original's D2). 'work_pointer' the opponent approach_point leaves, for the steps
   (the original's A0). */
void ai::walk_by_opponent(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(18);
	const uint32_t right_of_it = approach_point(player, pick_scratch, work_pointer);
	player->ai_decision_flags = right_of_it;
	cycles(30);
	const bool not_reached = aim_away_test();
	cycles((!not_reached) ? 10 : 8);
	if (!not_reached)
	{
		cycles(10);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	walk_blocked_test(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Restarts the phase when pushed (collision push) or against the wall or in the corner on the side it
   heads to; otherwise moves to phase 2 when the timer is ready. The tests of step_to_point, with their
   own timings. */
void ai::walk_blocked_test(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles((collision_push_flag != 0u) ? 22 : 24);
	if (collision_push_flag != 0u)
	{
		cycles(10);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	const uint8_t cornered = player->cornered_flag;
	cycles((cornered != 0u) ? 22 : 20);
	if (cornered != 0u)
	{
		const uint8_t corner_side = cornered - 1u;
		cycles((corner_side == player->ai_decision_flags) ? 26 : 24);
		if (corner_side == player->ai_decision_flags)
		{
			cycles(10);
			phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
			return;
		}
	}
	else
	{
		const uint8_t wall_contact = player->wall_contact;
		cycles((wall_contact == 0u) ? 22 : 20);
		if (wall_contact != 0u)
		{
			const uint8_t wall_side = wall_contact - 1u;
			cycles((wall_side == player->ai_decision_flags) ? 26 : 24);
			if (wall_side == player->ai_decision_flags)
			{
				cycles(10);
				phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
				return;
			}
		}
	}
	act_if_timer_ready(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Walks to the point the script gave (approach_point each frame): while the point is still ahead of it
   (left of it facing left, right facing right) goes on to walk_blocked_test; otherwise restarts the phase. A0
   the opponent. 'pick_scratch' low byte: the opponent's facing latch approach_point leaves (the original's D2).
   'work_pointer' the opponent approach_point leaves, for the steps (the original's A0). */
void ai::walk_to_point(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(18);
	const uint32_t right_of_it = approach_point(player, pick_scratch, work_pointer);
	player->ai_decision_flags = right_of_it;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing == FACING_LEFT)
	{
		cycles((right_of_it != 0u) ? 14 : 16);
		if (right_of_it == 0u)
		{
			const uint16_t aim_x = player->ai_move_aim_x;
			const uint16_t pos_x = player->pos_x;
			cycles((pos_x <= aim_x) ? 34 : 36);
			if (aim_x < pos_x)
			{
				cycles(10);
				walk_blocked_test(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
				return;
			}
		}
	}
	else
	{
		cycles((right_of_it == 0u) ? 14 : 16);
		if (right_of_it != 0u)
		{
			const uint16_t aim_x = player->ai_move_aim_x;
			const uint16_t pos_x = player->pos_x;
			cycles((aim_x < pos_x) ? 34 : 36);
			if (pos_x <= aim_x)
			{
				cycles(10);
				walk_blocked_test(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
				return;
			}
		}
	}
	phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Sets player_2's point to walk to (ai_move_aim_x): its distance (ai_move_velocity_x) past the opponent's
   body span from the opponent, on the side the opponent's latched facing turns to (the facing latch
   refreshed first while post_hit_timer runs). Returns 1 when the point is at or right of player_2, 0 left
   of it (the original's D0). 'latched_facing' low byte: the opponent's facing latch (the original's D2).
   'p_player' the opponent (the original's A0). */
uint32_t ai::approach_point(ram_ptr<struct player> player_2, uint32_t &latched_facing, ram_ref<struct player> p_player)
{
	cycles((post_hit_timer == 0u) ? 22 : 20);
	if (post_hit_timer != 0u)
	{
		uint32_t biased_gap = 0;
		cycles(18);
		latched_facing = player_facing_latch_update(biased_gap);
	}
	p_player = pointer_to((int16_t)player_2->opponent);
	set_low_byte(latched_facing, p_player->facing_latch);
	uint16_t body_span = p_player->body_span;
	uint16_t aim_x = player_2->ai_move_velocity_x;
	cycles((uint8_t)latched_facing != 0u ? 62 : 60);
	if ((uint8_t)latched_facing == 0u)
	{
		body_span = (uint16_t)(0u - body_span);
		aim_x = (uint16_t)(0u - aim_x);
		cycles(8);
	}
	aim_x += body_span + p_player->pos_x;
	player_2->ai_move_aim_x = aim_x;
	const uint16_t pos_x = player_2->pos_x;
	cycles((aim_x < pos_x) ? 54 : 52);
	if (aim_x < pos_x)
	{
		cycles(16);
		return 0u;
	}
	cycles(4);
	cycles(16);
	return 1u;
}

/* Script entry 8 (SCRIPT_JUMP_ATTACK), a jumping attack: sets it up (substage 0), waits to be in the air
   (substage 2), then until it has landed (substage 4). The substage's index takes ai_script_byte's high byte, as in
   the original (the original's D0). 'jump_word' the jump table word the steps dispatch on and leave (the original's
   D1). 'pick_scratch' picks and counts the steps leave (the original's D2). */
void ai::jump_attack_dispatch(uint16_t ai_script_byte, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const int16_t substage = (int16_t)((ai_script_byte & ~0xFFu) | player->ai_script_substage);
	set_low_word(jump_word, ai_jump_attack_dispatch_table[substage / 2]);
	cycles(40);
	/* On the table's word, as the original (the index may carry ai_script_byte's high byte): 6 the setup (substage 0),
	   0xCC the wait in the air (2), 0xD8 the landing (4). */
	switch ((uint32_t)(int16_t)jump_word)
	{
	case 0x6u:
		jump_attack_start(pick_scratch, work_pointer);
		return;
	case 0xCCu:
		wait_airborne();
		return;
	case 0xD8u:
		jump_attack_wait_landed(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_jump_attack_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Sets the jumping attack up from the script: defending meanwhile, the jump's direction from the opcode's
   low nibble (ai_move_velocity_x), the attack (ai_attack_choice) and the gap limits from the operands, and
   which half of the stage it is in (facing_saved 1 at x 0x280 or less). With a jump (the opcode's high
   nibble), and unless the choice's bit 4 has it roll the table at 0x2432F4 and miss: the attack goes
   (ai_attack_go, ACTION_JUMP) with the choice's low nibble, a throw try with its bit 7, the air special
   with the opcode's bit 7, a kick with its bit 5, a punch otherwise. 'mask' the roll's mask, as it leaves it (the
   original's D2). 'table_row' the random table it rolls (0x2432F4), as the roll leaves it (the original's A0). */
void ai::jump_attack_start(uint32_t &mask, uint32_t &table_row)
{
	player->ai_script_substage += 2u;
	player->ai_defense_flag = 1u;
	player->ai_attack_commit = 0u;
	player->cpu_move_mode = 0u;
	player->cpu_air_special_pending = 0u;
	player->throw_try = 0u;
	player->ai_attack_go = 0u;
	set_low_byte(player->ai_move_velocity_x, player->script_opcode);
	player->ai_attack_choice = player->script_operand2;
	set_low_byte(player->ai_x_gap_limit_high, player->script_operand3);
	player->ai_x_gap_limit_high &= 0xFFu;
	set_low_byte(player->ai_x_gap_limit_ground, player->script_operand4);
	player->ai_x_gap_limit_ground &= 0xFFu;
	player->facing_saved = 0u;
	const uint16_t pos_x = player->pos_x;
	cycles((pos_x > 0x280u) ? 274 : 272);
	if (pos_x <= 0x280u)
	{
		player->facing_saved = 1u;
		cycles(16);
	}
	const uint8_t opcode = (uint8_t)player->ai_move_velocity_x;
	player->ai_move_velocity_x &= 0xFF0Fu;
	const uint8_t jump = opcode & ~0xFu;
	cycles((jump == 0u) ? 50 : 48);
	if (jump == 0u)
	{
		cycles(16);
		return;
	}
	cycles((player->ai_attack_choice & 0x10u) == 0u ? 26 : 24);
	if ((player->ai_attack_choice & 0x10u) != 0u)
	{
		table_row = 0x2432F4u;
		cycles(30);
		uint32_t ignored = 0;
		bool miss = false;
		strength_table_roll(ignored, mask, table_row, miss);
		cycles(miss ? 10 : 8);
		if (miss)
		{
			cycles(16);
			return;
		}
	}
	cycles((player->ai_attack_choice & 0x80u) == 0u ? 26 : 24);
	if ((player->ai_attack_choice & 0x80u) != 0u)
	{
		player->throw_try = 1u;
		cycles(16);
	}
	player->ai_attack_go = 1u;
	player->action_mode = ACTION_JUMP;
	player->action_anim_sel = player->ai_attack_choice;
	player->action_anim_sel &= 0xFu;
	cycles((int8_t)player->script_opcode >= 0 ? 102 : 100);
	if ((int8_t)player->script_opcode < 0)
	{
		player->cpu_air_special_pending = 1u;
		cycles(16);
	}
	player->action_phase = ATTACK_KICK;
	cycles((player->script_opcode & 0x20u) != 0u ? 42 : 40);
	if ((player->script_opcode & 0x20u) != 0u)
	{
		cycles(16);
		return;
	}
	player->action_phase = ATTACK_PUNCH;
	cycles(16);
	cycles(16);
}

/* Moves the substage on once it is in the air. */
void ai::wait_airborne(void)
{
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state == 0u)
	{
		cycles(16);
		return;
	}
	player->ai_script_substage += 2u;
	cycles(32);
}

/* Restarts the phase once it is on the ground with no special move running. */
void ai::jump_attack_wait_landed(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t busy = player->air_state | player->cpu_special_active;
	cycles((busy == 0u) ? 34 : 36);
	if (busy == 0u)
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
	else
		cycles(16);
}

/* Script entry 6 (SCRIPT_COMMIT): commits the attack (only with opcode 0) and restarts the phase. */
void ai::phase_restart_with_commit(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_attack_commit = 1u;
	cycles((player->script_opcode == 0u) ? 38 : 36);
	if (player->script_opcode != 0u)
	{
		player->ai_attack_commit = 0u;
		cycles(16);
	}
	cycles(10);
	phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Script entry 10 (SCRIPT_ATTACK), a ground attack with punches: starts it (substage 0), then follows it (substage
   2). 'jump_word' the jump table word the steps dispatch on and leave (the original's D1). 'work_pointer' the script,
   table or record pointer the steps leave (the original's A0). */
void ai::punch_attack_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t substage = player->ai_script_substage;
	set_low_word(jump_word, ai_punch_attack_dispatch_table[substage / 2u]);
	cycles(40);
	switch (substage)
	{
	case ATTACK_START:
		work_pointer = punch_attack_start(jump_word, work_pointer);
		return;
	case ATTACK_FOLLOW:
		punch_attack_follow(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_punch_attack_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The two attack starts' commit (the original has it in each): outside phase 3, with no retry pending
   and the script running, the attack is committed when byte 0x12 of the opponent's animation record
   (stance) is set. 'opponent_record' the pointer it hands back: the opponent's animation record once read (the
   original's A0). */
uint32_t ai::attack_commit_by_stance(uint32_t opponent_record)
{
	cycles((player->ai_script_phase == PHASE_3) ? 26 : 24);
	if (player->ai_script_phase != PHASE_3)
	{
		cycles(((uint8_t)player->ai_retry_flags != 0u) ? 22 : 20);
		if ((uint8_t)player->ai_retry_flags == 0u)
		{
			cycles((player->ai_script_running == 0u) ? 22 : 20);
			if (player->ai_script_running != 0u)
			{
				uint8_t commit = 0u;
				opponent_record = mem_read32((int16_t)player->opponent + 0x1Au);
				const uint8_t stance = mem_read8(opponent_record + 0x12u);
				cycles((stance == 0u) ? 58 : 56);
				if (stance != 0u)
				{
					commit = 1u;
					cycles(8);
				}
				player->ai_attack_commit = commit;
				cycles(12);
			}
		}
	}
	return opponent_record;
}

/* Starts the ground attack the opcode says (punches): with bit 7 a throw (with bit 6 its setup from the
   operand); under 0x40 the attack (action_anim_sel) the opcode is; 0x40..0x4F a projectile (its low
   nibble) after the operand's frames less one; from 0x50 a move (cpu_move_mode 2) of the phase the low
   nibble gives with the operands, which, unless owned_object_probe sets its zero flag (its projectile
   test), becomes the attack the operand is, started again. 'move_word' the word owned_object_probe takes and leaves
   (the original's D1). 'opponent_record' the pointer it hands back, the opponent's record once the commit reads it
   (the original's A0). */
uint32_t ai::punch_attack_start(uint32_t move_word, uint32_t opponent_record)
{
	player->ai_script_substage += 2u;
	cycles(16);
	uint8_t opcode = 0;
	for (;;)
	{
		player->ai_attack_setup = 0u;
		player->ai_attack_active = 1u;
		player->facing_saved = 0u;
		const uint16_t pos_x = player->pos_x;
		cycles((pos_x > 0x280u) ? 74 : 72);
		if (pos_x <= 0x280u)
		{
			player->facing_saved = 1u;
			cycles(16);
		}
		opponent_record = attack_commit_by_stance(opponent_record);
		player->action_phase = ATTACK_PUNCH;
		player->throw_try = 0u;
		player->ai_projectile_request = 0u;
		player->cpu_move_mode = 0u;
		opcode = player->script_opcode;
		cycles((int8_t)opcode >= 0 ? 86 : 84);
		if ((int8_t)opcode < 0)
			break;
		cycles((opcode >= 0x40u) ? 18 : 16);
		if (opcode < 0x40u)
		{
			player->action_anim_sel = opcode;
			cycles(28);
			return opponent_record;
		}
		cycles((opcode >= 0x50u) ? 18 : 16);
		if (opcode < 0x50u)
		{
			player->action_anim_sel = opcode & 0xFu;
			player->ai_projectile_timer = player->script_operand2 - 1u;
			player->ai_projectile_request = 1u;
			cycles(80);
			return opponent_record;
		}
		player->action_phase = opcode & 0xFu;
		player->action_anim_sel = player->script_operand2;
		player->cpu_move_variant = player->script_operand3;
		player->cpu_move_operand4 = player->script_operand4;
		player->cpu_move_mode = 2u;
		cycles(126);
		bool blocked = false;
		owned_object_probe(move_word, blocked);
		cycles((!blocked) ? 10 : 8);
		if (blocked)
		{
			cycles(16);
			return opponent_record;
		}
		player->action_phase = ATTACK_PUNCH;
		player->script_opcode = player->script_operand2;
		player->script_operand3 = 0u;
		cycles(62);
	}
	cycles((opcode & 0x40u) != 0u ? 20 : 22);
	if ((opcode & 0x40u) != 0u)
	{
		player->action_anim_sel = opcode & 0xFu;
		player->ai_attack_setup = player->script_operand2;
		player->throw_try = 1u;
		cycles(72);
		return opponent_record;
	}
	player->throw_try = 1u;
	player->action_anim_sel = opcode & 0x7Fu;
	cycles(52);
	return opponent_record;
}

/* Follows the ground attack: once it is over (ai_attack_active clear) clears the retry flags and restarts
   the phase; with both retry bytes set and the round undecided, tries the saved attack again
   (attack_retry_saved). 'work_pointer' the script, table or record pointer the steps leave (the original's A0). */
void ai::punch_attack_follow(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles((player->ai_attack_active == 0u) ? 22 : 20);
	if (player->ai_attack_active == 0u)
	{
		player->ai_retry_flags &= 0xFFu;
		player->ai_retry_flags &= 0xFF00u;
		cycles(42);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	cycles(((uint8_t)player->ai_retry_flags == 0u) ? 22 : 20);
	if ((uint8_t)player->ai_retry_flags != 0u)
	{
		const uint8_t retry_high = (uint8_t)(player->ai_retry_flags >> 8u);
		cycles((retry_high == 0u) ? 22 : 20);
		if (retry_high != 0u)
		{
			cycles((round_winner != 0u) ? 22 : 20);
			if (round_winner == 0u)
			{
				work_pointer = attack_retry_saved(work_pointer);
				return;
			}
		}
	}
	cycles(16);
}

/* Tries the saved attack again: clears the retry's low byte, takes 4 off the hit freeze (0 at least) and,
   when owned_object_busy_test sets its zero flag for the saved move, puts the saved script byte, opcode
   and operands back and starts the attack again from substage 0 (punch_attack_start, for both attacks).
   'opponent_record' the pointer it hands back (the original's A0). */
uint32_t ai::attack_retry_saved(uint32_t opponent_record)
{
	player->ai_retry_flags &= 0xFF00u;
	uint8_t hitfreeze = player->hitfreeze_counter - 4u;
	cycles((int8_t)hitfreeze >= 0 ? 42 : 40);
	if ((int8_t)hitfreeze < 0)
	{
		hitfreeze = 0u;
		cycles(4);
	}
	player->hitfreeze_counter = hitfreeze;
	uint32_t move_word = player->saved_script_opcode & 0xFu;
	cycles(54);
	bool blocked = false;
	owned_object_busy_test(move_word, blocked);
	cycles((!blocked) ? 10 : 8);
	if (!blocked)
	{
		cycles(16);
		return opponent_record;
	}
	player->ai_script_byte = player->saved_script_byte;
	player->script_opcode = player->saved_script_opcode;
	player->script_operand2 = player->saved_script_operand2;
	player->script_operand3 = player->saved_script_operand3;
	player->script_operand4 = player->saved_script_operand4;
	player->ai_script_substage = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(158);
	return punch_attack_start(move_word, opponent_record);
}

/* Script entry 12 (SCRIPT_KICK_ATTACK), a ground attack with kicks: starts it (substage 0), then follows it
   (substage 2). 'jump_word' the jump table word the steps dispatch on and leave (the original's D1). 'work_pointer'
   the script, table or record pointer the steps leave (the original's A0). */
void ai::kick_attack_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t substage = player->ai_script_substage;
	set_low_word(jump_word, ai_kick_attack_dispatch_table[substage / 2u]);
	cycles(40);
	switch (substage)
	{
	case ATTACK_START:
		work_pointer = kick_attack_start(work_pointer);
		return;
	case ATTACK_FOLLOW:
		kick_attack_follow(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_kick_attack_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Starts the ground attack the opcode says, as punch_attack_start but with kicks (and ai_move_gated
   cleared): with bit 7 a throw (with bit 6 its setup from the operand; without, the rest as below, which
   the original reaches with bit 7 cleared); from 0x40 a projectile (its low nibble) after the operand's
   frames; under 0x40 the attack the opcode is. 'work_pointer' the pointer it hands back, the opponent's record once
   the commit reads it (the original's A0). */
uint32_t ai::kick_attack_start(uint32_t work_pointer)
{
	player->ai_script_substage += 2u;
	player->ai_attack_setup = 0u;
	player->ai_move_gated = 0u;
	player->ai_attack_active = 1u;
	player->facing_saved = 0u;
	const uint16_t pos_x = player->pos_x;
	cycles((pos_x > 0x280u) ? 106 : 104);
	if (pos_x <= 0x280u)
	{
		player->facing_saved = 1u;
		cycles(16);
	}
	work_pointer = attack_commit_by_stance(work_pointer);
	player->action_phase = ATTACK_KICK;
	player->throw_try = 0u;
	player->ai_projectile_request = 0u;
	player->cpu_move_mode = 0u;
	uint8_t opcode = player->script_opcode;
	const auto attack_or_projectile = [&] {
		cycles((opcode >= 0x40u) ? 18 : 16);
		if (opcode >= 0x40u)
		{
			player->action_anim_sel = opcode & 0xFu;
			player->ai_projectile_timer = player->script_operand2;
			player->ai_projectile_request = 1u;
			cycles(80);
			return;
		}
		player->action_anim_sel = opcode;
		cycles(28);
	};
	cycles((int8_t)opcode >= 0 ? 86 : 84);
	if ((int8_t)opcode >= 0)
	{
		attack_or_projectile();
		return work_pointer;
	}
	cycles((opcode & 0x40u) != 0u ? 20 : 22);
	if ((opcode & 0x40u) != 0u)
	{
		player->action_anim_sel = opcode & 0xFu;
		player->ai_attack_setup = player->script_operand2;
		player->throw_try = 1u;
		cycles(72);
		return work_pointer;
	}
	opcode &= 0x7Fu;
	player->throw_try = 1u;
	cycles(24);
	attack_or_projectile();
	return work_pointer;
}

/* Follows the kicking attack: as punch_attack_follow, with the round's test before the retry's high byte.
   'work_pointer' the script, table or record pointer the steps leave (the original's A0). */
void ai::kick_attack_follow(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles((player->ai_attack_active == 0u) ? 22 : 20);
	if (player->ai_attack_active == 0u)
	{
		player->ai_retry_flags &= 0xFFu;
		player->ai_retry_flags &= 0xFF00u;
		cycles(42);
		phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	}
	cycles(((uint8_t)player->ai_retry_flags == 0u) ? 22 : 20);
	if ((uint8_t)player->ai_retry_flags != 0u)
	{
		cycles((round_winner != 0u) ? 22 : 20);
		if (round_winner == 0u)
		{
			const uint8_t retry_high = (uint8_t)(player->ai_retry_flags >> 8u);
			cycles((retry_high != 0u) ? 22 : 24);
			if (retry_high != 0u)
			{
				work_pointer = attack_retry_saved(work_pointer);
				return;
			}
		}
	}
	cycles(16);
}

/* Script entry 14 (SCRIPT_GATED), a scripted attack or block: starts it (substage 0), follows it (substage 2),
   ends it (substage 4). 'jump_word' the jump table word the steps dispatch on and leave (the original's D1).
   'timer_table' the timer's table or the watched record, as the steps leave it (the original's A0). */
void ai::gated_attack_dispatch(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &timer_table)
{
	const uint8_t substage = player->ai_script_substage;
	set_low_word(jump_word, ai_gated_attack_dispatch_table[substage / 2u]);
	cycles(40);
	switch (substage)
	{
	case GATED_START:
		timer_table = gated_attack_start(jump_word);
		return;
	case GATED_CHECK:
		gated_attack_check(jump_word, pick_scratch, limit_scratch, operand_scratch, timer_table);
		return;
	case GATED_END:
		gated_attack_end(jump_word, pick_scratch, limit_scratch, operand_scratch, timer_table);
		return;
	default:
		invalid_jump(ai_gated_attack_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Starts the scripted attack (ai_attack_flag) from the opcode: 0xC1 and 0xC2 their own opcode with the
   operand's frames; 3 and 0x83 opcodes 0 and 2 for 2 frames; any other its low 7 bits for a random number of
   frames (the 0x20 bytes at 0x07D50A, at 0x07D52A with bit 7, which also sets ai_attack_gate_flag). Ends at
   once (substage 4) when the gate is already shut (attack_gate). Hands back the timer's table (the original's A0).
   'rng_taps' low word: the random taps, as rng and the gate leave them (the original's D1). */
uint32_t ai::gated_attack_start(uint32_t &rng_taps)
{
	player->ai_script_substage += 2u;
	player->ai_attack_flag = 1u;
	player->ai_attack_gate_flag = 0u;
	uint32_t timers = ai_gated_attack_start_data_2_ADDRESS;
	uint8_t opcode = player->script_opcode;
	cycles((opcode == 0xC1u) ? 86 : 84);
	if (opcode == 0xC1u)
	{
		player->ai_attack_opcode = opcode & 0x7Fu;
		player->ai_attack_gate_timer = player->script_operand2;
		cycles(50);
	}
	else
	{
		cycles((opcode != 0xC2u) ? 18 : 16);
		if (opcode == 0xC2u)
		{
			player->ai_attack_opcode = opcode & 0x7Fu;
			player->ai_attack_gate_timer = player->script_operand2;
			cycles(50);
		}
		else
		{
			cycles((opcode == 3u) ? 18 : 16);
			if (opcode == 3u)
			{
				player->ai_attack_gate_flag = 0u;
				player->ai_attack_opcode = 0u;
				player->ai_attack_gate_timer = 2u;
				cycles(58);
			}
			else
			{
				cycles((opcode == 0x83u) ? 18 : 16);
				if (opcode == 0x83u)
				{
					player->ai_attack_gate_flag = 0u;
					player->ai_attack_opcode = 2u;
					player->ai_attack_gate_timer = 2u;
					cycles(58);
				}
				else
				{
					opcode &= 0x80u;
					player->ai_attack_gate_flag = opcode;
					cycles((opcode == 0u) ? 30 : 28);
					if (opcode != 0u)
					{
						timers = ai_gated_attack_start_data_3_ADDRESS;
						cycles(8);
					}
					player->ai_attack_opcode = player->script_opcode & 0x7Fu;
					cycles(50);
					bool random_zero = false;
					const uint32_t random = rng(rng_taps, random_zero);
					player->ai_attack_gate_timer = DATA8(timers + (random & 0x1Fu));
					cycles(30);
				}
			}
		}
	}
	cycles(18);
	bool shut = false;
	attack_gate(rng_taps, timers, shut);
	cycles((!shut) ? 10 : 8);
	if (shut)
	{
		player->ai_attack_flag = 0u;
		player->ai_script_substage = GATED_END;
		cycles(32);
	}
	cycles(16);
	return timers;
}

/* Follows the scripted attack: ends it once its gate shuts (attack_gate). */
void ai::gated_attack_check(uint32_t &decision_rank, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &anim_record)
{
	bool shut = false;
	cycles(18);
	attack_gate(decision_rank, anim_record, shut);
	cycles(shut ? 10 : 8);
	if (shut)
		gated_attack_end(decision_rank, pick_scratch, limit_scratch, operand_scratch, anim_record);
	else
		cycles(16);
}

/* Ends the scripted attack: clears the attack flag and restarts the phase. */
void ai::gated_attack_end(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_attack_flag = 0u;
	cycles(26);
	phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* The scripted attack's gate, p_zero true when shut: without ai_attack_gate_flag, shut while byte 0x16 of
   the animation record (ai_reach_b) of the opponent, or of its projectile when the decision's rank lets it
   (decision_rank_gate), is set (anim_record that record); then shut without the attack flag or the threat latch,
   or when ai_attack_gate_timer runs out (counted down here). 'decision_rank' the decision's rank (the original's
   D1). 'anim_record' the watched animation record (its reach byte tested) (the original's A0). */
void ai::attack_gate(uint32_t &decision_rank, uint32_t &anim_record, bool &p_zero)
{
	cycles((player->ai_attack_gate_flag != 0u) ? 22 : 20);
	if (player->ai_attack_gate_flag == 0u)
	{
		ram_ptr<struct player> watched = pointer_to((int16_t)player->opponent);
		cycles(30);
		bool rank_off = false;
		decision_rank = decision_rank_gate(rank_off);
		cycles(rank_off ? 10 : 8);
		if (!rank_off)
		{
			const uint16_t projectile = watched->owned_object_ptr;
			cycles((projectile != 0u) ? 22 : 20);
			if (projectile != 0u)
			{
				watched = pointer_to((int16_t)projectile);
				cycles(4);
			}
			else
			{
				const uint16_t projectile_2 = watched->owned_object2_ptr;
				cycles((projectile_2 == 0u) ? 22 : 20);
				if (projectile_2 != 0u)
				{
					watched = pointer_to((int16_t)projectile_2);
					cycles(4);
				}
			}
		}
		anim_record = mem_read32(address_of(watched) + 0x1Au);
		const uint8_t reach_b = mem_read8(anim_record + 0x16u);
		cycles((reach_b != 0u) ? 38 : 36);
		if (reach_b != 0u)
		{
			cycles(20);
			p_zero = true;
			return;
		}
	}
	bool shut = true;
	cycles((player->ai_attack_flag == 0u) ? 22 : 24);
	if (player->ai_attack_flag != 0u)
	{
		cycles((player->ai_threat_latch == 0u) ? 22 : 24);
		if (player->ai_threat_latch != 0u)
		{
			const uint8_t timer = player->ai_attack_gate_timer;
			player->ai_attack_gate_timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 28);
			if (timer != 1u)
				shut = false;
		}
	}
	cycles(20);
	p_zero = shut;
}

/* Runs the present phase's body (the table at 0x07D5C8), after charge cycles: phase_reset_tail's and
   phase_restart's ends (the original has it in each). 'jump_word' the jump table word the steps dispatch on and
   leave (the original's D1). */
void ai::phase_body_run(uint32_t charge, uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint8_t phase = player->ai_script_phase;
	set_low_word(jump_word, ai_phase_reset_tail_table[phase / 2u]);
	cycles(charge);
	switch (phase)
	{
	case PHASE_1:
		phase1_body(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case PHASE_2:
		phase2_body(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case PHASE_3:
		phase3_body(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	case PHASE_4:
		phase4_body(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		return;
	default:
		invalid_jump(ai_phase_reset_tail_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Restarts the phase: its stage and substage, the attack and defense flags cleared, decision flag 2 set,
   and its body run at once. 'jump_word' the jump table word the AI steps dispatch on and leave (the original's D1).
   'pick_scratch' picks and counts the AI steps leave (the original's D2). 'limit_scratch' limits and scan values the
   AI steps leave (the original's D3). 'operand_scratch' operand and limit words the AI steps leave (the original's
   D4). 'work_pointer' the script, table or record pointer the AI steps leave (the original's A0). */
void ai::phase_restart(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_attack_active = 0u;
	player->ai_attack_flag = 0u;
	player->ai_defense_flag = 0u;
	player->ai_decision_flags |= 2u;
	phase_body_run(144, jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* Saves the sixteen checks' switches (ai_check_*_on) into their saved copies (ai_check_*_on_save). */
void ai::checks_save(void)
{
	player->ai_check_0_on_save = player->ai_check_0_on;
	player->ai_check_1_on_save = player->ai_check_1_on;
	player->ai_check_2_on_save = player->ai_check_2_on;
	player->ai_close_check_on_save = player->ai_close_check_on;
	player->ai_jump_in_check_on_save = player->ai_jump_in_check_on;
	player->ai_check_5_on_save = player->ai_check_5_on;
	player->ai_check_6_on_save = player->ai_check_6_on;
	player->ai_check_7_on_save = player->ai_check_7_on;
	player->ai_check_8_on_save = player->ai_check_8_on;
	player->ai_check_9_on_save = player->ai_check_9_on;
	player->ai_check_a_on_save = player->ai_check_a_on;
	player->ai_check_b_on_save = player->ai_check_b_on;
	player->ai_check_c_on_save = player->ai_check_c_on;
	player->ai_check_d_on_save = player->ai_check_d_on;
	player->ai_check_e_on_save = player->ai_check_e_on;
	player->ai_check_f_on_save = player->ai_check_f_on;
	cycles(336);
}

/* Puts the sixteen checks' switches back from their saved copies (checks_save), clearing a check's taken
   timer (ai_check_*_taken) where its switch comes back off. */
void ai::checks_restore(void)
{
	const auto restore = [](uint8_t &on, const uint8_t saved, uint8_t &taken) {
		on = saved;
		cycles((saved != 0u) ? 30 : 28);
		if (saved == 0u)
		{
			taken = 0u;
			cycles(16);
		}
	};
	restore(player->ai_check_0_on, player->ai_check_0_on_save, player->ai_check_0_taken);
	restore(player->ai_check_1_on, player->ai_check_1_on_save, player->ai_check_1_taken);
	restore(player->ai_check_2_on, player->ai_check_2_on_save, player->ai_check_2_taken);
	restore(player->ai_close_check_on, player->ai_close_check_on_save, player->ai_close_check_taken);
	restore(player->ai_jump_in_check_on, player->ai_jump_in_check_on_save, player->ai_jump_in_check_taken);
	restore(player->ai_check_5_on, player->ai_check_5_on_save, player->ai_check_5_taken);
	restore(player->ai_check_6_on, player->ai_check_6_on_save, player->ai_check_6_taken);
	restore(player->ai_check_7_on, player->ai_check_7_on_save, player->ai_check_7_taken);
	restore(player->ai_check_8_on, player->ai_check_8_on_save, player->ai_check_8_taken);
	restore(player->ai_check_9_on, player->ai_check_9_on_save, player->ai_check_9_taken);
	restore(player->ai_check_a_on, player->ai_check_a_on_save, player->ai_check_a_taken);
	restore(player->ai_check_b_on, player->ai_check_b_on_save, player->ai_check_b_taken);
	restore(player->ai_check_c_on, player->ai_check_c_on_save, player->ai_check_c_taken);
	restore(player->ai_check_d_on, player->ai_check_d_on_save, player->ai_check_d_taken);
	restore(player->ai_check_e_on, player->ai_check_e_on_save, player->ai_check_e_taken);
	restore(player->ai_check_f_on, player->ai_check_f_on_save, player->ai_check_f_taken);
	cycles(16);
}

/* Copies the character's reach box (four bytes of the four tables at ai_reach_box_copy_data.., Akuma's as
   0x10) into ai_reach_box: its x, y, half width and half height, for close_check. */
void ai::reach_box_copy(void)
{
	uint16_t character = player->character;
	cycles((player->char_akuma == 0u) ? 38 : 36);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(8);
	}
	const uint16_t entry = (uint16_t)((uint32_t)character << 2);
	player->ai_reach_box = (player->ai_reach_box & 0xFFFFFFu) | ((ai_reach_box_copy_data[entry] & 0xFFu) << 24u);
	player->ai_reach_box = (player->ai_reach_box & 0xFF00FFFFu) | ((ai_reach_box_copy_data_2[entry] & 0xFFu) << 16u);
	player->ai_reach_box = (player->ai_reach_box & 0xFFFF00FFu) | ((ai_reach_box_copy_data_3[entry] & 0xFFu) << 8u);
	player->ai_reach_box = (player->ai_reach_box & 0xFFFFFF00u) | (ai_reach_box_copy_data_4[entry] & 0xFFu);
	cycles(126);
}

/* Rolls whether the check ai_request_hit fires at the player's strength level: p_zero false when a random
   bit of the 32-bit mask (the table at 0x2455F4, 0x800 per character, Akuma's as 0x10, and 0x80 per check)
   is set. 'rng_taps' low word: the taps rng leaves
   (the original's D1). 'strength_mask' the 32-bit mask at the strength level (the original's D2). 'check_row' the
   check's row in the table (the original's A0). */
void ai::strength_roll(uint8_t ai_request_hit, uint32_t &rng_taps, uint32_t &strength_mask, uint32_t &check_row, bool &p_zero)
{
	uint8_t character = player->character;
	cycles((player->char_akuma == 0u) ? 34 : 32);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(8);
	}
	check_row = 0x2455F4u + (int16_t)(((uint32_t)(int8_t)ai_request_hit << 7) + (((uint32_t)(int8_t)character << 8) << 3));
	strength_mask = DATA32(check_row + (int16_t)((uint32_t)player->strength_level << 2));
	cycles(148);
	uint32_t taps = 0;
	bool random_zero = false;
	const uint32_t random = rng(taps, random_zero);
	const bool miss = (strength_mask & shl32(1u, (int)(random & 0x1Fu))) == 0u;
	cycles(30);
	set_low_word(rng_taps, taps);
	p_zero = miss;
}

/* p_zero true when the decision's rank (ai_decision_rank) is off in the table at 0x07D770. Hands back the decision's
   rank (the original's D1). */
uint32_t ai::decision_rank_gate(bool &p_zero)
{
	const uint32_t decision_rank = player->ai_decision_rank;
	const bool off = ai_decision_rank_gate_data[decision_rank] == 0u;
	cycles(54);
	p_zero = off;
	return decision_rank;
}

/* True when the decision's rank (ai_decision_rank) is off in the table at 0x07D7E0. */
bool ai::decision_rank_probe(void)
{
	const bool off = ai_decision_rank_probe_data[player->ai_decision_rank] == 0u;
	cycles(54);
	return off;
}

/* The checks that ask for an answer (0x07BC0A): counts the checks' timers down, clears the request, then
   the jump-in check and, when it does not ask, the close check. 'box_width' the roll's mask or the reach box's half
   width doubled, as the checks leave it (the original's D2). 'box_height' low word: the reach box's half height, as
   the close check leaves it (the original's D3). 'front_edge' low word: the opponent's front edge, as the close check
   leaves it (the original's D4). Hands back the taken timers' address, then the opponent the checks leave (the
   original's A0). */
uint32_t ai::request_checks_run(uint32_t &box_width, uint32_t &box_height, uint32_t &front_edge)
{
	cycles(18);
	uint32_t opponent_addr = check_timers_count_down();
	player->ai_request_pending = 0u;
	cycles(34);
	bool no_request = false;
	jump_in_check(player, box_width, opponent_addr, no_request);
	cycles((!no_request) ? 10 : 8);
	if (no_request)
	{
		cycles(18);
		close_check(player, box_width, box_height, front_edge, opponent_addr);
	}
	cycles(16);
	return opponent_addr;
}

/* The close check (check 3): while it is on and not taken, with the opponent's front edge (its body span
   ahead of it) within player_2's reach box, rolls it (strength_roll, check 3): on a miss it is taken for
   retry_jitter's frames, on a hit it asks for an answer (ai_request_pending bit 0, ai_request_check 3).
   D2 the box's half width doubled, D3 its half height (doubled past the x test), D4 the opponent's
   front edge, p_player the opponent, as the original leaves them. 'box_width' the reach box's half width doubled
   (the original's D2). 'box_height' low word: the box's half height (the original's D3). 'front_edge' low word: the
   opponent's front edge (the original's D4). */
void ai::close_check(ram_ptr<struct player> player_2, uint32_t &box_width, uint32_t &box_height, uint32_t &front_edge, ram_ref<struct player> p_player)
{
	uint32_t half_width = box_width;
	uint16_t half_height = (uint16_t)box_height;
	uint16_t front = (uint16_t)front_edge;
	ram_ptr<struct player> player = p_player;
	cycles((player_2->ai_close_check_on == 0u) ? 22 : 24);
	if (player_2->ai_close_check_on == 0u)
		cycles(20);
	else
	{
		cycles((player_2->ai_close_check_taken != 0u) ? 22 : 24);
		if (player_2->ai_close_check_taken != 0u)
			cycles(20);
		else
		{
			uint16_t dx = (uint16_t)((int8_t)(uint8_t)(player_2->ai_reach_box >> 24u) + player_2->pos_x);
			uint16_t dy = (uint16_t)((int8_t)(uint8_t)(player_2->ai_reach_box >> 16u) + player_2->pos_y);
			set_low_byte(half_width, player_2->ai_reach_box >> 8u);
			set_low_word(half_width, (uint16_t)(int8_t)half_width);
			half_height = (uint16_t)(int8_t)(uint8_t)player_2->ai_reach_box;
			player = pointer_to((int16_t)player_2->opponent);
			front = player->body_span;
			cycles((player->facing != FACING_LEFT) ? 134 : 132);
			if (player->facing == FACING_LEFT)
			{
				front = (uint16_t)(0u - front);
				cycles(4);
			}
			front += player->pos_x;
			dx = (uint16_t)(dx - front + half_width);
			set_low_word(half_width, half_width * 2u);
			cycles((uint16_t)half_width < dx ? 38 : 36);
			if ((uint16_t)half_width < dx)
				cycles(20);
			else
			{
				dy = (uint16_t)(dy - player->pos_y + half_height);
				half_height = (uint16_t)(half_height * 2u);
				cycles((half_height < dy) ? 34 : 32);
				struct game_ai_seen_state &seen = ai_seen(player_2);
				if (half_height >= dy)
				{
					/* (a port's reaction delay: within the box, taken once it has lasted) */
					if (!seen.close)
						seen.close_since = (uint32_t)program_frames();
					seen.close = seen.close_seen = 1u;
				}
				if (half_height < dy || !ai_reaction_taken(seen.close_since))
					cycles(20);
				else
				{
					cycles(26);
					uint32_t ignored = 0;
					bool miss = false;
					ai(player_2).strength_roll(3u, ignored, half_width, player.address, miss);
					cycles(miss ? 10 : 8);
					if (miss)
					{
						cycles(18);
						player_2->ai_close_check_taken = retry_jitter();
						cycles(12);
						cycles(20);
					}
					else
					{
						player_2->ai_request_pending |= 1u;
						player_2->ai_request_check = 3u;
						cycles(56);
					}
				}
			}
		}
	}
	box_width = half_width;
	set_low_word(box_height, half_height);
	set_low_word(front_edge, front);
	p_player = player;
}

/* The frames a missed check waits (a random byte of the table at 0x07D92A, whose entries are all 0x1E:
   always 30). */
uint32_t ai::retry_jitter(void)
{
	cycles(18);
	uint32_t ignored = 0;
	bool random_zero = false;
	const uint32_t random = rng(ignored, random_zero);
	const uint32_t frames = ai_retry_jitter_data[random & 0x1Fu];
	cycles(38);
	return frames;
}

/* Counts down the sixteen checks' taken timers (player+0x241..+0x250) that run. Hands back the first's
   address, as the loop leaves A0. */
uint32_t ai::check_timers_count_down(void)
{
	const uint32_t timers = address_of(player) + 0x241u;
	uint32_t timer = 0;
	uint16_t count = 0xFu;
	cycles(16);
	do
	{
		timer = timers + (int16_t)count;
		cycles((mem_read8(timer) == 0u) ? 30 : 28);
		if (mem_read8(timer) != 0u)
		{
			mem_write8(timer, mem_read8(timer) - 1u);
			cycles(12);
		}
		count--;
		cycles((count != 0xFFFFu) ? 10 : 14);
	} while (count != 0xFFFFu);
	cycles(16);
	return timer;
}

/* Whether the CPU answers a check's request now (p_zero false, reply the answer): not while answers are
   blocked or one was already given; in phase 4 by request_answer_phase_4; otherwise 1 when a check asked
   (ai_request_pending), which marks the answer given. reply 0 when not. 'reply' the answer, 0 when none (the original's
   D0). */
void ai::request_answer(uint32_t &reply, bool &p_zero)
{
	const auto none = [&] {
		reply = 0u;
		cycles(20);
		p_zero = true;
	};
	cycles((player->ai_request_answer_blocked != 0u) ? 22 : 20);
	if (player->ai_request_answer_blocked != 0u)
		return none();
	cycles((player->ai_request_answered != 0u) ? 22 : 20);
	if (player->ai_request_answered != 0u)
		return none();
	cycles((player->ai_script_phase == PHASE_4) ? 26 : 24);
	if (player->ai_script_phase == PHASE_4)
	{
		reply = request_answer_phase_4(p_zero);
		return;
	}
	cycles((player->ai_request_pending == 0u) ? 22 : 20);
	if (player->ai_request_pending == 0u)
		return none();
	player->ai_request_answered = 1u;
	reply = ANSWER_ENTER;
	cycles(36);
	p_zero = false;
}

/* request_answer in phase 4: with no check asking, 3 (leave) unless the record's header flag is set; with one
   asking that is not the request being answered (ai_request_current), 2 (within), which marks the answer given.
   Hands back the answer, 0 (p_zero true) when none (the original's D0). */
uint32_t ai::request_answer_phase_4(bool &p_zero)
{
	cycles((player->ai_request_pending == 0u) ? 22 : 20);
	if (player->ai_request_pending == 0u)
	{
		cycles((player->ai_record4_header_flag != 0u) ? 22 : 20);
		const bool flagged = player->ai_record4_header_flag != 0u;
		cycles(20);
		p_zero = flagged;
		return flagged ? 0u : ANSWER_LEAVE;
	}
	const uint8_t check = player->ai_request_check;
	const uint8_t current = player->ai_request_current;
	cycles((check == current) ? 34 : 32);
	if (check == current)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	player->ai_request_answered = 1u;
	cycles(36);
	p_zero = false;
	return ANSWER_WITHIN;
}

/* The check ai_request_hit's own answer: p_zero true when its switch is off, its taken timer runs, its
   roll misses (strength_roll; the timer then set to retry_jitter's frames) or no answer can be given now
   (hit_check_reply); otherwise the answer is applied (hit_check_answer_apply). 'rng_taps' low word: the random
   taps, or the check, as the roll leaves it (the original's D1). 'strength_mask' the roll's mask (the original's
   D2). Hands back the check's switch, timer or row address, then the record installed (the original's A0). */
uint32_t ai::hit_check_answer(uint32_t &rng_taps, uint32_t &strength_mask, bool &p_zero)
{
	const uint16_t check = player->ai_request_hit;
	uint32_t cursor = address_of(player) + 0x170u + check;
	const uint8_t on = mem_read8(cursor);
	cycles((on == 0u) ? 54 : 52);
	if (on == 0u)
	{
		cycles(20);
		p_zero = true;
		return cursor;
	}
	cursor = address_of(player) + 0x241u + check;
	const uint8_t taken = mem_read8(cursor);
	cycles((taken != 0u) ? 38 : 36);
	if (taken != 0u)
	{
		cycles(20);
		p_zero = true;
		return cursor;
	}
	cycles(18);
	bool miss = false;
	strength_roll((uint8_t)check, rng_taps, strength_mask, cursor, miss);
	cycles(miss ? 10 : 8);
	if (miss)
	{
		cycles(18);
		const uint32_t frames = retry_jitter();
		rng_taps = player->ai_request_hit;
		cursor = address_of(player) + 0x241u;
		mem_write8(cursor + rng_taps, frames);
		cycles(38);
		cycles(20);
		p_zero = true;
		return cursor;
	}
	cycles(18);
	uint32_t answer = 0;
	bool none = false;
	hit_check_reply(answer, none);
	cycles(none ? 10 : 8);
	if (none)
	{
		cycles(20);
		p_zero = true;
		return cursor;
	}
	cycles(18);
	hit_check_answer_apply((uint8_t)answer, rng_taps, cursor);
	cycles(20);
	p_zero = false;
	return cursor;
}

/* The answer hit_check_answer gives (p_zero false, reply the answer): none while answers are blocked or one was
   already given (reply 0); 1 (enter) outside phase 4; in phase 4, 2 (within) unless the check is the request being
   answered (ai_request_current). An answer marks itself given. 'reply' the answer, 0 when none (the original's D0). */
void ai::hit_check_reply(uint32_t &reply, bool &p_zero)
{
	const auto none = [&] {
		reply = 0u;
		cycles(20);
		p_zero = true;
	};
	const auto answer = [&](uint32_t value) {
		player->ai_request_answered = 1u;
		reply = value;
		cycles(36);
		p_zero = false;
	};
	cycles((player->ai_request_answer_blocked != 0u) ? 22 : 20);
	if (player->ai_request_answer_blocked != 0u)
		return none();
	cycles((player->ai_request_answered != 0u) ? 22 : 20);
	if (player->ai_request_answered != 0u)
		return none();
	cycles((player->ai_script_phase == PHASE_4) ? 26 : 24);
	if (player->ai_script_phase != PHASE_4)
		return answer(ANSWER_ENTER);
	const uint8_t check = player->ai_request_hit;
	const uint8_t current = player->ai_request_current;
	cycles((check == current) ? 34 : 32);
	if (check == current)
		return none();
	answer(ANSWER_WITHIN);
}

/* Applies hit_check_answer's answer for its own check (ai_request_hit, now the request answered). 'answer' the
   answer to apply (1 to 3) (the original's D0). 'rng_taps' the random taps the record install leaves (the original's
   D1). 'script_record' the record installed (the original's A0). */
void ai::hit_check_answer_apply(uint8_t answer, uint32_t &rng_taps, uint32_t &script_record)
{
	player->ai_request_current = player->ai_request_hit;
	cycles(30);
	rng_taps = 0;
	answer_apply(answer, rng_taps, script_record);
}

/* Applies request_answer's answer for the check that asked (ai_request_check, now the request answered).
   'answer' the answer to apply (1 to 3) (the original's D0). 'rng_taps' the random taps the record install leaves
   (the original's D1). 'script_record' the record installed (the original's A0). */
void ai::request_answer_apply(uint8_t answer, uint32_t &rng_taps, uint32_t &script_record)
{
	player->ai_request_current = player->ai_request_check;
	cycles(20);
	rng_taps = 0;
	answer_apply(answer, rng_taps, script_record);
}

/* Leaves a phase for the one saved (ai_script_phase_saved) with the checks' switches back, the stage,
   substage, pending, answer and attack and defense flags cleared and decision flag 2 set, and installs
   the script (script_install): the head phase_reset_tail and the answers' ANSWER_LEAVE share (the original has
   it in each). 'rng_taps' low word: the random taps the script install leaves (the original's D1). Hands back the
   character's script entry the install leaves (the original's A0). */
uint32_t ai::phase_leave(uint32_t &rng_taps)
{
	player->ai_script_phase = player->ai_script_phase_saved;
	cycles(38);
	checks_restore();
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_script_pending = 0u;
	player->ai_answer_taken = 0u;
	player->ai_attack_active = 0u;
	player->ai_attack_flag = 0u;
	player->ai_defense_flag = 0u;
	player->ai_decision_flags |= 2u;
	cycles(150);
	return script_install(rng_taps);
}

/* Applies a request's answer: 3 leaves the answer's phase (phase_leave); 2 answers within it (the checks'
   switches back); 1 enters the answer's phase (phase 4, saving the phase it leaves and, from phase 1, the
   checks' switches; from phase 3 the saved phase stays). 1 and 2 install the answer's record
   (answer_record_install) and start it afresh. Each ends with the decision loop flagged. 'answer' the answer
   (ANSWER_LEAVE, ANSWER_WITHIN or ANSWER_ENTER) (the original's D0). 'rng_taps' the random taps the record install
   leaves (the original's D1). 'script_record' the record installed (the original's A0). */
void ai::answer_apply(uint8_t answer, uint32_t &rng_taps, uint32_t &script_record)
{
	rng_taps = 0;
	cycles((answer != ANSWER_WITHIN) ? 18 : 16);
	if (answer != ANSWER_WITHIN)
	{
		cycles((answer == ANSWER_LEAVE) ? 18 : 20);
		if (answer == ANSWER_LEAVE)
		{
			script_record = phase_leave(rng_taps);
			player->ai_decision_loop_flag = 1u;
			cycles(32);
			return;
		}
		cycles((player->ai_script_phase != PHASE_1) ? 22 : 20);
		if (player->ai_script_phase != PHASE_1)
		{
			cycles(18);
			checks_restore();
			cycles((player->ai_script_phase == PHASE_3) ? 26 : 24);
			if (player->ai_script_phase != PHASE_3)
			{
				player->ai_script_phase_saved = player->ai_script_phase;
				cycles(20);
			}
		}
		else
		{
			player->ai_script_phase_saved = player->ai_script_phase;
			cycles(38);
			checks_save();
			cycles(10);
		}
		player->ai_script_phase = PHASE_4;
		cycles(16);
	}
	else
	{
		cycles(18);
		checks_restore();
		cycles(10);
	}
	cycles(18);
	answer_record_install(rng_taps, script_record);
	player->ai_timer_ready = 0u;
	player->ai_timer_count = 0u;
	player->ai_timer_cooldown = 0u;
	player->ai_attack_active = 0u;
	player->ai_defense_flag = 0u;
	player->ai_attack_go = 0u;
	player->ai_attack_commit = 0u;
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_defense_flag = 0u;
	player->ai_attack_flag = 0u;
	player->ai_decision_flags |= 2u;
	cycles((debug_mode == 0u) ? 178 : 176);
	if (debug_mode != 0u)
		cycles(20);
	player->ai_decision_loop_flag = 1u;
	cycles(32);
}

/* The threat's latch (0x07BC0E): in AI mode 0, with no threat (threat_pick), or while the threat timer
   runs (counted down), no latch. Otherwise the threat latches (ai_threat_latch, its kind ai_probe_result)
   when it already was or the AI mode is not 2; in mode 2 a roll decides (the table at 0x244334, or under
   time pressure in the linked game the mask 0x20200040), and a miss waits a random window (the table at
   0x07DB7C) before the next. 'ai_probe_result' the threat's kind, as threat_pick leaves it (the original's D0).
   'rng_taps' the random taps (or the mask 0x20200040) the rolls leave (the original's D1). 'mask' the roll's mask
   (the original's D2). 'front_x' as threat_pick leaves it (the original's D4). 'table_row' the threat pick's pointer,
   then the table rolled (the original's A0). */
void ai::threat_latch_update(uint32_t ai_probe_result, uint32_t &rng_taps, uint32_t &mask, uint32_t &front_x, uint32_t &table_row)
{
	const auto no_threat = [&] {
		player->ai_threat_timer = 0u;
		player->ai_threat_latch = 0u;
		cycles(48);
	};
	const auto latch = [&] {
		player->ai_threat_latch = 1u;
		player->ai_probe_result = ai_probe_result;
		cycles(44);
	};

	cycles((player->ai_mode == 0u) ? 22 : 20);
	if (player->ai_mode == 0u)
		return no_threat();
	cycles(18);
	bool none = false;
	threat_pick(player, rng_taps, front_x, ai_probe_result, table_row, none);
	cycles(none ? 10 : 8);
	if (none)
		return no_threat();
	cycles((player->ai_threat_timer != 0u) ? 22 : 20);
	if (player->ai_threat_timer != 0u)
	{
		player->ai_threat_timer--;
		player->ai_threat_latch = 0u;
		cycles(48);
		return;
	}
	cycles((player->ai_threat_latch != 0u) ? 22 : 20);
	if (player->ai_threat_latch != 0u)
		return latch();
	cycles((player->ai_mode != 2u) ? 26 : 24);
	if (player->ai_mode != 2u)
		return latch();

	bool by_table = true;
	cycles((net_link_active == 0u) ? 22 : 20);
	if (net_link_active != 0u)
	{
		cycles((player->ai_time_pressure == 0u) ? 22 : 20);
		by_table = player->ai_time_pressure == 0u;
	}
	bool miss = false;
	if (by_table)
	{
		table_row = 0x244334u;
		cycles(30);
		strength_table_roll(rng_taps, mask, table_row, miss);
	}
	else
	{
		cycles(18);
		uint32_t ignored = 0;
		bool random_zero = false;
		const uint32_t random = rng(ignored, random_zero);
		rng_taps = 0x20200040u;
		miss = (0x20200040u & shl32(1u, (int)(random & 0x1Fu))) == 0u;
		cycles(36);
	}
	cycles((!miss) ? 10 : 8);
	if (!miss)
		return latch();
	cycles(18);
	bool random_zero = false;
	const uint32_t random = rng(rng_taps, random_zero);
	player->ai_threat_timer = ai_mode_gate_windows[random & 0x1Fu];
	cycles(46);
}

/* Whether the CPU answers the latched threat now (p_zero false, reply the answer): not when a request or
   the threat was already answered or an answer was taken; outside phase 3, 1 while the threat is latched;
   in phase 3, with no latch 3 unless the record's header flag is set, with one 2 unless its rank is the
   threat being answered (ai_decision_rank). An answer marks the threat answered. 'reply' the answer, 0 when none
   (the original's D0). */
void ai::threat_answer(uint32_t &reply, bool &p_zero)
{
	const auto none = [&] {
		reply = 0u;
		cycles(20);
		p_zero = true;
	};
	const auto answer = [&](uint32_t value) {
		player->ai_threat_answered = 1u;
		reply = value;
		cycles(36);
		p_zero = false;
	};
	cycles((player->ai_request_answered != 0u) ? 22 : 20);
	if (player->ai_request_answered != 0u)
		return none();
	cycles((player->ai_threat_answered != 0u) ? 22 : 20);
	if (player->ai_threat_answered != 0u)
		return none();
	cycles((player->ai_answer_taken != 0u) ? 22 : 20);
	if (player->ai_answer_taken != 0u)
		return none();
	cycles((player->ai_script_phase == PHASE_3) ? 26 : 24);
	if (player->ai_script_phase != PHASE_3)
	{
		cycles((player->ai_threat_latch == 0u) ? 22 : 20);
		if (player->ai_threat_latch == 0u)
			return none();
		return answer(ANSWER_ENTER);
	}
	cycles((player->ai_threat_latch == 0u) ? 22 : 20);
	if (player->ai_threat_latch == 0u)
	{
		cycles((player->ai_record3_header_flag != 0u) ? 22 : 20);
		if (player->ai_record3_header_flag != 0u)
			return none();
		reply = ANSWER_LEAVE;
		cycles(20);
		p_zero = false;
		return;
	}
	const uint8_t reach_rank = player->ai_reach_rank;
	const uint8_t decision_rank = player->ai_decision_rank;
	cycles((reach_rank == decision_rank) ? 34 : 32);
	if (reach_rank == decision_rank)
		return none();
	answer(ANSWER_WITHIN);
}

/* Applies threat_answer's answer, as answer_apply does a request's, the threat's rank (ai_reach_rank) now the
   one answered (ai_decision_rank): 3 leaves the answer's phase (phase_leave); 2 answers within it; 1 enters it
   (phase 3, saving the phase it leaves and, from phase 1, the checks' switches; from phase 4 the saved phase
   stays). 1 and 2 install the threat's record (threat_record_install) and start it afresh. 'answer' the answer
   (ANSWER_LEAVE, ANSWER_WITHIN or ANSWER_ENTER) (the original's D0). 'record_offset' the record offset the record
   install leaves (the original's D1). 'part_left' what was left of the record's part (the original's D2).
   'script_record' the record installed (the original's A0). */
void ai::threat_answer_apply(uint8_t answer, uint32_t &record_offset, uint32_t &part_left, uint32_t &script_record)
{
	record_offset = 0;
	player->ai_decision_rank = player->ai_reach_rank;
	cycles((answer != ANSWER_WITHIN) ? 38 : 36);
	if (answer != ANSWER_WITHIN)
	{
		cycles((answer == ANSWER_LEAVE) ? 18 : 20);
		if (answer == ANSWER_LEAVE)
		{
			script_record = phase_leave(record_offset);
			player->ai_decision_loop_flag = 1u;
			cycles(32);
			return;
		}
		cycles((player->ai_script_phase != PHASE_1) ? 22 : 20);
		if (player->ai_script_phase != PHASE_1)
		{
			cycles(18);
			checks_restore();
			cycles((player->ai_script_phase == PHASE_4) ? 26 : 24);
			if (player->ai_script_phase != PHASE_4)
			{
				player->ai_script_phase_saved = player->ai_script_phase;
				cycles(20);
			}
		}
		else
		{
			player->ai_script_phase_saved = player->ai_script_phase;
			cycles(38);
			checks_save();
			cycles(10);
		}
		player->ai_script_phase = PHASE_3;
		cycles(16);
	}
	else
	{
		cycles(18);
		checks_restore();
		cycles(10);
	}
	cycles(18);
	threat_record_install(record_offset, part_left, script_record);
	player->ai_timer_ready = 0u;
	player->ai_timer_count = 0u;
	player->ai_timer_cooldown = 0u;
	player->ai_attack_active = 0u;
	player->ai_defense_flag = 0u;
	player->ai_attack_commit = 0u;
	player->ai_attack_go = 0u;
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_defense_flag = 0u;
	player->ai_attack_flag = 0u;
	player->ai_decision_flags |= 2u;
	cycles((debug_mode == 0u) ? 178 : 176);
	if (debug_mode != 0u)
		cycles(20);
	player->ai_decision_loop_flag = 1u;
	cycles(32);
}

/* False (go) only in phase 1 with the timer ready (ai_timer_ready); true otherwise. */
bool ai::timer_not_ready(void)
{
	bool not_ready = true;
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 20);
	if (player->ai_script_phase == PHASE_1)
	{
		cycles((player->ai_timer_ready == 0u) ? 22 : 20);
		if (player->ai_timer_ready != 0u)
			not_ready = false;
	}
	cycles(20);
	return not_ready;
}

/* Moves to phase 2 (0x07DDA8), saving the checks' switches and re-arming the sub record, and restarts it. */
void ai::phase_set_2(uint32_t &jump_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	cycles(18);
	checks_save();
	player->ai_script_phase = PHASE_2;
	player->sub_action_record_pc = 1u;
	cycles((debug_mode == 0u) ? 62 : 60);
	if (debug_mode != 0u)
		cycles(20);
	cycles(10);
	phase_restart(jump_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
}

/* The phase-1 timer (0x07BC06): outside phase 1, or far from the opponent (opponent_far_test), it is cleared.
   Otherwise its cooldown is counted down first; then, unless already ready, it is reloaded from its period
   (ai_timer_period) and counted down, and at its end rolls (the table at 0x243B14): ready on a hit, a
   cooldown of 30 frames on a miss. 'near_window' past the phase test cleared, its low word the near window, then
   the roll's taps (the original's D1). 'mask' the roll's mask (the original's D2). */
void ai::phase_1_timer(uint32_t &near_window, uint32_t &mask)
{
	const auto clear = [&] {
		player->ai_timer_ready = 0u;
		player->ai_timer_cooldown = 0u;
		player->ai_timer_count = 0u;
		cycles(64);
	};
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 20);
	if (player->ai_script_phase != PHASE_1)
		return clear();
	cycles(18);
	near_window = 0;
	bool far = false;
	opponent_far_test(near_window, far);
	cycles(far ? 10 : 8);
	if (far)
		return clear();
	cycles((player->ai_timer_cooldown != 0u) ? 22 : 20);
	if (player->ai_timer_cooldown != 0u)
	{
		player->ai_timer_cooldown--;
		cycles(32);
		return;
	}
	cycles((player->ai_timer_ready != 0u) ? 22 : 20);
	if (player->ai_timer_ready != 0u)
	{
		cycles(16);
		return;
	}
	cycles((player->ai_timer_count == 0u) ? 22 : 20);
	if (player->ai_timer_count == 0u)
	{
		player->ai_timer_count = player->ai_timer_period;
		cycles(36);
		return;
	}
	const uint8_t count = player->ai_timer_count;
	player->ai_timer_count = count - 1u;
	cycles((count != 1u) ? 26 : 24);
	if (count != 1u)
	{
		cycles(16);
		return;
	}
	uint32_t table = 0x243B14u;
	cycles(30);
	bool miss = false;
	strength_table_roll(near_window, mask, table, miss);
	cycles(miss ? 10 : 8);
	if (miss)
	{
		player->ai_timer_cooldown = 0x1Eu;
		player->ai_timer_ready = 0u;
		cycles(48);
		return;
	}
	player->ai_timer_ready = 1u;
	cycles(16);
	cycles(16);
}

/* p_zero true when the opponent is more than the player's body span + 0x40 away. 'near_window' low word: twice
   the body span plus 0x40 (the original's D1). */
void ai::opponent_far_test(uint32_t &near_window, bool &p_zero)
{
	uint16_t window = (uint16_t)(player->body_span + 0x40u);
	const uint16_t offset = (uint16_t)(player->pos_x - mem_read16((int16_t)player->opponent + 6u) + window);
	window = (uint16_t)(window * 2u);
	const bool far = window < offset;
	cycles(far ? 78 : 76);
	cycles(20);
	set_low_word(near_window, window);
	p_zero = far;
}

/* Rolls an AI random table (offsets by character to rows of 32-bit masks by strength level): p_zero false
   when a random bit of the player's mask is set. 'rng_taps' cleared, its low word the random taps, as rng leaves
   them (the original's D1). 'mask' the player's 32-bit mask (the original's D2). 'table_row' the random table, then
   the character's row (the original's A0). */
void ai::strength_table_roll(uint32_t &rng_taps, uint32_t &mask, uint32_t &table_row, bool &p_zero)
{
	uint32_t row = table_row;
	row += (int16_t)mem_read16(row + (uint16_t)(player->character * 2u));
	mask = mem_read32(row + (int16_t)((uint32_t)player->strength_level << 2));
	cycles(104);
	rng_taps = 0;
	bool random_zero = false;
	const uint32_t random = rng(rng_taps, random_zero);
	const bool miss = (mask & shl32(1u, (int)(random & 0x1Fu))) == 0u;
	cycles(30);
	table_row = row;
	p_zero = miss;
}

/* True while the player is more than 4 away from its point (ai_move_aim_x). */
bool ai::aim_away_test(void)
{
	const uint16_t offset = (uint16_t)(player->pos_x - player->ai_move_aim_x + 4u);
	const bool away = offset > 8u;
	cycles(away ? 50 : 48);
	cycles(20);
	return away;
}

/* Whether the script's move (a class-0x5x move, by its even number) is allowed for the character
   (Akuma's as 0x10): p_zero true when its bit is clear in the character's mask (ai_move_gate_data); for a
   character with a second word (ai_move_gate_data_2) and a projectile out, false at once. 'script_move' the script's move (its even number) (the
   original's D0). 'gate_mask' the character's move mask (or the entry's offset) (the original's D1). 'second_word'
   low word: the character's second word (the original's D2). */
void ai::move_gate(uint16_t script_move, uint32_t &gate_mask, uint32_t &second_word, bool &p_zero)
{
	bool disallowed = false;
	uint32_t entry = player->character;
	cycles((player->char_akuma == 0u) ? 38 : 36);
	if (player->char_akuma != 0u)
	{
		entry = 0x10u;
		cycles(8);
	}
	entry = (uint16_t)(entry << 2);
	const uint16_t second = ai_move_gate_data_2[entry / 2u];
	/* The original has the mask's test twice. */
	const auto by_mask = [&] {
		entry = ai_move_gate_data[entry / 2u];
		disallowed = (entry & shl32(1u, (int)(script_move >> 1))) == 0u;
		cycles(44);
	};
	cycles((second == 0u) ? 34 : 32);
	if (second == 0u)
		by_mask();
	else
	{
		bool projectile_out = true;
		cycles((player->owned_object_ptr != 0u) ? 22 : 20);
		if (player->owned_object_ptr == 0u)
		{
			cycles((player->owned_object2_ptr != 0u) ? 22 : 20);
			if (player->owned_object2_ptr == 0u)
				projectile_out = false;
		}
		if (projectile_out)
		{
			disallowed = false;
			cycles(20);
		}
		else
			by_mask();
	}
	gate_mask = entry;
	set_low_word(second_word, second);
	p_zero = disallowed;
}

/* Whether the CPU can throw the opponent now with the throw 'throw_box' (its low nibble, halved, picks the byte of
   the character's row at 0x07E1EE, the second half for 'throw_kind' 0xC): p_zero true when the byte is negative (no
   throw), otherwise throw_possible's answer for that throw. 'throw_kind' the entry
   kind: 0xC picks the row's second half (the original's D2). 'throw_box' the throw's index, then its box (or the
   index when there is none) (the original's D1). 'test_y' low word: the opponent's throwable y the test leaves (the
   original's D3). 'test_span' low word: the doubled span the test leaves (the original's D4). */
void ai::throw_reachable(uint8_t throw_kind, uint32_t &throw_box, uint32_t &test_y, uint32_t &test_span, bool &p_zero)
{
	uint32_t throw_index = throw_box;
	uint32_t probe_y = test_y;
	uint32_t probe_span = test_span;
	uint32_t row = 0x7E1EEu + (uint16_t)((uint32_t)player->character << 3);
	cycles((uint8_t)throw_kind != 0xCu ? 58 : 56);
	if ((uint8_t)throw_kind == 0xCu)
	{
		row += 4u;
		cycles(8);
	}
	throw_index = throw_index & ~0xFFF0u;
	set_low_word(throw_index, (uint16_t)throw_index >> 1);
	const uint8_t throw_id = DATA8(row + (uint16_t)throw_index);
	cycles((int8_t)throw_id < 0 ? 40 : 38);
	if ((int8_t)throw_id < 0)
	{
		cycles(20);
		throw_box = throw_index;
		p_zero = true;
		return;
	}
	cycles(10);
	uint32_t box = 0;
	throw_possible(throw_id, box, probe_y, probe_span, p_zero);
	throw_box = box;
	set_low_word(test_y, probe_y);
	set_low_word(test_span, probe_span);
}

/* p_zero true when the CPU cannot throw the opponent with the throw 'throw_id' (its box from load_throw_box):
   while its throws are locked out, either side has a hit landing or its life is negative or not as backed
   up, the opponent is not there, thrown, hit (unless dizzy suppression is pending), in the air, in a throw,
   with no hurt box on its frame (vuln_box0..2), or out of the throw box. 'throw_id' the throw, for load_throw_box (the original's D0). 'throw_box' the throw's
   box (load_throw_box) (the original's D1). 'test_y' low word: the opponent's throwable y (the original's D3).
   'test_span' low word: the doubled span last tested (the original's D4). */
void ai::throw_possible(uint8_t throw_id, uint32_t &throw_box, uint32_t &test_y, uint32_t &test_span, bool &p_zero)
{
	const auto refuse = [&] {
		cycles(20);
		p_zero = true;
	};
	cycles(20);
	throw_box = load_throw_box(throw_id);
	cycles((player->throw_lockout != 0u) ? 22 : 24);
	if (player->throw_lockout != 0u)
		return refuse();
	cycles((player->hit_landed != 0u) ? 22 : 24);
	if (player->hit_landed != 0u)
		return refuse();
	const uint16_t life = player->life;
	cycles((int16_t)life < 0 ? 22 : 24);
	if ((int16_t)life < 0)
		return refuse();
	cycles((life != player->life_backup) ? 22 : 24);
	if (life != player->life_backup)
		return refuse();

	const ram_ptr<struct player> player_2 = pointer_to((int16_t)player->opponent);
	cycles((player_2->hit_landed != 0u) ? 34 : 36);
	if (player_2->hit_landed != 0u)
		return refuse();
	const uint16_t opponent_life = player_2->life;
	cycles((int16_t)opponent_life < 0 ? 22 : 24);
	if ((int16_t)opponent_life < 0)
		return refuse();
	cycles((opponent_life != player_2->life_backup) ? 22 : 24);
	if (opponent_life != player_2->life_backup)
		return refuse();
	cycles((player_2->obj_status == 0u) ? 22 : 24);
	if (player_2->obj_status == 0u)
		return refuse();
	cycles((player_2->state == PLAYER_THROWN) ? 26 : 28);
	if (player_2->state == PLAYER_THROWN)
		return refuse();
	cycles((player_2->dizzy_suppress_pending != 0u) ? 22 : 20);
	if (player_2->dizzy_suppress_pending == 0u)
	{
		cycles((player_2->state == PLAYER_HIT) ? 26 : 28);
		if (player_2->state == PLAYER_HIT)
			return refuse();
	}
	cycles((player_2->air_state != 0u) ? 22 : 24);
	if (player_2->air_state != 0u)
		return refuse();
	cycles((player_2->throw_state_a != 0u) ? 22 : 24);
	if (player_2->throw_state_a != 0u)
		return refuse();
	const rom_ptr<struct anim_record> anim_record = rom_pointer(player_2->anim_ptr);
	cycles((anim_record->vuln_box0 != 0u) ? 38 : 36);
	if (anim_record->vuln_box0 == 0u)
	{
		cycles((anim_record->vuln_box1 != 0u) ? 22 : 20);
		if (anim_record->vuln_box1 == 0u)
		{
			cycles((anim_record->vuln_box2 == 0u) ? 22 : 24);
			if (anim_record->vuln_box2 == 0u)
				return refuse();
		}
	}
	cycles((player_2->throw_state_c != 0u) ? 22 : 24);
	if (player_2->throw_state_c != 0u)
		return refuse();
	cycles((player_2->throw_state_b != 0u) ? 22 : 24);
	if (player_2->throw_state_b != 0u)
		return refuse();

	uint16_t box_x = player->throw_box_x;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		box_x = (uint16_t)(0u - box_x);
		cycles(4);
	}
	box_x += player->pos_x;
	/* This copy tests the opponent's body offset and this player's facing but uses neither: only their
	   time is spent (throw_attempt_body measures from the offset). */
	cycles((player_2->body_offset_on == 0u) ? 46 : 44);
	if (player_2->body_offset_on != 0u)
	{
		cycles((player->facing != FACING_LEFT) ? 34 : 32);
		if (player->facing == FACING_LEFT)
			cycles(4);
		cycles(12);
	}
	uint16_t span = (uint16_t)(player->throw_box_w + (uint16_t)(player_2->throwable_box >> 16u));
	const uint16_t dx = (uint16_t)(box_x - player_2->pos_x + span);
	span = (uint16_t)(span * 2u);
	cycles((span < dx) ? 58 : 56);
	if (span < dx)
	{
		cycles(20);
		set_low_word(test_span, span);
		p_zero = true;
		return;
	}
	const uint16_t opponent_y = (uint16_t)(player_2->pos_y + (uint16_t)player_2->throwable_box);
	span = player->throw_box_h;
	const uint16_t dy = (uint16_t)(player->pos_y + player->throw_box_y - opponent_y + span);
	span = (uint16_t)(span * 2u);
	const bool out = span < dy;
	cycles(out ? 86 : 84);
	cycles(20);
	set_low_word(test_y, opponent_y);
	set_low_word(test_span, span);
	p_zero = out;
}

/* Installs the character's scripts at the present AI level (script_install_level): the script blocks
   (script_blocks_lookup) and both records (script_install_both). 'rng_taps' low word: the random taps the sub
   record install leaves (the original's D1). Hands back the character's script entry (script_blocks_lookup) (the
   original's A0). */
uint32_t ai::script_install(uint32_t &rng_taps)
{
	player->script_install_level = player->ai_level;
	cycles(38);
	const uint32_t script_entry = script_blocks_lookup();
	const uint32_t taps = script_install_both(0u);
	set_low_word(rng_taps, taps);
	return script_entry;
}

/* Installs the main record (main_record_install) and the sub record (sub_record_install). 'rng_taps' the word
   handed back, rng's taps in its low word (the original's D1). */
uint32_t ai::script_install_both(uint32_t rng_taps)
{
	cycles(18);
	main_record_install();
	cycles(10);
	return sub_record_install(rng_taps);
}

/* Sets the player's script blocks (script_block_ptr, script_sub_block_ptr) from the character's entry
   (the pointers at 0x24EBF8, Akuma's as 0x10, each with the two blocks' offsets). Hands back the entry. */
uint32_t ai::script_blocks_lookup(void)
{
	uint16_t character = player->character;
	cycles((player->char_akuma == 0u) ? 50 : 48);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	const uint32_t entry = DATA32(0x24EBF8u + (uint16_t)((uint32_t)character << 2));
	const uint32_t sub_block = entry + (int16_t)mem_read16(entry + 2u);
	player->script_block_ptr = entry + (int16_t)mem_read16(entry);
	player->script_sub_block_ptr = sub_block;
	cycles(124);
	return entry;
}

/* Installs the main record: the script block's record for the AI level, its first byte and its pc at 1;
   the script is no longer running. */
void ai::main_record_install(void)
{
	player->ai_script_running = 0u;
	uint32_t record = player->script_block_ptr;
	record += (int16_t)mem_read16(record + (int16_t)(player->ai_level * 2u));
	player->action_record_ptr = record;
	player->action_record_byte = mem_read8(record);
	player->action_record_pc = 1u;
	cycles(138);
}

/* Installs the sub record: from the sub block's part for the AI level, a random one of the 0x20 record
   numbers of its first or (script_half_select) second half (sub_action_select_byte), that record, its first
   byte and its pc at 1; the script is no longer running. 'rng_taps' the word it hands back, rng's taps in its low
   word (the original's D1). */
uint32_t ai::sub_record_install(uint32_t rng_taps)
{
	player->ai_script_running = 0u;
	uint32_t part = player->script_sub_block_ptr;
	set_low_word(rng_taps, mem_read16(part + (int16_t)(player->ai_level * 2u)));
	part += (int16_t)rng_taps;
	const uint32_t records = part;
	cycles((player->script_half_select == 0u) ? 100 : 98);
	if (player->script_half_select != 0u)
	{
		part += 0x20u;
		cycles(8);
	}
	cycles(18);
	bool random_zero = false;
	const uint32_t random = rng(rng_taps, random_zero);
	const uint8_t select = mem_read8(part + (random & 0x1Fu));
	player->sub_action_select_byte = select;
	const uint32_t record = records + (int16_t)mem_read16(records + 0x40u + (int16_t)((int8_t)select * 2u));
	player->sub_action_record_ptr = record;
	player->sub_action_record_byte = mem_read8(record);
	player->sub_action_record_pc = 1u;
	cycles(140);
	return rng_taps;
}

/* Installs the answer's record (phase 4's): from the character's table (the pointers at 0x24EBB4, Akuma's
   as 0x10) the part for the request answered (ai_request_current), a random one of its 0x20 record numbers
   (action_record4_select_byte), that record, its first byte and its pc at 1, or past the header at 2 when
   the record's second byte has bit 0 (ai_record4_header_flag). 'rng_taps' cleared, its low word the random taps, as
   rng leaves them (the original's D1). 'script_record' the record installed (the original's A0). */
void ai::answer_record_install(uint32_t &rng_taps, uint32_t &script_record)
{
	player->ai_script_running = 0u;
	uint16_t character = player->character;
	cycles((player->char_akuma == 0u) ? 66 : 64);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	uint32_t record = DATA32(0x24EBB4u + (uint16_t)((uint32_t)character << 2));
	record += (int16_t)mem_read16(record + (uint16_t)(player->ai_request_current * 2u));
	cycles(92);
	rng_taps = 0;
	bool random_zero = false;
	const uint32_t random = rng(rng_taps, random_zero) & 0x1Fu;
	const uint16_t select = mem_read8(record + random);
	player->action_record4_select_byte = (uint8_t)select;
	record = record + 0x20u + (int16_t)mem_read16(record + 0x20u + (uint16_t)(select * 2u));
	player->action_record4_ptr = record;
	player->action_record4_byte = mem_read8(record);
	player->action_record4_pc = 1u;
	player->ai_record4_header_flag = 0u;
	const uint8_t header = mem_read8(record + 1u);
	cycles((header & 1u) == 0u ? 172 : 170);
	if ((header & 1u) != 0u)
	{
		player->ai_record4_header_flag = 1u;
		player->action_record4_pc = 2u;
		cycles(32);
	}
	cycles(16);
	script_record = record;
}

/* Installs the threat's record (phase 3's): from the character's table (the pointers at 0x24EB70, Akuma's
   as 0x10) the part for the threat's rank (ai_decision_rank), its second half of 0x40 bytes in regions 6
   and 8; unless decision_rank_probe says no, its next 0x20 bytes when the life is at most a random one of
   the 0x10 words at 0x07E556. A random one of the 0x20 record numbers there (action_record3_select_byte),
   that record, its first byte and its pc at 1, or past the header at 2 when the record's second byte has
   bit 0 (ai_record3_header_flag). 'record_offset' low word: the record's offset (the original's D1). 'part_left' what was left of the
   part (the original's D2). 'script_record' the record installed (the original's A0). */
void ai::threat_record_install(uint32_t &record_offset, uint32_t &part_left, uint32_t &script_record)
{
	player->ai_script_running = 0u;
	uint16_t character = player->character;
	cycles((player->char_akuma == 0u) ? 66 : 64);
	if (player->char_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	uint32_t record = mem_read32(DATA32(0x24EB70u + (uint16_t)((uint32_t)character << 2)) + (uint16_t)((uint32_t)player->ai_decision_rank << 2));
	uint32_t rest = 0x80u;
	cycles((region == 6u) ? 110 : 108);
	if (region == 6u)
	{
		rest = 0x40u;
		record += 0x40u;
		cycles(20);
	}
	else
	{
		cycles((region != 8u) ? 26 : 24);
		if (region == 8u)
		{
			rest = 0x40u;
			record += 0x40u;
			cycles(20);
		}
	}
	cycles(18);
	const bool rank_off = decision_rank_probe();
	cycles(rank_off ? 10 : 8);
	uint32_t ignored = 0;
	bool random_zero = false;
	if (!rank_off)
	{
		cycles(18);
		const uint32_t random = rng(ignored, random_zero) & 0xFu;
		const uint16_t threshold = ai_threat_record_install_data[random];
		const uint16_t life = player->life;
		cycles((threshold < life) ? 44 : 42);
		if (life <= threshold)
		{
			rest -= 0x20u;
			record += 0x20u;
			cycles(24);
		}
	}
	cycles(18);
	const uint32_t random = rng(ignored, random_zero) & 0x1Fu;
	const uint16_t select = mem_read8(record + random);
	player->action_record3_select_byte = (uint8_t)select;
	record += rest;
	const uint16_t offset = mem_read16(record + (uint8_t)(select * 2u));
	record += (int16_t)offset;
	player->action_record3_ptr = record;
	player->action_record3_byte = mem_read8(record);
	player->action_record3_pc = 1u;
	player->ai_record3_header_flag = 0u;
	const uint8_t header = mem_read8(record + 1u);
	cycles((header & 1u) == 0u ? 172 : 170);
	if ((header & 1u) != 0u)
	{
		player->ai_record3_header_flag = 1u;
		player->action_record3_pc = 2u;
		cycles(32);
	}
	cycles(16);
	set_low_word(record_offset, offset);
	part_left = rest;
	script_record = record;
}

/* The phase's record and pc (the pairs of player offsets at 0x07E582, by ai_script_phase): A0 the record,
   A1 its pc's address, D0 the pc. 'script_pc' the record's pc (the original's D0). 'script_record' the phase's
   record (the original's A0). 'pc_addr' the address of the record's pc (the original's A1). */
void ai::script_slot_lookup(uint32_t &script_pc, uint32_t &script_record, uint32_t &pc_addr)
{
	const uint32_t slot = (uint16_t)(player->ai_script_phase * 2u);
	const uint16_t record_field = ai_script_slot_lookup_data[slot / 2u];
	const uint16_t pc_field = ai_script_slot_lookup_data_2[slot / 2u];
	script_record = mem_read32(address_of(player) + (int16_t)record_field);
	pc_addr = address_of(player) + (int16_t)pc_field;
	const uint32_t pc = mem_read16(pc_addr);
	cycles(102);
	script_pc = pc;
}

/* Fetches the phase's record's next byte (D0) and moves its pc on (script_slot_lookup's A0 and A1). 'fetched_byte'
   the byte fetched (the original's D0). 'script_record' the phase's record (the original's A0). 'pc_addr' the
   address of the record's pc (the original's A1). */
void ai::script_fetch_byte(uint32_t &fetched_byte, uint32_t &script_record, uint32_t &pc_addr)
{
	uint32_t pc = 0;
	cycles(18);
	script_slot_lookup(pc, script_record, pc_addr);
	set_low_byte(pc, mem_read8(script_record + (int16_t)pc));
	const uint32_t byte = pc & 0xFFu;
	mem_write16(pc_addr, mem_read16(pc_addr) + 1u);
	cycles(50);
	fetched_byte = byte;
}

/* The script's next entry, each time a phase starts: clears the pending, wall jump and throw flags; when
   the AI level changed since the scripts were installed, installs them again for it (script_restart)
   first. 'jump_word' the jump table word the commands dispatch on and leave (the original's D1). Hands back the
   record pointer the script fetches leave (the original's A0). */
uint32_t ai::script_reinstall(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_script_pending = 0u;
	player->ai_wall_jump = 0u;
	player->throw_state_b = 0u;
	const uint16_t install_level = player->script_install_level;
	const uint16_t ai_level = player->ai_level;
	cycles((install_level == ai_level) ? 82 : 80);
	if (install_level == ai_level)
		return script_next(jump_word, second_word, test_y, test_span);
	player->script_install_level = player->ai_level;
	player->ai_phase2_flagged = 0u;
	cycles(36);
	return script_restart(jump_word, second_word, test_y, test_span);
}

/* Installs both records again (script_install_both) and fetches the script's next entry. 'jump_word' the random taps
   the install leaves, then the commands' jump table word (the original's D1). Hands back the record pointer the
   script fetches leave (the original's A0). */
uint32_t ai::script_restart(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_script_running = 0u;
	cycles(34);
	jump_word = script_install_both(jump_word);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Fetches the script's next entry: a byte with bit 7 is a command (script_command_dispatch); any other is
   the entry's script byte, fetched with its opcode and the operands it takes (script_entry_fetch). 'jump_word' the
   jump table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the
   script fetches leave (the original's A0). */
uint32_t ai::script_next(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t byte = 0, ignored = 0;
	script_fetch_byte(byte, work_pointer, ignored);
	cycles((int8_t)byte < 0 ? 14 : 16);
	if ((int8_t)byte < 0)
	{
		script_command_dispatch((uint16_t)byte, jump_word, second_word, test_y, test_span, work_pointer);
		return work_pointer;
	}
	script_entry_fetch(byte, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Takes the entry's script byte (ai_script_byte) and fetches its opcode and the operands it takes: the
   end script_next and command 0x90 share (the original has it in each). 'jump_word' the jump table word the commands
   dispatch on and leave (the original's D1). 'work_pointer' the record the fetches leave (the original's A0). */
void ai::script_entry_fetch(uint32_t byte, uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	player->ai_script_byte = byte;
	const int16_t script_byte = (int16_t)(int8_t)byte;
	set_low_word(jump_word, ai_script_next_table[script_byte / 2]);
	cycles(44);
	switch (script_byte)
	{
	case SCRIPT_GATED:
		work_pointer = script_fetch_gated();
		return;
	case SCRIPT_STEP:
	case SCRIPT_COMMIT:
		work_pointer = script_fetch(0u);
		return;
	case SCRIPT_WALK:
	case SCRIPT_KICK_ATTACK:
		work_pointer = script_fetch(1u);
		return;
	case SCRIPT_OPCODES:
		work_pointer = script_fetch(2u);
		return;
	case SCRIPT_JUMP_ATTACK:
		work_pointer = script_fetch(3u);
		return;
	case SCRIPT_ATTACK:
		work_pointer = script_fetch_attack(jump_word, second_word, test_y, test_span);
		return;
	default:
		invalid_jump(ai_script_next_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Fetches the entry's opcode, and for the opcodes 0xC0..0xCF its operand. Hands back the record. */
uint32_t ai::script_fetch_gated(void)
{
	uint32_t record = 0, ignored = 0, byte = 0;
	cycles(18);
	script_fetch_byte(byte, record, ignored);
	player->script_opcode = byte;
	byte = byte & ~0xFu;
	cycles((byte != 0xC0u) ? 38 : 36);
	if (byte == 0xC0u)
	{
		cycles(18);
		script_fetch_byte(byte, record, ignored);
		player->script_operand2 = byte;
		cycles(12);
	}
	cycles(16);
	return record;
}

/* Fetches the entry's opcode and its operands (0 to 3: script_operand2..4). Hands back the record. The
   original has it four times, by the operands. */
uint32_t ai::script_fetch(uint8_t operands)
{
	uint32_t record = 0, ignored = 0, byte = 0;
	cycles(18);
	script_fetch_byte(byte, record, ignored);
	player->script_opcode = byte;
	if (operands >= 1u)
	{
		cycles(30);
		script_fetch_byte(byte, record, ignored);
		player->script_operand2 = byte;
	}
	if (operands >= 2u)
	{
		cycles(30);
		script_fetch_byte(byte, record, ignored);
		player->script_operand3 = byte;
	}
	if (operands >= 3u)
	{
		cycles(30);
		script_fetch_byte(byte, record, ignored);
		player->script_operand4 = byte;
	}
	cycles(28);
	return record;
}

/* Fetches the ground attack's opcode and operands; for a move (opcodes 0x50..0x5F) marks it allowed
   (ai_move_gated) when move_gate lets it, but with the meter not full (0x30) the entry is skipped and the
   next fetched. Hands back the record the fetches leave (the original's A0). 'gate_mask' the opcode's high nibble,
   then the move gate's mask (the original's D1). */
uint32_t ai::script_fetch_attack(uint32_t &gate_mask, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(18);
	const uint32_t record = script_fetch(3u);
	uint16_t opcode = player->script_opcode;
	set_low_byte(gate_mask, opcode);
	gate_mask = gate_mask & ~0xFu;
	cycles((uint8_t)gate_mask != 0x50u ? 42 : 40);
	if ((uint8_t)gate_mask != 0x50u)
	{
		player->ai_move_gated = 0u;
		cycles(32);
		return record;
	}
	opcode &= 0xFu;
	cycles(28);
	bool not_allowed = false;
	move_gate(opcode, gate_mask, second_word, not_allowed);
	cycles(not_allowed ? 10 : 8);
	if (not_allowed)
	{
		player->ai_move_gated = 0u;
		cycles(32);
		return record;
	}
	player->ai_move_gated = 1u;
	cycles((player->special_meter != 0x30u) ? 42 : 40);
	if (player->special_meter != 0x30u)
	{
		player->ai_move_gated = 0u;
		cycles(26);
		return script_next(gate_mask, second_word, test_y, test_span);
	}
	cycles(16);
	return record;
}

/* Runs the script's command (ai_script_byte, bit 7 set): its step by the table at 0x07E6CE, each command
   2 * (byte & 0x7F) into it. The commands the table's flag word marks (those that change the phase or the
   mode) end the record in phase 3 (ai_script_pending 0xFF) and in phase 4, there with answers blocked. 'jump_word'
   the jump table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the
   script fetches leave (the original's A0). */
void ai::script_command_dispatch(uint16_t ai_script_byte, uint32_t &jump_word, uint32_t &mask, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	const uint16_t command = (uint16_t)((ai_script_byte & 0x7Fu) * 2u);
	set_low_word(jump_word, ai_script_command_table[command / 2u]);
	const uint16_t flagged = ai_script_command_dispatch_data[command / 2u];
	cycles((flagged == 0u) ? 50 : 48);
	if (flagged != 0u)
	{
		cycles((player->ai_script_phase == PHASE_3) ? 26 : 24);
		if (player->ai_script_phase == PHASE_3)
		{
			player->ai_script_pending = 0xFFu;
			cycles(32);
			return;
		}
		cycles((player->ai_script_phase != PHASE_4) ? 26 : 24);
		if (player->ai_script_phase == PHASE_4)
		{
			player->ai_request_answered = 0u;
			player->ai_request_answer_blocked = 1u;
			cycles(42);
			player->ai_script_pending = 0xFFu;
			cycles(32);
			return;
		}
	}
	cycles(14);
	/* (The commands by their bytes; the "end" ones close the tests' blocks.) */
	switch (command)
	{
	case 0: /* 0x80 */
		work_pointer = cmd_record_pc_set(jump_word, mask, test_y, test_span);
		return;
	case 4: /* 0x82 */
		work_pointer = cmd_phase_2_enter(jump_word, mask, test_y, test_span);
		return;
	case 8: /* 0x84 */
		work_pointer = cmd_phase_leave(jump_word, mask, test_y, test_span);
		return;
	case 12: /* 0x86 */
		cmd_phase_random(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 16: /* 0x88 */
		work_pointer = cmd_throw_state_b_set(jump_word, mask, test_y, test_span);
		return;
	case 20: /* 0x8A */
		work_pointer = cmd_mode_1(jump_word, mask, test_y, test_span);
		return;
	case 24: /* 0x8C */
		work_pointer = cmd_mode_0(jump_word, mask, test_y, test_span);
		return;
	case 28: /* 0x8E */
		work_pointer = cmd_mode_2(jump_word, mask, test_y, test_span);
		return;
	case 32: /* 0x90 */
		work_pointer = cmd_wall_jump_entry(jump_word, mask, test_y, test_span);
		return;
	case 36: /* 0x92, its end 0x94 */
		cmd_if_opponent_dizzy(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 44: /* 0x96 */
		work_pointer = cmd_script_running_set(jump_word, mask, test_y, test_span);
		return;
	case 48: /* 0x98 */
		work_pointer = cmd_phase_2_random(jump_word, mask, test_y, test_span);
		return;
	case 52: /* 0x9A */
		work_pointer = cmd_phase_2_flagged(jump_word, mask, test_y, test_span);
		return;
	case 56: /* 0x9C */
		work_pointer = cmd_phase_2_flagged_random(jump_word, mask, test_y, test_span);
		return;
	case 60: /* 0x9E, its end 0xA0 */
		work_pointer = cmd_if_x_gap_below(jump_word, mask, test_y, test_span);
		return;
	case 68: /* 0xA2, its end 0xA4 */
		work_pointer = cmd_if_air_y_gap_below(jump_word, mask, test_y, test_span);
		return;
	case 76: /* 0xA6, its end 0xA8 */
		work_pointer = cmd_if_x_gap_above(jump_word, mask, test_y, test_span);
		return;
	case 84: /* 0xAA, its end 0xAC */
		work_pointer = cmd_if_air_y_gap_above(jump_word, mask, test_y, test_span);
		return;
	case 92: /* 0xAE, its else 0xB0 */
		cmd_compare(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 96: /* 0xB0, the else: on to the end 0xB2 */
		work_pointer = cmd_skip_to_end(jump_word, mask, test_y, test_span);
		return;
	case 104: /* 0xB4 */
		work_pointer = cmd_strike_block_timer_set(jump_word, mask, test_y, test_span);
		return;
	case 108: /* 0xB6, its end 0xB8 */
		work_pointer = cmd_if_opponent_192(jump_word, mask, test_y, test_span);
		return;
	case 116: /* 0xBA, its end 0xBC */
		work_pointer = cmd_if_x_and_y_gap(jump_word, mask, test_y, test_span);
		return;
	case 124: /* 0xBE */
		work_pointer = cmd_check_switch_set(jump_word, mask, test_y, test_span);
		return;
	case 128: /* 0xC0 */
		cmd_check_switches_set(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 132: /* 0xC2 */
		work_pointer = cmd_record_header_flag(jump_word, mask, test_y, test_span);
		return;
	case 136: /* 0xC4 */
		cmd_if_throw_possible(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 140: /* 0xC6 */
		work_pointer = cmd_if_throw_reachable(jump_word, mask, test_y, test_span);
		return;
	case 144: /* 0xC8 */
		cmd_attack_with_retry(jump_word, mask, test_y, test_span, work_pointer);
		return;
	case 148: /* 0xCA, its end 0xCC */
		work_pointer = cmd_if_meter_full(jump_word, mask, test_y, test_span);
		return;
	case 156: /* 0xCE, its end 0xD0 */
		work_pointer = cmd_if_y_gap_above(jump_word, mask, test_y, test_span);
		return;
	case 40: /* 0x94 */
	case 64: /* 0xA0 */
	case 72: /* 0xA4 */
	case 80: /* 0xA8 */
	case 88: /* 0xAC */
	case 100: /* 0xB2 */
	case 112: /* 0xB8 */
	case 120: /* 0xBC */
	case 152: /* 0xCC */
	case 160: /* 0xD0 */
		work_pointer = cmd_end(jump_word, mask, test_y, test_span);
		return;
	default:
		invalid_jump(ai_script_command_table_ADDRESS + (int16_t)jump_word);
	}
}

/* A test's false end (the original has it in each test): skips the script to the byte end (script_scan_to,
   D3's low byte end) and fetches the entry after it. 'jump_word' the jump table word the commands dispatch on and
   leave (the original's D1). 'second_word' low word: the scan's index it leaves (the original's D2). 'test_y' low
   byte: the end byte (the original's D3). 'work_pointer' the record pointer the script fetches leave (the original's
   A0). */
void ai::script_skip_to(uint8_t end, uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	set_low_byte(test_y, end);
	cycles(26);
	second_word = script_scan_to(second_word, (uint8_t)test_y);
	cycles(10);
	work_pointer = script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x80: re-arms the record at its first entry (the sub record's in a phase), then the next entry.
   'jump_word' the jump table word the commands dispatch on and leave (the original's D1). Hands back the record
   pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_record_pc_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 20);
	if (player->ai_script_phase != PHASE_1)
		player->sub_action_record_pc = 1u;
	else
		player->action_record_pc = 1u;
	cycles(26);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Enters phase 2 from its start, saving the checks' switches, with the script pending, and installs the
   scripts again (script_restart): the tail three commands share (the original has it in each). 'jump_word' the jump
   table word the commands dispatch on and leave (the original's D1). Hands back the record pointer the script
   fetches leave (the original's A0). */
uint32_t ai::phase_2_restart(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_script_phase = PHASE_2;
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	cycles(66);
	checks_save();
	player->ai_script_pending = 1u;
	cycles(26);
	return script_restart(jump_word, second_word, test_y, test_span);
}

/* Command 0x82: in phase 1 enters phase 2 (phase_2_restart); in a phase, puts the checks' switches back
   and installs the scripts again. 'jump_word' the jump table word the commands dispatch on and leave (the original's
   D1). Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_phase_2_enter(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase == PHASE_1) ? 22 : 20);
	if (player->ai_script_phase != PHASE_1)
	{
		cycles(18);
		checks_restore();
		cycles(10);
		return script_restart(jump_word, second_word, test_y, test_span);
	}
	return phase_2_restart(jump_word, second_word, test_y, test_span);
}

/* Command 0x84: in a phase, leaves it for phase 1 (the timer cleared and gated, the checks' switches back,
   the main record re-armed unless ai_phase2_flagged), with the script pending; in phase 1 re-arms the
   main record. Then the next entry. 'jump_word' the jump table word the commands dispatch on and leave (the
   original's D1). Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_phase_leave(uint32_t &jump_word, uint32_t &mask, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase == PHASE_1) ? 22 : 20);
	if (player->ai_script_phase == PHASE_1)
	{
		player->action_record_pc = 1u;
		cycles(26);
		return script_next(jump_word, mask, test_y, test_span);
	}
	player->ai_timer_ready = 0u;
	player->ai_timer_count = 0u;
	player->ai_timer_cooldown = 0u;
	player->ai_script_phase = PHASE_1;
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_script_pending = 1u;
	cycles((player->ai_phase2_flagged != 0u) ? 134 : 132);
	if (player->ai_phase2_flagged == 0u)
	{
		player->action_record_pc = 1u;
		cycles(16);
	}
	player->ai_phase2_flagged = 0u;
	cycles(34);
	phase_1_timer(jump_word, mask);
	cycles(18);
	checks_restore();
	cycles(10);
	return script_next(jump_word, mask, test_y, test_span);
}

/* Command 0x86: rolls the table at 0x242AD4: on a hit command 0x82 (enter phase 2), on a miss command 0x84
   (leave the phase). 'table_row' the table rolled (0x242AD4), then the record pointer the script fetches leave
   (the original's A0). */
void ai::cmd_phase_random(uint32_t &rng_taps, uint32_t &mask, uint32_t &test_y, uint32_t &test_span, uint32_t &table_row)
{
	table_row = 0x242AD4u;
	cycles(30);
	bool miss = false;
	strength_table_roll(rng_taps, mask, table_row, miss);
	cycles((!miss) ? 10 : 8);
	if (!miss)
	{
		table_row = cmd_phase_2_enter(rng_taps, mask, test_y, test_span);
		return;
	}
	cycles(10);
	table_row = cmd_phase_leave(rng_taps, mask, test_y, test_span);
}

/* Command 0x88: sets throw_state_b, then the next entry. 'jump_word' the jump table word the commands dispatch on
   and leave (the original's D1). Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_throw_state_b_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->throw_state_b = 1u;
	cycles(26);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x8A: AI mode 1, ai_cmd_mode the operand, then the next entry. 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_mode_1(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_mode = 1u;
	cycles(26);
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	player->ai_cmd_mode = operand;
	cycles(22);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x8C: AI mode 0, ai_cmd_mode the operand, then the next entry. 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_mode_0(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_mode = 0u;
	cycles(26);
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	player->ai_cmd_mode = operand;
	cycles(22);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x8E: AI mode 2, ai_cmd_mode the operand, then the next entry. 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_mode_2(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_mode = 2u;
	cycles(34);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	player->ai_cmd_mode = operand;
	cycles(22);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x90: the entry that follows at once (a command runs), a jumping attack (SCRIPT_JUMP_ATTACK)
   marked a wall jump (ai_wall_jump). 'jump_word' the jump table word the commands dispatch on and leave (the
   original's D1). 'second_word' the script byte or kind the commands leave (the original's D2). 'work_pointer' the
   record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_wall_jump_entry(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t byte = 0, ignored = 0;
	script_fetch_byte(byte, work_pointer, ignored);
	cycles((int8_t)byte < 0 ? 14 : 16);
	if ((int8_t)byte < 0)
	{
		script_command_dispatch((uint16_t)byte, jump_word, second_word, test_y, test_span, work_pointer);
		return work_pointer;
	}
	cycles((byte != SCRIPT_JUMP_ATTACK) ? 18 : 20);
	if (byte == SCRIPT_JUMP_ATTACK)
	{
		player->ai_wall_jump = 1u;
		cycles(26);
	}
	script_entry_fetch(byte, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0x92: goes on while the opponent is dizzy or about to be (dizzy_suppress_pending,
   dizzy_suppress_b_pending, dizzy_flag); otherwise skips to its end (0x94). 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script fetches leave
   (the original's A0). */
void ai::cmd_if_opponent_dizzy(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	const ram_ptr<struct player> player_2 = pointer_to((int16_t)player->opponent);
	cycles((player_2->dizzy_suppress_pending != 0u) ? 34 : 36);
	if (player_2->dizzy_suppress_pending == 0u)
	{
		cycles((player_2->dizzy_suppress_b_pending != 0u) ? 22 : 24);
		if (player_2->dizzy_suppress_b_pending == 0u)
		{
			cycles((player_2->dizzy_flag != 0u) ? 22 : 24);
			if (player_2->dizzy_flag == 0u)
				return script_skip_to(0x94u, jump_word, second_word, test_y, test_span, work_pointer);
		}
	}
	work_pointer = script_next(jump_word, second_word, test_y, test_span);
}

/* The end of a test's block (commands 0x94, 0xA0 ... 0xD0, ten copies in the original): nothing but the
   next entry. 'jump_word' the jump table word the commands dispatch on and leave (the original's D1). Hands back the
   record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_end(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(10);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x96: sets ai_script_running, then the next entry. 'jump_word' the jump table word the commands dispatch
   on and leave (the original's D1). Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_script_running_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_script_running = 1u;
	cycles(26);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0x98: in phase 1, on a hit of the table at 0x242AD4, enters phase 2 (phase_2_restart);
   otherwise the next entry. Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_phase_2_random(uint32_t &rng_taps, uint32_t &mask, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 24);
	if (player->ai_script_phase != PHASE_1)
		return script_next(rng_taps, mask, test_y, test_span);
	uint32_t table_row = 0x242AD4u;
	cycles(30);
	bool miss = false;
	strength_table_roll(rng_taps, mask, table_row, miss);
	cycles((!miss) ? 10 : 12);
	if (miss)
	{
		cycles(10);
		return script_next(rng_taps, mask, test_y, test_span);
	}
	return phase_2_restart(rng_taps, mask, test_y, test_span);
}

/* Command 0x9A: in phase 1 enters phase 2 flagged (phase_2_enter_flagged); otherwise the next entry. 'jump_word' the
   jump table word the commands dispatch on and leave (the original's D1). Hands back the record pointer the script
   fetches leave (the original's A0). */
uint32_t ai::cmd_phase_2_flagged(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 24);
	if (player->ai_script_phase != PHASE_1)
		return script_next(jump_word, second_word, test_y, test_span);
	return phase_2_enter_flagged(jump_word, second_word, test_y, test_span);
}

/* Enters phase 2 with ai_phase2_flagged set (the main record not re-armed when it ends). 'jump_word' the jump table
   word the commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches
   leave (the original's A0). */
uint32_t ai::phase_2_enter_flagged(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	player->ai_phase2_flagged = 1u;
	cycles(26);
	return phase_2_restart(jump_word, second_word, test_y, test_span);
}

/* Command 0x9C: in phase 1, on a hit of the table at 0x242AD4, enters phase 2 flagged; otherwise the next
   entry. Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_phase_2_flagged_random(uint32_t &rng_taps, uint32_t &mask, uint32_t &test_y, uint32_t &test_span)
{
	cycles((player->ai_script_phase != PHASE_1) ? 22 : 24);
	if (player->ai_script_phase != PHASE_1)
		return script_next(rng_taps, mask, test_y, test_span);
	uint32_t table_row = 0x242AD4u;
	cycles(30);
	bool miss = false;
	strength_table_roll(rng_taps, mask, table_row, miss);
	cycles((!miss) ? 10 : 8);
	if (!miss)
		return phase_2_enter_flagged(rng_taps, mask, test_y, test_span);
	cycles(10);
	return script_next(rng_taps, mask, test_y, test_span);
}

/* Command 0x9E: goes on while the x gap is under the operand; otherwise skips to its end (0xA0). 'gap_word' low
   word: the x gap, then the commands' jump table word (the original's D1). 'work_pointer' the record pointer the
   script fetches leave (the original's A0). */
uint32_t ai::cmd_if_x_gap_below(uint32_t &gap_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t limit = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(limit, ignored, ignored_2);
	set_low_word(gap_word, player->x_gap);
	cycles((uint16_t)gap_word < limit ? 34 : 36);
	if ((uint16_t)gap_word < limit)
		return script_next(gap_word, second_word, test_y, test_span);
	script_skip_to(0xA0u, gap_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xA2: goes on while the opponent is in the air (its byte 0x181) coming down (opponent_y_dir
   negative) with the y gap under the operand; otherwise skips to its end (0xA4). 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_if_air_y_gap_below(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t limit = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(limit, ignored, ignored_2);
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 42 : 40);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir >= 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir < 0)
		{
			const uint16_t y_gap = player->y_gap;
			cycles((y_gap < limit) ? 22 : 24);
			if (y_gap < limit)
				return script_next(jump_word, second_word, test_y, test_span);
		}
	}
	script_skip_to(0xA4u, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xA6: goes on while the x gap is over the operand; otherwise skips to its end (0xA8). 'jump_word' the jump
   table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script
   fetches leave (the original's A0). */
uint32_t ai::cmd_if_x_gap_above(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t limit = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(limit, ignored, ignored_2);
	const uint16_t x_gap = player->x_gap;
	cycles((limit < x_gap) ? 30 : 32);
	if (limit < x_gap)
		return script_next(jump_word, second_word, test_y, test_span);
	script_skip_to(0xA8u, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xAA: goes on while the opponent is in the air (its byte 0x181) going up (opponent_y_dir not
   negative) with the y gap over the operand; otherwise skips to its end (0xAC). 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_if_air_y_gap_above(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t limit = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(limit, ignored, ignored_2);
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 42 : 40);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir < 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir >= 0)
		{
			const uint16_t y_gap = player->y_gap;
			cycles((limit < y_gap) ? 22 : 24);
			if (limit < y_gap)
				return script_next(jump_word, second_word, test_y, test_span);
		}
	}
	script_skip_to(0xACu, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xAE: a comparison by its kind (the first operand, the table at 0x07E968) against its operand
   (two for kind 8, the first in D4): goes on when it holds, otherwise skips to its else (0xB0). D2's
   low word the kind, as the original leaves it. 'compare_word' the comparison's jump table word and value, then the
   commands' jump table word (the original's D1). 'second_word' low word: the comparison's kind (the original's D2).
   'test_span' low word: the first operand for kind 8 (the original's D4). 'work_pointer' the record pointer the
   script fetches leave (the original's A0). */
void ai::cmd_compare(uint32_t &compare_word, uint32_t &second_word, uint32_t &cleared, uint32_t &test_span, uint32_t &work_pointer)
{
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	uint32_t kind = second_word;
	set_low_word(kind, operand);
	cycles(22);
	script_fetch_byte(operand, ignored, ignored_2);
	cycles((uint16_t)kind != 8u ? 18 : 16);
	if ((uint16_t)kind == 8u)
	{
		set_low_word(test_span, operand);
		cycles(22);
		script_fetch_byte(operand, ignored, ignored_2);
	}
	set_low_word(compare_word, ai_cmd_compare_table[(uint16_t)kind / 2u]);
	cycles(36);
	bool fails = false;
	switch ((uint16_t)kind)
	{
	case 0:
		cmp_distance_below((uint16_t)operand, compare_word, kind, cleared, fails);
		break;
	case 2:
		fails = cmp_x_gap_above((uint16_t)operand);
		break;
	case 4:
		fails = cmp_air_y_gap_below((uint16_t)operand);
		break;
	case 6:
		fails = cmp_air_y_gap_above((uint16_t)operand);
		break;
	case 8:
		cmp_distance_or_air_y_gap(operand, compare_word, kind, cleared, test_span, fails);
		break;
	case 10:
		cmp_away_from_point(kind, fails);
		break;
	case 12:
		fails = cmp_opponent_no_vuln_boxes();
		break;
	case 14:
		fails = cmp_meter_full();
		break;
	case 16:
		fails = cmp_stance_clear();
		break;
	case 18:
		compare_word = cmp_random(fails);
		break;
	default:
		invalid_jump(ai_cmd_compare_table_ADDRESS + (int16_t)compare_word);
	}
	cycles((!fails) ? 10 : 12);
	second_word = kind;
	if (!fails)
	{
		work_pointer = script_next(compare_word, second_word, cleared, test_span);
		return;
	}
	script_skip_to(0xB0u, compare_word, second_word, cleared, test_span, work_pointer);
}

/* Comparison 0: holds (p_zero false) while the distance (cmp_distance_read) is under the operand. 'limit' the
   comparison's operand, the distance's limit (the original's D0). 'distance_word' low word: the distance compared
   (the original's D1). 'gap_flag' 0, or all ones with no projectile, as the gates leave it (the original's D2).
   'cleared' 0 once the projectile gap was read (the original's D3). */
void ai::cmp_distance_below(uint16_t limit, uint32_t &distance_word, uint32_t &gap_flag, uint32_t &cleared, bool &p_zero)
{
	cycles(18);
	cmp_distance_read(distance_word, gap_flag, cleared);
	const bool holds = (uint16_t)distance_word < limit;
	cycles(holds ? 14 : 16);
	cycles(20);
	p_zero = !holds;
}

/* Whether the comparisons' distance is the x gap alone: p_zero true (D2 0) outside phase 3; in phase 3
   decision_rank_gate's answer (true with the rank off). 'decision_rank' the decision's rank,
   in phase 3 (the original's D1). 'gap_flag' 0 outside phase 3 (the original's D2). */
void ai::projectile_gap_gate(uint32_t &decision_rank, uint32_t &gap_flag, bool &p_zero)
{
	cycles((player->ai_script_phase != PHASE_3) ? 26 : 24);
	if (player->ai_script_phase != PHASE_3)
	{
		p_zero = true;
		gap_flag = 0u;
		cycles(20);
	}
	else
	{
		cycles(10);
		decision_rank = decision_rank_gate(p_zero);
	}
}

/* The distance the comparisons take (D1's low word): the x gap; in phase 3, when the threat's rank lets
   it (projectile_gap_gate) and the opponent has a projectile out, the gap to it where that is the smaller.
   'distance_word' low word: the distance compared (the original's D1). 'gap_flag' 0, or all ones with no projectile,
   as the gates leave it (the original's D2). 'cleared' 0 once the projectile gap was read (the original's D3). */
void ai::cmp_distance_read(uint32_t &distance_word, uint32_t &gap_flag, uint32_t &cleared)
{
	const auto x_gap = [&] {
		set_low_word(distance_word, player->x_gap);
		cycles(28);
	};
	cycles(18);
	bool x_gap_only = false;
	projectile_gap_gate(distance_word, gap_flag, x_gap_only);
	cycles(x_gap_only ? 10 : 8);
	if (x_gap_only)
		return x_gap();
	cycles(18);
	bool none = false;
	opponent_projectile_gap(distance_word, gap_flag, cleared, none);
	cycles(none ? 10 : 8);
	if (none)
		return x_gap();
	const uint16_t gap = player->x_gap;
	cycles((gap < (uint16_t)distance_word) ? 22 : 20);
	if (gap < (uint16_t)distance_word)
		return x_gap();
	cycles(16);
}

/* The x distance to the opponent's projectile (the word at its +0x1D4) in D1's low word; p_negative true
   (D2 0xFFFFFFFF) when it has none, D2 0 when it has one. D3 0. 'distance_word' low word: the distance compared (the
   original's D1). 'gap_flag' all ones with no projectile, 0 with one (the original's D2). 'cleared' 0 (the
   original's D3). */
void ai::opponent_projectile_gap(uint32_t &distance_word, uint32_t &gap_flag, uint32_t &cleared, bool &p_negative)
{
	cleared = 0u;
	const uint16_t projectile = mem_read16((int16_t)player->opponent + 0x1D4u);
	uint16_t distance = projectile;
	bool none = false;
	cycles((projectile == 0u) ? 38 : 36);
	if (projectile == 0u)
	{
		none = true;
		gap_flag = 0xFFFFFFFFu;
		cycles(20);
	}
	else
	{
		const uint16_t gap = mem_read16((int16_t)projectile + 6u) - player->pos_x;
		distance = gap;
		cycles((int16_t)gap >= 0 ? 38 : 36);
		if ((int16_t)gap < 0)
		{
			distance = (uint16_t)(0u - distance);
			cycles(4);
		}
		gap_flag = 0u;
		cycles(20);
	}
	set_low_word(distance_word, distance);
	p_negative = none;
}

/* Comparison 2: holds (false) while the x gap is over the operand. */
bool ai::cmp_x_gap_above(uint16_t x_gap)
{
	const bool holds = x_gap < player->x_gap;
	cycles(holds ? 22 : 20);
	cycles(20);
	return !holds;
}

/* Comparison 4: holds (false) while the opponent is in the air (its byte 0x181) coming down with the y gap
   under the operand. */
bool ai::cmp_air_y_gap_below(uint16_t y_gap)
{
	bool fails = true;
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 34 : 32);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir >= 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir < 0)
		{
			const uint16_t gap = player->y_gap;
			cycles((gap < y_gap) ? 22 : 20);
			if (gap < y_gap)
				fails = false;
		}
	}
	cycles(20);
	return fails;
}

/* Comparison 6: holds (false) while the opponent is in the air (its byte 0x181) going up with the y gap
   over the operand. */
bool ai::cmp_air_y_gap_above(uint16_t y_gap)
{
	bool fails = true;
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 34 : 32);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir < 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir >= 0)
		{
			const uint16_t gap = player->y_gap;
			cycles((y_gap < gap) ? 22 : 24);
			if (y_gap < gap)
				fails = false;
		}
	}
	cycles(20);
	return fails;
}

/* Comparison 8: holds (p_zero false) while the distance (cmp_distance_read) is under the first operand (in
   D4 on entry), or else as comparison 4 with the second operand (d0). D4 swapped with d0 for the
   reading and back, as the original does. 'second_operand' the second operand, the height gap's limit (the
   original's D0). 'distance_word' low word: the distance compared (the original's D1). 'test_span' the x limit (the
   first operand), as it is left (the original's D4). */
void ai::cmp_distance_or_air_y_gap(uint32_t second_operand, uint32_t &distance_word, uint32_t &gap_flag, uint32_t &cleared, uint32_t &test_span, bool &p_zero)
{
	const uint32_t x_limit = test_span;
	test_span = second_operand;
	cycles(24);
	cmp_distance_read(distance_word, gap_flag, cleared);
	cycles((uint16_t)distance_word < (uint16_t)x_limit ? 14 : 16);
	if ((uint16_t)distance_word < (uint16_t)x_limit)
	{
		cycles(20);
		p_zero = false;
		return;
	}
	const uint16_t y_limit = (uint16_t)test_span;
	test_span = x_limit;
	bool fails = true;
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 40 : 38);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir >= 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir < 0)
		{
			const uint16_t gap = player->y_gap;
			cycles((gap < y_limit) ? 22 : 24);
			if (gap < y_limit)
				fails = false;
		}
	}
	cycles(20);
	p_zero = fails;
}

/* Comparison 10: sets the point by the opponent (approach_point) and holds (p_zero false) while the
   player is still away from it (aim_away_test). */
void ai::cmp_away_from_point(uint32_t &latched_facing, bool &p_zero)
{
	cycles(18);
	uint32_t ignored = 0;
	approach_point(player, latched_facing, ignored);
	cycles(18);
	const bool away = aim_away_test();
	cycles((!away) ? 10 : 12);
	cycles(20);
	p_zero = !away;
}

/* Comparison 12: holds (false) while the opponent's animation frame has none of the boxes at its record's
   bytes 8, 9 and 0xA (vuln_box0..2). */
bool ai::cmp_opponent_no_vuln_boxes(void)
{
	bool fails = true;
	const uint32_t record = mem_read32((int16_t)player->opponent + 0x1Au);
	const uint8_t box_0 = mem_read8(record + 8u);
	cycles((box_0 != 0u) ? 50 : 52);
	if (box_0 == 0u)
	{
		const uint8_t box_1 = mem_read8(record + 9u);
		cycles((box_1 != 0u) ? 22 : 24);
		if (box_1 == 0u)
		{
			const uint8_t box_2 = mem_read8(record + 0xAu);
			cycles((box_2 != 0u) ? 22 : 24);
			if (box_2 == 0u)
				fails = false;
		}
	}
	cycles(20);
	return fails;
}

/* Comparison 14: holds (false) with the special meter full (0x30). */
bool ai::cmp_meter_full(void)
{
	const bool fails = player->special_meter != 0x30u;
	cycles(fails ? 26 : 24);
	cycles(20);
	return fails;
}

/* Comparison 16: holds (false) while the player's animation frame's stance byte (its record's byte 0x12)
   is clear. */
bool ai::cmp_stance_clear(void)
{
	const bool fails = ANIM_RECORD(player->anim_ptr)->stance != 0u;
	cycles(fails ? 50 : 48);
	cycles(20);
	return fails;
}

/* Comparison 18: holds (p_zero false) on a random bit of the mask 0x4EAACD25. Hands back the mask (the original's
   D1). */
uint32_t ai::cmp_random(bool &p_zero)
{
	cycles(18);
	uint32_t ignored = 0;
	bool zero = false;
	const uint32_t random = rng(ignored, zero);
	const bool fails = (0x4EAACD25u & shl32(1u, (int)(random & 0x1Fu))) == 0u;
	cycles(fails ? 36 : 34);
	cycles(20);
	p_zero = fails;
	return 0x4EAACD25u;
}

/* Command 0xB0, the else of a comparison that held: skips to its end (0xB2). 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). 'second_word' the script byte or kind the commands leave (the
   original's D2). 'test_y' the scan's end byte or test values the commands leave (the original's D3). 'work_pointer'
   the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_skip_to_end(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	script_skip_to(0xB2u, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xB4: strike_block_timer is the operand, then the next entry. 'jump_word' the jump table word the commands
   dispatch on and leave (the original's D1). Hands back the record pointer the script fetches leave (the
   original's A0). */
uint32_t ai::cmd_strike_block_timer_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	player->strike_block_timer = operand;
	cycles(22);
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0xB6: goes on while the opponent's byte 0x192 is set; otherwise skips to its end (0xB8). 'jump_word' the
   jump table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the
   script fetches leave (the original's A0). */
uint32_t ai::cmd_if_opponent_192(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	const uint8_t flag = mem_read8((int16_t)player->opponent + 0x192u);
	cycles((flag != 0u) ? 34 : 36);
	if (flag != 0u)
		return script_next(jump_word, second_word, test_y, test_span);
	script_skip_to(0xB8u, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xBA: goes on while the x gap is under the first operand (D4), or else as command 0xA2 with
   the second; otherwise skips to its end (0xBC). 'gap_word' low word: the x gap, then the commands' jump table word
   (the original's D1). 'test_span' low word: the x gap's limit (the first operand) (the original's D4).
   'work_pointer' the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_if_x_and_y_gap(uint32_t &gap_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	set_low_word(test_span, operand);
	cycles(22);
	uint32_t y_limit = 0;
	script_fetch_byte(y_limit, ignored, ignored_2);
	set_low_word(gap_word, player->x_gap);
	cycles((uint16_t)gap_word < (uint16_t)test_span ? 34 : 36);
	if ((uint16_t)gap_word < (uint16_t)test_span)
		return script_next(gap_word, second_word, test_y, test_span);
	const uint8_t airborne = mem_read8((int16_t)player->opponent + 0x181u);
	cycles((airborne == 0u) ? 42 : 40);
	if (airborne != 0u)
	{
		cycles((int8_t)player->opponent_y_dir >= 0 ? 22 : 20);
		if ((int8_t)player->opponent_y_dir < 0)
		{
			const uint16_t y_gap = player->y_gap;
			cycles((y_gap < y_limit) ? 22 : 24);
			if (y_gap < y_limit)
				return script_next(gap_word, second_word, test_y, test_span);
		}
	}
	script_skip_to(0xBCu, gap_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xBE: the switch of the check the first operand's low nibble picks (player+0x170 + n) is the
   second operand; switched off, its taken timer (player+0x241 + n) is cleared. 'jump_word' the jump table word the
   commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches leave
   (the original's A0). */
uint32_t ai::cmd_check_switch_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	operand = operand & 0xFu;
	const uint32_t on = address_of(player) + 0x170u + operand;
	const uint32_t taken = address_of(player) + 0x241u + operand;
	cycles(66);
	script_fetch_byte(operand, ignored, ignored_2);
	mem_write8(on, operand);
	cycles((operand != 0u) ? 18 : 20);
	if (operand == 0u)
	{
		mem_write8(taken, 0u);
		cycles(22);
	}
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0xC0: the switches of the first checks (player+0x170..) are the operand's low bits, a check
   switched off losing its taken timer (player+0x241..). The loop runs five times for the nibble's four
   bits, so the fifth check is always switched off, as in the original. 'jump_word' the last check's switch, then the
   commands' jump table word (the original's D1). 'second_word' low word: the loop's count as it ends (the original's
   D2). 'test_y' low byte: the last taken timer (the original's D3). 'work_pointer' the record pointer the script
   fetches leave (the original's A0). */
void ai::cmd_check_switches_set(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	uint32_t count = second_word;
	uint32_t taken_timer = test_y;
	cycles(18);
	uint32_t bits = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(bits, ignored, ignored_2);
	bits = bits & 0xFu;
	uint32_t on = address_of(player) + 0x170u;
	uint32_t taken = address_of(player) + 0x241u;
	set_low_word(count, 4u);
	cycles(32);
	uint32_t switched = 0;
	uint16_t left = 0;
	do
	{
		switched = 0u;
		set_low_byte(taken_timer, mem_read8(taken));
		mem_write8(taken, 0u);
		const bool bit = bits & 1u;
		bits = bits >> 1;
		cycles((!bit) ? 42 : 40);
		if (bit)
		{
			mem_write8(taken, taken_timer);
			switched = 1u;
			cycles(12);
		}
		mem_write8(on, switched);
		taken++;
		left = count - 1u;
		set_low_word(count, left);
		on++;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	cycles(10);
	jump_word = switched;
	second_word = count;
	test_y = taken_timer;
	work_pointer = script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0xC2: the running record's header flag (phase 3's or phase 4's) is the operand. 'jump_word' the jump table
   word the commands dispatch on and leave (the original's D1). Hands back the record pointer the script fetches
   leave (the original's A0). */
uint32_t ai::cmd_record_header_flag(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(18);
	uint32_t operand = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(operand, ignored, ignored_2);
	cycles((player->ai_script_phase == PHASE_3) ? 26 : 24);
	if (player->ai_script_phase == PHASE_3)
	{
		player->ai_record3_header_flag = operand;
		cycles(22);
	}
	else
	{
		cycles((player->ai_script_phase == PHASE_4) ? 26 : 24);
		if (player->ai_script_phase == PHASE_4)
		{
			player->ai_record4_header_flag = operand;
			cycles(22);
		}
		else
			cycles(10);
	}
	return script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0xC4: goes on when the throw the operand is can be made (throw_possible); otherwise skips the
   five bytes after it. 'work_pointer' the record pointer the script fetches leave (the original's A0). */
void ai::cmd_if_throw_possible(uint32_t &throw_box, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	cycles(18);
	uint32_t throw_id = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(throw_id, ignored, ignored_2);
	cycles(18);
	bool refused = false;
	throw_possible((uint8_t)throw_id, throw_box, test_y, test_span, refused);
	cycles((!refused) ? 10 : 12);
	if (refused)
	{
		uint32_t skipped = 0;
		for (int i = 0; i < 5; i++)
		{
			cycles(18);
			script_fetch_byte(skipped, ignored, ignored_2);
		}
		cycles(10);
	}
	work_pointer = script_next(throw_box, second_word, test_y, test_span);
}

/* Command 0xC6: goes on when the throw the operands say can be made (throw_reachable with the first, the
   second's byte left to be fetched again: the pc goes back 2, onto it); otherwise skips the entry after it
   (three bytes for a kicking attack, five for any other). 'throw_box' low byte: the throw's operand, then its box or
   index (the original's D1). 'second_word' low byte: the entry kind, then the next script byte (the original's D2).
   Hands back the record pointer the script fetches leave (the original's A0). */
uint32_t ai::cmd_if_throw_reachable(uint32_t &throw_box, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	cycles(18);
	uint32_t byte = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(byte, ignored, ignored_2);
	set_low_byte(second_word, byte);
	cycles(22);
	uint32_t pc = 0;
	script_fetch_byte(byte, ignored, pc);
	set_low_byte(throw_box, byte);
	mem_write16(pc, mem_read16(pc) - 1u);
	mem_write16(pc, mem_read16(pc) - 1u);
	cycles(54);
	bool refused = false;
	throw_reachable((uint8_t)second_word, throw_box, test_y, test_span, refused);
	cycles((!refused) ? 10 : 12);
	if (!refused)
		return script_next(throw_box, second_word, test_y, test_span);
	cycles(18);
	script_fetch_byte(byte, ignored, ignored_2);
	set_low_byte(second_word, byte);
	uint32_t skipped = 0;
	cycles(22);
	script_fetch_byte(skipped, ignored, ignored_2);
	cycles(18);
	script_fetch_byte(skipped, ignored, ignored_2);
	cycles((uint8_t)second_word == SCRIPT_KICK_ATTACK ? 18 : 20);
	if ((uint8_t)second_word == SCRIPT_KICK_ATTACK)
		return script_next(throw_box, second_word, test_y, test_span);
	cycles(18);
	script_fetch_byte(skipped, ignored, ignored_2);
	cycles(18);
	script_fetch_byte(skipped, ignored, ignored_2);
	cycles(10);
	return script_next(throw_box, second_word, test_y, test_span);
}

/* Command 0xC8: reads the ground attack that follows (SCRIPT_ATTACK, or SCRIPT_KICK_ATTACK) as the entry
   (its byte, opcode and operands), and when another ground attack with a move (opcodes 0x50..0x5F) follows
   it, saves that one (saved_script_*) as the retry (ai_retry_flags' low byte 1) and stops there. Otherwise
   (no attack, a throw, a projectile 0x40.., a 0xC0 opcode, a move, or no second attack) the pc goes back
   over what it read past the entry and the next entry is fetched. 'jump_word'
   the second attack's opcode high nibble, else the commands' jump table word (the original's D1). 'second_word' low
   byte: the second attack's script byte (the original's D2). 'work_pointer' the record pointer the script fetches
   leave (the original's A0). */
void ai::cmd_attack_with_retry(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span, uint32_t &work_pointer)
{
	uint32_t pc = 0, ignored = 0, ignored_2 = 0, byte = 0;
	const auto back = [&](uint16_t bytes) { mem_write16(pc, mem_read16(pc) - bytes); };
	/* The second attack saved for the retry (the original has it twice). */
	const auto save_retry = [&](uint32_t saved_opcode) {
		player->saved_script_byte = second_word;
		player->saved_script_opcode = saved_opcode;
		cycles(42);
		script_fetch_byte(byte, ignored, ignored_2);
		player->saved_script_operand2 = byte;
		cycles(30);
		script_fetch_byte(byte, ignored, ignored_2);
		player->saved_script_operand3 = byte;
		cycles(30);
		script_fetch_byte(byte, work_pointer, ignored_2);
		player->saved_script_operand4 = byte;
		set_low_byte(player->ai_retry_flags, 1u);
		cycles(44);
	};

	cycles(18);
	uint32_t script_byte = 0;
	script_fetch_byte(script_byte, ignored, pc);
	cycles((script_byte == SCRIPT_ATTACK) ? 18 : 16);
	if (script_byte == SCRIPT_ATTACK)
	{
		player->ai_script_byte = script_byte;
		cycles(30);
		uint32_t opcode = 0;
		script_fetch_byte(opcode, ignored, pc);
		player->script_opcode = opcode;
		cycles((int8_t)opcode < 0 ? 26 : 24);
		if ((int8_t)opcode >= 0)
		{
			opcode = opcode & ~0xFu;
			cycles((opcode == 0xC0u) ? 26 : 24);
			if (opcode != 0xC0u)
			{
				cycles((opcode == 0x50u) ? 18 : 16);
				if (opcode != 0x50u)
				{
					cycles((opcode == 0x40u) ? 18 : 16);
					if (opcode == 0x40u)
					{
						back(1u);
						cycles(12);
						back(1u);
						cycles(22);
						work_pointer = script_next(jump_word, second_word, test_y, test_span);
						return;
					}
					cycles(18);
					script_fetch_byte(byte, ignored, ignored_2);
					player->script_operand2 = byte;
					cycles(30);
					script_fetch_byte(byte, ignored, ignored_2);
					player->script_operand3 = byte;
					cycles(30);
					script_fetch_byte(byte, ignored, ignored_2);
					player->script_operand4 = byte;
					cycles(30);
					script_fetch_byte(byte, ignored, pc);
					cycles((byte != SCRIPT_ATTACK) ? 18 : 16);
					if (byte == SCRIPT_ATTACK)
					{
						set_low_byte(second_word, byte);
						cycles(22);
						uint32_t saved_opcode = 0;
						script_fetch_byte(saved_opcode, ignored, pc);
						set_low_byte(jump_word, saved_opcode);
						jump_word = jump_word & ~0xFu;
						cycles((uint8_t)jump_word != 0x50u ? 30 : 28);
						if ((uint8_t)jump_word == 0x50u)
							return save_retry(saved_opcode);
						back(1u);
						cycles(12);
					}
					back(1u);
					cycles(12);
					back(1u);
					cycles(12);
					back(2u);
					cycles(12);
				}
			}
		}
	}
	else
	{
		cycles((script_byte != SCRIPT_KICK_ATTACK) ? 18 : 20);
		if (script_byte != SCRIPT_KICK_ATTACK)
		{
			back(1u);
			cycles(22);
			work_pointer = script_next(jump_word, second_word, test_y, test_span);
			return;
		}
		player->ai_script_byte = script_byte;
		cycles(30);
		uint32_t opcode = 0;
		script_fetch_byte(opcode, ignored, pc);
		player->script_opcode = opcode;
		cycles((int8_t)opcode < 0 ? 26 : 28);
		if ((int8_t)opcode >= 0)
		{
			opcode = opcode & ~0xFu;
			cycles((opcode == 0xC0u) ? 26 : 28);
			if (opcode != 0xC0u)
			{
				cycles((opcode == 0x40u) ? 18 : 20);
				if (opcode == 0x40u)
				{
					back(1u);
					cycles(12);
					back(1u);
					cycles(22);
					work_pointer = script_next(jump_word, second_word, test_y, test_span);
					return;
				}
				cycles(18);
				script_fetch_byte(byte, ignored, ignored_2);
				player->script_operand2 = byte;
				cycles(30);
				script_fetch_byte(byte, ignored, pc);
				cycles((byte != SCRIPT_ATTACK) ? 18 : 20);
				if (byte != SCRIPT_ATTACK)
				{
					back(2u);
					cycles(12);
					back(1u);
					cycles(12);
					back(1u);
					cycles(22);
					work_pointer = script_next(jump_word, second_word, test_y, test_span);
					return;
				}
				set_low_byte(second_word, byte);
				cycles(22);
				uint32_t saved_opcode = 0;
				script_fetch_byte(saved_opcode, ignored, pc);
				set_low_byte(jump_word, saved_opcode);
				jump_word = jump_word & ~0xFu;
				cycles((uint8_t)jump_word != 0x50u ? 30 : 32);
				if ((uint8_t)jump_word != 0x50u)
				{
					back(1u);
					cycles(12);
					back(2u);
					cycles(12);
					back(1u);
					cycles(12);
					back(1u);
					cycles(22);
					work_pointer = script_next(jump_word, second_word, test_y, test_span);
					return;
				}
				cycles(10);
				return save_retry(saved_opcode);
			}
		}
	}
	back(1u);
	cycles(12);
	back(1u);
	cycles(22);
	work_pointer = script_next(jump_word, second_word, test_y, test_span);
}

/* Command 0xCA: goes on with the special meter full (0x30); otherwise skips to its end (0xCC). 'jump_word' the jump
   table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script
   fetches leave (the original's A0). */
uint32_t ai::cmd_if_meter_full(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles((player->special_meter == 0x30u) ? 26 : 28);
	if (player->special_meter == 0x30u)
		return script_next(jump_word, second_word, test_y, test_span);
	script_skip_to(0xCCu, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* Command 0xCE: goes on while the y gap is over the operand; otherwise skips to its end (0xD0). 'jump_word' the jump
   table word the commands dispatch on and leave (the original's D1). 'work_pointer' the record pointer the script
   fetches leave (the original's A0). */
uint32_t ai::cmd_if_y_gap_above(uint32_t &jump_word, uint32_t &second_word, uint32_t &test_y, uint32_t &test_span)
{
	uint32_t work_pointer = 0;
	cycles(18);
	uint32_t limit = 0, ignored = 0, ignored_2 = 0;
	script_fetch_byte(limit, ignored, ignored_2);
	const uint16_t y_gap = player->y_gap;
	cycles((limit < y_gap) ? 30 : 32);
	if (limit < y_gap)
		return script_next(jump_word, second_word, test_y, test_span);
	script_skip_to(0xD0u, jump_word, second_word, test_y, test_span, work_pointer);
	return work_pointer;
}

/* The scan's byte fetch: the byte at 'record' + index (D2's low word) into D0's low word, the index moved on.
   'record' the record scanned (the original's A0). 'fetched_byte' low word: the byte fetched (the original's D0).
   'scan_index' low word: the scan's index, moved on (the original's D2). */
void ai::script_scan_fetch_byte(uint32_t record, uint32_t &fetched_byte, uint32_t &scan_index)
{
	uint16_t index = (uint16_t)scan_index;
	const uint16_t byte = mem_read8(record + (int16_t)index);
	index++;
	cycles(42);
	set_low_word(fetched_byte, byte);
	set_low_word(scan_index, index);
}

/* Skips the phase's record up to the byte d3 (a test's end or else), stepping over each entry's and
   command's operands on the way (script_scan_byte), and sets the record's pc past it. Hands back D2, the
   index in its low word. 'end_byte' the byte the skip stops at (a test's end or else) (the original's D3). */
uint32_t ai::script_scan_to(uint32_t second_word, uint8_t end_byte)
{
	uint32_t scan_index = second_word;
	cycles(18);
	uint32_t record = 0, pc = 0, byte = 0;
	script_slot_lookup(byte, record, pc);
	set_low_word(scan_index, byte);
	cycles(4);
	for (;;)
	{
		cycles(18);
		script_scan_fetch_byte(record, byte, scan_index);
		cycles((uint8_t)byte == (uint8_t)end_byte ? 14 : 12);
		if ((uint8_t)byte == (uint8_t)end_byte)
			break;
		cycles(18);
		scan_index = script_scan_byte((uint8_t)byte, scan_index, record);
		cycles(10);
	}
	mem_write16(pc, scan_index);
	cycles(24);
	return scan_index;
}

/* Steps the scan over the operands of the entry or command d0 (the tables at 0x07EE08 and 0x07EE5A); in
   phases 3 and 4 command 0x80 has none. Hands back the index (D2). 'entry' the entry or command byte scanned (the
   original's D0). 'scan_index' low word: the scan's index (the original's D2). */
uint32_t ai::script_scan_byte(uint8_t entry, uint32_t scan_index, uint32_t record)
{
	cycles((player->ai_script_phase < PHASE_3) ? 26 : 24);
	if (player->ai_script_phase >= PHASE_3)
	{
		cycles((uint8_t)entry == 0x80u ? 18 : 20);
		if ((uint8_t)entry == 0x80u)
		{
			script_scan_phase_command();
			return scan_index;
		}
	}
	cycles((int8_t)entry < 0 ? 14 : 16);
	if ((int8_t)entry < 0)
	{
		const uint16_t offset = ai_script_scan_byte_table[(entry & 0x7Fu) / 2u];
		cycles(36);
		switch (entry & 0x7Fu)
		{
		case 10:
		case 12:
		case 14:
		case 30:
		case 34:
		case 38:
		case 42:
		case 52:
		case 64:
		case 66:
		case 68:
		case 78:
			return script_scan_skip(scan_index, 1u);
		case 58:
		case 62:
			return script_scan_skip(scan_index, 2u);
		case 46:
			return script_scan_skip_compare(scan_index, record);
		case 8:
		case 16:
		case 18:
		case 20:
		case 22:
		case 24:
		case 26:
		case 28:
		case 32:
		case 36:
		case 40:
		case 44:
		case 48:
		case 50:
		case 54:
		case 56:
		case 60:
		case 70:
		case 72:
		case 74:
		case 76:
		case 80:
			script_scan_no_operands();
			return scan_index;
		case 0:
		case 2:
		case 4:
		case 6:
			script_scan_phase_command();
			return scan_index;
		default:
			invalid_jump(ai_script_scan_byte_table_ADDRESS + (int16_t)offset);
		}
	}
	else
	{
		const int16_t script_byte = (int16_t)(int8_t)entry;
		const uint16_t offset = ai_script_scan_byte_table_2[script_byte / 2];
		cycles(32);
		switch (script_byte)
		{
		case SCRIPT_GATED:
			return script_scan_skip_operand(scan_index, record);
		case SCRIPT_STEP:
		case SCRIPT_COMMIT:
			return script_scan_skip(scan_index, 1u);
		case SCRIPT_WALK:
		case SCRIPT_KICK_ATTACK:
			return script_scan_skip(scan_index, 2u);
		case SCRIPT_OPCODES:
			return script_scan_skip(scan_index, 3u);
		case SCRIPT_JUMP_ATTACK:
		case SCRIPT_ATTACK:
			return script_scan_skip(scan_index, 4u);
		default:
			invalid_jump(ai_script_scan_byte_table_2_ADDRESS + (int16_t)offset);
		}
	}
	unreachable();
}

/* The scan over a gated entry: its opcode and, for the opcodes 0xC0..0xCF, its operand. 'scan_index' low word: the
   scan's index (the original's D2). 'record' the record scanned (the original's A0). */
uint32_t ai::script_scan_skip_operand(uint32_t scan_index, uint32_t record)
{
	uint32_t fetched_byte = 0;
	cycles(18);
	uint32_t opcode = 0;
	script_scan_fetch_byte(record, opcode, scan_index);
	opcode = opcode & 0xF0u;
	cycles((opcode != 0xC0u) ? 26 : 24);
	if (opcode != 0xC0u)
	{
		cycles(16);
		return scan_index;
	}
	cycles(10);
	script_scan_fetch_byte(record, fetched_byte, scan_index);
	return scan_index;
}

/* The scan over bytes bytes (1 to 4; the original has a routine for each). Its reads are from address 0 +
   the index, as the original's, and go unused. 'scan_index' low word: the scan's index (the original's D2). */
uint32_t ai::script_scan_skip(uint32_t scan_index, uint8_t bytes)
{
	uint32_t fetched_byte = 0;
	for (uint8_t i = 1u; i < bytes; i++)
	{
		cycles(18);
		script_scan_fetch_byte(0u, fetched_byte, scan_index);
	}
	cycles(10);
	script_scan_fetch_byte(0u, fetched_byte, scan_index);
	return scan_index;
}

/* The scan over a comparison's operands (one more for kind 8). 'scan_index' low word: the scan's index (the
   original's D2). 'record' the record scanned (the original's A0). */
uint32_t ai::script_scan_skip_compare(uint32_t scan_index, uint32_t record)
{
	uint32_t fetched_byte = 0;
	cycles(18);
	uint32_t kind = 0;
	script_scan_fetch_byte(record, kind, scan_index);
	cycles((uint8_t)kind != 8u ? 18 : 16);
	if ((uint8_t)kind == 8u)
	{
		cycles(18);
		script_scan_fetch_byte(record, fetched_byte, scan_index);
	}
	cycles(10);
	script_scan_fetch_byte(record, fetched_byte, scan_index);
	return scan_index;
}

/* Does nothing: the scan's entry for the commands without operands. */
void ai::script_scan_no_operands(void)
{
	cycles(16);
}

/* Does nothing: the scan's entry for the phase commands (and 0x80 in phases 3 and 4). */
void ai::script_scan_phase_command(void)
{
	cycles(28);
}

/* After a hit the CPU's attack landed (outside a jump and a special move), asks for a retry (ai_retry_flags'
   high byte 1). */
void ai::retry_flag_on_hit(void)
{
	cycles((player->human_controlled != 0u) ? 22 : 20);
	if (player->human_controlled == 0u)
	{
		cycles((player->action_mode == ACTION_JUMP) ? 26 : 24);
		if (player->action_mode != ACTION_JUMP)
		{
			cycles((player->cpu_move_mode != 0u) ? 22 : 20);
			if (player->cpu_move_mode == 0u)
			{
				player->ai_retry_flags = (player->ai_retry_flags & 0xFFu) | 0x100u;
				cycles(16);
			}
		}
	}
	cycles(16);
}
