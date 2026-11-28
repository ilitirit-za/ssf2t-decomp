/**
 *    Name:        objects/linked/linked_obj_87.cpp
 *    Description: the linked game's object of type 0x87: a player's name entry (its initials, by the stick and
 *                 the buttons, against a time), sent to the other board when done, and its companion
 *                 (spawn_param 1), an animation once the entry has gone
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x067BD6), called by the object loop: its init, its run, and its end. 'loop_word' the object
   loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
void linked_obj_87::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &board_byte, uint32_t &companion_addr)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | linked_obj_87_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, board_byte, companion_addr);
		return;
	case RUN:
		run(dispatch_word, board_byte);
		return;
	case FREE:
	case FREE_6:
		obj_types_7e_7f_87_free();
		return;
	default:
		invalid_jump(linked_obj_87_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* At y 0x98 and x 0x40 (0x140 for a non-zero variant). The entry (spawn_param 0) starts with no initials
   (blanks), cursor, letter and repeat 0, its time 0xE10 (and its idle time 0x2D0), its blink 7 frames;
   with its player's count (linked_obj_param_a for variant 0, else linked_obj_param_b) 5 or more it is done
   at once (finish). Otherwise it builds its picture of the initials (a frame record at +0x90, its animation, with
   three characters at +0xB2 by the count from the table 0x0683B4), moves on in draw list 0, and spawns its
   companion (type 0x87, its variant, spawn_param 1, text_ptr the entry). The companion moves on in draw
   list 6 with its animation. D1 and A4 as the original leaves them (A4 the companion). 'scratch' a word the letter
   copy leaves (the original's D1). 'board_byte' low byte: the record byte finish leaves (the original's D2).
   'companion_addr' the companion object allocated (the original's A4). */
void linked_obj_87::init(uint32_t &scratch, uint32_t &board_byte, uint32_t &companion_addr)
{
	uint16_t pos_x = 0x40u;
	set_low_word(scratch, 0x98u);
	cycles((object->variant == 0u) ? 38 : 36);
	if (object->variant != 0u)
	{
		pos_x = 0x140u;
		cycles(8);
	}
	object->pos_x = pos_x;
	object->pos_y = scratch;

	cycles((object->spawn_param == 0u) ? 46 : 44);
	if (object->spawn_param != 0u)
	{
		cycles(30);
		anim::install(0u, rom_pointer(linked_obj_87_init_anim_table_ADDRESS), object);
		object->plane_sel = 0xFFu;
		object->list_index = 6u;
		object->state += 2u;
		cycles(64);
		return;
	}

	set_cursor(0u);
	set_letter(0u);
	set_repeat(0u);
	my.label = 0x20202020u;
	my.countdown = 0xE10u;
	my.countdown_reset = 0x2D0u;
	my.blink_timer = 7u;
	uint8_t count = linked_obj_param_a;
	cycles((object->variant == 0u) ? 146 : 144);
	if (object->variant != 0u)
	{
		count = linked_obj_param_b;
		cycles(12);
	}
	cycles((count >= 5u) ? 18 : 20);
	if (count >= 5u)
	{
		scratch = finish(board_byte);
		return;
	}

	uint32_t from = linked_obj_87_init_data_2_ADDRESS;
	uint32_t to = address_of(object) + 0x90u;
	uint16_t words = 0x17u;
	cycles(24);
	do
	{
		mem_write16(to, DATA16(from));
		words--;
		from += 2u;
		to += 2u;
		cycles((words != 0xFFFFu) ? 22 : 26);
	} while (words != 0xFFFFu);
	my.saved_anim_ptr = address_of(object) + 0xA8u;
	object->anim_ptr = address_of(&object->obj_work_90);
	object->anim_frames_left = my.saved_frames_left;
	object->anim_frame = my.saved_frame;

	uint16_t count_2 = linked_obj_param_a;
	cycles((object->variant == 0u) ? 118 : 116);
	if (object->variant != 0u)
	{
		count_2 = linked_obj_param_b;
		cycles(12);
	}
	from = 0x683B4u + (uint16_t)(count_2 * 2u * 2u);
	to = address_of(object) + 0xB2u;
	uint16_t letters = 2u;
	cycles(36);
	do
	{
		scratch = DATA8(from);
		scratch = (uint16_t)(scratch - 0x7F80u);
		mem_write16(to, scratch);
		letters--;
		from++;
		to += 2u;
		cycles((letters != 0xFFFFu) ? 38 : 42);
	} while (letters != 0xFFFFu);
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->state += 2u;
	cycles(66);

	uint32_t ignored = 0, ignored_2 = 0;
	bool none_free = false;
	ignored = obj8_alloc(ignored_2, companion_addr, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return;
	}
	const ram_ptr<struct object> companion = pointer_to(companion_addr);
	companion->active = 1u;
	companion->obj_type = OBJ_LINKED_OBJ_87;
	companion->variant = object->variant;
	companion->spawn_param = 1u;
	companion->linked_obj_87.text_ptr = address_of(object);
	cycles(84);
	cycles(16);
}

