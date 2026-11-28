/**
 *    Name:        scenes/difficulty.cpp
 *    Description: the computer's adaptive difficulty: its level (difficulty_level), the range the match
 *                 keeps it in, the strength it gives the computer, and the events that raise or lower it
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The full range and strength the demos, the ending fights and the locked difficulty use. */
static constexpr uint16_t FIXED_FLOOR = 0x69u, FIXED_CEILING = 0xFFu, FIXED_STRENGTH = 0x1Fu;

/* The match's difficulty: with the link on only the row of the setting (difficulty_row_ptr); the ending
   fights and the demos the fixed range; otherwise every 16th call drops the level, its floor and the
   computer's strength to 0 unless a random bit (0 to 31) is 13 or 23, then sets the range. 'scratch' the caller's
   D1, handed back as the range setting leaves it (the original's D1). */
uint32_t difficulty_auto_adjust(uint32_t scratch)
{
	uint32_t strength = 0, scratch_word = 0, strength_table = 0;
	scratch_word = scratch;
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 24);
	if (linked != 0u)
	{
		difficulty_row_ptr = 0x5902u + (int16_t)((uint32_t)difficulty_setting << 3);
		cycles(76);
		return scratch_word;
	}
	const uint8_t ending = ending_fight;
	cycles((ending != 0u) ? 22 : 20);
	if (ending != 0u)
	{
		difficulty_floor = FIXED_FLOOR;
		difficulty_ceiling = FIXED_CEILING;
		cpu_strength_level = FIXED_STRENGTH;
		cycles(64);
		return scratch_word;
	}
	const uint8_t demo = demo_input_mode;
	cycles((demo == 0u) ? 22 : 20);
	if (demo != 0u)
	{
		difficulty_floor = FIXED_FLOOR;
		difficulty_ceiling = FIXED_CEILING;
		cpu_strength_level = FIXED_STRENGTH;
		cycles(64);
		return scratch_word;
	}
	uint32_t ignored = 0, ignored_2 = 0;
	difficulty_roll_frames++;
	const uint8_t roll = difficulty_roll_frames & 0xFu;
	difficulty_roll_frames = roll;
	cycles((roll != 0u) ? 46 : 44);
	if (roll == 0u)
	{
		bool zero = false;
		uint32_t random = 0, ignored_3 = 0;
		cycles(18);
		random = rng(ignored_3, zero);
		scratch_word = 0x802000u;    /* (the bits kept: 13 and 23) */
		const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
		cycles((0x802000u & bit) != 0u ? 36 : 34);
		if ((0x802000u & bit) == 0u)
		{
			difficulty_level = 0u;
			difficulty_floor = 0u;
			cpu_strength_level = 0u;
			cycles(48);
			difficulty_range_set(strength, scratch_word, strength_table);
			return scratch_word;
		}
	}
	difficulty_range_set(strength, scratch_word, strength_table);
	return scratch_word;
}

/* Sets the computer's difficulty range for the match and keeps the level in it (nothing with the link on,
   in the demos or in the ending fights): the fixed range when the difficulty is locked or the Akuma gate
   says so; else the floor and ceiling from the table at 0x24DDF4 (0x24DFF4 in regions 2, 4, 6 and 8) by
   the setting and the ladder's progress, the level clamped to 0xFF and into the range, and the computer's
   strength from difficulty_range_set_data by the level. 'strength' handed to the Akuma gate, then back as the
   computer's strength where it sets the range (the original's D0). 'scratch' low word handed back as the ceiling
   where it clamps the level (the original's D1). 'strength_table' handed back as the strength table's address where
   it sets the range (the original's A0). */
