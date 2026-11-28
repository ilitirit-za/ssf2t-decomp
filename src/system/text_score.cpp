/**
 *    Name:        system/text_score.cpp
 *    Description: the text tasks (the linked game's credit prompt, the typing texts and lists, on the tile layer
 *                 or as objects), the texts and lists put on the tile layer or as objects, numbers drawn as digit
 *                 objects (hex, the scores, the round timer), the players' scores, the high score and BCD
 *                 arithmetic
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The texts' bytes: the end of a text, the start of its next line, a space (no object put). */
constexpr uint8_t TEXT_END = 0x00u;
constexpr uint8_t TEXT_NEW_LINE = 0x2Fu;
constexpr uint8_t TEXT_SPACE = 0x20u;

/* The objects of the texts and digits start here in object RAM; each is written twice, here and at the same
   place of the second copy, this far on. */
constexpr uint32_t TEXT_OBJECTS = 0x708FB0u;
constexpr uint32_t OBJECT_COPY_DISTANCE = 0x207050u;

/* The tile layer the tile texts are put on (a column every 0x80 bytes). */
constexpr uint32_t TEXT_TILES = 0x90C000u;

/* The players' blocks as the original addresses them (with the top byte set). */
constexpr uint32_t PLAYER_1_BLOCK = 0xFFFF844Eu;
constexpr uint32_t PLAYER_2_BLOCK = 0xFFFF884Eu;

/* The highest score the counters hold (7 BCD digits). */
constexpr uint32_t SCORE_MAX = 0x9999999u;

/* The digit drawer of draw_nibble_8000, digit_put and put_sprite_8100 (three copies in the original, but for
   the tile base and the step): puts the low digit of digit as an object at 'object_slot', the tile base plus the
   digit, unless no digit was drawn yet (p_started 0) and it is a 0, which leaves its place blank. Each digit
   (or blank) moves the position in p_xy on by step. 'object_slot' the object slot the digit goes to, moved on past
   it (the original's A0). */
void put_digit(uint16_t digit, uint16_t attr, uint32_t &p_started, uint32_t &p_xy, uint32_t &object_slot, uint16_t tile_base, uint32_t step)
{
	cycles((p_started == 0u) ? 14 : 12);
	if (p_started == 0u)
	{
		p_started = 1u;
		const uint16_t value = digit & 0xFu;
		cycles((value != 0u) ? 22 : 20);
		if (value == 0u)
		{
			p_started = 0u;
			p_xy += step;
			cycles(36);
			return;
		}
	}
	uint32_t slot = object_slot;
	sprite::put_both_copies(slot, p_xy, (uint16_t)((digit & 0xFu) + tile_base), attr);
	p_xy += step;
	cycles(142);
	objram_copy_req_post();
	object_slot = slot;
}

/* Adds the 4-byte BCD amount to the player's score a byte at a time, the low byte first (ABCD with X
   cleared before the first), writing each byte as it goes, as the original does. */
void score_add_bcd(ram_ptr<struct player> player, uint32_t amount)
{
	bool extend = false;
	for (uint32_t shift = 0u; shift < 32u; shift += 8u)
	{
		const uint8_t score_byte = (uint8_t)(player->score >> shift);
		const uint8_t amount_byte = (uint8_t)(amount >> shift);
		const uint32_t sum = m68k_abcd(score_byte, amount_byte, extend);
		extend = m68k_abcd_cy(score_byte, amount_byte, extend);
		player->score = (player->score & ~(0xFFu << shift)) | ((sum & 0xFFu) << shift);
	}
}

/* Reads a 4-byte BCD number from its first (highest) byte at address, as the bus reads it. */
uint32_t read_bcd(uint32_t address)
{
	return mem_read8(address) << 24 | mem_read8(address + 1u) << 16 | mem_read8(address + 2u) << 8 | mem_read8(address + 3u);
}

/* Sets the credit prompt's text (arg0's low 7 bits) from the byte table prompts by the task's count
   (scratch_17): from 0xE on, the entry (count - 0xE) / 2, up to count 0x14. */
void credit_prompt_pick(ram_ptr<struct task> task, uint32_t prompts)
{
	const uint8_t count = task->scratch_17;
	const uint8_t index = (uint8_t)(count - 0xEu);
	cycles((int8_t)count < 0xE ? 34 : 32);
	if ((int8_t)count >= 0xE)
	{
		cycles((int8_t)index > 6 ? 18 : 16);
		if ((int8_t)index <= 6)
		{
			task->arg0 &= 0xFF80u;
			task->arg0 = (task->arg0 & 0xFF00u) | ((uint8_t)task->arg0 | DATA8(prompts + (index >> 1)) & 0xFFu);
			cycles(58);
		}
	}
}

/* The end of a typing text on the tile layer: frees the scene when the task held it (arg1's high byte), and
   exits unless the task stays (scratch_14). */
void tile_text_finish(ram_ptr<struct task> task)
{
	const uint8_t holds_scene = (uint8_t)(task->arg1 >> 8u);
	cycles((holds_scene == 0u) ? 22 : 20);
	if (holds_scene != 0u)
	{
		scene_busy = 0u;
		cycles(16);
	}
	const uint8_t stays = task->scratch_14;
	cycles((stays != 0u) ? 22 : 20);
	if (stays != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	task_exit_free();
}
}

/* Task 0xE, the credit prompt. Without the linked game it is the blinking task; with it, it keeps the prompt
   chosen (task_e_credit_prompt_step) and blinks it, flipping arg0's top bit every 0x18 frames. */
void task_e_entry(void)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
	{
		blink_task();
		return;
	}
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->scratch_14 = 1u;
	task->tag = (uint8_t)(task->arg1 >> 8u);
	task->scratch_15 = (uint8_t)task->arg1;
	task->scratch_17 = (uint8_t)task->arg0;
	task->arg0 ^= 0x80u;
	cycles(112);
	for (;;)
	{
		/* (the original's loop has the blink twice) */
		for (int twice = 0; twice < 2; twice++)
		{
			task->arg0 ^= 0x80u;
			cycles(38);
			task_e_credit_prompt_step(task);
			cycles(18);
			blink_task_draw(task);
			cycles(22);
			task_sleep(0x18u);
		}
		cycles(10);
	}
}

