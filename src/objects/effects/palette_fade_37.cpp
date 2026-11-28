/**
 *    Name:        objects/effects/palette_fade_37.cpp
 *    Description: the object of type 0x37: a palette fade, which waits its variant's time and then fades the
 *                 palette RAM a level at a time (every spawn_param frames): to white (variant 0), from white
 *                 back to the scene's colours (1) or the last block in from black (2), clearing scene_cue at
 *                 the end
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A colour of the palette RAM is a word: its brightness in bits 12-15 and three channels of four bits
 *    below. The fades take a channel at a time from the low bits up, rotating the word right by 4, 4 and 8
 *    (ROR.W, which does not read the X flag the original leaves: the extend handed on is of no effect).
 */
#include "game.h"

/* Frees the object's slot. */
void palette_fade_37::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x05BB0A), called by the object loop: wait, fade and its end. 'unused' unused word (the
   original's D0). 'jump_offset' step's jump-table offset handed on (the original's D1). 'loop_count' palette loop
   counter handed back (the original's D3). */
void palette_fade_37::step(uint32_t unused, uint32_t &jump_offset, uint32_t &loop_count)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, palette_fade_37_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return;
	case WAIT:
		jump_offset = wait(jump_offset);
		return;
	case FADE:
		fade(jump_offset, loop_count);
		return;
	default:
		invalid_jump(palette_fade_37_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Sets up (START), then counts its timer down (COUNT) and moves on to FADE at its end. 'jump_offset' step's
   jump-table offset handed back (the original's D1). */
uint32_t palette_fade_37::wait(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, palette_fade_37_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case START:
		start();
		return jump_offset;
	case COUNT:
		palette_fade_37_obj_word_1e_step_state();
		return jump_offset;
	default:
		invalid_jump(palette_fade_37_step_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Moves on to COUNT with its step count at spawn_param, and its variant's first fade level (0x05BB2E) and
   time (0x05BB32, a word in its two timer bytes), and counts the timer's first frame. */
void palette_fade_37::start(void)
{
	object->substate += 2u;
	my.step_timer = object->spawn_param;
	my.fade_level = 0u;    /* (written twice, as the original does) */
	const uint16_t variant = object->variant;
	my.fade_level = palette_fade_37_start_data[variant];
	const uint32_t wait_time = palette_fade_37_step_state_0_start_timer[(uint8_t)(variant * 2u) / 2u];
	object->timer = (uint8_t)(wait_time >> 8u);
	object->timer_b = (uint8_t)wait_time;
	cycles(112);
	palette_fade_37_obj_word_1e_step_state();
}

/* Runs its variant's fade: TO_WHITE, FROM_WHITE or FROM_BLACK. 'jump_offset' fade's jump-table offset handed on (the
   original's D1). 'loop_count' palette loop counter handed back (the original's D3). */
void palette_fade_37::fade(uint32_t &jump_offset, uint32_t &loop_count)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(jump_offset, palette_fade_37_step_state_2_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2 / 2u)
	{
	case TO_WHITE:
		to_white(jump_offset, loop_count);
		return;
	case FROM_WHITE:
		from_white(jump_offset, loop_count);
		return;
	case FROM_BLACK:
		from_black(jump_offset, loop_count);
		return;
	default:
		invalid_jump(palette_fade_37_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Every spawn_param frames: one level up (at 0xF it ends: next state, scene_cue cleared), and every channel
   of the palette RAM raised to at least the level, a block a frame (0x900020-0x9003FF, 0x900400,
   0x900800, 0x900C00), sleeping the task a frame between them. 'last_channel' last channel word the raise leaves,
   handed back (the original's D1). 'loop_count' count end the raise leaves, handed back (the original's D3). */
void palette_fade_37::to_white(uint32_t &last_channel, uint32_t &loop_count)
{
	const uint8_t steps_left = my.step_timer;
	my.step_timer = steps_left - 1u;
	cycles((steps_left != 1u) ? 26 : 28);
	if (steps_left != 1u)
	{
		cycles(16);
		return;
	}
	my.step_timer = object->spawn_param;
	my.fade_level = my.fade_level + 1u;
	cycles((my.fade_level != 0xFu) ? 62 : 60);
	if (my.fade_level == 0xFu)
	{
		object->state += 2u;
		scene_cue = 0u;
		cycles(32);
	}

	uint32_t ignored = 0;
	uint32_t count = 0x1EFu;
	cycles(38);
	palette_channels_raise(GFX_RAM_900020, false, last_channel, count);
	cycles(22);
	task_sleep(1u);
	cycles(30);
	palette_channels_raise_512(GFX_RAM_900400, false, ignored);
	cycles(22);
	task_sleep(1u);
	cycles(30);
	palette_channels_raise_512(0x900800u, false, ignored);
	cycles(22);
	task_sleep(1u);
	loop_count = 0;    /* (the call keeps its high word) */
	cycles(12);
	last_channel = palette_channels_raise_512(GFX_RAM_900C00, false, loop_count);
}

/* Raises every channel of the count+1 colours at 'colours' to at least the fade level, in place. Hands back its
   last channel in 'last_channel' and the count's end (0xFFFF) in p_count. 'colours' the address of the colours raised in place
   (the original's A1). 'last_channel' the last channel raised in its low word (the original's D1). */
void palette_fade_37::palette_channels_raise(uint32_t colours, bool extend, uint32_t &last_channel, uint32_t &p_count)
{
	uint16_t count = (uint16_t)p_count;
	uint8_t channel = 0;
	uint16_t t1 = 0;

	/* channel, raised to at least the fade level; cycles_kept the cycles of the test when it is kept */
	const auto at_least_level = [&](uint8_t channel, int cycles_kept) -> uint8_t {
		cycles((int8_t)my.fade_level <= (int8_t)channel ? cycles_kept : cycles_kept - 2);
		if ((int8_t)channel < (int8_t)my.fade_level)
		{
			channel = my.fade_level;
			cycles(12);
		}
		return channel;
	};

	do
	{
		uint16_t colour = io_read16(colours);
		channel = at_least_level((uint8_t)colour & 0xFu, 50);
		colour = m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 4u, extend, 16);
		channel = at_least_level((uint8_t)colour & 0xFu, 60);
		colour = m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 4u, extend, 16);
		channel = at_least_level((uint8_t)colour & 0xFu, 60);
		io_write16(colours, m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 8u, extend, 16));
		t1 = count - 1u;
		count = t1;
		colours += 2u;
		cycles((t1 != 0xFFFFu) ? 44 : 48);
	} while (t1 != 0xFFFFu);
	cycles(16);
	set_low_word(last_channel, channel);
	set_low_word(p_count, count);
}

/* Every spawn_param frames: one level down (from 1 it ends: next state, scene_cue cleared), and every
   colour of the palette RAM set to its colour in the ROM (by scroll_tiles_scene, the scene's) with every
   channel raised to at least the level, a block a frame (0x900020-0x9001FF, 0x900200, 0x900400, 0x900800),
   sleeping the task a frame between them. 'last_brightness' last brightness word the lower leaves, handed back (the
   original's D1). 'loop_count' count end the lower leaves, handed back (the original's D3). */
void palette_fade_37::from_white(uint32_t &last_brightness, uint32_t &loop_count)
{
	const uint8_t steps_left = my.step_timer;
	my.step_timer = steps_left - 1u;
	cycles((steps_left != 1u) ? 26 : 28);
	if (steps_left != 1u)
	{
		cycles(16);
		return;
	}
	my.step_timer = object->spawn_param;
	const uint8_t level = my.fade_level;
	my.fade_level = level - 1u;
	cycles((level != 1u) ? 46 : 44);
	if (level == 1u)
	{
		object->state += 2u;
		scene_cue = 0u;
		cycles(32);
	}

	const uint32_t scene_offset = (uint32_t)scroll_tiles_scene << 10;
	uint32_t ignored = 0;
	uint32_t count = 0xEFu;
	cycles(102);
	palette_channels_lower(palette_fade_37_from_white_data_2_ADDRESS, GFX_RAM_900020, false, last_brightness, count);
	cycles(22);
	task_sleep(1u);
	count = 0xFFu;
	cycles(58);
	palette_channels_lower(0xD403Cu + scene_offset, 0x900200u, false, last_brightness, count);
	cycles(22);
	task_sleep(1u);
	cycles(50);
	palette_channels_lower_512(0x2E0000u + scene_offset, GFX_RAM_900400, false, ignored);
	cycles(22);
	task_sleep(1u);
	cycles(54);
	task_sleep(1u);
	loop_count = 0;    /* (the call keeps its high word) */
	last_brightness = palette_channels_lower_512(0x2E8000u + scene_offset, 0x900800u, false, loop_count);
}

/* Sets each of the count+1 colours at 'destination' to the colour at 'source' with every channel raised to at least the
   fade level, keeping 'destination's brightness. Hands back the brightness bits of the last colour in 'last_brightness' and the
   count's end (0xFFFF) in p_count. 'source' the address of the ROM's colours (the original's A0). 'destination' the
   address of the palette RAM's colours set (the original's A1). 'last_brightness' the last colour's brightness bits
   in its low word (the original's D1). */
void palette_fade_37::palette_channels_lower(uint32_t source, uint32_t destination, bool extend, uint32_t &last_brightness, uint32_t &p_count)
{
	uint16_t count = (uint16_t)p_count;
	uint16_t brightness = 0;
	uint16_t t1 = 0;

	/* channel, raised to at least the fade level; cycles_kept the cycles of the test when it is kept */
	const auto at_least_level = [&](uint8_t channel, int cycles_kept) -> uint8_t {
		cycles((int8_t)my.fade_level <= (int8_t)channel ? cycles_kept : cycles_kept - 2);
		if ((int8_t)channel < (int8_t)my.fade_level)
		{
			channel = my.fade_level;
			cycles(12);
		}
		return channel;
	};

	do
	{
		uint16_t colour = mem_read16(source);
		source += 2u;
		uint8_t channel = at_least_level((uint8_t)colour & 0xFu, 50);
		colour = m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 4u, extend, 16);
		channel = at_least_level((uint8_t)colour & 0xFu, 60);
		colour = m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 4u, extend, 16);
		channel = at_least_level((uint8_t)colour & 0xFu, 60);
		colour = m68k_shift(M68K_ROR, (colour & ~0xFu) | channel, 8u, extend, 16);
		brightness = io_read16(destination) & ~0xFFFu;
		io_write16(destination, colour | brightness);
		t1 = count - 1u;
		count = t1;
		destination += 2u;
		cycles((t1 != 0xFFFFu) ? 64 : 68);
	} while (t1 != 0xFFFFu);
	cycles(16);
	set_low_word(last_brightness, brightness);
	set_low_word(p_count, count);
}

/* Every spawn_param frames: two levels up (at 0xF it ends: next state, scene_cue cleared), and the 512
   colours at 0x900C00 set to their colours in the ROM (by scroll_tiles_scene) with every channel lowered by
   0xF less the level (0 at the least), keeping their brightness. Hands back 'channel_word' as the loop leaves it (its
   high word the caller's until a channel is held at 0, then 0) and the count's end. 'channel_word' channel work word
   handed back (the original's D1). 'loop_count' palette loop counter handed back (the original's D3). */
void palette_fade_37::from_black(uint32_t &channel_word, uint32_t &loop_count)
{
	uint32_t channel_bits = channel_word;
	uint16_t count = (uint16_t)loop_count;

	const uint8_t steps_left = my.step_timer;
	my.step_timer = steps_left - 1u;
	cycles((steps_left != 1u) ? 26 : 28);
	if (steps_left == 1u)
	{
		my.step_timer = object->spawn_param;
		my.fade_level += 2u;
		cycles((my.fade_level != 0xFu) ? 62 : 60);
		if (my.fade_level == 0xFu)
		{
			object->state += 2u;
			scene_cue = 0u;
			cycles(32);
		}

		/* the channel in colour's low bits, less 0xF, plus the level, in channel_bits' low byte; channel_bits
		   as a whole 0 when that is below 0 (the original's N^V after its ADD.B: the true sum's sign) */
		const auto from_black_channel = [&](uint16_t &colour, int cycles_kept) {
			set_low_word(channel_bits, colour);
			colour &= ~0xFu;
			channel_bits = channel_bits & ~0xFFF0u;
			set_low_byte(channel_bits, channel_bits - 0xFu);
			const bool below_zero = (int)(int8_t)(uint8_t)channel_bits + (int)(int8_t)my.fade_level < 0;
			set_low_byte(channel_bits, channel_bits + my.fade_level);
			cycles(!below_zero ? cycles_kept : cycles_kept - 2);
			if (below_zero)
			{
				channel_bits = 0u;
				cycles(4);
			}
		};

		uint32_t destination = GFX_RAM_900C00;
		uint32_t source = 0x2F0400u + ((uint32_t)scroll_tiles_scene << 10);
		count = 0x1FFu;
		cycles(92);
		uint16_t t1 = 0;
		do
		{
			uint16_t colour = mem_read16(source);
			source += 2u;
			from_black_channel(colour, 58);
			colour = m68k_shift(M68K_ROR, colour | (uint8_t)channel_bits, 4u, 0u, 16);
			from_black_channel(colour, 68);
			colour = m68k_shift(M68K_ROR, colour | (uint8_t)channel_bits, 4u, 0u, 16);
			from_black_channel(colour, 68);
			colour = m68k_shift(M68K_ROR, colour | (uint8_t)channel_bits, 8u, 0u, 16);
			set_low_word(channel_bits, io_read16(destination));
			channel_bits = channel_bits & ~0xFFFu;
			io_write16(destination, colour | channel_bits);
			t1 = count - 1u;
			count = t1;
			destination += 2u;
			cycles((t1 != 0xFFFFu) ? 64 : 68);
		} while (t1 != 0xFFFFu);
	}
	cycles(16);
	channel_word = channel_bits;
	set_low_word(loop_count, count);
}
