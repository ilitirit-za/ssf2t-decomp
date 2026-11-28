/**
 *    Name:        system/settings.cpp
 *    Description: the operator's settings (their record, its two copies and the region's defaults), the
 *                 serial EEPROM they are kept in (its commands clocked out by hand on the coin outputs'
 *                 port) and the coin outputs themselves
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace {

/* The settings record in the work RAM: two copies of 0x30 bytes (the EEPROM's words 0 to 0x17 each),
   and the spare the EEPROM test keeps the EEPROM's contents in. */
constexpr uint32_t SETTINGS_RECORD = 0xFFFF1A88u;
constexpr uint32_t SETTINGS_RECORD_COPY = 0xFFFF1AB8u;
constexpr uint32_t SETTINGS_SPARE = 0xFFFF1B08u;
constexpr uint32_t SETTINGS_RECORD_SIZE = 0x30u;

/* The region's default records: a table of offsets (by the region's word, or 0xC for region 0 when ROM
   option 2 is set) from 0x008558 to records of 0x30 bytes. */
constexpr uint32_t DEFAULT_SETTINGS = 0x8558u;

/* The settings in a record. */
enum settings_field : uint8_t
{
	FIELD_TURBO = 0x1Eu,
	FIELD_COINAGE = 0x1Fu,          /* region8_option: 0x10 continue on, 0x12 free play */
	FIELD_DIFFICULTY = 0x20u,
	FIELD_SEPARATE_CREDITS = 0x21u,
	FIELD_FLIP_SCREEN = 0x22u,
	FIELD_DEMO_SOUND = 0x23u,
	FIELD_CONTINUE = 0x24u,
	FIELD_STEREO = 0x25u,
	FIELD_FREE_PLAY = 0x26u,
	FIELD_GLIDE_GATE = 0x27u,
	FIELD_SIGNATURE = 0x28u         /* eight bytes the region's defaults must match */
};

/* The coin counters' copies in the EEPROM (words 0x30 on) and in the work RAM. */
constexpr uint16_t EEPROM_COUNTERS = 0x30u;
constexpr uint32_t COUNTERS_RAM = 0xFFFF83B2u;

/* The EEPROM's commands (start bit, opcode and six address bits), clocked out by eeprom_command_send. */
constexpr uint16_t EEPROM_ENABLE_WRITE = 0x130u;
constexpr uint16_t EEPROM_WRITE = 0x140u;
constexpr uint16_t EEPROM_READ = 0x180u;
constexpr uint16_t EEPROM_ERASE = 0x1C0u;

/* The EEPROM's lines in the coin outputs' word (0x804040) and its data out (bit 0 of 0x804020). */
constexpr uint32_t EEPROM_SELECT = 0x4000u;
constexpr uint32_t EEPROM_CLOCK = 0x2000u;
constexpr uint32_t EEPROM_DATA_IN = 0x1000u;

}  /* namespace */

/* At power-on: reads the settings from the EEPROM (settings_load_verify, which restores the defaults when
   its two copies disagree), then checks the record's eight signature bytes against the region's defaults:
   a record that differs is replaced by the defaults (settings_defaults_restore), else it is applied. 'coinage_index'
   session count in, left with the default byte compared last (the original's D0). 'eeprom_outputs' left with the
   verify's EEPROM output bits (the original's D2). */