/* Outside free play, picks the credit prompt's text (credit_prompt_pick) from the table 0x00646C (with
   credits: always on a common coin slot, else once a coin passed), 0x006470 (with credits, separate slots
   and no coin passed) or 0x006474 (no credits, separate slots, once a coin passed); with no credits on a
   common slot it leaves the text as it is. */
void task_e_credit_prompt_step(ram_ptr<struct task> task)
{
	const uint8_t free_play_on = free_play;
	cycles((free_play_on != 0u) ? 22 : 20);
	if (free_play_on != 0u)
	{
		cycles(16);
		return;
	}
	uint32_t prompts = 0x6470u;
	const uint8_t has_credits = credits;
	cycles((has_credits != 0u) ? 30 : 28);
	if (has_credits != 0u)
	{
		const uint8_t separate = separate_credits;
		cycles((separate == 0u) ? 22 : 20);
		if (separate == 0u)
		{
			prompts = 0x646Cu;
			cycles(8);
		}
		else
		{
			const uint8_t coin_passed = coin_pass_count;
			cycles((coin_passed == 0u) ? 22 : 20);
			if (coin_passed != 0u)
			{
				prompts = 0x646Cu;
				cycles(8);
				credit_prompt_pick(task, prompts);
				cycles(16);
				return;
			}
		}
		credit_prompt_pick(task, prompts);
	}
	else
	{
		prompts = 0x6474u;
		const uint8_t separate = separate_credits;
		cycles((separate == 0u) ? 30 : 28);
		if (separate != 0u)
		{
			const uint8_t coin_passed = coin_pass_count;
			cycles((coin_passed == 0u) ? 22 : 20);
			if (coin_passed == 0u)
			{
				cycles(16);
				return;
			}
			cycles(10);
			credit_prompt_pick(task, prompts);
			cycles(16);
			return;
		}
	}
	cycles(16);
}

/* Draws the word value as four hex digits (draw_byte), the high byte first. 'drawn_byte' the word's low byte in its
   low byte (the original's D1). 'started' whether a digit was drawn yet (the original's D2). 'tile_at' where the next
   digit goes (the original's A0). */
void draw_word(uint16_t value, uint16_t attr, uint32_t &drawn_byte, uint32_t &started, uint32_t &tile_at)
{
	const uint8_t low = (uint8_t)value;
	uint32_t ignored = 0;
	cycles(44);
	draw_byte((uint8_t)(value >> 8), attr, ignored, started, tile_at);
	uint32_t byte = 0;
	cycles(4);
	draw_byte(low, attr, byte, started, tile_at);
	set_low_byte(drawn_byte, byte);
}

/* Draws the byte value as two hex digits (hud::nibble_put), the high one first. 'drawn_byte' left with the byte, in
   its low byte (the original's D1). 'started' whether a digit has been drawn yet (a leading 0 is left blank) (the
   original's D2). 'tile_at' the object slot the digits go to (the original's A0). */
void draw_byte(uint8_t value, uint16_t attr, uint32_t &drawn_byte, uint32_t &started, uint32_t &tile_at)
{
	cycles(36);
	hud::nibble_put(value >> 4, attr, started, tile_at);
	cycles(4);
	hud::nibble_put(value, attr, started, tile_at);
	set_low_byte(drawn_byte, value);
}

/* Starts a sprite header (sprite::header, from x and y) and draws the byte value as two digits of tile base 0x8000 at
   'slot' (draw_nibble_8000), the high one first. 'slot' the object slot the digits go to (the original's A0).
   'drawn_byte' the last byte drawn, in its low byte (the original's D1). */
void draw_byte_8000(uint8_t value, uint16_t attr, uint32_t x, uint16_t y, uint32_t slot, uint32_t &drawn_byte, uint32_t &started)
{
	cycles(18);
	uint32_t xy = sprite::header(x, y);
	cycles(36);
	draw_nibble_8000(value >> 4, attr, xy, started, slot);
	cycles(4);
	draw_nibble_8000(value, attr, xy, started, slot);
	set_low_byte(drawn_byte, value);
}

/* Puts the low digit of digit as an object of tile base 0x8000 at 'slot', a leading 0 left blank while
   p_started is 0; the next digit's place is 8 pixels on. 'slot' the object slot the digits go to (the original's
   A0). */
void draw_nibble_8000(uint16_t digit, uint16_t attr, uint32_t &p_xy, uint32_t &started, uint32_t &slot)
{
	put_digit(digit, attr, started, p_xy, slot, 0x8000u, 0x80000u);
}

/* Starts a sprite header (sprite::header, from x and y) and draws the long value's low seven digits (the
   top one cleared) as objects of tile base 0x80B0 at 'slot', the high word first (hud::word_put_80b0); started
   says whether a leading 0 is drawn. Hands back where it stopped. 'slot' the object slot the digits go to (the
   original's A0). */
uint32_t draw_word_80b0(uint32_t value, uint32_t started, uint16_t attr, uint32_t x, uint16_t y, uint32_t slot)
{
	cycles(18);
	uint32_t xy = sprite::header(x, y);
	value = (value << 16) | (value >> 16);
	value = value & ~0xF000u;
	cycles(30);
	hud::word_put_80b0((uint16_t)value, attr, started, xy, slot);
	value = (value << 16) | (value >> 16);
	cycles(4);
	hud::word_put_80b0((uint16_t)value, attr, started, xy, slot);
	return slot;
}

/* Puts the two digits of the byte value through digit_put (the score's), the high one first. 'drawn_byte' the last
   byte drawn, in its low byte (the original's D1). 'slot' the object slot the digits go to (the original's A0). */
