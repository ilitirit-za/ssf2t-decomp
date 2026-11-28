/**
 *    Name:        players/mash.cpp
 *    Description: the throws' and holds' mash counters: a held player's counter, armed from a base and a random
 *                 amount, that mashing (a human) or a random rate by strength and character (the computer) drains
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The random amounts (0..0x1F bytes each) added to a mash counter's base when it is armed. */
constexpr uint32_t MASH_TIMER_RANDOM_TABLE = 0x52E6u;
constexpr uint32_t MASH_OPPONENT_RANDOM_TABLE = 0x52C6u;

/* Arms this (holding) player's own periodic timer: notes the damage class the hold deals, arms the counter
   from 'mash_counter' and a random amount (0x0052E6), and keeps its value to reload it from. Hands back in
   A4 this player's address and in the low word of p_pending_damage_class the D1 the random routine left.
   'self_address' set to the player address (the original's A4). */
uint32_t player_methods::mash_timer(uint8_t mash_counter, uint32_t &p_pending_damage_class)
{
	uint32_t self_address = 0;
	player->pending_damage_class = p_pending_damage_class;
	self_address = address_of(player);
	cycles(42);
	const uint32_t taps_word = mash_arm_body(mash_counter, p_pending_damage_class, MASH_TIMER_RANDOM_TABLE);
	player->mash_reload = player->mash_counter;
	cycles(36);
	set_low_word(p_pending_damage_class, taps_word);
	return self_address;
}

/* Arms the held opponent's counter from 'mash_counter' and a random amount (0x0052C6), and clears its being
   held flag. */
void player_methods::mash_arm_opponent(uint8_t mash_counter)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->being_held = 0u;
	cycles(36);
	player_methods(opponent).mash_arm_body(mash_counter, 0u, MASH_OPPONENT_RANDOM_TABLE);
}

/* Sets this player's mash counter to 'base' (sign-extended) plus a random byte of 'random_table'; hands back
   the D1 the random routine leaves ('rng_taps' going in). */
uint32_t player_methods::mash_arm_body(uint8_t base, uint32_t rng_taps, uint32_t random_table)
{
	player->mash_counter = (int8_t)base;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	player->mash_counter += (int8_t)mem_read8(random_table + (random & 0x1Fu));
	cycles(58);
	return rng_taps;
}

/* One frame of the held opponent's mash: p_player is set to player_2's opponent, whose counter drops by its
   rate this frame. Hands back zero set while the counter has not run out (stays >= 0); clear once it has, or
   at once (the counter untouched) when the round has a winner. 'rng_taps' random call taps word (the original's D1).
   'chance_bits' mash chance bits by strength level (the original's D2). 'rate' mash rate taken off the counter (the
   original's D3). 'rate_table' mash chance table address, out (the original's A0). */
void mash_tick_opponent(ram_ptr<struct player> player_2, uint32_t &rng_taps, uint32_t &chance_bits, uint32_t &rate, uint32_t &rate_table, ram_ref<struct player> p_player, bool &p_zero)
{
	p_player = pointer_to((int16_t)player_2->opponent);
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 34 : 32);
	if (winner != 0u)
	{
		cycles(20);
		p_zero = false;
		return;
	}
	cycles(18);
	rate = player_methods(p_player).mash_rate_opponent(player_2, rng_taps, chance_bits, rate_table);
	const uint16_t left = p_player->mash_counter - rate;
	p_player->mash_counter = left;
	cycles((int16_t)left >= 0 ? 26 : 24);
	cycles(20);
	p_zero = (int16_t)left >= 0;
}

/* One frame of this (holding) player's own timer: the counter drops by the rate (A4 is set to this
   player). Hands back zero set while it has not run out; once it has, it is reloaded and zero is clear. 'rng_taps'
   random call taps word (the original's D1). 'chance_bits' mash chance bits by strength level (the original's D2).
   'rate' mash rate taken off the counter (the original's D3). 'rate_table' mash chance table address, out (the
   original's A0). 'self_address' set to the player address (the original's A4). */
void player_methods::mash_tick_self(uint32_t &rng_taps, uint32_t &chance_bits, uint32_t &rate, uint32_t &rate_table, uint32_t &self_address, bool &p_zero)
{
	self_address = address_of(player);
	cycles(22);
	rate = mash_rate_self(player, rng_taps, chance_bits, rate_table);
	const uint16_t left = player->mash_counter - rate;
	player->mash_counter = left;
	cycles((int16_t)left >= 0 ? 26 : 24);
	if ((int16_t)left >= 0)
	{
		cycles(20);
		p_zero = true;
		return;
	}
	player->mash_counter = player->mash_reload;
	cycles(40);
	p_zero = false;
}