uint32_t boot_settings_load(uint32_t &coinage_index)
{
	uint32_t eeprom_outputs = 0;
	uint32_t ignored = 0;

	cycles(18);
	eeprom_outputs = settings_load_verify((uint16_t)coinage_index);
	uint32_t record = SETTINGS_RECORD + FIELD_SIGNATURE;
	uint32_t defaults = DEFAULT_SETTINGS;
	const uint16_t region_offset = region;
	uint32_t default_byte = region_offset;
	cycles((region_offset != 0u) ? 38 : 36);
	if (region_offset == 0u)
	{
		const uint8_t option = rom_option_2;
		cycles((option == 0u) ? 22 : 20);
		if (option != 0u)
		{
			default_byte = 0xCu;
			cycles(8);
		}
	}
	default_byte = DATA16(defaults + (int16_t)default_byte);
	defaults = defaults + (int16_t)default_byte + FIELD_SIGNATURE;
	uint16_t count = 7u;
	uint16_t left = 0;
	cycles(42);
	do
	{
		set_low_byte(default_byte, DATA8(defaults));
		const uint8_t stored = mem_read8(record);
		record++;
		defaults++;
		cycles((uint8_t)default_byte != stored ? 26 : 24);
		if ((uint8_t)default_byte != stored)
		{
			coinage_index = default_byte;
			settings_defaults_restore(coinage_index, eeprom_outputs);
			return eeprom_outputs;
		}
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(10);
	cycles(8);
	coinage_index = default_byte;
	settings_record_apply(SETTINGS_RECORD, coinage_index, ignored);
	return eeprom_outputs;
}

/* Writes the default settings (and the EEPROM's words up to 0x40) until the EEPROM reads them back (ten
   tries), then applies them. Failing, shows the error band; then, with ROM option 3 and no add-on, holds the
   EEPROM, waits two seconds and goes on with the defaults unsaved, else stops for good. 'coinage_index' left with
   the last default longword compared (the original's D0). 'eeprom_outputs' left with the EEPROM read's output bits
   (the original's D2). */
void settings_defaults_restore(uint32_t &coinage_index, uint32_t &eeprom_outputs)
{
	bool zero = false;
	coinage_index = 0; uint32_t ignored = 0, ignored_2 = 0;

	settings_load_retries = 0xAu;
	cycles(16);
	for (;;)
	{
		cycles(18);
		coinage_index = settings_defaults_copy(coinage_index);
		settings_spare_a = 0u;
		settings_spare_b = 0u;
		settings_spare_c = 0u;
		eeprom_count = 0x40u;
		eeprom_address = 0u;
		eeprom_buffer = SETTINGS_RECORD;
		cycles(154);
		eeprom_words_write(coinage_index, ignored, ignored_2, zero);
		cycles(18);
		eeprom_outputs = eeprom_settings_read(coinage_index);
		uint32_t record = SETTINGS_RECORD;
		uint32_t defaults = DEFAULT_SETTINGS;
		const uint16_t region_offset = region;
		uint16_t offset = region_offset;
		cycles((region_offset != 0u) ? 38 : 36);
		if (region_offset == 0u)
		{
			const uint8_t option = rom_option_2;
			cycles((option == 0u) ? 22 : 20);
			if (option != 0u)
			{
				offset = 0xCu;
				cycles(8);
			}
		}
		defaults += (int16_t)DATA16(defaults + (int16_t)offset);
		uint16_t count = 0xBu;
		cycles(34);
		for (;;)
		{
			coinage_index = DATA32(defaults);
			const uint32_t stored = mem_read32(record);
			defaults += 4u;
			record += 4u;
			cycles((coinage_index != stored) ? 36 : 34);
			if (coinage_index != stored)
				break;
			const uint16_t left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
			if (left != 0xFFFFu)
				continue;
			cycles(10);
			cycles(8);
			settings_record_apply(SETTINGS_RECORD, coinage_index, ignored);
			return;
		}
		const uint8_t tries = settings_load_retries;
		settings_load_retries = tries - 1u;
		cycles((int8_t)tries > 1 ? 26 : 24);
		if ((int8_t)tries > 1)
			continue;
		uint32_t value = 0x5Du;    /* the band's id, then the frames to sleep, then D0 */
		cycles(28);
		tilemap_band_effect_fill(value, ignored, eeprom_outputs);
		cycles(20);
		eeprom_outputs = spawn_request_c10_and_wait(ignored);
		const uint8_t option = rom_option_3;
		cycles((option == 0u) ? 22 : 20);
		if (option != 0u)
		{
			const uint8_t present = addon_present;
			cycles((present != 0u) ? 22 : 20);
			if (present == 0u)
			{
				eeprom_held = 1u;
				value = 0x78u;
				cycles(38);
				task_sleep((uint16_t)value);
				cycles(20);
				eeprom_outputs = spawn_request_c00_and_wait(ignored);
				cycles(18);
				value = settings_defaults_copy(value);
				cycles(10);
				cycles(8);
				coinage_index = value;
				settings_record_apply(SETTINGS_RECORD, coinage_index, ignored);
				return;
			}
		}
		for (;;)
		{
			const uint16_t sleep_frames = 1u;
			cycles(22);
			task_sleep(sleep_frames);
			cycles(10);
		}
	}
}

/* Applies a settings record at 'record': turbo, the difficulty, the demo sound, stereo, the screen's flip, free
   play's setting, continue and the coinage (0x10: continue on and a start for one credit less, 0x12: free
   play), its table word from 0x008536 the coinage of both slots. Hands back the coinage (D0) and its word
   (D1's low word). 'record' the settings record applied (the original's A0). 'coinage_index' the coinage setting in
   its low word (the original's D0). 'coinage_word' the coinage's table word in its low word (the original's D1). */
void settings_record_apply(uint32_t record, uint32_t &coinage_index, uint32_t &coinage_word)
{
	net_link_active = 0u;
	settings_glide_gate = net_link_active;
	turbo = mem_read8(record + FIELD_TURBO);
	difficulty_setting = (difficulty_setting & 0xFF00u) | (mem_read8(record + FIELD_DIFFICULTY) & 0xFFu);
	cfg_demo_sound = mem_read8(record + FIELD_DEMO_SOUND);
	cfg_sound_stereo = mem_read8(record + FIELD_STEREO);
	cfg_flip_screen = mem_read8(record + FIELD_FLIP_SCREEN);
	cfg_free_play = mem_read8(record + FIELD_FREE_PLAY);
	separate_credits = 0u;
	continue_enable = mem_read8(record + FIELD_CONTINUE);
	free_play = 0u;
	const uint16_t coinage = mem_read8(record + FIELD_COINAGE);
	region8_option = (uint8_t)coinage;
	const uint16_t coins = TABLE16(test_menu_coinage_option_step_data_2, coinage);
	coinage_1 = coins;
	coinage_2 = coins;
	start_cost_less_1 = 0u;
	const uint8_t continue_on = mem_read8(record + FIELD_COINAGE);
	cycles((continue_on != 0x10u) ? 328 : 326);
	if (continue_on == 0x10u)
	{
		start_cost_less_1 = 1u;
		continue_enable = 1u;
		cycles(32);
	}
	const uint8_t free = mem_read8(record + FIELD_COINAGE);
	cycles((free != 0x12u) ? 26 : 24);
	if (free == 0x12u)
	{
		free_play = 1u;
		cycles(16);
	}
	cycles(16);
	set_low_word(coinage_index, coinage);
	coinage_word = (coinage_word & 0xFFFF0000u) | coins;
}

/* Unless the EEPROM is held, puts the current settings into both copies of the record (over the region's
   defaults), writes them to the EEPROM and applies them. 'coinage_index' the default copy's input, then the coinage
   setting (the original's D0). 'coinage_word' the coinage's table word in its low word (the original's D1).
   'output_word' the EEPROM outputs' word the write leaves (the original's D2). */
void settings_save(uint32_t &coinage_index, uint32_t &coinage_word, uint32_t &output_word)
{
	uint32_t count = coinage_index;

	const uint8_t held = eeprom_held;
	cycles((held != 0u) ? 22 : 20);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	settings_defaults_copy(count);
	uint32_t record = SETTINGS_RECORD;
	count = 1u;
	cycles(12);
	uint16_t left = 0;
	do
	{
		mem_write8(record + FIELD_TURBO, turbo);
		mem_write8(record + FIELD_DIFFICULTY, (uint8_t)difficulty_setting);
		mem_write8(record + FIELD_SEPARATE_CREDITS, separate_credits);
		mem_write8(record + FIELD_CONTINUE, continue_enable);
		mem_write8(record + FIELD_DEMO_SOUND, cfg_demo_sound);
		mem_write8(record + FIELD_STEREO, cfg_sound_stereo);
		mem_write8(record + FIELD_FLIP_SCREEN, cfg_flip_screen);
		mem_write8(record + FIELD_COINAGE, region8_option);
		mem_write8(record + FIELD_FREE_PLAY, cfg_free_play);
		mem_write8(record + FIELD_GLIDE_GATE, settings_glide_gate);
		record += SETTINGS_RECORD_SIZE;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 218 : 222);
	} while (left != 0xFFFFu);
	cycles(18);
	output_word = eeprom_settings_write(count);
	cycles(10);
	cycles(8);
	coinage_index = count;
	settings_record_apply(SETTINGS_RECORD, coinage_index, coinage_word);
}