void score_byte_put(uint8_t value, uint16_t attr, uint32_t &drawn_byte, uint32_t &started, uint32_t &xy, uint32_t &slot)
{
	cycles(36);
	digit_put(value >> 4, attr, xy, started, slot);
	cycles(4);
	digit_put(value, attr, xy, started, slot);
	set_low_byte(drawn_byte, value);
}

/* Puts the low digit of digit as an object of tile base 0x80B0 (the score's digits) at 'slot', a leading 0 left blank
   while 'started' is 0; the next digit's place is 12 pixels on. 'slot' the object slot the digit goes to (the
   original's A0). */
void digit_put(uint16_t digit, uint16_t attr, uint32_t &p_xy, uint32_t &started, uint32_t &slot)
{
	put_digit(digit, attr, started, p_xy, slot, 0x80B0u, 0xC0000u);
}

/* Puts the low digit of digit as an object of tile base 0x8100 (the round timer's digits) at 'slot', a leading
   0 left blank while p_started is 0; the next digit's place is 16 pixels on. 'slot' the object slot the digit goes
   to (the original's A0). */
void put_sprite_8100(uint16_t digit, uint16_t attr, uint32_t &p_started, uint32_t &p_xy, uint32_t &slot)
{
	put_digit(digit, attr, p_started, p_xy, slot, 0x8100u, 0x100000u);
}

/* Draws round_timer as its two BCD digits (put_sprite_8100, a 0 drawn too) at 0x709020, at x 0xB0, y 0xCF;
   the expiry path of round_timer_tick 0x00FE48 tail-jumps here at 0x00FEAA. Returns whether a digit was drawn
   (the original's D2). 'timer_byte' the round timer in its low byte (the original's D1). 'attr_word' the attributes
   in its low word (the original's D3). */
uint32_t draw_round_timer(uint32_t &timer_byte, uint32_t &attr_word)
{
	constexpr uint16_t attr = 0xDu;
	uint32_t started = 1u;
	cycles(46);
	uint32_t xy = sprite::header_e040(0xB0u, 0xCFu);
	const uint8_t timer = round_timer;
	uint32_t slot = 0x709020u;
	cycles(60);
	put_sprite_8100(timer >> 4, attr, started, xy, slot);
	cycles(14);
	put_sprite_8100(timer, attr, started, xy, slot);
	set_low_byte(timer_byte, timer);
	set_low_word(attr_word, attr);
	return started;
}

/* Puts a timer digit (tile base 0x8100) as an object and in the second copy, its position long and tile only (its
   attributes left as they are), a 0 included; moves p_xy 16 pixels and 'next_slot' to the next object. 'next_slot'
   the object slot, the next one on return (the original's A0). */
void round_timer_digit_put_plain(uint16_t digit, uint32_t &p_xy, uint32_t &next_slot)
{
	const uint32_t slot = next_slot;
	const uint16_t tile = (uint16_t)((digit & 0xFu) - 0x7F00u);
	io_write32(slot, p_xy);
	io_write16(slot + 4u, tile);
	io_write32(slot + OBJECT_COPY_DISTANCE, p_xy);
	io_write16(slot + OBJECT_COPY_DISTANCE + 4u, tile);
	p_xy += 0x100000u;
	cycles(130);
	objram_copy_req_post();
	next_slot = slot + 8u;
}

/* 0x006894-0x0068C8: converts the 16-bit value to packed BCD in bcd_digits (0xFF0A60, a long) by adding up,
   for each of its bits that is set, that power of two in BCD (the table at 0x0068C8, a long each, from 1).
   Hands back 0 (the original's D1, cleared). */
uint32_t binary_to_bcd(uint16_t value)
{
	bcd_digits = 0u;
	uint32_t power_end = 0x68CCu;
	uint16_t count = 0xFu;
	cycles(44);
	do
	{
		const bool bit = value & 1u;
		value = value >> 1;
		cycles((!bit) ? 18 : 16);
		if (bit)
		{
			cycles(18);
			bcd_add_4(0xFFFF0A64u, power_end);
		}
		count = count - 1u;
		power_end += 4u;
		cycles((count != 0xFFFFu) ? 18 : 22);
	} while (count != 0xFFFFu);
	cycles(16);
	return 0u;
}

/* Adds the 4-byte BCD number that ends at addend_end to the one that ends at sum_end (ABCD a byte at a time,
   the low one first, X cleared before the first). */
void bcd_add_4(uint32_t sum_end, uint32_t addend_end)
{
	bool extend = false;
	for (uint32_t back = 1u; back <= 4u; back++)
	{
		const uint8_t addend = mem_read8(addend_end - back);
		const uint8_t sum = mem_read8(sum_end - back);
		mem_write8(sum_end - back, m68k_abcd(sum, addend, extend));
		extend = m68k_abcd_cy(sum, addend, extend);
	}
	cycles(124);
}

/* Adds the BCD amount at 0x006AB8 to the score of player 1 (side 0) or player 2, when that player is in
   play, up to 9999999. */
void add_score(uint8_t side)
{
	ram_ptr<struct player> player = pointer_to(PLAYER_1_BLOCK);
	cycles((side == 0u) ? 22 : 20);
	if (side != 0u)
	{
		player = pointer_to(PLAYER_2_BLOCK);
		cycles(8);
	}
	const uint8_t in_play = players_in_play;
	const uint8_t player_bit = shl32(1u, (int)(player->index & 7u));
	cycles((in_play & player_bit) == 0u ? 34 : 32);
	if ((in_play & player_bit) != 0u)
	{
		const uint32_t amount = (uint32_t)add_score_data << 24 | (uint32_t)text_score_add_score_data << 16 |
		                        (uint32_t)add_score_data_2 << 8 | add_score_data_3;
		score_add_bcd(player, amount);
		const uint32_t score = player->score;
		cycles((score < SCORE_MAX) ? 138 : 136);
		if (score >= SCORE_MAX)
		{
			player->score = SCORE_MAX;
			cycles(20);
		}
	}
	cycles(16);
}