void difficulty_range_set(uint32_t &strength, uint32_t &scratch, uint32_t &strength_table)
{
	uint16_t ceiling = (uint16_t)scratch;

	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 24);
	if (linked != 0u)
		cycles(16);
	else
	{
		const uint8_t demo = demo_input_mode;
		cycles((demo != 0u) ? 22 : 24);
		if (demo != 0u)
		{
			cycles(16);
			set_low_word(scratch, ceiling);
			return;
		}
		const uint8_t ending = ending_fight;
		cycles((ending != 0u) ? 22 : 24);
		if (ending != 0u)
		{
			cycles(16);
			set_low_word(scratch, ceiling);
			return;
		}
		const uint8_t locked = difficulty_locked;
		cycles((locked != 0u) ? 22 : 20);
		if (locked == 0u)
		{
			bool zero = false;
			cycles(18);
			strength = cpu_akuma_gate(zero);
			cycles(zero ? 10 : 8);
			if (zero)
			{
				difficulty_floor = FIXED_FLOOR;
				difficulty_ceiling = FIXED_CEILING;
				cpu_strength_level = FIXED_STRENGTH;
				cycles(64);
				set_low_word(scratch, ceiling);
				return;
			}
			/* the row: 0x40 bytes a setting, 4 a ladder step */
			uint32_t row_offset = difficulty_setting;
			row_offset = (uint16_t)(row_offset << 6);
			row_offset = (uint16_t)(row_offset + ladder_progress * 2u * 2u);
			uint32_t range_table = 0x24DDF4u;
			const uint16_t region_4 = region;
			cycles((region_4 == 4u) ? 92 : 90);
			if (region_4 == 4u)
			{
				range_table = 0x24DFF4u;
				cycles(12);
			}
			else
			{
				const uint16_t region_6 = region;
				cycles((region_6 == 6u) ? 26 : 24);
				if (region_6 == 6u)
				{
					range_table = 0x24DFF4u;
					cycles(12);
				}
				else
				{
					const uint16_t region_2 = region;
					cycles((region_2 == 2u) ? 26 : 24);
					if (region_2 == 2u)
					{
						range_table = 0x24DFF4u;
						cycles(12);
					}
					else
					{
						const uint16_t region_8 = region;
						cycles((region_8 != 8u) ? 26 : 24);
						if (region_8 == 8u)
						{
							range_table = 0x24DFF4u;
							cycles(12);
						}
					}
				}
			}
			const uint32_t floor_and_ceiling = DATA32(range_table + (int16_t)row_offset);
			difficulty_floor = (uint16_t)(floor_and_ceiling >> 16u);
			difficulty_ceiling = (uint16_t)floor_and_ceiling;
			uint32_t level = difficulty_level;
			cycles((level < 0x100u) ? 60 : 58);
			if (level >= 0x100u)
			{
				level = 0xFFu;
				difficulty_level = level;
				cycles(20);
			}
			const uint16_t floor = difficulty_floor;
			cycles((floor <= level) ? 26 : 24);
			if (level < floor)
			{
				level = floor;
				cycles(4);
			}
			ceiling = difficulty_ceiling;
			cycles((level < ceiling) ? 26 : 24);
			if (ceiling <= level)
			{
				level = ceiling;
				cycles(4);
			}
			difficulty_level = level;
			strength_table = difficulty_range_set_data_ADDRESS;
			strength = (level & ~0xFFu) | TABLE8(difficulty_range_set_data, (uint32_t)(int16_t)level);
			strength = (uint16_t)(int8_t)strength;
			cpu_strength_level = strength;
			cycles(50);
			cycles(16);
			set_low_word(scratch, ceiling);
			return;
		}
		difficulty_floor = FIXED_FLOOR;
		difficulty_ceiling = FIXED_CEILING;
		cpu_strength_level = FIXED_STRENGTH;
		cycles(64);
	}
	set_low_word(scratch, ceiling);
}

/* Outside two-player games and the link: every 0xF0 frames raises the difficulty by 3 (and sets its
   range); counts the human's new attack presses (attack_press_count, to 0xFFFF). 'scratch' the caller's D1, handed
   back as the range setting leaves it (the original's D1). */
