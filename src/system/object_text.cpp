/**
 *    Name:        system/object_text.cpp
 *    Description: the object text tasks: texts written a character at a time as objects into the object RAM
 *                 (and its copy), or erased
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A text task's table (its entry's data) holds a word offset for each text, by the task's arg1 (bit 15
 *    set: erase the text instead). A text: the word offset of its first object from 0x708FB0, then its
 *    lines, each a header (its x, its y and the attribute: words in the word texts; in the byte texts the x
 *    and the y two bytes each, the attribute one) and its characters, ended by 0xFFFF (word texts) or 0x2F
 *    (byte texts); a 0 ends the text. An object is its x (with the put bank), its y, its tile and its
 *    attribute. A character object is written twice: into the object RAM at 0x708FB0... and into its
 *    copy 0x207050 further on (from 0x910000). The task's tag is the frames it sleeps after each character
 *    (0 for none); its scratch byte +0x17 the text's y offset.
 */
#include "game.h"

/* From an object in the object RAM to its copy. */
static constexpr uint32_t OBJECT_COPY_OFFSET = 0x207050u;

/* A text task's start: its tag (the frames it sleeps after each character) 'tag' while the scene service
   is on, else 0 (all at once); its y offset (scratch byte +0x17) 'y_offset'. Returns the task. The
   original has it in five of its entries (the sixth, task_9_entry, tests credits_started too). */
static ram_ptr<struct task> text_task_start(uint8_t tag, uint8_t y_offset)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->tag = 0u;
	const uint8_t service_off = scene_service_off;
	cycles((service_off != 0u) ? 54 : 52);
	if (service_off == 0u)
	{
		task->tag = tag;
		cycles(16);
	}
	task->scratch_17 = y_offset;
	/* clr.b for a y offset of 0, move.b otherwise */
	cycles((y_offset == 0u) ? 28 : 38);
	return task;
}

/* The end of a text: the object RAM's copy asked for, scene_busy cleared, and the task ends and frees
   its slot (task_exit_free does not return). */
static void text_end(void)
{
	cycles(18);
	objram_copy_req_post();
	scene_busy = 0u;
	cycles(26);
	task_exit_free();
}

/* Erases a byte text ('text' past its first object's offset, its objects from 'at'): zeros over each of
   its characters' objects but the spaces, line by line, to its end (text_end). The original has it in
   both object_text_bytes_step and object_text_bytes_put_and_exit. */
static void text_erase_bytes(uint32_t text, uint32_t at)
{
	for (;;)
	{
		const uint32_t zero = 0u;
		text += 5u;
		cycles(12);
		for (;;)
		{
			const uint8_t character = mem_read8(text);
			text++;
			cycles((character == 0u) ? 22 : 24);
			if (character == 0u)
			{
				text_end();
				return;
			}
			cycles((character == 0x2Fu) ? 18 : 16);
			if (character == 0x2Fu)
				break;
			cycles((character == 0x20u) ? 18 : 16);
			if (character != 0x20u)
			{
				io_write32(at, zero);
				io_write32(at + 4u, zero);
				at += OBJECT_COPY_OFFSET;
				io_write32(at, zero);
				at += 4u;
				io_write32(at, zero);
				at = at + 4u - OBJECT_COPY_OFFSET;
				cycles(88);
			}
			cycles(10);
		}
	}
}

/* A byte text line's header at p_text: the position longword of its first character (p_position: in the
   high word the x (object_text_alt_tile in its place on a text's first line with the scene service off)
   plus 0x40, with the put bank; in the low word the y, its low byte plus the task's y offset, then
   inverted, and the word plus one) and its attribute (p_attribute, 5 bits). p_text left at its first character.
   The original has it in both object_text_bytes_step and object_text_bytes_put_and_exit. */
static void text_line_start_bytes(uint32_t &p_text, ram_ptr<struct task> task, uint32_t &p_position, uint16_t &p_attribute)
{
	uint32_t text = p_text;

	uint32_t position = (uint16_t)((uint32_t)mem_read8(text) << 8);
	text++;
	position |= mem_read8(text);
	const uint8_t erased_before = task->scratch_15;
	text++;
	cycles((erased_before != 0u) ? 68 : 66);
	if (erased_before == 0u)
	{
		const uint8_t service_off = scene_service_off;
		cycles((service_off == 0u) ? 22 : 20);
		if (service_off != 0u)
		{
			position = object_text_alt_tile;
			cycles(12);
		}
	}
	position = (uint16_t)((position + 0x40u) | put_bank);
	position = (position << 16) | (position >> 16) | mem_read8(text);
	text++;
	position = (position & ~0xFFFFu) | (uint16_t)(position << 8) | mem_read8(text);
	set_low_byte(position, position + task->scratch_17);
	position = (position & ~0xFFu) | (uint8_t)~position;
	set_low_word(position, position + 1u);
	text++;
	p_attribute = mem_read8(text) & 0x1Fu;
	text++;
	cycles(98);
	p_text = text;
	p_position = position;
}