/* Task 8, the score task: adds an amount to a player's score (score_add_task_step), then exits. 'attr_word' the
   digits' attributes, handed on to the score drawing (the original's D3). */
void task_8_entry(uint16_t attr_word)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	const uint16_t amount_offset = task->arg0;
	cycles(46);
	score_add_task_step(amount_offset, attr_word, task);
	cycles(10);
	task_exit_free();
}

/* Adds the BCD amount at amount (4 bytes) to the score of player 1 (side 0) or player 2, up to 9999999, and
   draws it (score_draw_player); none of it in a demo. 'drawn_byte' the last byte drawn, in its low byte (the
   original's D1). 'started' whether a digit was drawn yet (the original's D2). 'attr_word' the digits' attributes,
   in its low word (the original's D3). */
void score_add_bonus(uint8_t side, uint32_t amount, ram_ptr<struct task> task, uint32_t &drawn_byte, uint32_t &started, uint32_t &attr_word)
{
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 24);
	if (demo != 0u)
	{
		cycles(16);
		return;
	}
	uint32_t player_block = PLAYER_1_BLOCK;
	cycles((side == 0u) ? 22 : 20);
	if (side != 0u)
	{
		player_block = PLAYER_2_BLOCK;
		cycles(8);
	}
	const ram_ptr<struct player> player = pointer_to(player_block);
	score_add_bcd(player, read_bcd(amount));
	const uint32_t score = player->score;
	cycles((score < SCORE_MAX) ? 138 : 140);
	if (score >= SCORE_MAX)
	{
		player->score = SCORE_MAX;
		cycles(30);
	}
	started = score_draw_player(player, task, drawn_byte, attr_word);
}

/* The score task's step: adds the BCD amount of the table 0x006908 by amount_offset to the score of player 1
   (arg1's low byte 0) or player 2, when that player is or was human, up to 9999999, then draws it and the
   high score (score_draw_player), or only the high score when arg1's high byte is set. Nothing in the linked
   game's no-damage mode or a demo. 'attr_word' the digits' attributes, handed on to the score drawing (the
   original's D3). */
void score_add_task_step(uint16_t amount_offset, uint32_t attr_word, ram_ptr<struct task> task)
{
	const uint8_t no_damage = linked_no_damage;
	cycles((no_damage != 0u) ? 22 : 24);
	if (no_damage != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 24);
	if (demo != 0u)
	{
		cycles(16);
		return;
	}
	/* (the entry is where the amount ends) */
	const uint32_t amount_end = score_add_task_step_data_ADDRESS +
	                            (int16_t)TABLE16(score_add_task_step_data, (uint32_t)(int16_t)amount_offset);
	ram_ptr<struct player> player = pointer_to(PLAYER_1_BLOCK);
	const uint8_t side = (uint8_t)task->arg1;
	cycles((side == 0u) ? 64 : 62);
	if (side != 0u)
	{
		player = pointer_to(PLAYER_2_BLOCK);
		cycles(8);
	}
	const uint8_t human = player->human_controlled | player->formerly_human;
	cycles((human == 0u) ? 34 : 36);
	if (human == 0u)
	{
		cycles(16);
		return;
	}
	score_add_bcd(player, read_bcd(amount_end - 4u));
	const uint32_t score = player->score;
	cycles((score < SCORE_MAX) ? 130 : 128);
	if (score >= SCORE_MAX)
	{
		player->score = SCORE_MAX;
		cycles(20);
	}
	uint32_t drawn_byte = 0, started = 0;
	const uint8_t high_score_only = (uint8_t)(task->arg1 >> 8u);
	cycles((high_score_only != 0u) ? 22 : 20);
	if (high_score_only != 0u)
	{
		high_score_update_draw(player, task, drawn_byte, started, attr_word);
		return;
	}
	score_draw_player(player, task, drawn_byte, attr_word);
}

/* Draws the player's score (+0x39A) at 0x708FB0 (x 0x20), or 0x708FE8 (x 0x128) for player 2, then the high
   score (high_score_update_draw); returns whether a digit was drawn (the original's D2). 'drawn_byte' the last byte
   drawn, in its low byte (the original's D1). 'attr_word' the digits' attributes, in its low word (the
   original's D3). */
uint32_t score_draw_player(ram_ptr<struct player> player, ram_ptr<struct task> task, uint32_t &drawn_byte, uint32_t &attr_word)
{
	uint16_t x = 0x20u;
	uint16_t y = 0xEAu;
	uint32_t slot = 0x708FB0u;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 50 : 48);
	if (index != PLAYER_1)
	{
		x = 0x128u;
		y = 0xEAu;
		slot = 0x708FE8u;
		cycles(28);
	}
	const uint32_t score_address = address_of(player) + 0x39Au;
	uint32_t started = 0u;
	cycles(30);
	score_digits_draw(x, y, slot, score_address, drawn_byte, started, attr_word);
	high_score_update_draw(player, task, drawn_byte, started, attr_word);
	return started;
}

/* Outside the linked game, when the player's score reaches the high score, takes it as the high score and,
   unless arg1's high byte is set, draws it at 0x709048 (x 0xA4, y 0xF0). 'drawn_byte' the last byte drawn, in its
   low byte (the original's D1). 'started' whether a digit was drawn yet (the original's D2). 'attr_word' the digits'
   attributes, in its low word (the original's D3). */