/* Ends the entry: initials "SEX" or all blanks become "CAP"; sets its variant's bit of the scene's cue,
   puts the initials (with twice the board plus one plus its variant in the low byte) in its variant's
   transfer record (xfer_records), and frees it (state FREE_6). D1 the record and D2's low byte that
   byte, as the original leaves them. 'record_copy' the transfer record written (the original's D1). 'board_byte' low
   byte: twice the board plus one plus the variant (the original's D2). */
uint32_t linked_obj_87::finish(uint32_t &board_byte)
{
	uint32_t record_copy = 0;
	const uint32_t initials = my.label & ~0xFFu;
	cycles((initials == 0x53455800u) ? 56 : 54);
	if (initials == 0x53455800u)
	{
		my.label = 0x43415020u;
		cycles(24);
	}
	else
	{
		cycles((initials != 0x20202000u) ? 24 : 22);
		if (initials == 0x20202000u)
		{
			my.label = 0x43415020u;
			cycles(24);
		}
	}

	const uint16_t variant = object->variant;
	scene_cue |= shl32(1u, (int)(variant & 7u));
	uint32_t record = my.label;
	const uint8_t from = (uint8_t)(link_board_id * 2u + 1u + variant);
	set_low_byte(record, from);
	xfer_records(variant & 0x3FFFu) = record;
	object->state = FREE_6;
	cycles(142);
	record_copy = record;
	set_low_byte(board_byte, from);
	return record_copy;
}

/* The entry: after its first blink, each frame moves the letter by the stick, takes the buttons, and
   watches the idle time; on its player's start (0x10 for variant 0, else 0x20) or at the end of its time
   it finishes, with the end letter (0x1B) put at the cursor if it was not on the back or end letter;
   otherwise it puts the letter at the cursor, shows the initials, and draws. The companion: waits while
   its entry lives (the entry's first byte), then plays its animation for 6 frames and frees itself. 'scratch' a word
   as the animation, draw queue and finish leave it (the original's D1). 'board_byte' low byte: finish's record byte
   (the original's D2). */