/* Copies the region's default settings record into both copies of the record. Hands back D0 (its high word
   kept, the low word the default record's offset). 'table_offset' returned with the region's defaults offset in its
   low word (the original's D0). */
uint32_t settings_defaults_copy(uint32_t table_offset)
{
	uint32_t record = SETTINGS_RECORD;
	uint16_t copies = 1u;
	uint16_t more_copies = 0;

	cycles(12);
	do
	{
		uint32_t defaults = DEFAULT_SETTINGS;
		const uint16_t region_offset = region;
		uint32_t offset = (table_offset & ~0xFFFFu) | region_offset;
		cycles((region_offset != 0u) ? 30 : 28);
		if (region_offset == 0u)
		{
			const uint8_t option = rom_option_2;
			cycles((option == 0u) ? 22 : 20);
			if (option != 0u)
			{
				set_low_word(offset, 0xCu);
				cycles(8);
			}
		}
		table_offset = (offset & ~0xFFFFu) | DATA16(defaults + (int16_t)offset);
		defaults += (int16_t)table_offset;
		uint16_t longs = 0xBu;
		uint16_t more_longs = 0;
		cycles(34);
		do
		{
			mem_write32(record, DATA32(defaults));
			record += 4u;
			more_longs = longs - 1u;
			longs = more_longs;
			defaults += 4u;
			cycles((more_longs != 0xFFFFu) ? 30 : 34);
		} while (more_longs != 0xFFFFu);
		more_copies = copies - 1u;
		copies = more_copies;
		cycles((more_copies != 0xFFFFu) ? 10 : 14);
	} while (more_copies != 0xFFFFu);
	cycles(16);
	return table_offset;
}