uint32_t difficulty_time_step(uint32_t scratch)
{
	uint32_t strength = 0, scratch_word = 0, strength_table = 0;
	scratch_word = scratch;
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return scratch_word;
	}
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 24);
	if (linked != 0u)
	{
		cycles(16);
		return scratch_word;
	}
	difficulty_frames++;
	const uint16_t frames = difficulty_frames;
	cycles((frames < 0xF0u) ? 42 : 40);
	if (frames >= 0xF0u)
	{
		uint32_t ignored = 0, ignored_2 = 0;
		difficulty_frames = 0u;
		difficulty_level += 3u;
		cycles(50);
		difficulty_range_set(strength, scratch_word, strength_table);
	}
	uint16_t pressed = ~p1_input_prev & p1_input;
	const uint8_t p1_human = players[0]->human_controlled;
	cycles((p1_human != 0u) ? 50 : 48);
	if (p1_human == 0u)
	{
		pressed = ~p2_input_prev & p2_input;
		cycles(28);
	}
	const uint16_t attacks = pressed & 0x770u;
	cycles((attacks == 0u) ? 18 : 20);
	if (attacks == 0u)
	{
		cycles(16);
		return scratch_word;
	}
	uint16_t count = attack_press_count;
	const bool carry = (uint16_t)(count + 1u) < count;
	count++;
	cycles((!carry) ? 26 : 24);
	if (carry)
	{
		count = 0xFFFFu;
		cycles(8);
	}
	attack_press_count = count;
	cycles(28);
	return scratch_word;
}

/* Outside two-player games: raises the difficulty by difficulty_add_by_presses_data's amount for
   attack_press_count (4 past 0x3C) and sets its range. 'scratch' the caller's D1, unused (the amount is handed back)
   (the original's D1). */
uint32_t difficulty_add_by_presses(uint32_t scratch)
{
	uint32_t kept_scratch = 0;
	kept_scratch = scratch;
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return kept_scratch;
	}
	uint32_t amount = 4u;
	const uint16_t presses = attack_press_count;
	cycles((presses >= 0x3Du) ? 34 : 32);
	if (presses < 0x3Du)
	{
		amount = difficulty_add_by_presses_data[(int16_t)presses];
		cycles(14);
	}
	difficulty_level += amount;
	difficulty_add_presses = amount;
	cycles(38);
	uint32_t ignored = 0, ignored_2 = 0;
	difficulty_range_set(ignored, amount, ignored_2);
	return amount;
}

/* On a continue: lowers difficulty_level by continue_difficulty_ease_data's amount for the continues used
   (0x54 past 0x10), clamped at 0, sets the range and counts the continue. */
void continue_difficulty_ease(void)
{
	uint16_t amount = 0x54u;
	const uint16_t continues = continues_used;
	cycles((continues >= 0x10u) ? 34 : 32);
	if (continues < 0x10u)
	{
		amount = continue_difficulty_ease_data[(int16_t)continues];
		cycles(14);
	}
	const uint16_t level = difficulty_level - amount;
	difficulty_level = level;
	cycles((int16_t)level >= 0 ? 26 : 24);
	if ((int16_t)level < 0)
	{
		difficulty_level = 0u;
		cycles(16);
	}
	cycles(18);
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	difficulty_range_set(ignored, ignored_2, ignored_3);
	continues_used++;
	cycles(32);
}

/* Raises the difficulty by 8 every second call (and sets its range). */
void difficulty_escalate_half_rate(void)
{
	difficulty_half_rate++;
	const uint8_t calls = difficulty_half_rate;
	cycles((calls & 1u) == 0u ? 42 : 40);
	if ((calls & 1u) == 0u)
	{
		uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
		difficulty_level += 8u;
		cycles(26);
		difficulty_range_set(ignored, ignored_2, ignored_3);
		return;
	}
	cycles(16);
}

