/**
 *    Name:        system/sprite.cpp
 *    Description: the sprite position longs, and the sprite texts, frames, hex digits and strips put as objects
 *                 into both object RAM copies; the frame's sprite pass (the object queues restored, the objects
 *                 emitted in drawing order, the unused slots cleared and the object RAM banks flipped) and its
 *                 drawing orders (the fight's, one without the players, one with the stage script's overlay)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    An object is 8 bytes: its x word (with its bank bits), its y word, its tile and its attributes; the
 *    position long of a "header" holds x in its high word and y in its low.
 */
#include "game.h"
#include "game/frame_delay.h"

namespace
{
/* The texts' bytes: the end of a text, the start of its next line, a space (no object put). */
constexpr uint8_t TEXT_END = 0x00u;
constexpr uint8_t TEXT_NEW_LINE = 0x2Fu;
constexpr uint8_t TEXT_SPACE = 0x20u;

/* The objects of the texts and frames start here in object RAM; each is written twice, here and at the
   same place of the second copy, this far on. */
constexpr uint32_t TEXT_OBJECTS = 0x708FB0u;
constexpr uint32_t OBJECT_COPY_DISTANCE = 0x207050u;

/* The players' blocks as the original addresses them (with the top byte set). */
constexpr uint32_t PLAYER_1_BLOCK = 0xFFFF844Eu;
constexpr uint32_t PLAYER_2_BLOCK = 0xFFFF884Eu;

/* Emits the class-0xC object at object (as the original addresses it, the top byte set) when it is active
   and on screen (its first two bytes). gate_side1 and gate_side2 in the original (two copies). 'origin_x' the screen
   x of the last object emitted (the original's D0). 'origin_y' the screen y of the last object emitted (the
   original's D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2).
   'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's
   D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list
   (the original's A0). */
void gate_class_c_object(uint32_t object, uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot)
{
	const uint8_t active = RAM8(object & 0xFFFFFFu);
	cycles((active == 0u) ? 22 : 20);
	if (active != 0u)
	{
		const uint8_t onscreen = RAM8((object & 0xFFFFFFu) + 1u);
		cycles((onscreen == 0u) ? 22 : 20);
		if (onscreen != 0u)
		{
			origin_y = 0;
			cycles(18);
			emit_object(pointer_to(object), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
			return;
		}
	}
	cycles(16);
}
}

/* Writes an object (its position long, tile and attributes) at p_slot and at the same place of the second
   object RAM copy, and moves p_slot to the next object. */
void sprite::put_both_copies(uint32_t &p_slot, uint32_t xy, uint16_t tile, uint16_t attr)
{
	io_write32(p_slot, xy);
	io_write16(p_slot + 4u, tile);
	io_write16(p_slot + 6u, attr);
	io_write32(p_slot + OBJECT_COPY_DISTANCE, xy);
	io_write16(p_slot + OBJECT_COPY_DISTANCE + 4u, tile);
	io_write16(p_slot + OBJECT_COPY_DISTANCE + 6u, attr);
	p_slot += 8u;
}

/* 0x006610: draws the long value as eight hex digits (draw_word, the high word first). 'slot' the object slot the
   digits go to (the original's A0). */
void sprite::text_lib(uint32_t value, uint32_t started, uint16_t attr, uint32_t slot)
{
	uint32_t drawn_byte = 0;
	value = (value << 16) | (value >> 16);
	cycles(22);
	draw_word((uint16_t)value, attr, drawn_byte, started, slot);
	value = (value << 16) | (value >> 16);
	cycles(4);
	draw_word((uint16_t)value, attr, drawn_byte, started, slot);
}

/* A sprite position long from x and y: x in put_bank's bank (sprite::header_e000). */
uint32_t sprite::header(uint32_t x, uint16_t y)
{
	x = x | put_bank;
	cycles(12);
	return sprite::header_e000(x, y);
}

/* A sprite position long from x and y: x + 0x40 in the high word; y negated in the low (the original's NOT
   of its low byte and +1, its high byte kept). */
uint32_t sprite::header_e000(uint32_t x, uint16_t y)
{
	x = (uint16_t)(x + 0x40u);
	x = (x << 16) | (x >> 16) | (uint16_t)(((y & ~0xFFu) | (uint8_t)~y) + 1u);
	cycles(40);
	return x;
}

/* A sprite position long from x and y in bank 0xE000: x + 0x40 in the high word; y's low byte negated in
   the low. */
uint32_t sprite::header_e040(uint32_t x, uint16_t y)
{
	x = (uint16_t)((x | 0xE000u) + 0x40u);
	x = (x << 16) | (x >> 16) | (uint16_t)((uint8_t)~y + 1u);
	cycles(48);
	return x;
}

/* Clears the bank override and puts the sprite text text_id (sprite::text_put). */
void sprite::text_put_plain(uint16_t text_id)
{
	put_bank_override = 0u;
	cycles(16);
	sprite::text_put(text_id);
}

/* Puts the sprite text text_id (the table 0x01C4D4) as objects from 0x708FB0 plus the entry's offset word,
   or clears it (sprite::text_clear) when its top bit is set; then clears the bank override and posts the
   copy. A line is an x word (big-endian, + 0x40, in put_bank or the override's bank), a y word (negated,
   the original's NOT of its low byte and +1) and an attribute byte (its low 5 bits); a character is tile
   0x8080 plus its code, 12 pixels apart, a space leaving its place. */
void sprite::text_put(uint16_t text_id)
{
	const bool clear = (uint8_t)text_id >> 7;
	const uint16_t offset = (uint16_t)((text_id & ~0xFFu) | (uint8_t)((uint32_t)text_id << 1));
	cycles(clear ? 18 : 20);
	if (clear)
	{
		sprite::text_clear(offset);
		return;
	}
	uint32_t text = sprite_text_put_data_2_ADDRESS + (int16_t)TABLE16(sprite_text_put_data_2, (uint32_t)(int16_t)offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(text);
	text += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = (uint16_t)((uint32_t)DATA8(text) << 8);
		text++;
		xy = (uint16_t)(((xy | DATA8(text)) + 0x40u) | put_bank);
		const uint16_t override = put_bank_override;
		text++;
		cycles((override == 0u) ? 88 : 86);
		if (override != 0u)
		{
			xy = (xy & 0x1FFFu) | put_bank_override;
			cycles(20);
		}
		xy = (xy << 16) | (xy >> 16);
		xy |= DATA8(text);
		text++;
		set_low_word(xy, (uint16_t)(xy << 8) | DATA8(text));
		set_low_byte(xy, (uint8_t)~xy);
		set_low_word(xy, xy + 1u);
		text++;
		const uint16_t attr = DATA8(text) & 0x1Fu;
		text++;
		cycles(66);
		for (;;)
		{
			const uint16_t character = DATA8(text);
			text++;
			cycles((character == TEXT_END) ? 22 : 24);
			if (character == TEXT_END)
			{
				put_bank_override = 0u;
				cycles(26);
				objram_copy_req_post();
				return;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			cycles((character == TEXT_SPACE) ? 18 : 16);
			if (character != TEXT_SPACE)
			{
				sprite::put_both_copies(slot, xy, (uint16_t)(character - 0x7F80u), attr);
				cycles(108);
			}
			xy += 0xC0000u;
			cycles(30);
		}
	}
}

/* Clears the objects of the sprite text at offset (the table 0x01C4D4): each character's but a space's
   object filled with put_bank; then clears the bank override and posts the copy. */
void sprite::text_clear(uint16_t offset)
{
	uint32_t text = sprite_text_put_data_2_ADDRESS + (int16_t)TABLE16(sprite_text_put_data_2, (uint32_t)(int16_t)offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(text);
	text += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t filler = put_bank;
		filler = (filler << 16) | (filler >> 16);
		text += 5u;
		cycles(28);
		for (;;)
		{
			const uint8_t character = DATA8(text);
			text++;
			cycles((character == TEXT_END) ? 22 : 24);
			if (character == TEXT_END)
			{
				put_bank_override = 0u;
				cycles(26);
				objram_copy_req_post();
				return;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			cycles((character == TEXT_SPACE) ? 18 : 16);
			if (character != TEXT_SPACE)
			{
				sprite::put_both_copies(slot, filler, (uint16_t)filler, (uint16_t)filler);
				cycles(100);
			}
			cycles(10);
		}
	}
}

/* Draws the parts of the sprite frame sprite_frame names (the table 0x01EFBA) into both object RAM copies
   from 0x708FB0 plus the entry's offset word, put_bank ORed into each part's x; or, with its top bit set,
   fills the entry's count of objects there with put_bank. An entry is the offset, an x word (+ 0x40), a y
   word (negated), a count of parts, and then either (count negative: its low byte the count) the frame
   (frame_lookup) and each part's tile and attributes, or one attributes word, the frame and each part's
   tile. A tile of 0 skips its part without counting it. Returns the frame's x, or the filler when it clears (the
   original's D2). 'last_attr' the last attributes, left as it was when it clears (the original's D1). 'frame_y' the
   y in its low word (the original's D3). 'last_part_x' the last part's x in its low word (the original's D4); both
   left as they were when it clears. */
uint32_t sprite::frame_put(uint16_t sprite_frame, uint32_t &last_attr, uint32_t &frame_y, uint32_t &last_part_x)
{
	const bool clear = (uint8_t)sprite_frame >> 7;
	sprite_frame = (uint16_t)((sprite_frame & ~0xFFu) | (uint8_t)((uint32_t)sprite_frame << 1));
	cycles(clear ? 18 : 20);
	if (clear)
	{
		const uint32_t entry = sprite_frame_put_data_ADDRESS + (int16_t)TABLE16(sprite_frame_put_data, (uint32_t)(int16_t)sprite_frame);
		uint32_t slot = TEXT_OBJECTS + DATA16(entry);
		uint16_t count = (uint16_t)(DATA16(entry + 6u) - 1u);
		uint32_t filler = put_bank;
		filler = (filler << 16) | (filler >> 16);
		cycles(110);
		do
		{
			sprite::put_both_copies(slot, filler, (uint16_t)filler, (uint16_t)filler);
			count = count - 1u;
			cycles((count != 0xFFFFu) ? 110 : 114);
		} while (count != 0xFFFFu);
		cycles(10);
		objram_copy_req_post();
		return filler;
	}
	uint32_t entry = sprite_frame_put_data_ADDRESS + (int16_t)TABLE16(sprite_frame_put_data, (uint32_t)(int16_t)sprite_frame);
	uint32_t slot = TEXT_OBJECTS + DATA16(entry);
	entry += 2u;
	const uint32_t x = (uint16_t)(DATA16(entry) + 0x40u);
	entry += 2u;
	uint16_t y = DATA16(entry);
	y = (uint16_t)(((y & ~0xFFu) | (uint8_t)~y) + 1u);
	/* (both set before the first part is put, and a frame puts at least one) */
	uint32_t attr = 0u;
	uint16_t part_x = 0u;
	entry += 2u;
	const uint16_t count_word = DATA16(entry);
	uint16_t count = count_word;
	entry += 2u;
	cycles((int16_t)count_word < 0 ? 128 : 130);
	if ((int16_t)count_word < 0)
	{
		count = (uint16_t)((count & 0xFFu) - 1u);
		entry += 2u;
		const uint16_t frame = DATA16(entry);
		entry += 2u;
		cycles(48);
		uint32_t offsets = frame_lookup(frame);
		for (;;)
		{
			const uint16_t tile = DATA16(entry);
			entry += 2u;
			cycles((tile == 0u) ? 18 : 20);
			if (tile == 0u)
			{
				entry += 2u;
				offsets += 4u;
				cycles(26);
				continue;
			}
			attr = DATA16(entry);
			part_x = mem_read16(offsets);
			offsets += 2u;
			const uint16_t part_y = (uint16_t)(mem_read16(offsets) + y);
			part_x = (uint16_t)((part_x + x) | put_bank);
			sprite::put_both_copies(slot, (uint32_t)part_x << 16 | part_y, tile, (uint16_t)attr);
			count = count - 1u;
			entry += 2u;
			offsets += 2u;
			cycles((count != 0xFFFFu) ? 166 : 170);
			if (count != 0xFFFFu)
				continue;
			break;
		}
		cycles(10);
		objram_copy_req_post();
	}
	else
	{
		count--;
		attr = DATA16(entry);
		entry += 2u;
		const uint16_t frame = DATA16(entry);
		entry += 2u;
		cycles(40);
		uint32_t offsets = frame_lookup(frame);
		for (;;)
		{
			const uint16_t tile = DATA16(entry);
			entry += 2u;
			cycles((tile == 0u) ? 18 : 20);
			if (tile == 0u)
			{
				offsets += 4u;
				cycles(18);
				continue;
			}
			part_x = mem_read16(offsets);
			offsets += 2u;
			const uint16_t part_y = (uint16_t)(mem_read16(offsets) + y);
			part_x = (uint16_t)((part_x + x) | put_bank);
			sprite::put_both_copies(slot, (uint32_t)part_x << 16 | part_y, tile, (uint16_t)attr);
			count = count - 1u;
			offsets += 2u;
			cycles((count != 0xFFFFu) ? 158 : 162);
			if (count != 0xFFFFu)
				continue;
			break;
		}
		cycles(10);
		objram_copy_req_post();
	}
	last_attr = attr;
	set_low_word(frame_y, y);
	set_low_word(last_part_x, part_x);
	return x;
}

/* As sprite::frame_put (its entry the low byte of frame_id times two), in the fixed bank 0x6000 in place of
   put_bank's (the clearing fills with put_bank still), each part 4 cycles quicker; when it clears, the three
   results are left as they were. 'last_attr' the last attributes (the original's D1). 'frame_y' the y in its low
   word (the original's D3). 'last_part_x' the last part's x in its low word (the original's D4). */
void sprite::frame_put_fixed(uint16_t frame_id, uint32_t &last_attr, uint32_t &frame_y, uint32_t &last_part_x)
{
	const bool clear = frame_id >> 7;
	const uint16_t offset = (uint8_t)((uint32_t)frame_id << 1);
	cycles(clear ? 18 : 20);
	if (clear)
	{
		const uint32_t entry = sprite_frame_put_data_ADDRESS + (int16_t)TABLE16(sprite_frame_put_data, offset);
		uint32_t slot = TEXT_OBJECTS + DATA16(entry);
		uint16_t count = (uint16_t)(DATA16(entry + 6u) - 1u);
		uint32_t filler = put_bank;
		filler = (filler << 16) | (filler >> 16);
		cycles(110);
		do
		{
			sprite::put_both_copies(slot, filler, (uint16_t)filler, (uint16_t)filler);
			count = count - 1u;
			cycles((count != 0xFFFFu) ? 110 : 114);
		} while (count != 0xFFFFu);
		cycles(10);
		objram_copy_req_post();
		return;
	}
	uint32_t entry = sprite_frame_put_data_ADDRESS + (int16_t)TABLE16(sprite_frame_put_data, offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(entry);
	uint32_t attr = 0u;
	entry += 2u;
	const uint16_t x = (uint16_t)(DATA16(entry) + 0x40u);
	entry += 2u;
	uint16_t y = DATA16(entry);
	y = (uint16_t)(((y & ~0xFFu) | (uint8_t)~y) + 1u);
	entry += 2u;
	const uint16_t count_word = DATA16(entry);
	uint16_t count = count_word;
	entry += 2u;
	cycles((int16_t)count_word < 0 ? 128 : 130);
	if ((int16_t)count_word < 0)
	{
		count = (uint16_t)((count & 0xFFu) - 1u);
		entry += 2u;
		/* (the original keeps the frame and then each part's x in the same register) */
		uint16_t frame_or_x = DATA16(entry);
		entry += 2u;
		cycles(48);
		uint32_t offsets = frame_lookup(frame_or_x);
		for (;;)
		{
			const uint16_t tile = DATA16(entry);
			entry += 2u;
			cycles((tile == 0u) ? 18 : 20);
			if (tile == 0u)
			{
				entry += 2u;
				offsets += 4u;
				cycles(26);
				continue;
			}
			attr = DATA16(entry);
			frame_or_x = mem_read16(offsets);
			offsets += 2u;
			const uint16_t part_y = (uint16_t)(mem_read16(offsets) + y);
			frame_or_x = (uint16_t)((frame_or_x + x) | 0x6000u);
			sprite::put_both_copies(slot, (uint32_t)frame_or_x << 16 | part_y, tile, (uint16_t)attr);
			count = count - 1u;
			entry += 2u;
			offsets += 2u;
			cycles((count != 0xFFFFu) ? 162 : 166);
			if (count != 0xFFFFu)
				continue;
			break;
		}
		cycles(10);
		objram_copy_req_post();
		last_attr = attr;
		set_low_word(frame_y, y);
		set_low_word(last_part_x, frame_or_x);
		return;
	}
	count--;
	attr = DATA16(entry);
	entry += 2u;
	uint16_t frame_or_x = DATA16(entry);
	entry += 2u;
	cycles(40);
	uint32_t offsets = frame_lookup(frame_or_x);
	for (;;)
	{
		const uint16_t tile = DATA16(entry);
		entry += 2u;
		cycles((tile == 0u) ? 18 : 20);
		if (tile == 0u)
		{
			offsets += 4u;
			cycles(18);
			continue;
		}
		frame_or_x = mem_read16(offsets);
		offsets += 2u;
		const uint16_t part_y = (uint16_t)(mem_read16(offsets) + y);
		frame_or_x = (uint16_t)((frame_or_x + x) | 0x6000u);
		sprite::put_both_copies(slot, (uint32_t)frame_or_x << 16 | part_y, tile, (uint16_t)attr);
		count = count - 1u;
		offsets += 2u;
		cycles((count != 0xFFFFu) ? 154 : 158);
		if (count != 0xFFFFu)
			continue;
		break;
	}
	cycles(10);
	objram_copy_req_post();
	last_attr = attr;
	set_low_word(frame_y, y);
	set_low_word(last_part_x, frame_or_x);
}

/* Puts the strip list (an attributes word, then tiles up to a 0 word) as objects at slot, from the position
   sprite::header makes of x and y, 16 pixels apart; then posts the copy. */
void sprite::strip_put(uint32_t x, uint16_t y, uint32_t slot, uint32_t list)
{
	cycles(18);
	uint32_t xy = sprite::header(x, y);
	const uint16_t attr = mem_read16(list);
	list += 2u;
	cycles(8);
	for (;;)
	{
		const uint16_t tile = mem_read16(list);
		cycles((tile == 0u) ? 18 : 16);
		if (tile == 0u)
			break;
		/* (the original reads the tile again for each copy) */
		io_write32(slot, xy);
		io_write16(slot + 4u, mem_read16(list));
		io_write16(slot + 6u, attr);
		io_write32(slot + OBJECT_COPY_DISTANCE, xy);
		io_write16(slot + OBJECT_COPY_DISTANCE + 4u, mem_read16(list));
		io_write16(slot + OBJECT_COPY_DISTANCE + 6u, attr);
		list += 2u;
		slot += 8u;
		xy += 0x100000u;
		cycles(134);
	}
	cycles(10);
	objram_copy_req_post();
}

/* Arms the sprite pass (marked done, the slot cursor at 0x2C0) and runs it (sprite::pass_copies). */
void sprite::pass_arm_shared(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	sprite_pass_armed = 0xFFu;
	sprite_pass_done = 1u;
	sprite_slot_cursor = 0x2C0u;
	cycles(78);
	sprite::pass_copies(origin_y, attributes, tile_count, scratch, queue_stack);
}

/* Clears turbo_mode, arms the sprite pass (marked done) and runs it (sprite::pass_copies); first, when the
   frame tick runs and the object RAM bank is the one last seen, it latches that bank to the video
   (0x8040E0), takes it as seen, clears the pending flip and refills the object RAM (obj_ram_refill). */
void sprite::pass_arm_latchable(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	turbo_mode = 0u;
	sprite_pass_armed = 0xFFu;
	sprite_pass_done = 1u;
	const uint8_t ticking = frame_tick_enabled;
	cycles((ticking == 0u) ? 70 : 68);
	if (ticking == 0u)
		sprite::pass_copies(origin_y, attributes, tile_count, scratch, queue_stack);
	else
	{
		const uint32_t bank_seen = objram_bank_seen;
		const uint16_t bank = objram_bank;
		cycles((bank_seen != bank) ? 34 : 32);
		if (bank_seen != bank)
			sprite::pass_copies(origin_y, attributes, tile_count, scratch, queue_stack);
		else
		{
			io_write16(IO_8040E0, objram_bank);
			objram_bank_seen = objram_bank;
			objram_flip_pending = 0u;
			cycles(78);
			obj_ram_refill(bank_seen);
			sprite::pass_copies(origin_y, attributes, tile_count, scratch, queue_stack);
		}
	}
}

/* The sprite pass: restores every object queue's count and stack from its saved copy, emits the objects
   from 0x708FA8 down (0x1F5 slots at most, sprite::order_a0), clears the slots left unused
   (sprite::list_clear), and flips the object RAM banks (sprite::pass_tail). */
void sprite::pass_copies(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t work = 0;	/* the order's origin_x, then list_clear's bank and pass_tail's columns */
	obj4_queue0_count = obj4_queue0_count_save;
	obj4_queue0_sp = obj4_queue0_sp_save;
	obj4_queue1_count = obj4_queue1_count_save;
	obj4_queue1_sp = obj4_queue1_sp_save;
	obj8_queue0_count = obj8_queue0_count_save;
	obj8_queue0_sp = obj8_queue0_sp_save;
	obj8_queue1_count = obj8_queue1_count_save;
	obj8_queue1_sp = obj8_queue1_sp_save;
	obj8_queue2_count = obj8_queue2_count_save;
	obj8_queue2_sp = obj8_queue2_sp_save;
	obj8_queue3_count = obj8_queue3_count_save;
	obj8_queue3_sp = obj8_queue3_sp_save;
	obj8_queue4_count = obj8_queue4_count_save;
	obj8_queue4_sp = obj8_queue4_sp_save;
	obj8_queue5_count = obj8_queue5_count_save;
	obj8_queue5_sp = obj8_queue5_sp_save;
	obj8_queue6_count = obj8_queue6_count_save;
	obj8_queue6_sp = obj8_queue6_sp_save;
	obj8_queue7_count = obj8_queue7_count_save;
	obj8_queue7_sp = obj8_queue7_sp_save;
	obj6_queue0_count = obj6_queue0_count_save;
	obj6_queue0_sp = obj6_queue0_sp_save;
	obj6_queue1_count = obj6_queue1_count_save;
	obj6_queue1_sp = obj6_queue1_sp_save;
	obj6_queue2_count = obj6_queue2_count_save;
	obj6_queue2_sp = obj6_queue2_sp_save;
	uint32_t slot = 0x708FA8u;
	uint32_t slots_left = 0x1F4u;
	sprite_slot_cursor = 0x2C0u;
	cycles(574);
	sprite::order_a0(work, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	sprite::list_clear(work, (uint16_t)slots_left, slot);
	cycles(10);
	sprite::pass_tail(work);
}

/* A port's reduced frame delay (game/frame_delay.h), at the end of the frame's work: the object RAM bank just
   written handed to the video now, for this vblank's latch, rather than by the vblank interrupt after it (the flip
   no longer pending, so that a second pass in the same frame flips and hands over its own; the texts' refill and the
   bank seen are left to the game's own steps, at their own moments); with it the row scroll's buffer filled this
   frame (the CPS-A's other base, cps_other_base) and the palette written this frame (the palette base's write, which
   has the CPS-B copy it; frame_service writes the same values again), as the scroll registers are (frame_video.cpp).
   No cycles are charged: the game's timing is the same. */
static void early_bank_to_video(void)
{
	if (!game_frame_delay_reduced)
		return;
	io_write16(IO_8040E0, objram_bank);
	objram_flip_pending = 0u;
	io_write16(IO_804108, cps_other_base);
	io_write16(IO_804170, cps_palette_ctrl);
	io_write16(IO_80410A, gfx_base_mode_prev ? 0x9240u : cps_palette_base);
}

/* The end of the sprite pass: flips the object RAM banks (object_bank_flip). With the frame tick running,
   it first takes the bank as seen, and when the pass was not marked done it then latches the bank to the
   video (0x8040E0), clears the pending flip and refills the object RAM (obj_ram_refill, whose result it
   hands back); else it clears the done mark. Hands back 'columns' otherwise. */
uint32_t sprite::pass_tail(uint32_t columns)
{
	const uint8_t ticking = frame_tick_enabled;
	cycles((ticking == 0u) ? 22 : 20);
	if (ticking != 0u)
	{
		objram_bank_seen = objram_bank;
		const uint8_t done = sprite_pass_done;
		cycles((done != 0u) ? 42 : 40);
		if (done != 0u)
		{
			sprite_pass_done = 0u;
			cycles(26);
			object_bank_flip();
			early_bank_to_video();
			return columns;
		}
		cycles(18);
		object_bank_flip();
		io_write16(IO_8040E0, objram_bank);
		objram_bank_seen = objram_bank;
		objram_flip_pending = 0u;
		cycles(70);
		return obj_ram_refill(columns);
	}
	sprite_pass_done = 0u;
	cycles(26);
	object_bank_flip();
	early_bank_to_video();
	return columns;
}

/* Clears the object slots the pass left unused: the bank being drawn (objram_bank, the other while a flip
   is pending) keeps its last count of free slots at 0xFF82BE (bank 0) or 0xFF82C0 (bank 1); when there are
   more now (slots_left), the slots from slot down (8 bytes each) that many more are zeroed. Stores the new
   count and disarms the pass. Returns 'bank' with the drawn bank in its low word, or 0 when it cleared (the
   original's D0). */
uint32_t sprite::list_clear(uint32_t bank, uint16_t slots_left, uint32_t slot)
{
	uint32_t free_count = 0xFFFF82BEu;
	set_low_word(bank, objram_bank);
	const uint8_t flip_pending = objram_flip_pending;
	cycles((flip_pending == 0u) ? 42 : 40);
	if (flip_pending != 0u)
	{
		bank = bank ^ 1u;
		cycles(8);
	}
	cycles((uint16_t)bank == 0u ? 14 : 12);
	if ((uint16_t)bank != 0u)
	{
		free_count = 0xFFFF82C0u;
		cycles(8);
	}
	const uint16_t before = mem_read16(free_count);
	uint16_t count = (uint16_t)(slots_left - before);
	cycles((slots_left <= before) ? 22 : 20);
	if (slots_left <= before)
	{
		mem_write16(free_count, slots_left);
		sprite_pass_armed = 0u;
		cycles(40);
		return bank;
	}
	count--;
	bank = 0u;
	cycles(8);
	do
	{
		io_write32(slot, bank);
		io_write32(slot + 4u, bank);
		count = count - 1u;
		slot -= 8u;
		cycles((count != 0xFFFFu) ? 50 : 54);
	} while (count != 0xFFFFu);
	mem_write16(free_count, slots_left);
	sprite_pass_armed = 0u;
	cycles(40);
	return bank;
}

/* The drawing order of a fight: the object pools 3, 2 and 0, the players and theirs (sprite::player_order),
   the class-2 objects (sprite::gate_shadow1), then the pools 11, 4, 10 and 5 (y masked to 0x3FF). */
void sprite::order_a0(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	sprite_y_mask = 0x3FFu;
	cycles(34);
	obj_pool3_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool2_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool0_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	sprite::player_order(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	sprite::gate_shadow1(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
	cycles(18);
	obj_pool11_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool4_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool10_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(10);
	obj_pool5_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* A drawing order without the players: the object pools 3, 2, 0, 11, 4, 10 and 5 (y masked to 0x3FF), then
   pool 6 (y masked to 0xFF). */
void sprite::order_b0(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	uint32_t ignored = 0;
	sprite_y_mask = 0x3FFu;
	cycles(34);
	obj_pool3_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool2_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool0_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool11_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool4_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool10_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool5_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	sprite_y_mask = 0xFFu;
	cycles(26);
	obj_pool6_head(ignored, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* A drawing order with the stage script's overlay: the object pools 3, 2, 4 and 5 (y masked to 0x3FF),
   then, while the stage script runs, its cells from stage_script_ptr as objects at 'list_cursor' (attribute 0xD),
   while slots are left (sprite_slot_cursor and 'slots_left' both count them). A script line is a tile word (+ 0x40,
   in put_bank) and a y word (negated), then commands: 0x80 and up an object of that x (the tile 12 on after
   it), 0x7F the end, 0x7E a set of 4 cells by the next word (sprite_order_c0_table), 0x7C the next line,
   and below an object whose x the table 0x0C7D9A gives by the command (the tile 10 on after it). 'last_y' the y of
   the last object or script line, in its low word (the original's D1). 'last_attributes' the attribute word of the
   last object emitted, in its low word (the original's D2). 'scratch' the emitter's scratch, the last script command
   (the original's D4). 'slots_left' the sprite slots left in the list (the original's D7). 'list_cursor' the next
   sprite slot of the list (the original's A0). */
void sprite::order_c0(uint32_t &last_y, uint32_t &last_attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &list_cursor, uint32_t &queue_stack)
{
	uint32_t origin_y = last_y;
	uint32_t attributes = last_attributes;
	uint32_t command = scratch;
	uint32_t slot = list_cursor;
	uint32_t ignored = 0;
	sprite_y_mask = 0x3FFu;
	cycles(34);
	obj_pool3_head(ignored, origin_y, attributes, tile_count, command, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool2_head(ignored, origin_y, attributes, tile_count, command, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool4_head(ignored, origin_y, attributes, tile_count, command, slots_left, slot, queue_stack);
	cycles(18);
	obj_pool5_head(ignored, origin_y, attributes, tile_count, command, slots_left, slot, queue_stack);
	cycles(10);
	const uint8_t script_active = stage_script_active;
	cycles((script_active == 0u) ? 30 : 32);
	if (script_active == 0u)
	{
		cycles(16);
		set_low_word(last_y, origin_y);
		set_low_word(last_attributes, attributes);
		scratch = command;
		list_cursor = slot;
		return;
	}
	uint32_t script = stage_script_ptr;
	cycles(16);
	for (;;)
	{
		overlay_cell_tile = (mem_read16(script) + 0x40u) | put_bank;
		script += 2u;
		uint32_t y = mem_read16(script);
		y = (uint16_t)(((y & ~0xFFu) | (uint8_t)~y) + 1u);
		overlay_cell_pos = y;
		script += 2u;
		cycles(68);
		for (;;)
		{
			set_low_word(command, mem_read16(script));
			script += 2u;
			cycles((uint16_t)command < 0x80u ? 26 : 24);
			if ((uint16_t)command >= 0x80u)
			{
				const uint16_t cursor = sprite_slot_cursor;
				cycles((cursor == 0u) ? 30 : 32);
				if (cursor == 0u)
				{
					cycles(16);
					set_low_word(last_y, y);
					set_low_word(last_attributes, attributes);
					scratch = command;
					list_cursor = slot;
					return;
				}
				sprite_slot_cursor = (uint16_t)(cursor - 1u);
				cycles((uint16_t)slots_left == 0u ? 26 : 28);
				if ((uint16_t)slots_left == 0u)
				{
					cycles(16);
					set_low_word(last_y, y);
					set_low_word(last_attributes, attributes);
					scratch = command;
					list_cursor = slot;
					return;
				}
				set_low_word(slots_left, slots_left - 1u);
				io_write16(slot, overlay_cell_tile);
				io_write16(slot + 2u, overlay_cell_pos);
				io_write16(slot + 4u, command);
				io_write16(slot + 6u, 0xDu);
				overlay_cell_tile += 0xCu;
				slot -= 8u;
				cycles(92);
				cycles(10);
				continue;
			}
			cycles((uint16_t)command != 0x7Fu ? 18 : 16);
			if ((uint16_t)command == 0x7Fu)
			{
				cycles(16);
				set_low_word(last_y, y);
				set_low_word(last_attributes, attributes);
				scratch = command;
				list_cursor = slot;
				return;
			}
			cycles((uint16_t)command == 0x7Eu ? 18 : 16);
			if ((uint16_t)command == 0x7Eu)
			{
				const uint16_t cursor = sprite_slot_cursor;
				cycles((cursor < 4u) ? 30 : 32);
				if (cursor < 4u)
				{
					cycles(16);
					set_low_word(last_y, y);
					set_low_word(last_attributes, attributes);
					scratch = command;
					list_cursor = slot;
					return;
				}
				sprite_slot_cursor = (uint16_t)(cursor - 4u);
				const uint16_t left = slots_left - 4u;
				set_low_word(slots_left, left);
				cycles((int16_t)left >= 0 ? 26 : 24);
				if ((int16_t)left < 0)
				{
					slots_left = 0u;
					cycles(14);
					cycles(16);
					set_low_word(last_y, y);
					set_low_word(last_attributes, attributes);
					scratch = command;
					list_cursor = slot;
					return;
				}
				uint32_t doubled = (command & ~0xFFFFu) | mem_read16(script);
				set_low_word(doubled, doubled * 2u);
				const int16_t cell_set = (int16_t)doubled / 2;
				command = doubled;
				set_low_word(command, sprite_order_c0_table[cell_set]);
				script += 2u;
				cycles(48);
				switch (cell_set)
				{
				case 0:
					overlay_cells_put_9a8(y, attributes, slot);
					break;
				case 1:
					overlay_cells_put_908(y, attributes, slot);
					break;
				case 2:
					overlay_cells_put_a30(y, attributes, slot);
					break;
				case 3:
					overlay_cells_put_918(y, attributes, slot);
					break;
				case 4:
					overlay_cells_put_9b8(y, attributes, slot);
					break;
				case 5:
					overlay_cells_put_93f(y, attributes, slot);
					break;
				case 6:
					overlay_cells_put_aee(y, attributes, slot);
					break;
				case 7:
					overlay_cells_put_928(y, attributes, slot);
					break;
				default:
					invalid_jump(sprite_order_c0_table_ADDRESS + (int16_t)command);
				}
				cycles(10);
				cycles(10);
				continue;
			}
			cycles((uint16_t)command == 0x7Cu ? 18 : 16);
			if ((uint16_t)command == 0x7Cu)
				break;
			const uint16_t cursor = sprite_slot_cursor;
			cycles((cursor == 0u) ? 30 : 28);
			if (cursor == 0u)
			{
				cycles(16);
				set_low_word(last_y, y);
				set_low_word(last_attributes, attributes);
				scratch = command;
				list_cursor = slot;
				return;
			}
			sprite_slot_cursor = (uint16_t)(cursor - 1u);
			cycles((uint16_t)slots_left == 0u ? 26 : 24);
			if ((uint16_t)slots_left == 0u)
			{
				cycles(16);
				set_low_word(last_y, y);
				set_low_word(last_attributes, attributes);
				scratch = command;
				list_cursor = slot;
				return;
			}
			set_low_word(slots_left, slots_left - 1u);
			set_low_word(command, sprite_order_c0_data[(int16_t)command / 2]);
			io_write16(slot, overlay_cell_tile);
			io_write16(slot + 2u, overlay_cell_pos);
			io_write16(slot + 4u, command);
			io_write16(slot + 6u, 0xDu);
			overlay_cell_tile += 0xAu;
			slot -= 8u;
			cycles(116);
			cycles(10);
		}
	}
}

/* The players and their objects in drawing order, the one in front last: with player_draw_order set,
   player 2's side first (sprite::gate_side2, pool 7, its claw and itself), then player 1's (gate_side1,
   pool 6, its claw and itself), then pools 9 and 8; else player 1's side first, then player 2's, then
   pools 8 and 9. 'origin_x' the screen x of the last object emitted (the original's D0). 'origin_y' the screen y of
   the last object emitted (the original's D1). 'attributes' the sprite attribute word of the last object emitted
   (the original's D2). 'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's
   scratch (the original's D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next
   sprite slot of the list (the original's A0). 'queue_stack' where the draw queue's stack stopped (the original's
   A4). */
void sprite::player_order(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	const uint8_t player_2_first = player_draw_order;
	cycles((player_2_first != 0u) ? 22 : 20);
	if (player_2_first != 0u)
	{
		cycles(18);
		sprite::gate_side2(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool7_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(26);
		emit_claw(pointer_to(PLAYER_2_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_player(pointer_to(PLAYER_2_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_side1(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool6_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(26);
		emit_claw(pointer_to(PLAYER_1_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_player(pointer_to(PLAYER_1_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool9_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(10);
		obj_pool8_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	}
	else
	{
		cycles(18);
		sprite::gate_side1(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool6_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(26);
		emit_claw(pointer_to(PLAYER_1_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_player(pointer_to(PLAYER_1_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_side2(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool7_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(26);
		emit_claw(pointer_to(PLAYER_2_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		sprite::gate_player(pointer_to(PLAYER_2_BLOCK), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		cycles(18);
		obj_pool8_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
		cycles(10);
		obj_pool9_head(origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
	}
}

/* Emits the player (emit_object) when it is active and on screen, noting the air state it is drawn in. 'origin_x'
   the screen x of the last object emitted (the original's D0). 'origin_y' the screen y of the last object emitted
   (the original's D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2).
   'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's
   D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list
   (the original's A0). */
void sprite::gate_player(ram_ptr<struct player> player, uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot)
{
	const uint8_t active = player->obj_status;
	cycles((active == 0u) ? 22 : 20);
	if (active != 0u)
	{
		const uint8_t onscreen = player->onscreen;
		cycles((onscreen == 0u) ? 22 : 20);
		if (onscreen != 0u)
		{
			player->air_state_drawn = player->air_state;
			origin_y = 0;
			cycles(30);
			emit_object(player, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
			return;
		}
	}
	cycles(16);
}

/* Emits the two class-2 objects (0xFF95A2, 0xFF96A2) that are active and on screen (emit_object). 'origin_x' the
   screen x of the last object emitted (the original's D0). 'origin_y' the screen y of the last object emitted (the
   original's D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2).
   'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's
   D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list
   (the original's A0). */
void sprite::gate_shadow1(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot)
{
	const uint8_t first_active = class2_obj0_active;
	cycles((first_active == 0u) ? 30 : 28);
	if (first_active != 0u)
	{
		const uint8_t first_onscreen = class2_obj0_onscreen;
		cycles((first_onscreen == 0u) ? 22 : 20);
		if (first_onscreen != 0u)
		{
			cycles(18);
			emit_object(pointer_to(0xFFFF95A2u), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		}
	}
	const uint8_t second_active = class2_obj1_active;
	cycles((second_active == 0u) ? 30 : 28);
	if (second_active == 0u)
		cycles(16);
	else
	{
		const uint8_t second_onscreen = class2_obj1_onscreen;
		cycles((second_onscreen == 0u) ? 22 : 20);
		if (second_onscreen == 0u)
			cycles(16);
		else
		{
			cycles(10);
			emit_object(pointer_to(0xFFFF96A2u), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
		}
	}
}

/* Emits the class-0xC object at 0xFF210E (player 1's side) when it is active and on screen. 'origin_x' the screen x
   of the last object emitted (the original's D0). 'origin_y' the screen y of the last object emitted (the original's
   D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the
   emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left'
   the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's
   A0). */
void sprite::gate_side1(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot)
{
	gate_class_c_object(0xFFFF210Eu, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
}

/* Emits the class-0xC object at 0xFF218E (player 2's side) when it is active and on screen. 'origin_x' the screen x
   of the last object emitted (the original's D0). 'origin_y' the screen y of the last object emitted (the original's
   D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the
   emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left'
   the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's
   A0). */
void sprite::gate_side2(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot)
{
	gate_class_c_object(0xFFFF218Eu, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
}
