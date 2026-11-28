/**
 *    Name:        system/addon_counters.cpp
 *    Description: the add-on board's counters: kept three times over (one copy in each of three banks of
 *                 the add-on's RAM) and mended by a vote of the three, ticked by the coins, the play time
 *                 and the game's sessions, and mirrored into the work RAM
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace {

/* The three banks of the add-on's RAM: each holds the same rows, so that one bad copy is outvoted. */
constexpr uint32_t BANK_0 = 0x661000u;
constexpr uint32_t BANK_1 = 0x662000u;
constexpr uint32_t BANK_2 = 0x663000u;

/* The rows of a bank: five counters (each a long kept in the odd bytes of four words, as the 68000's
   movep.l leaves it) and the signature, 32 words whose low bytes must match the ROM's at 0x008F7C. */
constexpr uint32_t ROW_COINS_A = 0x20u;    /* ticked for each coin (coin_slot), where coin_count_a is */
constexpr uint32_t ROW_COINS_B = 0x28u;    /* ticked by coin_pass, where coin_count_b is */
constexpr uint32_t ROW_SECONDS = 0x30u;    /* ticked once a second */
constexpr uint32_t ROW_SESSIONS = 0x38u;   /* added to by the sessions' steps */
constexpr uint32_t ROW_FREE_PLAY = 0x40u;  /* added to as ROW_SESSIONS is, in free play */
constexpr uint32_t ROW_SIGNATURE = 0x140u;
constexpr uint32_t SIGNATURE_ROM = 0x8F7Cu;

/* The counters' limits: past it, the coins' and free play's counters go back to 0, the seconds' and the
   sessions' stay at it. */
constexpr uint32_t COUNTER_LIMIT = addon_counters_cap_data_ADDRESS;  /* 999999 (0x0F423F) */
constexpr uint32_t SECONDS_LIMIT = 0x127A3980u;                      /* 310000000 */
constexpr uint32_t SESSIONS_LIMIT = 0x4F5880u;                       /* 5200000 */

/* The vote of compare_banks: a bit for each pair of banks whose copies differ. A mask of one bit cannot
   happen (two pairs that agree make the third agree); the program clears the row for it as for 7. */
enum bank_vote : uint8_t
{
	BANKS_AGREE = 0,
	BANK_1_VS_0 = 1,
	BANK_2_VS_0 = 2,
	BANK_2_VS_1 = 4,
	BANK_0_DIFFERS = BANK_1_VS_0 | BANK_2_VS_0,     /* 3: banks 1 and 2 agree */
	BANK_1_DIFFERS = BANK_1_VS_0 | BANK_2_VS_1,     /* 5: banks 0 and 2 agree */
	BANK_2_DIFFERS = BANK_2_VS_0 | BANK_2_VS_1,     /* 6: banks 0 and 1 agree */
	BANKS_ALL_DIFFER = BANK_1_VS_0 | BANK_2_VS_0 | BANK_2_VS_1
};

/* Reads a counter: the long in the odd bytes of the four words at address. */
uint32_t read_counter(uint32_t address)
{
	uint32_t value = (uint32_t)io_read8(address + 1u) << 24;
	value |= (uint32_t)io_read8(address + 3u) << 16;
	value |= (uint32_t)io_read8(address + 5u) << 8;
	value |= (uint32_t)io_read8(address + 7u);
	return value;
}

/* Writes a counter into the odd bytes of the four words at address. */
void write_counter(uint32_t address, uint32_t value)
{
	io_write8(address + 1u, value >> 24);
	io_write8(address + 3u, value >> 16);
	io_write8(address + 5u, value >> 8);
	io_write8(address + 7u, value);
}

/* Adds amount to a row's counter in each of the three banks, bank 0 first. */
void add_to_counter_row(uint32_t row, uint32_t amount)
{
	write_counter(BANK_0 + row, read_counter(BANK_0 + row) + amount);
	write_counter(BANK_1 + row, read_counter(BANK_1 + row) + amount);
	write_counter(BANK_2 + row, read_counter(BANK_2 + row) + amount);
}

/* Does nothing: the empty entry of the counters' votes and their limits' tail (one at each of 0x008A1A,
   0x008B32, 0x008BBC, 0x008C46 and 0x008AA6). */
void row_nop(void)
{
	cycles(16);
}

/* Copies a row's two longs from one bank to another (the copy arms of the votes: three for each of the
   five rows in the original). */
void copy_counter_row(uint32_t row, uint32_t from_bank, uint32_t to_bank)
{
	io_write32(to_bank + row, io_read32(from_bank + row));
	io_write32(to_bank + row + 4u, io_read32(from_bank + row + 4u));
	cycles(88);
}

