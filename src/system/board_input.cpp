/**
 *    Name:        system/board_input.cpp
 *    Description: the coins: the coin switches' last four samples, the two coin slots' press and release,
 *                 the credits they give, the coin counters and the coin lockout pulse
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A coin slot's record (0xFF82AA for slot 1, 0xFF82B2 for slot 2), in the 68000's view: +0 whether a coin
 *    is going in, +2 the coins counted towards a credit (credit_adjust_a/_b), +4 the coins a credit costs,
 *    +5 the credits they give (coinage_1/_2), +6 the time a coin may take to pass, +7 the switch's last
 *    four samples (one a bit, the oldest the highest).
 */
#include "game.h"

/* A slot's last four samples when a coin starts going in (off, off, on, on) and when it has passed (on,
   on, off, off). */
static constexpr uint8_t COIN_SAMPLES_ENTERING = 0x3u;
static constexpr uint8_t COIN_SAMPLES_PASSED = 0xCu;

/* Gathers the last four samples of the panel's switches (panel_state, one byte a sample, the oldest the
   lowest) by switch: bit 0's into coin slot 1's record (unread_82b1), bit 1's into slot 2's (unread_82b9),
   bit 2's into input_mode, each the oldest sample in its highest bit. Returns the newest sample shifted
   down by 3 (D0). */
uint32_t input_transpose(uint32_t slot)
{
	bool extend = false;
	uint8_t slot_1 = 0, slot_2 = 0, switch_3 = 0;
	uint32_t sample = 0;

	sample = (uint8_t)panel_state;
	extend = sample & 1u;
	sample = sample >> 1;
	slot_1 = m68k_shift(M68K_ROXL, 0u, 1u, extend, 8);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_2 = m68k_shift(M68K_ROXL, 0u, 1u, extend, 8);
	extend = sample & 1u;
	switch_3 = m68k_shift(M68K_ROXL, 0u, 1u, extend, 8);
	sample = (uint8_t)(panel_state >> 8u);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_1 = m68k_shift(M68K_ROXL, slot_1, 1u, extend, 8);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_2 = m68k_shift(M68K_ROXL, slot_2, 1u, extend, 8);
	extend = sample & 1u;
	switch_3 = m68k_shift(M68K_ROXL, switch_3, 1u, extend, 8);
	sample = (uint8_t)(panel_state >> 16u);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_1 = m68k_shift(M68K_ROXL, slot_1, 1u, extend, 8);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_2 = m68k_shift(M68K_ROXL, slot_2, 1u, extend, 8);
	extend = sample & 1u;
	switch_3 = m68k_shift(M68K_ROXL, switch_3, 1u, extend, 8);
	sample = (uint8_t)(panel_state >> 24u);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_1 = m68k_shift(M68K_ROXL, slot_1, 1u, extend, 8);
	extend = sample & 1u;
	sample = sample >> 1;
	slot_2 = m68k_shift(M68K_ROXL, slot_2, 1u, extend, 8);
	extend = sample & 1u;
	sample = sample >> 1;
	unread_82b1 = slot_1;
	unread_82b9 = slot_2;
	input_mode = m68k_shift(M68K_ROXL, switch_3, 1u, extend, 8);
	cycles(308);
	return sample;
}

/* The coins' pass of the frame (not while booting or with the scene service off): the switches' samples,
   the coin lockout pulse, the two slots; and when the third switch has just come on (input_mode
   COIN_SAMPLES_ENTERING), a credit with no coin: the coin counter B (in the EEPROM
   without the add-on, the add-on's own with it), one more credit (9 at most), and a coin pulse (in the
   linked game with separate credits, one more of coin_pass_count too, 9 at most). Returns D1 as the
   counters leave it. 'slot_state' the coin slots' leftover long, handed back (the original's D1). */