void linked_obj_87::run(uint32_t &scratch, uint32_t &board_byte)
{
	uint32_t ignored = 0;
	const auto animate = [&] {
		cycles(18);
		anim::advance(object, scratch, ignored);
		cycles(10);
		scratch = obj_class_dispatch(scratch);
	};

	cycles((object->spawn_param == 0u) ? 22 : 20);
	if (object->spawn_param == 0u)
	{
		const uint8_t blink_timer = my.blink_timer;
		cycles((blink_timer == 0u) ? 22 : 20);
		if (blink_timer != 0u)
		{
			my.blink_timer = blink_timer - 1u;
			cycles(32);
			return;
		}

		cycles(18);
		move_letter();
		cycles(18);
		confirm();
		cycles(18);
		watch_idle();
		const uint8_t starts = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
		uint8_t start = 0x10u;
		cycles((object->variant == 0u) ? 58 : 56);
		if (object->variant != 0u)
		{
			start = 0x20u;
			cycles(8);
		}
		cycles(((starts & start) != 0u) ? 14 : 12);
		if ((starts & start) == 0u)
		{
			cycles(18);
			scratch = put_letter();
			const uint16_t countdown = my.countdown;
			my.countdown = countdown - 1u;
			cycles((countdown == 1u) ? 26 : 24);
			if (countdown != 1u)
			{
				cycles(18);
				show_initials();
				cycles(10);
				scratch = obj_class_dispatch(scratch);
				return;
			}
		}
		cycles((letter() >= 0x1Cu) ? 26 : 24);
		if (letter() < 0x1Cu)
		{
			set_letter(0x1Bu);
			cycles(34);
			put_letter();
		}
		cycles(10);
		scratch = finish(board_byte);
		return;
	}

	cycles((object->substate != 0u) ? 22 : 24);
	if (object->substate != 0u)
	{
		const uint8_t blink_timer = my.blink_timer;
		my.blink_timer = blink_timer - 1u;
		cycles((blink_timer != 1u) ? 26 : 24);
		if (blink_timer == 1u)
		{
			object->state = FREE_6;
			cycles(16);
		}
		animate();
		return;
	}
	const uint8_t entry_active = mem_read8(my.text_ptr);
	cycles((entry_active != 0u) ? 38 : 36);
	if (entry_active != 0u)
	{
		animate();
		return;
	}
	cycles(30);
	anim::install(0u, rom_pointer(linked_obj_87_run_anim_table_ADDRESS), object);
	my.blink_timer = 6u;
	object->substate += 2u;
	cycles(48);
}

/* Puts the letter's character (the table 0x068366) in the initials (+0x84) at the cursor. Hands back the
   cursor. */
uint32_t linked_obj_87::put_letter(void)
{
	const uint32_t at = cursor();
	mem_write8(address_of(object) + 0x84u + at, linked_name_entry_letter_put_data[letter()]);
	cycles(88);
	return at;
}

/* Copies the initials (+0x84, four characters) as tiles into its picture (+0xB8), the one at the cursor
   blank (0x80A0) half the time (bit 4 of the time clear). */
void linked_obj_87::show_initials(void)
{
	uint32_t from = address_of(object) + 0x84u;
	uint32_t to = address_of(object) + 0xB8u;
	uint16_t count = 3u;
	cycles(20);
	do
	{
		mem_write16(to, mem_read8(from) - 0x7F80u);
		count--;
		from++;
		to += 2u;
		cycles((count != 0xFFFFu) ? 38 : 42);
	} while (count != 0xFFFFu);
	cycles(((uint8_t)my.countdown & 0x10u) != 0u ? 26 : 24);
	if (((uint8_t)my.countdown & 0x10u) == 0u)
	{
		mem_write16(address_of(object) + 0xB8u + (uint16_t)(cursor() * 2u), 0x80A0u);
		cycles(46);
	}
	cycles(16);
}

/* On any stick held, sets the idle time back to 0x2D0; else counts it down, and at its end ends the entry's
   time (countdown 1). */
void linked_obj_87::watch_idle(void)
{
	uint32_t held = 0, ignored = 0;
	cycles(18);
	linked_name_entry_input_read(ignored, held);
	cycles((uint16_t)held != 0u ? 14 : 12);
	if ((uint16_t)held != 0u)
	{
		my.countdown_reset = 0x2D0u;
		cycles(32);
		return;
	}
	const uint16_t countdown_reset = my.countdown_reset;
	my.countdown_reset = countdown_reset - 1u;
	cycles((countdown_reset != 1u) ? 26 : 24);
	if (countdown_reset == 1u)
	{
		my.countdown = 1u;
		cycles(16);
	}
	cycles(16);
}