/* Outside two-player games: moves the difficulty by the round time left, the signed amount from the table
   at 0x005D18 by round_timer (when the human lost: taken away) or 0x005C78 (when the computer lost:
   added), and sets its range. A negative amount in the table divides by zero: the original's DIVU #0 (the
   zero-divide exception, exc_default). 'amount_word' handed back as the signed amount the round time moved the
   difficulty by (the original's D1). 'second_word' handed to the zero-divide exception only (the original's D2).
   'third' handed to the zero-divide exception only (the original's D3). 'fourth_word' handed to the zero-divide
   exception only (the original's D4). 'kept_pointer' handed to the zero-divide exception only (the original's A4). */
void difficulty_add_by_round_time(uint32_t &amount_word, uint32_t &second_word, uint32_t &third, uint32_t &fourth_word, uint32_t &kept_pointer)
{
	uint32_t strength = 0, strength_table = 0;
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
		cycles(16);
	else
	{
		uint8_t computer_lost = 0u;
		uint32_t amounts = 0x5D18u;
		const uint8_t loser_human = round_loser_human;
		cycles((loser_human != 0u) ? 34 : 32);
		if (loser_human == 0u)
		{
			computer_lost = 1u;
			amounts = 0x5C78u;
			cycles(12);
		}
		const uint8_t amount = DATA8(amounts + round_timer);
		amount_word = (amount_word & ~0xFFu) | amount;
		cycles((int8_t)amount < 0 ? 40 : 42);
		if ((int8_t)amount >= 0)
		{
			amount_word = (amount_word & ~0xFFFFu) | (uint16_t)(int8_t)amount_word;
			difficulty_add_round_time = amount_word;
			cycles((computer_lost == 0u) ? 30 : 28);
			if (computer_lost == 0u)
			{
				/* (the human lost: taken away, the record of it negated) */
				difficulty_level -= amount_word;
				set_low_word(amount_word, 0u - amount_word);
				difficulty_add_round_time = amount_word;
				cycles(42);
				difficulty_range_set(strength, amount_word, strength_table);
				return;
			}
			difficulty_level += amount_word;
			cycles(26);
			difficulty_range_set(strength, amount_word, strength_table);
			return;
		}
		cycles(divu_cycles(0u, 0u));
		amount_word = 0u;
		cycles(8);
		if (1u)
			exc_default(amount_word, second_word, third, fourth_word, kept_pointer);
		cycles(16);
	}
}

/* A throw's difficulty event: raises the difficulty by 2 and sets its range. 'scratch' the caller's D1, handed back
   as the range setting leaves it (the original's D1). */
uint32_t throw_difficulty_event(uint32_t scratch)
{
	uint32_t strength = 0, scratch_word = 0, strength_table = 0;
	scratch_word = scratch;
	uint32_t ignored = 0, ignored_2 = 0;

	difficulty_level += 2u;
	cycles(26);
	difficulty_range_set(strength, scratch_word, strength_table);
	return scratch_word;
}

/* A move's difficulty event (the characters' code calls it): outside two-player games raises the
   difficulty by one and sets its range. 'committed' the special move commit's value, kept by the difficulty range
   (the original's D0). 'scratch' low word: scratch the difficulty range leaves (the original's D1). 'strength_table'
   the strength table the difficulty range leaves (the original's A0). */
void difficulty_event(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table)
{
	uint32_t range_word = scratch;

	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return;
	}
	difficulty_level++;
	cycles(26);
	difficulty_range_set(committed, range_word, strength_table);
	set_low_word(scratch, range_word);
}

/* Outside two-player games: raises the difficulty by difficulty_add_by_count_8dd8_data's amount for
   difficulty_extra_count (0x20 past 8) and sets its range. 'scratch' the caller's D1, unused (the amount is handed
   back) (the original's D1). */