/* The text task 0x0A: word text (object_text_task_a_entry_data), 6 frames a character with the scene
   service on, y offset 0xFF. */
void task_a_entry(void)
{
	const ram_ptr<struct task> task = text_task_start(6u, 0xFFu);
	object_text_words_step(object_text_task_a_entry_data_ADDRESS, task);
}

/* The text task 0x09: word text (object_text_task_9_entry_data), 9 frames a character once credits have
   started, else 3 with the scene service on; y offset 0. */
void task_9_entry(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->tag = 0u;
	const uint8_t started = credits_started;
	cycles((started == 0u) ? 54 : 52);
	if (started == 0u)
	{
		const uint8_t service_off = scene_service_off;
		cycles((service_off != 0u) ? 22 : 20);
		if (service_off == 0u)
		{
			task->tag = 3u;
			cycles(16);
		}
	}
	else
	{
		task->tag = 9u;
		cycles(26);
	}
	task->scratch_17 = 0u;
	cycles(28);
	object_text_words_step(object_text_task_9_entry_data_ADDRESS, task);
}

/* Writes the word text the task's arg1 picks from the table at 'table' (or erases it, arg1's bit 15
   set), a character object at a time, sleeping the task's tag in frames after each; a character up to
   0x80 is looked up in object_text_words_step_data and is 2 pixels narrower. The task ends with the
   text. */
void object_text_words_step(uint32_t table, ram_ptr<struct task> task)
{
	uint32_t text = table;

	task->scratch_15 = 0u;
	uint16_t pick = task->arg1;
	const bool erase = pick >> 15;
	pick = (uint16_t)((uint32_t)pick << 1);
	cycles(erase ? 46 : 48);
	if (erase)
	{
		text += (int16_t)mem_read16(text + (int16_t)pick);
		uint32_t at = 0x708FB0u + mem_read16(text);
		text += 2u;
		cycles(58);
		for (;;)
		{
			const uint32_t zero = 0u;
			text += 6u;
			cycles(12);
			for (;;)
			{
				const uint16_t character = mem_read16(text);
				text += 2u;
				cycles((character == 0u) ? 18 : 20);
				if (character == 0u)
				{
					text_end();
					return;
				}
				cycles((character == 0xFFFFu) ? 18 : 16);
				if (character == 0xFFFFu)
					break;
				io_write32(at, zero);
				io_write32(at + 4u, zero);
				at += OBJECT_COPY_OFFSET;
				io_write32(at, zero);
				at += 4u;
				io_write32(at, zero);
				at = at + 4u - OBJECT_COPY_OFFSET;
				cycles(102);
			}
		}
	}
	text += (int16_t)mem_read16(text + (int16_t)pick);
	uint32_t at = 0x708FB0u + mem_read16(text);
	text += 2u;
	cycles(58);
	for (;;)
	{
		/* The line's header: as text_line_start_bytes, in words. */
		uint32_t position = mem_read16(text);
		const uint8_t erased_before = task->scratch_15;
		text += 2u;
		cycles((erased_before != 0u) ? 38 : 36);
		if (erased_before == 0u)
		{
			const uint8_t service_off = scene_service_off;
			cycles((service_off == 0u) ? 22 : 20);
			if (service_off != 0u)
			{
				position = object_text_alt_tile;
				cycles(12);
			}
		}
		position = (uint16_t)((position + 0x40u) | put_bank);
		position = (position << 16) | (position >> 16) | mem_read16(text);
		set_low_byte(position, position + task->scratch_17);
		position = (position & ~0xFFu) | (uint8_t)~position;
		set_low_word(position, position + 1u);
		text += 2u;
		const uint16_t attribute = mem_read16(text);
		text += 2u;
		cycles(60);
		for (;;)
		{
			uint16_t character = mem_read16(text);
			text += 2u;
			cycles((character == 0u) ? 18 : 20);
			if (character == 0u)
			{
				text_end();
				return;
			}
			cycles((character != 0xFFFFu) ? 18 : 16);
			if (character == 0xFFFFu)
				break;
			bool narrow = false;
			cycles((character > 0x80u) ? 22 : 20);
			if (character <= 0x80u)
			{
				character = object_text_words_step_data[(int16_t)character / 2];
				narrow = true;
				cycles(18);
			}
			io_write32(at, position);
			io_write16(at + 4u, character);
			io_write16(at + 6u, attribute);
			at += OBJECT_COPY_OFFSET;
			io_write32(at, position);
			at += 4u;
			io_write16(at, character);
			at += 2u;
			io_write16(at, attribute);
			position += 0xC0000u;
			at = at + 2u - OBJECT_COPY_OFFSET;
			cycles((!narrow) ? 130 : 128);
			if (narrow)
			{
				position -= 0x20000u;
				cycles(16);
			}
			const uint8_t tag = task->tag;
			const uint16_t sleep_frames = tag;
			cycles((tag == 0u) ? 26 : 24);
			if (tag == 0u)
				continue;
			cycles(18);
			objram_copy_req_post();
			cycles(18);
			task_sleep(sleep_frames);
			cycles(10);
		}
		task->scratch_15 = 1u;
		cycles(26);
	}
}