void high_score_update_draw(ram_ptr<struct player> player, ram_ptr<struct task> task, uint32_t &drawn_byte, uint32_t &started, uint32_t &attr_word)
{
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 24);
	if (linked == 0u)
	{
		const uint32_t score = player->score;
		const uint32_t high_score = high_score_top;
		cycles((score < high_score) ? 44 : 46);
		if (high_score <= score)
		{
			high_score_top = score;
			const uint8_t no_draw = (uint8_t)(task->arg1 >> 8u);
			cycles((no_draw != 0u) ? 38 : 36);
			if (no_draw == 0u)
			{
				cycles(36);
				started = score_draw_at(0xA4u, 0xF0u, 0x709048u, 0xFF000000u | high_score_top_ADDRESS, drawn_byte, attr_word);
				return;
			}
		}
	}
	cycles(16);
}

/* Draws the long at number_address as digits at slot (score_digits_draw), no digit drawn yet; returns whether a
   digit was drawn (the original's D2). 'drawn_byte' the last byte drawn, in its low byte (the original's D1).
   'attr_word' the digits' attributes, in its low word (the original's D3). */
uint32_t score_draw_at(uint16_t x, uint16_t y, uint32_t slot, uint32_t number_address, uint32_t &drawn_byte, uint32_t &attr_word)
{
	uint32_t started = 0u;
	cycles(4);
	score_digits_draw(x, y, slot, number_address, drawn_byte, started, attr_word);
	return started;
}

/* Starts a sprite header (sprite::header_e040, from x and y) and draws the BCD long at number_address as seven digits
   (digit_put, attribute 0xD), leading zeros blank; a score of 0 is one 0 in the last place, drawn with the attributes
   in attr_word's low word, which it then leaves as they are, and drawn_byte too. 'drawn_byte' the last byte drawn, in
   its low byte (the original's D1). 'started' whether a digit was drawn yet (the original's D2). 'attr_word' the
   digits' attributes, in its low word (the original's D3). */
void score_digits_draw(uint32_t x, uint16_t y, uint32_t slot, uint32_t number_address, uint32_t &drawn_byte, uint32_t &started, uint32_t &attr_word)
{
	cycles(18);
	uint32_t xy = sprite::header_e040(x, y);
	const uint32_t number = mem_read32(number_address);
	cycles((number == 0u) ? 26 : 24);
	if (number == 0u)
	{
		/* six places on, and the 0 drawn */
		xy += 0x480000u;
		started = 1u;
		cycles(30);
		digit_put((uint8_t)number, (uint16_t)attr_word, xy, started, slot);
		return;
	}
	constexpr uint16_t attr = 0xDu;
	uint32_t ignored = 0;
	uint8_t byte = mem_read8(number_address);
	cycles(34);
	digit_put(byte, attr, xy, started, slot);
	byte = mem_read8(number_address + 1u);
	cycles(34);
	score_byte_put(byte, attr, ignored, started, xy, slot);
	byte = mem_read8(number_address + 2u);
	cycles(34);
	score_byte_put(byte, attr, ignored, started, xy, slot);
	byte = mem_read8(number_address + 3u);
	uint32_t last_byte = 0;
	cycles(26);
	score_byte_put(byte, attr, last_byte, started, xy, slot);
	set_low_byte(drawn_byte, last_byte);
	set_low_word(attr_word, attr);
}

/* Puts the text text_id (the table 0x01AED0, past each entry's object-RAM offset word) on the tile layer at
   0x90C000, or blanks it (space tiles, attributes 0) when text_id's top bit is set. A text is lines of a
   column byte, a row byte and an attribute byte, then its characters up to a '/' (the next line) or a 0 (its
   end). */
void blink_text_tiles_put(uint16_t text_id)
{
	const bool blank = (uint8_t)text_id >> 7;
	const uint16_t offset = (uint16_t)((text_id & ~0xFFu) | (uint8_t)((uint32_t)text_id << 1));
	cycles(blank ? 18 : 16);
	if (blank)
	{
		uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS + 2u +
		                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, (uint32_t)(int16_t)offset);
		cycles(46);
		for (;;)
		{
			const uint32_t column = (uint16_t)(DATA8(text) << 7);
			text++;
			uint32_t tile = TEXT_TILES + (uint16_t)(column + DATA8(text));
			text += 2u;
			cycles(76);
			for (;;)
			{
				const uint8_t character = DATA8(text);
				text++;
				cycles((character == TEXT_END) ? 18 : 16);
				if (character == TEXT_END)
				{
					cycles(16);
					return;
				}
				cycles((character == TEXT_NEW_LINE) ? 18 : 16);
				if (character == TEXT_NEW_LINE)
					break;
				io_write16(tile, TEXT_SPACE);
				io_write16(tile + 2u, 0u);
				tile += 0x80u;
				cycles(46);
			}
		}
	}
	uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS + 2u +
	                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, (uint32_t)(int16_t)offset);
	cycles(46);
	for (;;)
	{
		const uint16_t column = (uint16_t)((uint32_t)DATA8(text) << 7);
		text++;
		const uint16_t row = DATA8(text);
		uint32_t tile = TEXT_TILES + (int16_t)(column + row);
		text++;
		const uint16_t attr = DATA8(text);
		text++;
		cycles(80);
		for (;;)
		{
			const uint8_t character = DATA8(text);
			text++;
			cycles((character == TEXT_END) ? 22 : 20);
			if (character == TEXT_END)
			{
				cycles(16);
				return;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			io_write16(tile, character);
			io_write16(tile + 2u, attr);
			tile += 0x80u;
			cycles(50);
		}
	}
}

/* Puts the blinking item's text as objects (text_sprites_put) with the bank override 0xE000. */
void blink_object_put_e000(uint16_t text_id)
{
	put_bank_override = 0xE000u;
	cycles(26);
	text_sprites_put(text_id);
}

/* Clears the bank override, then puts the text as objects (text_sprites_put). */
void text_sprites_put_reset(uint16_t text_id)
{
	put_bank_override = 0u;
	cycles(16);
	text_sprites_put(text_id);
}