/* How fast this (held) player mashes out of a hold, in D3: a human's own mashing; for the computer, while
   it is held, a random chance from its strength's bits (0x2454F4) of a per-character rate (0x0053B8, Akuma's
   at 0x10, his flag read from player_2), else 0. 'rng_taps' random call taps word (the original's D1). 'chance_bits'
   mash chance bits by strength level (the original's D2). 'rate' mash rate, out (the original's D3). 'rate_table'
   mash chance table address, out (the original's A0). */
uint32_t player_methods::mash_rate_opponent(ram_ptr<struct player> player_2, uint32_t &rng_taps, uint32_t &chance_bits, uint32_t &rate_table)
{
	uint32_t rate = 0;
	const uint8_t human = player->human_controlled;
	cycles((human == 0u) ? 22 : 20);
	if (human != 0u)
	{
		cycles(10);
		mash_human_rate(rng_taps, chance_bits, rate);
		return rate;
	}
	const uint8_t held = player->being_held;
	cycles((held == 0u) ? 26 : 24);
	if (held != 0u)
	{
		rate_table = mash_rate_opponent_strength_level_data_ADDRESS;
		chance_bits = TABLE32(mash_rate_opponent_strength_level_data, (uint32_t)(int16_t)((uint32_t)player->strength_level << 2));
		cycles(70);
		bool zero = false;
		const uint32_t random = rng(rng_taps, zero);
		const uint32_t chance_bit = shl32(1u, (int)(random & 0x1Fu));
		cycles((chance_bits & chance_bit) == 0u ? 24 : 22);
		if ((chance_bits & chance_bit) != 0u)
		{
			uint16_t character = player->character;
			const uint8_t akuma = player_2->char_akuma;
			cycles((akuma == 0u) ? 38 : 36);
			if (akuma != 0u)
			{
				character = 0x10u;
				cycles(8);
			}
			rate = mash_rate_opponent_data[character];
			cycles(14);
		}
	}
	cycles(16);
	return rate;
}

/* The same for the holding side's own timer, read from player_2: the computer's chance from 0x245574 and its
   rate from 0x0053FE (Akuma's at 0x10). 'rng_taps' random call taps word (the original's D1). 'chance_bits' mash
   chance bits by strength level (the original's D2). 'rate' mash rate, out (the original's D3). 'rate_table' mash
   chance table address, out (the original's A0). */
uint32_t player_methods::mash_rate_self(ram_ptr<struct player> player_2, uint32_t &rng_taps, uint32_t &chance_bits, uint32_t &rate_table)
{
	uint32_t rate = 0;
	const uint8_t human = player_2->human_controlled;
	cycles((human == 0u) ? 22 : 24);
	if (human != 0u)
	{
		mash_human_rate(rng_taps, chance_bits, rate);
		return rate;
	}
	chance_bits = TABLE32(mash_rate_self_strength_level_data, (uint32_t)(int16_t)((uint32_t)player_2->strength_level << 2));
	cycles(74);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t chance_bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((chance_bits & chance_bit) == 0u ? 24 : 22);
	if ((chance_bits & chance_bit) != 0u)
	{
		uint16_t character = player_2->character;
		const uint8_t akuma = player_2->char_akuma;
		cycles((akuma == 0u) ? 38 : 36);
		if (akuma != 0u)
		{
			character = 0x10u;
			cycles(8);
		}
		rate = mash_rate_self_data[character];
		cycles(14);
	}
	cycles(16);
	rate_table = mash_rate_self_strength_level_data_ADDRESS;
	return rate;
}

/* A human's mashing this frame, in D3: 3 for pushing the stick from neutral, plus 1 for pressing any
   button. Hands back in D1 whether the stick was neutral last frame and in D2's low word the buttons
   pressed. 'was_neutral' 1 when the stick was neutral last frame (the original's D1). 'buttons_word' low word: the
   buttons pressed (the original's D2). 'rate' this frame's mashing (the original's D3). */
void player_methods::mash_human_rate(uint32_t &was_neutral, uint32_t &buttons_word, uint32_t &rate)
{
	rate = 0u;
	was_neutral = 0u;
	const bool stick_was_neutral = (player->prev_input & 0xFu) == 0u;
	cycles(!stick_was_neutral ? 38 : 36);
	if (stick_was_neutral)
	{
		was_neutral = 1u;
		cycles(4);
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input;
	cycles((was_neutral == 0u) ? 46 : 44);
	if (was_neutral != 0u)
	{
		const bool stick_pushed = (pressed & 0xFu) != 0u;
		cycles(!stick_pushed ? 18 : 16);
		if (stick_pushed)
		{
			rate = 3u;
			cycles(8);
		}
	}
	const uint16_t buttons = pressed & 0x770u;
	cycles((buttons == 0u) ? 18 : 16);
	if (buttons != 0u)
	{
		rate = (uint16_t)(rate + 1u);
		cycles(4);
	}
	cycles(16);
	set_low_word(buttons_word, buttons);
}