/* Zeroes a row's two longs in the three banks (0x008E72, 0x008EC2, 0x008EEA, 0x008F12 and 0x008E9A for
   the five rows). */
void clear_counter_row(uint32_t row)
{
	io_write32(BANK_0 + row, 0u);
	io_write32(BANK_0 + row + 4u, 0u);
	io_write32(BANK_1 + row, 0u);
	io_write32(BANK_1 + row + 4u, 0u);
	io_write32(BANK_2 + row, 0u);
	io_write32(BANK_2 + row + 4u, 0u);
	cycles(140);
}

/* Compares the words of a row (count + 1 of them, from address in bank 0) with their copies in banks 1 and
   2 by their low bytes and hands back the vote's mask (D3), stopping early once all three differ. Hands
   back also the last word read from bank 2 (D2's low word) and the count left (-1 when it ran out). 'last_word' the
   last word read from bank 2 (the original's D2). */
uint32_t compare_banks(uint32_t address, uint32_t &last_word, uint32_t &p_count)
{
	uint32_t p_mask = 0;
	uint16_t count = (uint16_t)p_count;
	uint32_t bank_1 = address + 0x1000u;
	uint32_t bank_2 = bank_1 + 0x1000u;
	uint16_t bank_2_word = 0;
	uint32_t mask = BANKS_AGREE;
	uint16_t left = 0;

	cycles(20);
	do
	{
		const uint8_t byte_0 = (uint8_t)io_read16(address);
		const uint8_t byte_1 = (uint8_t)io_read16(bank_1);
		bank_1 += 2u;
		bank_2_word = io_read16(bank_2);
		bank_2 += 2u;
		address += 2u;
		const uint8_t byte_2 = (uint8_t)bank_2_word;
		cycles(byte_1 == byte_0 ? 38 : 36);
		if (byte_1 != byte_0)
		{
			mask |= BANK_1_VS_0;
			cycles(8);
		}
		cycles(byte_2 == byte_0 ? 14 : 12);
		if (byte_2 != byte_0)
		{
			mask |= BANK_2_VS_0;
			cycles(8);
		}
		cycles(byte_2 == byte_1 ? 14 : 12);
		if (byte_2 != byte_1)
		{
			mask |= BANK_2_VS_1;
			cycles(8);
		}
		cycles((mask == BANKS_ALL_DIFFER) ? 18 : 16);
		if (mask == BANKS_ALL_DIFFER)
			break;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	set_low_word(last_word, bank_2_word);
	p_mask = mask;
	set_low_word(p_count, count);
	return p_mask;
}

/* Votes a counter row's three copies and mends them: the copy the other two disagree with takes theirs,
   and when no two agree the row is cleared in every bank. table is the vote's jump table (one for each
   row in the original, all alike). Hands back the vote's mask, D2 and the count as compare_banks does. 'last_word'
   bank 2's last word read, as compare_banks leaves it (the original's D2). */
uint32_t vote_counter_row(uint32_t row, const uint16_t *table, uint32_t table_address, uint32_t &last_word,
	uint32_t &p_count)
{
	uint32_t mask = 0;

	p_count = 3u;
	cycles(34);
	mask = compare_banks(BANK_0 + row, last_word, p_count);
	const uint16_t offset = table[mask & 0x7FFFu];
	cycles(40);
	switch (mask)
	{
	case BANKS_AGREE:
		row_nop();
		break;
	case BANK_1_VS_0:
	case BANK_2_VS_0:
	case BANK_2_VS_1:
	case BANKS_ALL_DIFFER:
		clear_counter_row(row);
		break;
	case BANK_0_DIFFERS:
		copy_counter_row(row, BANK_1, BANK_0);
		break;
	case BANK_1_DIFFERS:
		copy_counter_row(row, BANK_0, BANK_1);
		break;
	case BANK_2_DIFFERS:
		copy_counter_row(row, BANK_0, BANK_2);
		break;
	default:
		invalid_jump(table_address + (int16_t)offset);
	}
	return mask;
}

/* When bank 0's counter of the row is past limit, writes over_limit into the row's counter in the three
   banks. Hands back what D1 held: limit, or over_limit when it was written. */
uint32_t limit_counter_row(uint32_t row, uint32_t limit, uint32_t over_limit, int write_cycles)
{
	const uint32_t counter = read_counter(BANK_0 + row);

	cycles((counter <= limit) ? 64 : 62);
	if (counter <= limit)
	{
		row_nop();
		return limit;
	}
	write_counter(BANK_0 + row, over_limit);
	write_counter(BANK_1 + row, over_limit);
	write_counter(BANK_2 + row, over_limit);
	cycles(write_cycles);
	row_nop();
	return over_limit;
}

/* The coin counter A: votes its row and resets it past 999999 (0x0089E2). */
uint32_t mend_coins_a(void)
{
	uint32_t ignored = 0, count = 0;

	vote_counter_row(ROW_COINS_A, addon_counters_cap_20_table, addon_counters_cap_20_table_ADDRESS, ignored, count);
	return limit_counter_row(ROW_COINS_A, COUNTER_LIMIT, 0u, 76);
}

/* The coin counter B: votes its row and resets it past 999999 (0x008AFA). */
uint32_t mend_coins_b(void)
{
	uint32_t ignored = 0, count = 0;

	vote_counter_row(ROW_COINS_B, addon_counters_cap_28_table, addon_counters_cap_28_table_ADDRESS, ignored, count);
	return limit_counter_row(ROW_COINS_B, COUNTER_LIMIT, 0u, 76);
}

/* The seconds' counter: votes its row and holds it at 310000000 (0x008B86). */
uint32_t mend_seconds(void)
{
	uint32_t ignored = 0, count = 0;

	vote_counter_row(ROW_SECONDS, addon_counters_cap_30_table, addon_counters_cap_30_table_ADDRESS, ignored, count);
	return limit_counter_row(ROW_SECONDS, SECONDS_LIMIT, SECONDS_LIMIT, 72);
}

/* The sessions' counter: votes its row and holds it at 5200000 (0x008C10, its limit 0x008C26). Hands back
   the limit's D1, the vote's D2 low word, its mask doubled (D3) and its count (D4). 'kept_limit' receives the limit
   check's leftover (the original's D1). 'last_word' receives the vote's last word (the original's D2). 'mask_offset'
   receives the vote's mask doubled (the original's D3). */
void mend_sessions(uint32_t &kept_limit, uint32_t &last_word, uint32_t &mask_offset, uint32_t &count)
{
	last_word = 0;

	const uint32_t mask = vote_counter_row(ROW_SESSIONS, vote_counter_row_table,
		vote_counter_row_table_ADDRESS, last_word, count);
	kept_limit = limit_counter_row(ROW_SESSIONS, SESSIONS_LIMIT, SESSIONS_LIMIT, 72);
	mask_offset = (uint16_t)(mask * 2u);
}

/* Free play's counter: votes its row and resets it past 999999 (0x008A6E). Hands back the registers as
   mend_sessions does. 'kept_limit' receives the limit check's leftover (the original's D1). 'last_word' receives the
   vote's last word (the original's D2). 'mask_offset' receives the vote's mask doubled (the original's D3). */
void mend_free_play(uint32_t &kept_limit, uint32_t &last_word, uint32_t &mask_offset, uint32_t &count)
{
	last_word = 0;

	const uint32_t mask = vote_counter_row(ROW_FREE_PLAY, addon_counters_cap_40_table,
		addon_counters_cap_40_table_ADDRESS, last_word, count);
	mask_offset = (uint16_t)(mask * 2u);
	kept_limit = limit_counter_row(ROW_FREE_PLAY, COUNTER_LIMIT, 0u, 76);
}

/* Copies bank 0's counters into their work RAM mirrors, one row each (the five mirror leaves). */
uint32_t mirror_coins_a(void)
{
	const uint32_t counter = read_counter(BANK_0 + ROW_COINS_A);

	addon_counter_20 = counter;
	cycles(68);
	return counter;
}

void mirror_coins_b(void)
{
	addon_counter_28 = read_counter(BANK_0 + ROW_COINS_B);
	cycles(68);
}

void mirror_seconds(void)
{
	addon_counter_31 = read_counter(BANK_0 + ROW_SECONDS);
	cycles(68);
}

uint32_t mirror_sessions(void)
{
	const uint32_t counter = read_counter(BANK_0 + ROW_SESSIONS);

	addon_counter_38 = counter;
	cycles(68);
	return counter;
}

void mirror_free_play(void)
{
	addon_counter_40 = read_counter(BANK_0 + ROW_FREE_PLAY);
	cycles(68);
}

/* Writes the ROM's signature bytes into the 32 words of a bank's signature row. */
void write_signature(uint32_t address)
{
	uint32_t rom = SIGNATURE_ROM;
	uint16_t count = 0x1Fu;
	uint16_t left = 0;

	cycles(16);
	do
	{
		const uint16_t byte = DATA8(rom);
		io_write16(address, byte);
		address += 2u;
		left = count - 1u;
		count = left;
		rom++;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Starts the add-on's RAM over: clears the five counter rows in every bank and writes the signature into
   each bank (0x008E38). */
void clear_all(void)
{
	cycles(18);
	clear_counter_row(ROW_COINS_A);
	cycles(18);
	clear_counter_row(ROW_COINS_B);
	cycles(18);
	clear_counter_row(ROW_SECONDS);
	cycles(18);
	clear_counter_row(ROW_SESSIONS);
	cycles(18);
	clear_counter_row(ROW_FREE_PLAY);
	cycles(30);
	write_signature(BANK_0 + ROW_SIGNATURE);
	cycles(30);
	write_signature(BANK_1 + ROW_SIGNATURE);
	cycles(12);
	write_signature(BANK_2 + ROW_SIGNATURE);
}

/* Copies the signature row from one bank to another while its bytes match the ROM's; at the first that
   does not, starts the add-on's RAM over (clear_all). Then mends the five counters. Hands back D2, whose
   low word the sessions' vote leaves. 'last_word' the vote's last word, handed back (the original's D2). */
uint32_t copy_signature(uint32_t last_word, uint32_t from, uint32_t to)
{
	uint32_t kept_limit = 0, vote_word = 0, mask_offset = 0, mend_count = 0;
	vote_word = last_word;
	uint32_t rom = SIGNATURE_ROM;
	uint16_t count = 0x1Fu;
	uint16_t left = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(16);
	do
	{
		const uint16_t word = io_read16(from);
		const uint8_t expected = DATA8(rom);
		rom++;
		from += 2u;
		cycles((uint8_t)word != expected ? 26 : 28);
		if ((uint8_t)word != expected)
		{
			clear_all();
			return vote_word;
		}
		io_write16(to, word);
		left = count - 1u;
		count = left;
		to += 2u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(18);
	mend_coins_a();
	cycles(18);
	mend_coins_b();
	cycles(18);
	mend_seconds();
	cycles(18);
	mend_free_play(kept_limit, vote_word, mask_offset, mend_count);
	cycles(10);
	mend_sessions(kept_limit, vote_word, mask_offset, mend_count);
	return vote_word;
}

/* Copies the signature row (and mends the counters) from one bank to another, after setup_cycles (the
   three entries 0x008992, 0x0089A0 and 0x0089AE). 'last_word' the vote's last word, handed back (the original's D2). */
uint32_t sync_banks(uint32_t last_word, uint32_t from_bank, uint32_t to_bank, int setup_cycles)
{
	cycles(setup_cycles);
	return copy_signature(last_word, from_bank + ROW_SIGNATURE, to_bank + ROW_SIGNATURE);
}

/* Votes the three banks' signature rows and mends the add-on's RAM by the vote: the bank the other two
   disagree with is copied over (bank 2 is copied over from bank 0 also when all agree), and with no two
   agreeing the RAM starts over (0x00896C). Hands back D2. */
uint32_t resync_banks(uint32_t last_word)
{
	uint32_t vote_word = 0;
	vote_word = last_word;
	uint32_t mask = 0, count = 0x1Fu;

	cycles(34);
	mask = compare_banks(BANK_0 + ROW_SIGNATURE, vote_word, count);
	const uint16_t offset = resync_banks_table[mask & 0x7FFFu];
	cycles(32);
	switch (mask)
	{
	case BANKS_AGREE:
	case BANK_2_DIFFERS:
		return sync_banks(vote_word, BANK_0, BANK_2, 34);
	case BANK_0_DIFFERS:
		return sync_banks(vote_word, BANK_1, BANK_0, 34);
	case BANK_1_DIFFERS:
		return sync_banks(vote_word, BANK_0, BANK_1, 24);
	case BANK_1_VS_0:
	case BANK_2_VS_0:
	case BANK_2_VS_1:
	case BANKS_ALL_DIFFER:
		clear_all();
		return vote_word;
	default:
		invalid_jump(resync_banks_table_ADDRESS + (int16_t)offset);
	}
}

/* Adds amount to free play's counter, mends it and mirrors it (0x008D12). Hands back the registers as
   mend_free_play does. 'kept_limit' receives the limit check's leftover (the original's D1). 'last_word' receives
   the vote's last word (the original's D2). 'mask_offset' receives the vote's mask doubled (the original's D3). */
void add_free_play(uint32_t amount, uint32_t &kept_limit, uint32_t &last_word, uint32_t &mask_offset, uint32_t &count)
{
	kept_limit = 0; last_word = 0;

	add_to_counter_row(ROW_FREE_PLAY, amount);
	cycles(222);
	mend_free_play(kept_limit, last_word, mask_offset, count);
	mirror_free_play();
}

}  /* namespace */

/* At power-on, with the add-on there: mends its RAM by the banks' vote and mirrors its five counters into
   the work RAM. Hands back the sessions' counter (D0) and D2. 'sessions' the sessions' counter (the original's D0).
   'last_word' the last bank word the resync read (the original's D2). */
void addon_counters_mirror(uint32_t &sessions, uint32_t &last_word)
{

	const uint8_t present = addon_present;
	cycles((present == 0u) ? 22 : 20);
	if (present == 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	last_word = resync_banks(last_word);
	cycles(18);
	mirror_coins_a();
	cycles(18);
	mirror_coins_b();
	cycles(18);
	mirror_seconds();
	cycles(18);
	mirror_free_play();
	cycles(10);
	sessions = mirror_sessions();
}

/* Ticks coin counter A (for each coin, coin_slot): adds 1 to it, mends it and mirrors it. Hands back the
   counter (D0) and the limit's D1. 'mirrored' receives the mirror's result (the original's D0). 'kept_limit'
   receives the limit check's leftover (the original's D1). */
void addon_counters_tick_20(uint32_t &mirrored, uint32_t &kept_limit)
{
	add_to_counter_row(ROW_COINS_A, 1u);
	cycles(222);
	const uint32_t limit = mend_coins_a();
	mirrored = mirror_coins_a();
	kept_limit = limit;
}

/* Ticks coin counter B (coin_pass): adds 1 to it, mends it and mirrors it. Hands back the limit's D1. */
uint32_t addon_counters_tick_28(void)
{
	add_to_counter_row(ROW_COINS_B, 1u);
	cycles(222);
	const uint32_t limit = mend_coins_b();
	mirror_coins_b();
	return limit;
}

/* Counts a second: adds 1 to the seconds' counter, mends it and mirrors it. Hands back the limit's D1. */
uint32_t addon_counters_second_tick(void)
{
	add_to_counter_row(ROW_SECONDS, 1u);
	cycles(222);
	const uint32_t limit = mend_seconds();
	mirror_seconds();
	return limit;
}

/* Adds a session's step to the sessions' counter (and, in free play, to free play's counter), mends and
   mirrors them. Hands back D1, D2's low word, D3 and D4 as the mends leave them. 'kept_limit' receives the limit
   check's leftover (the original's D1). 'last_word' receives the vote's last word (the original's D2). 'mask_offset'
   receives the vote's mask doubled (the original's D3). */
void addon_counters_producer(uint32_t session_step, uint32_t &kept_limit, uint32_t &last_word, uint32_t &mask_offset, uint32_t &count)
{
	kept_limit = 0; last_word = 0;

	addon_session_step_seen = session_step;
	add_to_counter_row(ROW_SESSIONS, session_step);
	cycles(238);
	mend_sessions(kept_limit, last_word, mask_offset, count);
	cycles(18);
	mirror_sessions();
	const uint32_t step = addon_session_step_seen;
	const uint8_t free = free_play;
	cycles((free != 0u) ? 38 : 40);
	if (free != 0u)
		add_free_play(step, kept_limit, last_word, mask_offset, count);
	else
		cycles(16);
}

/* At power-on, with the add-on there: zeroes the counters' mirrors and four of the five counter rows. The
   original leaves free play's row and its mirror (addon_counter_40) as they were. */
void addon_counters_reset(void)
{
	const uint8_t present = addon_present;
	cycles((present == 0u) ? 22 : 20);
	if (present == 0u)
	{
		cycles(16);
		return;
	}
	addon_counter_20 = 0u;
	addon_counter_28 = 0u;
	addon_counter_31 = 0u;
	addon_counter_38 = 0u;
	cycles(114);
	clear_counter_row(ROW_COINS_A);
	cycles(18);
	clear_counter_row(ROW_COINS_B);
	cycles(18);
	clear_counter_row(ROW_SECONDS);
	cycles(10);
	clear_counter_row(ROW_SESSIONS);
}

/* With the add-on there, sets bit 0 of its control register (0x664000) if it is clear. */
void addon_ctrl_arm(void)
{
	const uint8_t present = addon_present;
	cycles((present == 0u) ? 22 : 20);
	if (present != 0u)
	{
		const uint16_t control = io_read16(EXTRA_RAM_664000);
		cycles((control & 1u) != 0u ? 36 : 34);
		if ((control & 1u) == 0u)
		{
			io_write16(EXTRA_RAM_664000, control | 1u);
			cycles(26);
		}
	}
	cycles(16);
}