uint32_t coin_pass(uint32_t slot_state)
{
	uint32_t credit_word = 0, slot_long = 0;
	slot_long = slot_state;
	const uint8_t booting = boot_pending;
	cycles((booting != 0u) ? 22 : 24);
	if (booting == 0u)
	{
		const uint8_t service_off = scene_service_off;
		cycles((service_off != 0u) ? 22 : 24);
		if (service_off == 0u)
		{
			uint32_t slot = 0xFFFF82AAu;
			cycles(26);
			credit_word = input_transpose(slot);
			const uint32_t lockout_bits = 0x2288u;
			cycles(26);
			credit_word = coin_lockout(credit_word, lockout_bits, slot);
			uint8_t slot_number = 0u;
			cycles(22);
			coin_slot(slot_number, slot, credit_word, slot_long);
			slot = 0xFFFF82B2u;
			slot_number = 1u;
			cycles(38);
			coin_slot(slot_number, slot, credit_word, slot_long);
			const uint8_t service = input_mode;
			cycles((service != COIN_SAMPLES_ENTERING) ? 26 : 24);
			if (service != COIN_SAMPLES_ENTERING)
			{
				cycles(16);
				return slot_long;
			}
			const uint8_t counters_on = rom_option_3;
			cycles((counters_on == 0u) ? 22 : 20);
			if (counters_on != 0u)
			{
				const uint8_t addon = addon_present;
				cycles((addon != 0u) ? 22 : 20);
				if (addon == 0u)
				{
					coin_count_b++;
					cycles(44);
					slot_long = eeprom_counter_32_write(credit_word, slot_long);
				}
			}
			const uint8_t addon = addon_present;
			cycles((addon == 0u) ? 22 : 20);
			if (addon != 0u)
			{
				cycles(20);
				slot_long = addon_counters_tick_28();
			}
			uint8_t credit_count = (uint8_t)(credits + 1u);
			cycles((credit_count <= 9u) ? 34 : 32);
			if (credit_count > 9u)
			{
				credit_count = 9u;
				cycles(8);
			}
			credits = credit_count;
			const uint8_t linked = net_link_active;
			cycles((linked == 0u) ? 34 : 32);
			if (linked != 0u)
			{
				const uint8_t separate = separate_credits;
				cycles((separate == 0u) ? 22 : 20);
				if (separate == 0u)
				{
					coin_pulses_pending++;
					cycles(16);
					cycles(16);
					return slot_long;
				}
				uint8_t passes = (uint8_t)(coin_pass_count + 1u);
				cycles((passes <= 9u) ? 34 : 32);
				if (passes > 9u)
				{
					passes = 9u;
					cycles(8);
				}
				coin_pass_count = passes;
				cycles(12);
			}
			coin_pulses_pending++;
			cycles(16);
			cycles(16);
			return slot_long;
		}
	}
	cycles(16);
	return slot_long;
}

/* One coin slot ('slot_number' 0 or 1, its record at 'slot'): a coin starts going in when the switch's
   samples are COIN_SAMPLES_ENTERING (it then has 0x78 frames to pass); it has passed when they are
   COIN_SAMPLES_PASSED: the coin counter, a coin pulse, the credit (coin_credit), and the coin counter A
   (in the EEPROM without the add-on, the add-on's own with it). A coin that takes too long is forgotten.
   D1's low byte the record's +0 as it was; D0 and D1 as the calls leave D0 and D1. 'credit_word' the long the coin
   credit and lockout leave (the original's D0). 'slot_state' receives the slot's entering byte and the counters'
   leftover (the original's D1). */
void coin_slot(uint8_t slot_number, uint32_t slot, uint32_t &credit_word, uint32_t &slot_state)
{
	const uint8_t entering = mem_read8(slot);
	set_low_byte(slot_state, entering);
	cycles((entering != 0u) ? 22 : 20);
	if (entering == 0u)
	{
		const uint8_t samples = mem_read8(slot + 7u);
		cycles((samples != COIN_SAMPLES_ENTERING) ? 26 : 24);
		if (samples != COIN_SAMPLES_ENTERING)
		{
			cycles(16);
			return;
		}
		mem_write8(slot, mem_read8(slot) + 1u);
		mem_write8(slot + 6u, 0x78u);
		cycles(48);
		return;
	}
	const uint8_t samples = mem_read8(slot + 7u);
	cycles((samples == COIN_SAMPLES_PASSED) ? 26 : 24);
	if (samples != COIN_SAMPLES_PASSED)
	{
		const uint8_t time_left = mem_read8(slot + 6u);
		mem_write8(slot + 6u, time_left - 1u);
		cycles((time_left != 1u) ? 26 : 24);
		if (time_left != 1u)
		{
			cycles(16);
			return;
		}
		mem_write8(slot, 0u);
		cycles(16);
		cycles(16);
		return;
	}
	coin_count++;
	coin_pulses_pending++;
	cycles(50);
	credit_word = coin_credit(credit_word, slot_number, slot);
	mem_write8(slot, 0u);
	const uint8_t counters_on = rom_option_3;
	cycles((counters_on == 0u) ? 38 : 36);
	if (counters_on != 0u)
	{
		const uint8_t addon = addon_present;
		cycles((addon != 0u) ? 22 : 20);
		if (addon == 0u)
		{
			coin_count_a++;
			cycles(44);
			eeprom_counter_30_write(credit_word, slot_state);
		}
	}
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon == 0u)
	{
		cycles(16);
		return;
	}
	cycles(12);
	addon_counters_tick_20(credit_word, slot_state);
}