/* Reads the settings from the EEPROM until the record's two copies agree (ten tries), else restores the
   defaults. Hands back D2. 'compare_word' data word for the EEPROM read, then the longword compared (the original's
   D0). */
uint32_t settings_load_verify(uint32_t compare_word)
{
	uint32_t data_word = 0, outputs = 0;
	data_word = compare_word;
	outputs = 0; uint32_t ignored = 0;

	settings_load_retries = 0xAu;
	cycles(16);
	for (;;)
	{
		cycles(18);
		outputs = eeprom_settings_read(data_word);
		uint32_t record = SETTINGS_RECORD;
		uint32_t copy = SETTINGS_RECORD_COPY;
		uint16_t count = 0xBu;
		cycles(24);
		for (;;)
		{
			data_word = mem_read32(copy);
			const uint32_t stored = mem_read32(record);
			record += 4u;
			copy += 4u;
			cycles((data_word != stored) ? 36 : 34);
			if (data_word != stored)
				break;
			const uint16_t left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
			if (left != 0xFFFFu)
				continue;
			cycles(10);
			cycles(16);
			return outputs;
		}
		const uint8_t tries = settings_load_retries;
		settings_load_retries = tries - 1u;
		cycles((int8_t)tries > 1 ? 26 : 24);
		if ((int8_t)tries <= 1)
		{
			cycles(10);
			settings_defaults_restore(data_word, outputs);
			return outputs;
		}
	}
	unreachable();
}

/* Reads the EEPROM's 0x30 settings words into the record. Hands back D2. */
uint32_t eeprom_settings_read(uint32_t sessions)
{
	uint32_t data_word = 0, outputs = 0;
	data_word = sessions;
	outputs = 0;

	eeprom_count = 0x30u;
	eeprom_address = 0u;
	eeprom_buffer = SETTINGS_RECORD;
	cycles(66);
	outputs = eeprom_words_read(data_word);
	return outputs;
}

/* Writes the record's 0x30 settings words to the EEPROM. Hands back D2. */
uint32_t eeprom_settings_write(uint32_t count)
{
	uint32_t outputs = 0;
	bool zero = false;
	outputs = 0; uint32_t ignored = 0;

	eeprom_count = 0x30u;
	eeprom_address = 0u;
	eeprom_buffer = SETTINGS_RECORD;
	cycles(66);
	eeprom_words_write(count, ignored, outputs, zero);
	return outputs;
}

/* Unless the EEPROM is held, reads its six coin counter words (0x30 on) into the work RAM's copies (from
   coin_count_a on). Hands back D2. 'eeprom_outputs' returned when held; else replaced by the read's output bits (the
   original's D2). */
uint32_t eeprom_counters_read(uint32_t sessions, uint32_t eeprom_outputs)
{
	uint32_t data_word = 0, outputs = 0;
	data_word = sessions;
	outputs = eeprom_outputs;
	uint32_t read_outputs = 0;

	const uint8_t held = eeprom_held;
	cycles((held != 0u) ? 22 : 20);
	if (held != 0u)
	{
		cycles(16);
		return outputs;
	}
	eeprom_count = 6u;
	eeprom_address = EEPROM_COUNTERS;
	eeprom_buffer = COUNTERS_RAM;
	cycles(66);
	read_outputs = eeprom_words_read(data_word);
	return read_outputs;
}