/* The text task 0x0B: byte text (object_text_task_b_entry_data), 6 frames a character with the scene
   service on, y offset 0xFE. */
void task_b_entry(void)
{
	const ram_ptr<struct task> task = text_task_start(6u, 0xFEu);
	object_text_bytes_step(object_text_task_b_entry_data_ADDRESS, task);
}

/* The text task 0x06: byte text (object_text_task_6_entry_data), 3 frames a character with the scene
   service on, y offset 0. */
void task_6_entry(void)
{
	const ram_ptr<struct task> task = text_task_start(3u, 0u);
	object_text_bytes_step(object_text_task_6_entry_data_ADDRESS, task);
}

/* Writes the byte text the task's arg1 picks from the table at 'table' (or erases it, arg1's bit 15
   set), a character object at a time (tile character - 0x7F80; a space leaves its place empty),
   sleeping the task's tag in frames after each. The task ends with the text. */
void object_text_bytes_step(uint32_t table, ram_ptr<struct task> task)
{
	uint32_t text = table;

	task->scratch_15 = 0u;
	uint16_t pick = task->arg1;
	const bool erase = pick >> 15;
	pick = (uint16_t)((uint32_t)pick << 1);
	cycles(erase ? 46 : 48);
	if (erase)
	{
		text += (int16_t)mem_read16(text + (int16_t)pick);
		const uint32_t at = 0x708FB0u + mem_read16(text);
		text += 2u;
		cycles(58);
		text_erase_bytes(text, at);
		return;
	}
	text += (int16_t)mem_read16(text + (int16_t)pick);
	uint32_t at = 0x708FB0u + mem_read16(text);
	text += 2u;
	cycles(58);
	for (;;)
	{
		uint32_t position = 0;
		uint16_t attribute = 0;
		text_line_start_bytes(text, task, position, attribute);
		for (;;)
		{
			uint16_t character = mem_read8(text);
			text++;
			cycles((character == 0u) ? 22 : 24);
			if (character == 0u)
			{
				text_end();
				return;
			}
			cycles((character != 0x2Fu) ? 18 : 16);
			if (character == 0x2Fu)
				break;
			cycles((character == 0x20u) ? 18 : 16);
			if (character != 0x20u)
			{
				character -= 0x7F80u;
				io_write32(at, position);
				io_write16(at + 4u, character);
				io_write16(at + 6u, attribute);
				at += OBJECT_COPY_OFFSET;
				io_write32(at, position);
				at += 4u;
				io_write16(at, character);
				at += 2u;
				io_write16(at, attribute);
				at = at + 2u - OBJECT_COPY_OFFSET;
				cycles(108);
			}
			const uint8_t tag = task->tag;
			const uint16_t sleep_frames = tag;
			position += 0xC0000u;
			cycles((tag == 0u) ? 42 : 40);
			if (tag == 0u)
				continue;
			cycles(18);
			objram_copy_req_post();
			cycles(18);
			task_sleep(sleep_frames);
			cycles(10);
		}
		task->scratch_15 = 1u;
		cycles(26);
	}
}