/* On a new button (0x770): on the back letter (0x1C) blanks (0x1B) the cursor's character and the one
   before it, moving the cursor back (not below 0); on the end letter (0x1D) ends the entry's time
   (countdown 1); otherwise puts the letter and moves the cursor on, to the end letter after the third. */
void linked_obj_87::confirm(void)
{
	uint32_t pressed = 0, ignored = 0;
	cycles(18);
	linked_name_entry_input_read(pressed, ignored);
	const uint16_t buttons = pressed & 0x770u;
	cycles((buttons == 0u) ? 18 : 20);
	if (buttons == 0u)
	{
		cycles(16);
		return;
	}

	cycles((letter() == 0x1Cu) ? 26 : 28);
	if (letter() == 0x1Cu)
	{
		set_letter(0x1Bu);
		cycles(34);
		put_letter();
		set_letter(0x1Cu);
		const uint8_t back = cursor() - 1u;
		set_cursor(back);
		cycles((int8_t)back >= 0 ? 42 : 40);
		if ((int8_t)back < 0)
		{
			set_cursor(0u);
			cycles(16);
		}
		mem_write8(address_of(object) + 0x84u + cursor(), 0x1Bu);
		cycles(58);
		return;
	}
	cycles((letter() == 0x1Du) ? 26 : 28);
	if (letter() == 0x1Du)
	{
		my.countdown = 1u;
		cycles(32);
		return;
	}
	cycles(18);
	put_letter();
	set_cursor(cursor() + 1u);
	cycles((cursor() != 3u) ? 42 : 44);
	if (cursor() == 3u)
	{
		set_letter(0x1Du);
		cycles(16);
	}
	cycles(16);
}

/* Steps the letter by the stick (bit 1 back, bit 0 on, through the 0x1E letters round), at once on a new
   push and then every 0xE frames held after a first wait of 0x14; at the end place (cursor 3) it toggles
   between the back and end letters. */
void linked_obj_87::move_letter(void)
{
	uint32_t pressed = 0, held = 0;
	cycles(18);
	linked_name_entry_input_read(pressed, held);
	cycles((uint16_t)pressed != 0u ? 14 : 16);
	if ((uint16_t)pressed == 0u)
	{
		cycles((uint16_t)held == 0u ? 14 : 16);
		if ((uint16_t)held == 0u)
		{
			set_repeat(0x14u);
			cycles(16);
			cycles(16);
			return;
		}
		const uint8_t repeat_left = repeat();
		set_repeat(repeat_left - 1u);
		cycles((repeat_left != 0u) ? 26 : 24);
		if (repeat_left != 0u)
		{
			cycles(16);
			return;
		}
	}
	set_repeat(0xEu);

	cycles((held & 2u) != 0u ? 36 : 38);
	if ((held & 2u) != 0u)
	{
		cycles((cursor() == 3u) ? 26 : 28);
		if (cursor() == 3u)
		{
			set_letter(letter() ^ 1u);
			cycles(36);
			return;
		}
		const uint8_t back = letter() - 1u;
		set_letter(back);
		cycles((int8_t)back >= 0 ? 26 : 24);
		if ((int8_t)back >= 0)
		{
			cycles(16);
			return;
		}
		set_letter(0x1Du);
		cycles(32);
		return;
	}
	cycles((held & 1u) != 0u ? 20 : 22);
	if ((held & 1u) == 0u)
	{
		set_repeat(0x14u);
		cycles(16);
		cycles(16);
		return;
	}
	cycles((cursor() == 3u) ? 26 : 24);
	if (cursor() == 3u)
	{
		set_letter(letter() ^ 1u);
		cycles(36);
		return;
	}
	set_letter(letter() + 1u);
	cycles((letter() < 0x1Eu) ? 42 : 40);
	if (letter() < 0x1Eu)
	{
		cycles(16);
		return;
	}
	set_letter(0u);
	cycles(32);
}