/* Writes coin_count_a to the EEPROM (its two words at 0x30), unless the EEPROM is held. 'data_word' data line word,
   as the EEPROM write leaves it (the original's D0). 'shifted_out' left 0 on success, 1 on a timeout (the original's
   D1). */
void eeprom_counter_30_write(uint32_t &data_word, uint32_t &shifted_out)
{
	bool zero = false;
	uint32_t ignored = 0;

	eeprom_count = 2u;
	eeprom_address = EEPROM_COUNTERS;
	eeprom_buffer = COUNTERS_RAM;
	const uint8_t held = eeprom_held;
	cycles((held != 0u) ? 78 : 76);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	eeprom_words_write(data_word, shifted_out, ignored, zero);
}

/* Writes coin_count_b to the EEPROM (its two words at 0x32), unless the EEPROM is held. Hands back D1. 'data_word'
   data line word for the EEPROM write (the original's D0). 'shifted_out' returned when held; else the write's 0 on
   success, 1 on a timeout (the original's D1). */
uint32_t eeprom_counter_32_write(uint32_t data_word, uint32_t shifted_out)
{
	uint32_t data = 0, shifted = 0;
	data = data_word;
	shifted = shifted_out;
	bool zero = false;
	uint32_t shifted_back = 0, ignored = 0;

	eeprom_count = 2u;
	eeprom_address = EEPROM_COUNTERS + 2u;
	eeprom_buffer = COUNTERS_RAM + 4u;
	const uint8_t held = eeprom_held;
	cycles((held != 0u) ? 78 : 76);
	if (held != 0u)
	{
		cycles(16);
		return shifted;
	}
	cycles(10);
	eeprom_words_write(data, shifted_back, ignored, zero);
	return shifted_back;
}

/* The test menu's EEPROM test: reads the EEPROM's 0x40 words and keeps them in the spare, checks that it
   holds the patterns 0xFFFF, 0xAAAA, 0x5555 and 0 (eeprom_pattern_check), then puts the words kept back.
   Zero clear: a pattern did not read back (and the EEPROM is left with it). 'data_word' data line word, as the
   EEPROM reads and writes leave it (the original's D0). 'copy_end' left holding the end of the last record copy (the
   original's A1). */
uint32_t eeprom_pattern_test(uint32_t &data_word, bool &p_zero)
{
	uint32_t copy_end = 0;
	uint32_t write_outputs = 0;
	bool zero = p_zero;
	uint32_t ignored = 0, ignored_2 = 0;

	eeprom_count = 0x40u;
	eeprom_address = 0u;
	eeprom_buffer = SETTINGS_RECORD;
	cycles(86);
	ignored = eeprom_words_read(data_word);
	uint32_t from = SETTINGS_RECORD;
	uint32_t to = SETTINGS_SPARE;
	uint16_t count = 0x3Fu;
	uint16_t left = 0;
	cycles(24);
	do
	{
		mem_write16(to, mem_read16(from));
		left = count - 1u;
		count = left;
		from += 2u;
		to += 2u;
		cycles((left != 0xFFFFu) ? 22 : 26);
	} while (left != 0xFFFFu);
	uint16_t pattern = 0xFFFFu;
	cycles(26);
	data_word = eeprom_pattern_check(pattern, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		pattern = 0xAAAAu;
		cycles(26);
		data_word = eeprom_pattern_check(pattern, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			pattern = 0x5555u;
			cycles(26);
			data_word = eeprom_pattern_check(pattern, zero);
			cycles((!zero) ? 10 : 8);
			if (zero)
			{
				pattern = 0u;
				cycles(26);
				data_word = eeprom_pattern_check(pattern, zero);
				cycles((!zero) ? 10 : 8);
				if (zero)
				{
					to = SETTINGS_RECORD;
					from = SETTINGS_SPARE;
					count = 0x3Fu;
					cycles(24);
					do
					{
						mem_write16(to, mem_read16(from));
						left = count - 1u;
						count = left;
						from += 2u;
						to += 2u;
						cycles((left != 0xFFFFu) ? 22 : 26);
					} while (left != 0xFFFFu);
					eeprom_count = 0x40u;
					eeprom_address = 0u;
					eeprom_buffer = SETTINGS_RECORD;
					cycles(74);
					eeprom_words_write(data_word, ignored_2, write_outputs, zero);
				}
			}
		}
	}
	cycles(28);
	copy_end = to;
	p_zero = zero;
	return copy_end;
}

