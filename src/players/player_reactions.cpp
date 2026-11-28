/**
 *    Name:        players/player_reactions.cpp
 *    Description: blocks, reactions and dizziness: the block timer, the per-character reaction pair, the stun a
 *                 hit adds and the dizzy it can bring; Ryu's standing punch and kick by strength, and the turn
 *                 round to neutral the original keeps here
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The character index of the per-character tables that have Akuma's entry after Deejay's. */
constexpr uint16_t CHAR_INDEX_AKUMA = 0x10u;

/* Sets the player's block timer to 3 frames. */
void player_methods::player_block_timer_set(void)
{
	player->block_timer = 3u;
	cycles(32);
}

/* Loads the character's (Akuma's at 0x10) reaction pair into the player's two special cancel windows; a
   human playing an old character gets only the first, read by the character index undoubled. */
void player_methods::player_reaction_pair_load(void)
{
	uint16_t character = player->character;
	const uint8_t akuma = player->char_akuma;
	cycles((akuma == 0u) ? 38 : 36);
	if (akuma != 0u)
	{
		character = CHAR_INDEX_AKUMA;
		cycles(8);
	}
	const uint8_t human = player->human_controlled;
	cycles((human == 0u) ? 22 : 20);
	if (human != 0u)
	{
		const uint8_t old = player->char_old;
		cycles((old == 0u) ? 22 : 20);
		if (old != 0u)
		{
			player->special_cancel = player_reaction_pair_load_data[character];
			cycles(38);
			return;
		}
	}
	const uint16_t pair = (uint8_t)(character * 2u);
	player->special_cancel = player_reaction_pair_load_data[pair];
	player->special_cancel_b = player_reaction_pair_load_special_cancel_b[pair];
	cycles(64);
}

/* Adds one hit's stun to this player and dizzies them once it crosses the threshold. Nothing while the
   player is recovering or the hit did not land; at once dizzy if the dizzy flag is set already. The stun
   and timeout are by the attack's stun id (0x07EE68, id 0xB as 0x17 outside region 0), by the hit box's
   flag (8 for reactions 0x16 and 0x2C, else 0xC) or by the reaction (dizzy_accumulate_table at 0x07F0AE). */