/* The text task 0x0D: byte text with marks (object_text_task_d_entry_data), 6 frames a character with
   the scene service on, y offset 0xFC. */
void task_d_entry(void)
{
	const ram_ptr<struct task> task = text_task_start(6u, 0xFCu);
	object_text_bytes_put_and_exit(object_text_task_d_entry_data_ADDRESS, task);
}

/* The text task 0x0C: byte text with marks (object_text_task_c_entry_data), 3 frames a character with
   the scene service on, y offset 0. */
void task_c_entry(void)
{
	const ram_ptr<struct task> task = text_task_start(3u, 0u);
	object_text_bytes_put_and_exit(object_text_task_c_entry_data_ADDRESS, task);
}

/* object_text_bytes_step's text with marks: a character below 0x20 is a mark, looked up in
   object_text_bytes_put_and_exit_data (marks 1, 2 and 3 go over the character before: 0xC back, so that
   they take no room, and 0x10 off in the low word); the others as there (object_char_put). The task ends with the text. */
void object_text_bytes_put_and_exit(uint32_t table, ram_ptr<struct task> task)
{
	uint32_t text = table;

	task->scratch_15 = 0u;
	uint16_t pick = task->arg1;
	const bool erase = pick >> 15;
	pick = (uint16_t)((uint32_t)pick << 1);
	cycles(erase ? 46 : 48);
	if (erase)
	{
		text += (int16_t)mem_read16(text + (int16_t)pick);
		const uint32_t at = 0x708FB0u + mem_read16(text);
		text += 2u;
		cycles(58);
		text_erase_bytes(text, at);
		return;
	}
	text += (int16_t)mem_read16(text + (int16_t)pick);
	uint32_t at = 0x708FB0u + mem_read16(text);
	text += 2u;
	cycles(58);
	for (;;)
	{
		uint32_t position = 0;
		uint16_t attribute = 0;
		text_line_start_bytes(text, task, position, attribute);
		for (;;)
		{
			uint16_t character = mem_read8(text);
			text++;
			cycles((character == 0u) ? 22 : 24);
			if (character == 0u)
			{
				text_end();
				return;
			}
			cycles((character != 0x2Fu) ? 18 : 16);
			if (character == 0x2Fu)
				break;
			cycles((character < 0x20u) ? 18 : 16);
			if (character < 0x20u)
			{
				const uint8_t mark = (uint8_t)character;
				character = object_text_bytes_put_and_exit_data[(int16_t)((character - 1u) * 2u) / 2];
				const uint32_t mark_bit = shl32(1u, (int)(mark & 0x1Fu));
				cycles((0xEu & mark_bit) == 0u ? 54 : 52);
				if ((0xEu & mark_bit) == 0u)
				{
					cycles(18);
					at = object_char_put(character, attribute, position, at);
					cycles(10);
				}
				else
				{
					position -= 0xC0010u;
					cycles(34);
					at = object_char_put(character, attribute, position, at);
					position += 0x10u;
					cycles(26);
				}
			}
			else
			{
				cycles((character == 0x20u) ? 10 : 8);
				if (character != 0x20u)
				{
					character -= 0x7F80u;
					cycles(26);
					at = object_char_put(character, attribute, position, at);
				}
			}
			const uint8_t tag = task->tag;
			const uint16_t sleep_frames = tag;
			position += 0xC0000u;
			cycles((tag == 0u) ? 42 : 40);
			if (tag == 0u)
				continue;
			cycles(18);
			objram_copy_req_post();
			cycles(18);
			task_sleep(sleep_frames);
			cycles(10);
		}
		task->scratch_15 = 1u;
		cycles(26);
	}
}

/* Puts one character object ('tile', 'attribute', and 'position' its x and y longword) at 'at' and at its
   copy 0x207050 further on. Returns the next object's place. */
uint32_t object_char_put(uint16_t tile, uint16_t attribute, uint32_t position, uint32_t at)
{
	io_write32(at, position);
	io_write16(at + 4u, tile);
	io_write16(at + 6u, attribute);
	at += OBJECT_COPY_OFFSET;
	io_write32(at, position);
	at += 4u;
	io_write16(at, tile);
	at += 2u;
	io_write16(at, attribute);
	at = at + 2u - OBJECT_COPY_OFFSET;
	cycles(116);
	return at;
}