uint32_t difficulty_add_by_count_8dd8(uint32_t scratch)
{
	uint32_t kept_scratch = 0;
	kept_scratch = scratch;
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return kept_scratch;
	}
	const uint16_t count = difficulty_extra_count;
	uint32_t amount = 0x20u;
	cycles((count >= 9u) ? 34 : 32);
	if (count < 9u)
	{
		amount = difficulty_add_by_count_8dd8_data[(int16_t)count];
		cycles(14);
	}
	difficulty_add_count = amount;
	difficulty_level += amount;
	cycles(38);
	uint32_t ignored = 0, ignored_2 = 0;
	difficulty_range_set(ignored, amount, ignored_2);
	return amount;
}

/* Outside two-player games: lowers the difficulty by a random amount of difficulty_random_drop_data's
   32 and sets its range. */
void difficulty_random_drop(void)
{
	uint32_t strength = 0, rng_taps = 0, strength_table = 0;
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return;
	}
	bool zero = false;
	uint32_t random = 0; rng_taps = 0; uint32_t ignored = 0, ignored_2 = 0;
	cycles(18);
	random = rng(rng_taps, zero);
	const uint16_t amount = difficulty_random_drop_data[(random & 0x3Eu) / 2u];
	difficulty_level -= amount;
	difficulty_add_random_drop = 0u - amount;
	cycles(64);
	difficulty_range_set(strength, rng_taps, strength_table);
}

/* Outside two-player games: raises the difficulty by the computer's hit ratio, its hits landed times 100
   over the attacks started (0 to 0x3C percent: 0; to 0x50: 1; to 0x5A: 2; past it: 3), and sets its
   range. The quotient is counted by subtraction in a byte. 'hit_ratio' handed back as the hit ratio (the original's
   D1). 'divisor_word' low word handed back as the last divisor (the original's D2). */
void difficulty_add_by_hit_ratio(uint32_t &hit_ratio, uint32_t &divisor_word)
{
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return;
	}
	uint16_t hits = cpu_hits_landed;
	uint16_t divisor = (uint16_t)((uint32_t)hits << 5);
	hits = (uint16_t)(((uint32_t)hits << 2) + ((uint32_t)hits << 6) + divisor);    /* (times 100) */
	uint32_t ratio = 0u;
	cycles((hits == 0u) ? 90 : 88);
	if (hits != 0u)
	{
		const uint16_t attacks = attacks_started;
		divisor = attacks;
		cycles((attacks == 0u) ? 22 : 20);
		if (attacks != 0u)
		{
			for (;;)
			{
				const uint16_t rest = hits - divisor;
				hits = rest;
				cycles((int16_t)rest < 0 ? 14 : 12);
				if ((int16_t)rest < 0)
					break;
				ratio = (uint8_t)(ratio + 1u);
				cycles(14);
			}
		}
	}
	uint16_t amount = 0u;
	cycles((ratio <= 0x28u) ? 22 : 20);
	if (ratio > 0x28u)
	{
		amount = 0u;
		cycles((ratio <= 0x3Cu) ? 22 : 20);
		if (ratio > 0x3Cu)
		{
			amount = 1u;
			cycles((ratio <= 0x50u) ? 22 : 20);
			if (ratio > 0x50u)
			{
				amount = 2u;
				cycles((ratio <= 0x5Au) ? 22 : 20);
				if (ratio > 0x5Au)
				{
					amount = 3u;
					cycles(4);
				}
			}
		}
	}
	difficulty_add_hit_ratio = amount;
	difficulty_level += amount;
	cycles(38);
	uint32_t ignored = 0, ignored_2 = 0;
	difficulty_range_set(ignored, ratio, ignored_2);
	hit_ratio = ratio;
	divisor_word = (divisor_word & 0xFFFF0000u) | divisor;
}

/* Raises the difficulty level by one and sets its range, unless both players are human. */
void difficulty_level_raise(void)
{
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return;
	}
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	difficulty_level++;
	cycles(26);
	difficulty_range_set(ignored, ignored_2, ignored_3);
}