void dizzy_accumulate(ram_ptr<struct player> player)
{
	const uint16_t recovering = player->recovery_dir;
	cycles((recovering == 0u) ? 22 : 20);
	if (recovering != 0u)
	{
		cycles(16);
		return;
	}
	dizzy_last_stun_points = player->stun_points;
	dizzy_accum = 0u;
	const uint8_t hit_landed = player->hit_landed;
	cycles((hit_landed != 0u) ? 58 : 56);
	if (hit_landed != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t dizzy = player->dizzy_flag;
	cycles((dizzy != 0u) ? 22 : 24);
	if (dizzy != 0u)
	{
		player_methods(player).dizzy_trigger();
		return;
	}
	const uint8_t stun_attack_id = player->stun_attack_id;
	cycles((stun_attack_id != 0u) ? 22 : 24);
	if (stun_attack_id != 0u)
	{
		uint16_t id = player->stun_attack_id;
		cycles((id != 0xBu) ? 34 : 32);
		if (id == 0xBu)
		{
			const uint16_t region_code = region;
			cycles((region_code == 0u) ? 22 : 20);
			if (region_code != 0u)
			{
				id = 0x17u;
				cycles(8);
			}
		}
		const uint32_t entry = 0x7EE68u + (uint16_t)((uint32_t)id << 2);
		dizzy_accum += DATA16(entry);
		player->dizzy_timeout += DATA16(entry + 2u);
		cycles(116);
		player_methods(player).dizzy_points_accumulate();
		return;
	}
	const uint8_t hit_box_flag = player->hit_box_flag;
	cycles((hit_box_flag != 0u) ? 22 : 24);
	if (hit_box_flag != 0u)
	{
		/* the original reads the reaction again for its second test; nothing writes it between them */
		const uint8_t reaction = player->hit_reaction;
		uint16_t stun = 8u;
		cycles((reaction == 0x16u) ? 26 : 24);
		if (reaction != 0x16u)
		{
			cycles((reaction == 0x2Cu) ? 26 : 24);
			if (reaction != 0x2Cu)
				stun = 0xCu;
		}
		dizzy_accum += stun;
		player->dizzy_timeout += 0x64u;
		cycles(50);
		player_methods(player).dizzy_points_accumulate();
		return;
	}
	const uint16_t hit_reaction = (uint16_t)(int8_t)player->hit_reaction;
	const uint16_t offset = dizzy_accumulate_table[(int16_t)hit_reaction / 2];
	cycles(44);
	switch (hit_reaction)
	{
	case 0: case 2: case 4: case 10: case 16: case 18: case 20: case 22: case 24: case 26: case 28: case 30:
	case 32: case 34: case 36: case 38: case 40: case 42: case 44: case 46: case 48: case 50: case 52: case 54:
	case 56: case 58: case 60: case 62: case 64: case 66: case 68: case 70: case 72: case 74:
		player_methods(player).dizzy_add_by_strength(dizzy_add_by_strength_a_data, dizzy_add_by_strength_a_data_2);
		return;
	case 6:
	case 8:
		/* no stun (the table's entry at 0x07F120 only returns) */
		cycles(16);
		return;
	case 12:
		player_methods(player).dizzy_add_by_strength(dizzy_add_by_strength_data, dizzy_add_by_strength_data_2);
		return;
	case 14:
		player_methods(player).dizzy_add_fixed();
		return;
	default:
		invalid_jump(dizzy_accumulate_table_ADDRESS + (int16_t)offset);
	}
}

/* Adds the hit's stun and timeout by its strength (the pairs of words at 0x07F114 for most reactions, at
   0x07F13C for reaction 0xC: the original has the two at their own addresses) and accumulates the stun. */
void player_methods::dizzy_add_by_strength(const uint16_t *stun_table, const uint16_t *timeout_table)
{
	const uint16_t offset = (uint16_t)((uint32_t)player->hit_strength << 2);
	dizzy_accum += stun_table[(int16_t)offset / 2];
	player->dizzy_timeout += timeout_table[(int16_t)offset / 2];
	cycles(92);
	dizzy_points_accumulate();
}

/* Adds 8 stun and 0x82 timeout and accumulates the stun. */
void player_methods::dizzy_add_fixed(void)
{
	dizzy_accum += 8u;
	player->dizzy_timeout += 0x82u;
	cycles(50);
	dizzy_points_accumulate();
}

/* Adds the stun (after its random jitter) to the player's stun points and, once they reach the threshold
   the dizzy index selects (0x07F1C6), steps the index (of 16, wrapping) and dizzies the player. */
void player_methods::dizzy_points_accumulate(void)
{
	cycles(18);
	dizzy_jitter_accum_p2();
	player->stun_points += dizzy_accum;
	const uint16_t threshold = TABLE16(stun_points_accumulate_data, player->dizzy_threshold_index);
	const uint16_t stun_points = player->stun_points;
	cycles((stun_points < threshold) ? 92 : 94);
	if (stun_points < threshold)
	{
		cycles(16);
		return;
	}
	player->dizzy_threshold_index += 2u;
	player->dizzy_threshold_index &= 0x1Eu;
	cycles(36);
	dizzy_trigger();
}

/* Makes the player dizzy: counts it, clears the stun and its timeout, and turns the hit's reaction into its
   dizzy form: 0x18 for 0x36, 0x2A, 0x30, 0x46 and 0x32; 0x1C for 0x44 and 0x3E; 0x3A and the dizzy forms
   (0x18, 0x1A, 0x1C, 0x1E, 0x0E, 0x22) stay; any other becomes 0x12. */
void player_methods::dizzy_trigger(void)
{
	player->dizzy_count++;
	player->dizzy_flag = 1u;
	player->dizzy_timeout = 0u;
	player->stun_points = 0u;
	/* the original reads the reaction again for each test; nothing writes it between them */
	const uint8_t reaction = player->hit_reaction;
	const auto is = [reaction](uint8_t value) {
		const bool match = reaction == value;
		cycles(match ? 26 : 24);
		return match;
	};
	cycles((reaction == 0x36u) ? 90 : 88);
	if (reaction == 0x36u || is(0x2Au) || is(0x30u))
	{
		player->hit_reaction = 0x18u;
		cycles(16);
		cycles(16);
		return;
	}
	if (is(0x3Au))
	{
		cycles(16);
		return;
	}
	if (is(0x46u))
	{
		player->hit_reaction = 0x18u;
		cycles(16);
		cycles(16);
		return;
	}
	/* a quirk (as decompiled): this test's charges are the other way round to the others' */
	cycles((reaction != 0x32u) ? 26 : 24);
	if (reaction == 0x32u)
	{
		player->hit_reaction = 0x18u;
		cycles(16);
		cycles(16);
		return;
	}
	if (is(0x44u) || is(0x3Eu))
	{
		player->hit_reaction = 0x1Cu;
		cycles(32);
		return;
	}
	if (!is(0x18u) && !is(0x1Au) && !is(0x1Cu) && !is(0x1Eu) && !is(0xEu) && !is(0x22u))
	{
		player->hit_reaction = 0x12u;
		cycles(16);
	}
	cycles(16);
}

/* The stun jitter of the first copy of the dizzy meter (0x004F1C; its amount is stun_increment): a random
   byte of 0x07F39A (a negative sum becomes 1), one of the 32 bytes of player_2's character's row of 0x07F3BA
   and one of this player's row of 0x07F5BA (a negative sum becomes 1). */
void player_methods::dizzy_jitter_accum_p1(ram_ptr<struct object> object, ram_ptr<struct player> player_2)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	uint32_t random = rng(ignored, zero);
	stun_increment += (int8_t)dizzy_jitter_accum_data[random & 0x1Fu];
	const uint16_t first = stun_increment;
	cycles((int16_t)first >= 0 ? 72 : 70);
	if ((int16_t)first < 0)
	{
		stun_increment = 1u;
		cycles(16);
	}
	const uint32_t attacker_row = 0x7F3BAu + (int16_t)((uint32_t)(int8_t)player_2->character << 5);
	cycles(70);
	random = rng(ignored, zero);
	const uint16_t second = stun_increment + (int8_t)DATA8(attacker_row + (random & 0x1Fu));
	stun_increment = second;
	cycles((int16_t)second >= 0 ? 52 : 50);
	if ((int16_t)second < 0)
	{
		/* a quirk (as decompiled): a negative sum here clears the object's active flag and sets its onscreen
		   flag where the others reset the amount to 1 */
		object->active = 0u;
		object->onscreen = 1u;
		cycles(12);
	}
	const uint32_t victim_row = 0x7F5BAu + (int16_t)((uint32_t)(int8_t)player->character << 5);
	cycles(70);
	random = rng(ignored, zero);
	const uint16_t third = stun_increment + (int8_t)DATA8(victim_row + (random & 0x1Fu));
	stun_increment = third;
	cycles((int16_t)third >= 0 ? 52 : 50);
	if ((int16_t)third < 0)
	{
		stun_increment = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The stun jitter of the second copy (0x07F06E; its amount is dizzy_accum): a random byte of 0x07F39A, and
   unless the player is shaking dizzy, one of the 32 bytes of the opponent's character's row of 0x07F3BA and
   one of this player's row of 0x07F5BA, a negative sum becoming 1 after each. */
void player_methods::dizzy_jitter_accum_p2(void)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	uint32_t random = rng(ignored, zero);
	dizzy_accum += (int8_t)dizzy_jitter_accum_data[random & 0x1Fu];
	const uint8_t shaking = player->dizzy_shake;
	cycles((shaking != 0u) ? 72 : 70);
	if (shaking != 0u)
	{
		cycles(16);
		return;
	}
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint32_t attacker_row = 0x7F3BAu + (int16_t)((uint32_t)(int8_t)opponent->character << 5);
	cycles(82);
	random = rng(ignored, zero);
	const uint16_t second = dizzy_accum + (int8_t)DATA8(attacker_row + (random & 0x1Fu));
	dizzy_accum = second;
	cycles((int16_t)second >= 0 ? 52 : 50);
	if ((int16_t)second < 0)
	{
		dizzy_accum = 1u;
		cycles(16);
	}
	const uint32_t victim_row = 0x7F5BAu + (int16_t)((uint32_t)(int8_t)player->character << 5);
	cycles(70);
	random = rng(ignored, zero);
	const uint16_t third = dizzy_accum + (int8_t)DATA8(victim_row + (random & 0x1Fu));
	dizzy_accum = third;
	cycles((int16_t)third >= 0 ? 52 : 50);
	if ((int16_t)third < 0)
	{
		dizzy_accum = 1u;
		cycles(16);
	}
	cycles(16);
}

/* Ryu's standing punch by its strength (the table at 0x0800A2, read by the animation select). 'sound_id' strength
   jump offset, then the sound word handed on (the original's D1). 'sound_pan' sound pan handed on (the original's
   D2). 'third' third sound word handed on (the original's D3). 'kept_pointer' pointer kept across the sound request
   (the original's A4). */
void ryu_stand_punch(uint8_t curr_input_facing, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t strength = player->action_anim_sel;

	set_low_word(sound_id, ryu_stand_punch_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ryu(player).action_anim_sel_ryu_a_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		ryu(player).action_anim_sel_ryu_a_medium(curr_input_facing, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		ryu(player).action_anim_sel_ryu_a_heavy(curr_input_facing, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(ryu_stand_punch_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Ryu's standing kick by its strength (the table at 0x08019A, read by the animation select). 'sound_id' strength
   jump offset, then the sound word handed on (the original's D1). 'sound_pan' sound pan handed on (the original's
   D2). 'third' third sound word handed on (the original's D3). 'kept_pointer' pointer kept across the sound request
   (the original's A4). */
void ryu_stand_kick(uint8_t curr_input_facing, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	const uint16_t strength = player->action_anim_sel;

	set_low_word(sound_id, ryu_stand_kick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ryu(player).action_anim_sel_ryu_b_light(sound_id, sound_pan, third, kept_pointer);
		return;
	case STRENGTH_MEDIUM:
		ryu(player).action_anim_sel_ryu_b_medium(curr_input_facing, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	case STRENGTH_HEAVY:
		ryu(player).action_anim_sel_ryu_b_heavy(curr_input_facing, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		return;
	default:
		invalid_jump(ryu_stand_kick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Advances the animation; at its end (a frame whose sign is set) turns the player round (the facing and its
   latch) and returns him to neutral. 'frame_word' frame slot / new facing, handed back (the original's D1). */
void player_flip_and_return_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	const uint16_t anim_frame = player->anim_frame;
	cycles((int16_t)anim_frame >= 0 ? 22 : 20);
	if ((int16_t)anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
	}
	else
	{
		set_low_byte(frame_word, player->facing);
		frame_word ^= 1u;
		player->facing = frame_word;
		player->facing_latch = frame_word;
		cycles(58);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, player);
	}
	p_player = player;
}