/* Puts the text text_id (the table 0x01AED0) as objects into both object RAM copies from 0x708FB0 plus the
   entry's offset word, or blanks them (put_bank in every word) when text_id's top bit is set; then clears
   the bank override and posts the copy. A line is an x byte (x 0x40 + 8 each, in put_bank, or in the
   override's bank), a y byte and an attribute byte; a character is tile 0x8000 plus its code, 8 pixels
   apart, a space leaving its place. */
void text_sprites_put(uint16_t text_id)
{
	const bool blank = (uint8_t)text_id >> 7;
	const uint16_t offset = (uint16_t)((text_id & ~0xFFu) | (uint8_t)((uint32_t)text_id << 1));
	cycles(blank ? 18 : 20);
	if (blank)
	{
		uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS +
		                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, (uint32_t)(int16_t)offset);
		uint32_t slot = TEXT_OBJECTS + DATA16(text);
		text += 2u;
		cycles(70);
		for (;;)
		{
			uint32_t filler = put_bank;
			filler = (filler << 16) | (filler >> 16);
			text += 3u;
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
	uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS +
	                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, (uint32_t)(int16_t)offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(text);
	text += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = DATA8(text);
		xy = (uint16_t)(xy << 3);
		xy = (uint16_t)(xy + 0x40u);
		xy = xy | put_bank;
		const uint16_t override = put_bank_override;
		text++;
		cycles((override == 0u) ? 70 : 68);
		if (override != 0u)
		{
			xy = xy & 0x1FFFu;
			xy = xy | put_bank_override;
			cycles(20);
		}
		xy = (xy << 16) | (xy >> 16);
		xy |= DATA8(text);
		set_low_word(xy, xy * 2u);
		text++;
		const uint16_t attr = DATA8(text);
		text++;
		cycles(24);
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
				sprite::put_both_copies(slot, xy, (uint16_t)(character - 0x8000u), attr);
				cycles(108);
			}
			xy += 0x80000u;
			cycles(30);
		}
	}
}

/* Puts the text text_id (the table 0x01C4D4) as objects from 0x708FB0 plus the entry's offset word, in bank 0xE000,
   12 pixels apart (tile 0x8080 plus the character); with text_id's top bit set it clears it (sprite::text_clear)
   instead. A line is an x word (big-endian, + 0x40), a y word (negated, the original's NOT of its low byte and +1)
   and an attribute byte (its low 5 bits). Hands back the last line's attributes, or 'last_attr' when it clears.
   'last_attr' the caller's attributes, handed back when the text is cleared (the original's D1). */
uint32_t object_text_put(uint16_t text_id, uint32_t last_attr)
{
	const bool clear = text_id >> 7;
	const uint16_t offset = (uint8_t)((uint32_t)text_id << 1);
	cycles(clear ? 18 : 16);
	if (clear)
	{
		sprite::text_clear(offset);
		return last_attr;
	}
	uint32_t text = sprite_text_put_data_2_ADDRESS + (int16_t)TABLE16(sprite_text_put_data_2, offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(text);
	text += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = (uint16_t)((uint32_t)DATA8(text) << 8);
		text++;
		xy = (uint16_t)(((xy | DATA8(text)) + 0x40u) | 0xE000u);
		text++;
		xy = (xy << 16) | (xy >> 16) | DATA8(text);
		text++;
		set_low_word(xy, (uint16_t)(xy << 8) | DATA8(text));
		set_low_byte(xy, (uint8_t)~xy);
		set_low_word(xy, xy + 1u);
		text++;
		const uint32_t attr = DATA8(text) & 0x1Fu;
		text++;
		cycles(128);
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
				return attr;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			cycles((character == TEXT_SPACE) ? 18 : 16);
			if (character != TEXT_SPACE)
			{
				sprite::put_both_copies(slot, xy, (uint16_t)(character - 0x7F80u), (uint16_t)attr);
				cycles(108);
			}
			xy += 0xC0000u;
			cycles(30);
		}
	}
	unreachable();
}

/* Puts the list list_number as objects (put_list_choose) with the bank override 0xE000. */
uint32_t put_list_override(uint32_t list_number, uint32_t &line_attr)
{
	put_bank_override = 0xE000u;
	cycles(26);
	return put_list_choose(list_number, line_attr);
}

/* Clears the bank override, then puts the list list_number as objects (put_list_choose). */
uint32_t put_list(uint32_t &list_number, uint32_t &line_attr)
{
	put_bank_override = 0u;
	cycles(16);
	return put_list_choose(list_number, line_attr);
}

/* Puts the list list_number (the table 0x01C5E0, words) as objects into both object RAM copies from 0x708FB0
   plus the entry's offset word, or blanks them (put_bank in every word) when its top bit is set; then clears the
   bank override and posts the copy. A line is an x word (+ 0x40, in put_bank or the override's bank), a y word
   (negated, the original's NOT of its low byte and +1) and an attribute word (left in 'line_attr'); then its tiles
   to a 0xFFFF (the next line) or a 0 (the end), 16 pixels apart. Returns the last position long (the original's
   D2). 'list_number' the list id, 0 on return (the original's D0). 'line_attr' the last line's attribute word (the
   original's D1). */