/* Fills the record's 0x40 words with the pattern, writes them to the EEPROM, reads them back and compares:
   zero set when every word reads back (count 0), clear at the first that does not. 'count_left' left with the words
   left at a mismatch, 0 when all match (the original's D0). */
uint32_t eeprom_pattern_check(uint16_t pattern, bool &p_zero)
{
	uint32_t count_left = 0;
	uint32_t read_outputs = 0;
	bool zero = p_zero;
	uint32_t ignored = 0, ignored_2 = 0;

	uint32_t count = 0x3Fu;
	uint32_t word = SETTINGS_RECORD;
	cycles(16);
	uint16_t left = 0;
	do
	{
		mem_write16(word, pattern);
		left = count - 1u;
		count = left;
		word += 2u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	eeprom_count = 0x40u;
	eeprom_address = 0u;
	eeprom_buffer = SETTINGS_RECORD;
	cycles(74);
	eeprom_words_write(count, ignored, ignored_2, zero);
	cycles(18);
	read_outputs = eeprom_words_read(count);
	word = SETTINGS_RECORD;
	count = 0x3Fu;
	cycles(16);
	for (;;)
	{
		const uint16_t read_back = mem_read16(word);
		zero = (uint16_t)(pattern - read_back) == 0u;
		word += 2u;
		cycles((pattern != read_back) ? 18 : 16);
		if (pattern != read_back)
			break;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
		if (left == 0xFFFFu)
		{
			zero = true;
			count = 0u;
			cycles(4);
			break;
		}
	}
	cycles(16);
	count_left = count;
	p_zero = zero;
	return count_left;
}

/* With the outputs held, reads eeprom_count words from the EEPROM's eeprom_address on into eeprom_buffer:
   a READ command for each, then sixteen bits clocked in from 0x804020's bit 0. Hands back the last word
   (D0) and the outputs' word (D2). 'data_word' data line word, left with the last word read (the original's D0).
   'final_outputs' left with the output bits (the original's D2). */
uint32_t eeprom_words_read(uint32_t data_word)
{
	uint32_t final_outputs = 0;
	uint32_t ignored = 0;

	hw_output_inhibit = 1u;
	uint32_t outputs = 0u;
	uint32_t buffer = eeprom_buffer;
	uint16_t count = (uint16_t)(eeprom_count - 1u);
	uint16_t command = (eeprom_address & 0x3Fu) | EEPROM_READ;
	uint16_t left = 0;
	cycles(80);
	do
	{
		cycles(18);
		eeprom_command_send(command, data_word, ignored, outputs);
		uint16_t bits = 0xFu;
		uint16_t more_bits = 0;
		data_word = 0u;
		cycles(12);
		do
		{
			data_word = (uint16_t)(data_word * 2u);
			cycles(22);
			outputs = eeprom_clock_pulse(outputs);
			data_word = data_word | (io_read16(IO_804020) & 1u);
			more_bits = bits - 1u;
			bits = more_bits;
			cycles((more_bits != 0xFFFFu) ? 38 : 42);
		} while (more_bits != 0xFFFFu);
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		outputs = outputs & ~EEPROM_SELECT;
		cycles(26);
		outputs = coin_outputs_write(outputs);
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		mem_write16(buffer, data_word);
		command++;
		left = count - 1u;
		count = left;
		buffer += 2u;
		cycles((left != 0xFFFFu) ? 22 : 26);
	} while (left != 0xFFFFu);
	hw_output_inhibit = 0u;
	cycles(32);
	final_outputs = outputs;
	return final_outputs;
}

/* With the outputs held, enables writing (EWEN), then for each of eeprom_count words from eeprom_buffer
   erases the EEPROM's word at eeprom_address on and writes it (its sixteen bits clocked out on the data
   line), waiting for the EEPROM after each. Zero set and D1 = 0 when all are written, zero clear and
   D1 = 1 when the EEPROM did not get ready. Hands back the last word's shifted bits (D0's low word) and the
   outputs' word (D2). 'data_word' data line word, left with the last word shifted (the original's D0). 'shifted_out'
   data bit shifted out, left 0 on success, 1 on a timeout (the original's D1). 'final_outputs' left with the output
   bits (the original's D2). */
void eeprom_words_write(uint32_t &data_word, uint32_t &shifted_out, uint32_t &final_outputs, bool &p_zero)
{
	bool zero = p_zero;
	bool extend = false;
	shifted_out = 0; uint32_t ignored = 0;

	hw_output_inhibit = 1u;
	uint32_t outputs = 0u;
	uint16_t command = EEPROM_ENABLE_WRITE;
	cycles(46);
	eeprom_command_send(command, data_word, ignored, outputs);
	outputs = outputs & ~EEPROM_SELECT;
	cycles(26);
	outputs = coin_outputs_write(outputs);
	cycles(18);
	outputs = eeprom_clock_pulse(outputs);
	uint32_t buffer = eeprom_buffer;
	uint16_t count = (uint16_t)(eeprom_count - 1u);
	command = eeprom_address;
	cycles(44);
	for (;;)
	{
		command = (command & 0x3Fu) | EEPROM_ERASE;
		cycles(34);
		eeprom_command_send(command, data_word, ignored, outputs);
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		outputs = outputs & ~EEPROM_SELECT;
		cycles(26);
		outputs = coin_outputs_write(outputs);
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		cycles(18);
		eeprom_ready_wait(data_word, outputs, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			command = (command & 0x3Fu) | EEPROM_WRITE;
			cycles(34);
			eeprom_command_send(command, data_word, shifted_out, outputs);
			uint16_t bits = 0xFu;
			uint16_t more_bits = 0;
			data_word = mem_read16(buffer);
			buffer += 2u;
			cycles(16);
			do
			{
				/* the word's top bit, shifted out into X, onto the data line */
				extend = (uint16_t)(data_word * 2u) < data_word;
				data_word = (uint16_t)(data_word * 2u);
				shifted_out = (m68k_shift(M68K_ROXR, (uint16_t)shifted_out, 1u, extend, 16) >> 3) & EEPROM_DATA_IN;
				outputs = outputs & ~EEPROM_DATA_IN;
				outputs = outputs | shifted_out;
				cycles(62);
				outputs = coin_outputs_write(outputs);
				cycles(18);
				outputs = eeprom_clock_pulse(outputs);
				more_bits = bits - 1u;
				bits = more_bits;
				cycles((more_bits != 0xFFFFu) ? 10 : 14);
			} while (more_bits != 0xFFFFu);
			outputs = outputs & ~EEPROM_SELECT;
			cycles(26);
			outputs = coin_outputs_write(outputs);
			cycles(18);
			outputs = eeprom_clock_pulse(outputs);
			cycles(18);
			outputs = eeprom_clock_pulse(outputs);
			cycles(18);
			eeprom_ready_wait(data_word, outputs, zero);
			cycles((!zero) ? 10 : 12);
			if (zero)
			{
				outputs = outputs & ~EEPROM_CLOCK;
				cycles(26);
				outputs = coin_outputs_write(outputs);
				command++;
				const uint16_t left = count - 1u;
				count = left;
				cycles((left != 0xFFFFu) ? 14 : 18);
				if (left != 0xFFFFu)
					continue;
				hw_output_inhibit = 0u;
				zero = true;
				shifted_out = 0u;
				cycles(36);
				break;
			}
		}
		hw_output_inhibit = 0u;
		zero = false;
		shifted_out = 1u;
		cycles(36);
		break;
	}
	final_outputs = outputs;
	p_zero = zero;
}

/* Selects the EEPROM and clocks it until its data out (0x804020's bit 0) goes high (ready), then deselects
   it: zero set. Gives up after 0x2FFFF tries: zero clear, the EEPROM left selected. 'ready_word' low word left with
   the last ready bit read (the original's D0). 'output_bits' output bits in, low word left as last written (the
   original's D2). */
void eeprom_ready_wait(uint32_t &ready_word, uint32_t &output_bits, bool &p_zero)
{
	uint16_t ready_bit = (uint16_t)ready_word;
	uint32_t outputs = output_bits;

	outputs = (uint16_t)(outputs | EEPROM_SELECT);
	cycles(26);
	outputs = coin_outputs_write(outputs);
	uint32_t tries = settings_eeprom_ready_wait_data_ADDRESS;    /* 0x2FFFF, a number */
	cycles(12);
	uint16_t ready = 0;
	do
	{
		const uint32_t tries_before = tries;
		tries = tries_before - 1u;
		cycles((tries_before == 1u) ? 18 : 16);
		if (tries_before == 1u)
		{
			cycles(20);
			set_low_word(ready_word, ready_bit);
			set_low_word(output_bits, outputs);
			p_zero = false;
			return;
		}
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		ready = io_read16(IO_804020) & 1u;
		ready_bit = ready;
		cycles((ready == 0u) ? 34 : 32);
	} while (ready == 0u);
	outputs = outputs & 0xBFFFu;    /* (~EEPROM_SELECT, as a word) */
	cycles(26);
	outputs = coin_outputs_write(outputs);
	cycles(18);
	outputs = eeprom_clock_pulse(outputs);
	cycles(20);
	set_low_word(ready_word, ready_bit);
	set_low_word(output_bits, outputs);
	p_zero = true;
}

/* Selects the EEPROM and clocks out the ten bits of a command (its start bit, opcode and address: the
   command's bits 9 to 0, top first) on the data line. Hands back the last bit's data line (D0's low word),
   the command shifted out (D1's low word) and the outputs' word (D2's low word). 'data_line' the data line bit in
   its low word (the original's D0). 'shifted_out' the command shifted out in its low word (the original's D1).
   'output_word' the outputs' word in its low word (the original's D2). */
void eeprom_command_send(uint16_t command, uint32_t &data_line, uint32_t &shifted_out, uint32_t &output_word)
{
	uint16_t data_bit = (uint16_t)data_line;
	uint32_t outputs = output_word;
	bool extend = false;

	outputs = (uint16_t)(outputs | EEPROM_SELECT);
	cycles(26);
	outputs = coin_outputs_write(outputs);
	uint16_t count = 9u;
	uint16_t shifted = (uint16_t)((uint32_t)command << 6);
	uint16_t left = 0;
	cycles(30);
	do
	{
		extend = shifted >> 15;
		shifted = (uint16_t)((uint32_t)shifted << 1);
		data_bit = (m68k_shift(M68K_ROXR, (uint16_t)data_bit, 1u, extend, 16) >> 3) & EEPROM_DATA_IN;
		outputs = (outputs & 0xEFFFu) | data_bit;
		cycles(66);
		outputs = coin_outputs_write(outputs);
		cycles(18);
		outputs = eeprom_clock_pulse(outputs);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	set_low_word(data_line, data_bit);
	shifted_out = (shifted_out & 0xFFFF0000u) | shifted;
	set_low_word(output_word, outputs);
}

/* Pulses the EEPROM's clock: writes the outputs' word with the clock bit set, then clear. */
uint32_t eeprom_clock_pulse(uint32_t outputs)
{
	outputs = outputs | EEPROM_CLOCK;
	cycles(26);
	outputs = coin_outputs_write(outputs);
	outputs = outputs & ~EEPROM_CLOCK;
	cycles(26);
	outputs = coin_outputs_write(outputs);
	cycles(16);
	return outputs;
}

/* Writes the outputs' word to 0x804040 with the coin outputs in it: coin_output_bits_a/_b and the coin
   counters' and lockouts' flags of coin_outputs (bits 2 and 3 as 0x10 and 0x20, bits 0 and 1 as they are).
   Hands back the word with only its bits 12-14 (the EEPROM's lines) kept. */
uint32_t coin_outputs_write(uint32_t outputs)
{
	outputs = outputs | coin_output_bits_b;
	outputs = outputs | coin_output_bits_a;
	const uint8_t flags = coin_outputs;
	cycles((flags & 4u) == 0u ? 50 : 48);
	if ((flags & 4u) != 0u)
	{
		outputs = outputs | 0x10u;
		cycles(8);
	}
	const uint8_t flags_2 = coin_outputs;
	cycles((flags_2 & 8u) == 0u ? 26 : 24);
	if ((flags_2 & 8u) != 0u)
	{
		outputs = outputs | 0x20u;
		cycles(8);
	}
	const uint8_t flags_3 = coin_outputs;
	cycles((flags_3 & 1u) == 0u ? 26 : 24);
	if ((flags_3 & 1u) != 0u)
	{
		outputs = outputs | 1u;
		cycles(8);
	}
	const uint8_t flags_4 = coin_outputs;
	cycles((flags_4 & 2u) == 0u ? 26 : 24);
	if ((flags_4 & 2u) != 0u)
	{
		outputs = outputs | 2u;
		cycles(8);
	}
	io_write16(IO_804040, outputs);
	outputs = outputs & ~0x8FFFu;
	cycles(40);
	return outputs;
}