/* A coin has passed slot 'slot_number' (its record at 'slot'): one more coin lockout pulse to give and
   one more coin counted; once the coins a credit costs are in (at once when start_cost_less_1 is set),
   the credits a coin gives are added in BCD to credits (in the linked game with separate credits, slot
   2's to coin_pass_count), unless that carries past 99, at most 0x18, and the count starts again.
   Returns D0: the record's credits a coin gives, or D0 with the count in its low byte while a credit is
   not yet paid. 'coins_in' the long whose low byte takes the slot's coin count (the original's D0). */
uint32_t coin_credit(uint32_t coins_in, uint8_t slot_number, uint32_t slot)
{
	coin_lockout_count++;
	mem_write8(slot + 2u, mem_read8(slot + 2u) + 1u);
	const uint8_t cost_less_1 = start_cost_less_1;
	cycles((cost_less_1 != 0u) ? 54 : 52);
	if (cost_less_1 == 0u)
	{
		set_low_byte(coins_in, mem_read8(slot + 2u));
		const uint8_t coins_per_credit = mem_read8(slot + 4u);
		cycles((int8_t)coins_in < (int8_t)coins_per_credit ? 34 : 36);
		if ((int8_t)coins_in < (int8_t)coins_per_credit)
		{
			cycles(16);
			return coins_in;
		}
	}
	cycles(10);
	uint32_t credit_count = 0xFFFF82E9u;
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 30 : 28);
	if (linked != 0u)
	{
		const uint8_t separate = separate_credits;
		cycles((separate == 0u) ? 22 : 20);
		if (separate != 0u)
		{
			cycles((slot_number == 0u) ? 14 : 12);
			if (slot_number != 0u)
			{
				credit_count = 0xFFFF834Bu;
				cycles(8);
			}
		}
	}
	const uint32_t credits_per_coin = mem_read8(slot + 5u);
	/* andi #$EF,ccr: X cleared before the abcd. */
	const bool extend = false;
	const uint8_t old_count = mem_read8(credit_count);
	const bool carry = m68k_abcd_cy(old_count, credits_per_coin, extend);
	const uint8_t new_count = m68k_abcd(old_count, credits_per_coin, extend);
	cycles(carry ? 60 : 58);
	if (!carry)
	{
		mem_write8(credit_count, new_count);
		cycles(8);
	}
	const uint8_t count = mem_read8(credit_count);
	cycles((count <= 0x18u) ? 22 : 20);
	if (count > 0x18u)
	{
		mem_write8(credit_count, 0x18u);
		cycles(12);
	}
	mem_write8(slot + 2u, 0u);
	cycles(32);
	return credits_per_coin;
}

/* The coin lockout's pulse: while its timer (coin_output_timer) is out and a pulse is owed
   (coin_lockout_count), sets the coin outputs' bits of 'lockout_bits'+1 for 0x1E frames, one pulse less
   owed; the timer counts down, and at 0xF the bits are taken off again (the mask at 'lockout_bits').
   Returns D0 as it leaves it. 'outputs' the long whose low byte takes the timer and the coin outputs (the original's
   D0). */
uint32_t coin_lockout(uint32_t outputs, uint32_t lockout_bits, uint32_t slot)
{
	const uint8_t timer = coin_output_timer;
	set_low_byte(outputs, timer);
	cycles((timer == 0u) ? 22 : 20);
	if (timer == 0u)
	{
		const uint8_t owed = coin_lockout_count;
		outputs = (outputs & ~0xFFu) | owed;
		cycles((owed == 0u) ? 22 : 20);
		if (owed != 0u)
		{
			coin_lockout_count--;
			outputs = (outputs & ~0xFFu) | coin_outputs;
			outputs = outputs | mem_read8(lockout_bits + 1u);
			coin_outputs = outputs;
			coin_output_timer = 0x1Eu;
			cycles(76);
		}
		cycles(16);
		return outputs;
	}
	set_low_byte(outputs, outputs - 1u);
	coin_output_timer = outputs;
	cycles((uint8_t)outputs != 0xFu ? 34 : 32);
	if ((uint8_t)outputs != 0xFu)
	{
		cycles(16);
		return outputs;
	}
	outputs = (outputs & ~0xFFu) | coin_outputs;
	outputs = outputs & (mem_read8(lockout_bits) | 0xFFFFFF00u);
	coin_outputs = outputs;
	cycles(56);
	return outputs;
}