uint32_t put_list_choose(uint32_t &list_number, uint32_t &line_attr)
{
	const uint16_t list_id = (uint16_t)list_number;
	const bool blank = (uint8_t)list_id >> 7;
	const uint16_t offset = (uint16_t)((list_id & ~0xFFu) | (uint8_t)((uint32_t)list_id << 1));
	cycles(blank ? 18 : 20);
	if (blank)
	{
		uint32_t list = text_score_put_list_choose_data_ADDRESS +
		                (int16_t)TABLE16(text_score_put_list_choose_data, (uint32_t)(int16_t)offset);
		uint32_t slot = TEXT_OBJECTS + DATA16(list);
		list += 2u;
		cycles(70);
		for (;;)
		{
			uint32_t filler = put_bank;
			filler = (filler << 16) | (filler >> 16);
			list += 6u;
			cycles(28);
			for (;;)
			{
				const uint32_t tile = DATA16(list);
				list += 2u;
				cycles((tile == 0u) ? 18 : 20);
				if (tile == 0u)
				{
					put_bank_override = 0u;
					cycles(26);
					objram_copy_req_post();
					list_number = tile;
					return filler;
				}
				cycles((tile == 0xFFFFu) ? 18 : 16);
				if (tile == 0xFFFFu)
					break;
				sprite::put_both_copies(slot, filler, (uint16_t)filler, (uint16_t)filler);
				cycles(110);
			}
		}
	}
	uint32_t list = text_score_put_list_choose_data_ADDRESS +
	                (int16_t)TABLE16(text_score_put_list_choose_data, (uint32_t)(int16_t)offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(list);
	list += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = (uint16_t)((DATA16(list) + 0x40u) | put_bank);
		const uint16_t override = put_bank_override;
		list += 2u;
		cycles((override == 0u) ? 58 : 56);
		if (override != 0u)
		{
			xy = (xy & 0x1FFFu) | put_bank_override;
			cycles(20);
		}
		xy = (xy << 16) | (xy >> 16);
		xy |= DATA16(list);
		set_low_byte(xy, (uint8_t)~xy);
		set_low_word(xy, xy + 1u);
		list += 2u;
		line_attr = DATA16(list);
		list += 2u;
		cycles(28);
		for (;;)
		{
			const uint32_t tile = DATA16(list);
			list += 2u;
			cycles((tile == 0u) ? 18 : 20);
			if (tile == 0u)
			{
				put_bank_override = 0u;
				cycles(26);
				objram_copy_req_post();
				list_number = tile;
				return xy;
			}
			cycles((tile == 0xFFFFu) ? 18 : 16);
			if (tile == 0xFFFFu)
				break;
			sprite::put_both_copies(slot, xy, (uint16_t)tile, (uint16_t)line_attr);
			xy += 0x100000u;
			cycles(126);
		}
	}
	unreachable();
}

/* Task 1, a typing text on the tile layer (tile_text_type_step); it exits at the text's end. */
void task_1_entry(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->scratch_14 = 0u;
	cycles(32);
	tile_text_type_step(task);
}

/* The typing text task on the tile layer: puts its text (arg0, the table 0x01AED0 as blink_text_tiles_put
   reads it; arg0's top bit blanks it) a character at a time, sleeping arg1's low byte frames after each
   (none: all at once), then ends (tile_text_finish). Only the blanking posts the object copy before it
   sleeps (as the original). */
void tile_text_type_step(ram_ptr<struct task> task)
{
	const uint16_t text_id = (uint8_t)task->arg0;
	const bool blank = text_id >> 7;
	const uint16_t offset = (uint8_t)((uint32_t)text_id << 1);
	cycles(blank ? 34 : 36);
	if (blank)
	{
		uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS + 2u +
		                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, offset);
		cycles(46);
		for (;;)
		{
			const uint32_t column = (uint16_t)(DATA8(text) << 7);
			text++;
			uint32_t tile = TEXT_TILES + (uint16_t)(column + DATA8(text));
			text += 2u;
			cycles(76);
			for (;;)
			{
				const uint8_t character = DATA8(text);
				text++;
				cycles((character == TEXT_END) ? 18 : 16);
				if (character == TEXT_END)
				{
					tile_text_finish(task);
					return;
				}
				cycles((character == TEXT_NEW_LINE) ? 18 : 16);
				if (character == TEXT_NEW_LINE)
					break;
				io_write16(tile, TEXT_SPACE);
				io_write16(tile + 2u, 0u);
				const uint8_t delay = (uint8_t)task->arg1;
				tile += 0x80u;
				cycles((delay == 0u) ? 62 : 60);
				if (delay == 0u)
					continue;
				cycles(18);
				objram_copy_req_post();
				cycles(18);
				task_sleep(delay);
				cycles(10);
			}
		}
	}
	uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS + 2u +
	                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, offset);
	cycles(46);
	for (;;)
	{
		const uint32_t column = (uint16_t)(DATA8(text) << 7);
		text++;
		const uint16_t row = DATA8(text);
		uint32_t tile = TEXT_TILES + (uint16_t)(column + row);
		text++;
		const uint16_t attr = DATA8(text);
		text++;
		cycles(76);
		for (;;)
		{
			const uint8_t character = DATA8(text);
			text++;
			cycles((character == TEXT_END) ? 22 : 20);
			if (character == TEXT_END)
			{
				tile_text_finish(task);
				return;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			io_write16(tile, character);
			io_write16(tile + 2u, attr);
			const uint8_t delay = (uint8_t)task->arg1;
			tile += 0x80u;
			cycles((delay == 0u) ? 66 : 64);
			if (delay == 0u)
				continue;
			cycles(18);
			task_sleep(delay);
			cycles(10);
		}
	}
}

/* Ends a typing text as objects: frees the scene when the task held it (arg1's high byte), posts the object
   copy, and exits unless the task stays (scratch_14). */
void text_task_finish(ram_ptr<struct task> task)
{
	const uint8_t holds_scene = (uint8_t)(task->arg1 >> 8u);
	cycles((holds_scene == 0u) ? 22 : 20);
	if (holds_scene != 0u)
	{
		scene_busy = 0u;
		cycles(16);
	}
	const uint8_t stays = task->scratch_14;
	cycles((stays != 0u) ? 22 : 20);
	if (stays != 0u)
	{
		cycles(10);
		objram_copy_req_post();
		return;
	}
	cycles(18);
	objram_copy_req_post();
	cycles(10);
	task_exit_free();
}

/* Task 5, a typing text as objects (object_text_type_step); it exits at the text's end. */
void task_5_entry(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->scratch_14 = 0u;
	cycles(32);
	object_text_type_step(task);
}

/* The typing text task as objects: puts its text (arg0, the table 0x01AED0 as text_sprites_put reads it, in
   put_bank; arg0's top bit blanks it) a character at a time, posting the object copy and sleeping arg1's
   low byte frames after each (none: all at once), then ends (text_task_finish). */
void object_text_type_step(ram_ptr<struct task> task)
{
	const uint16_t text_id = (uint8_t)task->arg0;
	const bool blank = text_id >> 7;
	const uint16_t offset = (uint8_t)((uint32_t)text_id << 1);
	cycles(blank ? 34 : 36);
	if (blank)
	{
		uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS +
		                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, offset);
		uint32_t slot = TEXT_OBJECTS + DATA16(text);
		text += 2u;
		cycles(70);
		for (;;)
		{
			uint32_t filler = put_bank;
			filler = (filler << 16) | (filler >> 16);
			text += 3u;
			cycles(28);
			for (;;)
			{
				const uint8_t character = DATA8(text);
				text++;
				cycles((character == TEXT_END) ? 22 : 24);
				if (character == TEXT_END)
				{
					text_task_finish(task);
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
				const uint8_t delay = (uint8_t)task->arg1;
				cycles((delay == 0u) ? 26 : 24);
				if (delay == 0u)
					continue;
				cycles(18);
				objram_copy_req_post();
				cycles(18);
				task_sleep(delay);
				cycles(10);
			}
		}
	}
	uint32_t text = text_score_blink_text_tiles_put_data_ADDRESS +
	                (int16_t)TABLE16(text_score_blink_text_tiles_put_data, offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(text);
	text += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = DATA8(text);
		xy = (uint16_t)(xy << 3);
		xy = (uint16_t)(xy + 0x40u);
		xy = xy | put_bank;
		text++;
		xy = (xy << 16) | (xy >> 16) | DATA8(text);
		set_low_word(xy, xy * 2u);
		text++;
		const uint16_t attr = DATA8(text);
		text++;
		cycles(72);
		for (;;)
		{
			const uint16_t character = DATA8(text);
			text++;
			cycles((character == TEXT_END) ? 22 : 24);
			if (character == TEXT_END)
			{
				text_task_finish(task);
				return;
			}
			cycles((character == TEXT_NEW_LINE) ? 18 : 16);
			if (character == TEXT_NEW_LINE)
				break;
			cycles((character == TEXT_SPACE) ? 18 : 16);
			if (character != TEXT_SPACE)
			{
				sprite::put_both_copies(slot, xy, (uint16_t)(character - 0x8000u), attr);
				cycles(108);
			}
			const uint8_t delay = (uint8_t)task->arg1;
			xy += 0x80000u;
			cycles((delay == 0u) ? 42 : 40);
			if (delay == 0u)
				continue;
			cycles(18);
			objram_copy_req_post();
			cycles(18);
			task_sleep(delay);
			cycles(10);
		}
	}
}

/* Task 7, a typing list as objects: puts its list (arg0, the table 0x01C5E0 as put_list_choose reads it, in
   put_bank; arg0's top bit blanks it) a tile at a time, posting the object copy and sleeping arg1's low
   byte frames after each (none: all at once), then ends (text_task_finish). */
void task_7_entry(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->scratch_14 = 0u;
	const uint16_t list_id = (uint8_t)task->arg0;
	const bool blank = list_id >> 7;
	const uint16_t offset = (uint8_t)((uint32_t)list_id << 1);
	cycles(blank ? 66 : 68);
	if (blank)
	{
		uint32_t list = text_score_put_list_choose_data_ADDRESS + (int16_t)TABLE16(text_score_put_list_choose_data, offset);
		uint32_t slot = TEXT_OBJECTS + DATA16(list);
		list += 2u;
		cycles(70);
		for (;;)
		{
			uint32_t filler = put_bank;
			filler = (filler << 16) | (filler >> 16);
			list += 6u;
			cycles(28);
			for (;;)
			{
				const uint16_t tile = DATA16(list);
				list += 2u;
				cycles((tile == 0u) ? 18 : 20);
				if (tile == 0u)
				{
					text_task_finish(task);
					return;
				}
				cycles((tile == 0xFFFFu) ? 18 : 16);
				if (tile == 0xFFFFu)
					break;
				sprite::put_both_copies(slot, filler, (uint16_t)filler, (uint16_t)filler);
				const uint8_t delay = (uint8_t)task->arg1;
				cycles((delay == 0u) ? 126 : 124);
				if (delay == 0u)
					continue;
				cycles(18);
				objram_copy_req_post();
				cycles(18);
				task_sleep(delay);
				cycles(10);
			}
		}
	}
	uint32_t list = text_score_put_list_choose_data_ADDRESS + (int16_t)TABLE16(text_score_put_list_choose_data, offset);
	uint32_t slot = TEXT_OBJECTS + DATA16(list);
	list += 2u;
	cycles(70);
	for (;;)
	{
		uint32_t xy = (uint16_t)((DATA16(list) + 0x40u) | put_bank);
		list += 2u;
		xy = (xy << 16) | (xy >> 16) | DATA16(list);
		set_low_byte(xy, (uint8_t)~xy);
		set_low_word(xy, xy + 1u);
		list += 2u;
		const uint16_t attr = DATA16(list);
		list += 2u;
		cycles(64);
		for (;;)
		{
			const uint16_t tile = DATA16(list);
			list += 2u;
			cycles((tile == 0u) ? 18 : 20);
			if (tile == 0u)
			{
				text_task_finish(task);
				return;
			}
			cycles((tile == 0xFFFFu) ? 18 : 16);
			if (tile == 0xFFFFu)
				break;
			sprite::put_both_copies(slot, xy, tile, attr);
			xy += 0x100000u;
			const uint8_t delay = (uint8_t)task->arg1;
			cycles((delay == 0u) ? 142 : 140);
			if (delay == 0u)
				continue;
			cycles(18);
			objram_copy_req_post();
			cycles(18);
			task_sleep(delay);
			cycles(10);
		}
	}
}
