/**
 *    Name:        objects/stage/boxer_stage_47.cpp
 *    Description: the object of type 0x47 (class 0x08): the Boxer's stage's palette scripts, which play one of
 *                 four scripts of animations at random, again and again, each frame of them naming the
 *                 colours it writes into the palette at 0x900340
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x058D16), called by the class-0x08 object loop: the start, run, and free. D1 the
   table's word alone (the original's register cleared). 'loop_word' the object loop's cleared word, unused (the
   original's D0). 'dispatch_word' low word: the state table's entry, then the word its handler leaves (the
   original's D1). */
void boxer_stage_47::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &count)
{
	const uint16_t state = object->state;
	uint32_t table_word = boxer_stage_47_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		init(table_word, count);
		break;
	case RUN:
		run(table_word, count);
		break;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(boxer_stage_47_step_table_ADDRESS + (int16_t)table_word);
	}
	set_low_word(dispatch_word, table_word);
}

/* Moves on to RUN on list 6, clears unk5a's high byte, and runs. 'dispatch_word' the state table's entry, handed on
   to the run (the original's D1). */
void boxer_stage_47::init(uint32_t &dispatch_word, uint32_t &count)
{
	object->state += 2u;
	object->list_index = 6u;
	object->unk5a &= 0xFFu;
	cycles(48);
	run(dispatch_word, count);
}

/* RUN by its substate (a script's start, then its animation), then the cull service. D1 the table's word
   alone. 'dispatch_word' low word: the substate table's entry, then the word the cull leaves (the original's D1). */
void boxer_stage_47::run(uint32_t &dispatch_word, uint32_t &count)
{
	const uint16_t substate = object->substate;
	uint32_t table_word = boxer_stage_47_step_state_2_table[substate / 2u];

	cycles(48);
	switch (substate)
	{
	case START:
		script_start(table_word, count);
		break;
	case ANIMATE:
		script_animate(table_word, count);
		break;
	default:
		invalid_jump(boxer_stage_47_step_state_2_table_ADDRESS + (int16_t)table_word);
	}
	cycles(10);
	table_word = obj_cull_service(table_word);
	set_low_word(dispatch_word, table_word);
}

/* Moves on to ANIMATE with one of its four scripts at random (boxer_stage_47_script_start_data: their
   offsets from it), from its first byte, and takes that byte (script_step). 'script_word' low word: the script's
   offset, then the word the script step leaves (the original's D1). */
void boxer_stage_47::script_start(uint32_t &script_word, uint32_t &p_count)
{
	uint32_t count = p_count;
	uint32_t ignored = 0, random = 0;
	bool zero = false;

	object->substate += 2u;
	my.script_wait = 0u;
	my.script_index = 0u;
	cycles(66);
	random = rng(ignored, zero);
	uint32_t script_offset = boxer_stage_47_script_start_data[(random & 6u) / 2u];
	my.script_ptr = boxer_stage_47_script_start_data_ADDRESS + (int16_t)script_offset;
	cycles(68);
	script_step(script_offset, count, zero);
	set_low_word(script_word, script_offset);
	set_low_word(p_count, count);
}

/* Animates and steps the frame; when the frame hands back zero clear, takes the script's next byte, and at
   the script's end starts another. 'frame_word' low word: the frame word the advance and script steps leave (the
   original's D1). 'write_count' low word: the palette write's count (the original's D3). */
void boxer_stage_47::script_animate(uint32_t &frame_word, uint32_t &write_count)
{
	uint32_t work = frame_word;
	uint32_t count = write_count;
	uint32_t ignored = 0;
	bool zero = false;

	cycles(18);
	anim::advance(object, work, ignored);
	cycles(18);
	frame_step(work, count, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		my.script_index++;
		cycles(34);
		script_step(work, count, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			uint32_t script_word = 0;

			object->substate = START;
			cycles(26);
			script_start(script_word, count);
			set_low_word(frame_word, script_word);
			set_low_word(write_count, count);
			return;
		}
	}
	cycles(16);
	set_low_word(frame_word, work);
	set_low_word(write_count, count);
}

/* Takes its script's next byte: a negative one is the script's end (zero clear handed back, nothing else);
   any other is the animation it installs (boxer_stage_47_script_step_anim_table), with a random byte of
   boxer_stage_47_data times 32 in D1's low byte, and steps the frame (frame_step). 'rng_taps' the generator's taps,
   then the random colour byte (the original's D1). */
void boxer_stage_47::script_step(uint32_t &rng_taps, uint32_t &p_count, bool &p_zero)
{
	const uint8_t entry = mem_read8(my.script_ptr + my.script_index);

	cycles((int8_t)entry < 0 ? 56 : 54);
	if ((int8_t)entry < 0)
	{
		cycles(20);
		p_zero = false;
		return;
	}
	uint32_t count = p_count;
	bool zero = p_zero;
	uint32_t random = 0; rng_taps = 0;

	cycles(26);
	anim::install(entry, rom_pointer(boxer_stage_47_script_step_anim_table_ADDRESS), object);
	cycles(18);
	random = rng(rng_taps, zero);
	random &= 0xFu;
	rng_taps = (rng_taps & ~0xFFu) | boxer_stage_47_data[random];
	set_low_byte(rng_taps, rng_taps << 5);
	cycles(58);
	frame_step(rng_taps, count, zero);
	set_low_word(p_count, count);
	p_zero = zero;
}

/* Steps the frame: a frame whose low byte is set (bit 7 set: the random frame random_frame keeps in its
   place) and is not the one last written (script_wait) writes its colours into the palette (palette_write,
   from 0x58EB2 + the byte times 32, in a byte as the original's). Hands back zero set when the frame is 0 or
   the colours are written, clear when it is negative, the byte's (less script_wait's) test otherwise. 'rng_taps' low
   word: the random taps the random frame leaves (the original's D1). */
void boxer_stage_47::frame_step(uint32_t &rng_taps, uint32_t &p_count, bool &p_zero)
{
	uint32_t count = p_count;
	bool zero = object->anim_frame == 0u;

	cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
	if ((int16_t)object->anim_frame < 0)
		cycles(16);
	else
	{
		const uint8_t frame = (uint8_t)object->anim_frame;
		uint32_t shown = frame;

		zero = frame == 0u;
		cycles((frame == 0u) ? 22 : 20);
		if (frame == 0u)
			cycles(16);
		else
		{
			const bool negative = frame >> 7;

			cycles((!negative) ? 10 : 8);
			if (negative)
			{
				cycles(18);
				shown = random_frame(rng_taps);
			}
			const uint8_t last = my.script_wait;
			zero = (uint8_t)(shown - last) == 0u;
			cycles((shown == last) ? 22 : 20);
			if (shown == last)
				cycles(16);
			else
			{
				my.script_wait = shown;
				const uint32_t colours = 0x58EB2u + (uint8_t)(shown << 5);
				cycles(58);
				palette_write(colours, count, zero);
				cycles(16);
			}
		}
	}
	set_low_word(p_count, count);
	p_zero = zero;
}

/* The random frame by its hold (object->sub_step): HOLD_START, then HOLD. Hands back the frame shown in
   p_frame. D1 the table's word alone. 'rng_taps' low word: the random taps the hold leaves (the original's D1). */
uint32_t boxer_stage_47::random_frame(uint32_t &rng_taps)
{
	uint32_t p_frame = 0;
	p_frame = object->sub_step;
	uint32_t taps = boxer_stage_47_random_frame_table[p_frame / 2u];
	cycles(40);
	switch (p_frame)
	{
	case HOLD_START:
		p_frame = hold_start(taps);
		set_low_word(rng_taps, taps);
		return p_frame;
	case HOLD:
		p_frame = hold(taps);
		set_low_word(rng_taps, taps);
		return p_frame;
	default:
		invalid_jump(boxer_stage_47_random_frame_table_ADDRESS + (int16_t)taps);
	}
	return p_frame;
}

/* Moves on to HOLD for as long as the animation's frame lasts (anim_wait), and holds. 'rng_taps' low word: the
   random taps, as rng leaves them (the original's D1). */
uint32_t boxer_stage_47::hold_start(uint32_t &rng_taps)
{
	uint32_t p_frame = 0;

	object->sub_step += 2u;
	my.anim_wait = object->anim_frames_left;
	cycles(36);
	p_frame = hold(rng_taps);
	return p_frame;
}

/* Holds the frame shown, counting anim_wait down; when it has run out, back to HOLD_START with a random frame
   (boxer_stage_47_data) shown. Hands back the frame shown in p_frame. 'rng_taps' low word: the random taps, as rng
   leaves them (the original's D1). */
uint32_t boxer_stage_47::hold(uint32_t &rng_taps)
{
	uint32_t p_frame = 0;

	cycles((my.anim_wait != 0u) ? 22 : 20);
	if (my.anim_wait == 0u)
	{
		uint32_t random = 0;
		bool zero = false;

		object->sub_step = HOLD_START;
		cycles(34);
		random = rng(rng_taps, zero);
		random &= 0xFu;
		my.frame_pick = boxer_stage_47_data[random];
		my.frame_shown = my.frame_pick;
		cycles(50);
	}
	p_frame = my.frame_shown;
	my.anim_wait--;
	cycles(44);
	return p_frame;
}

/* Writes eight palette longs from colours into the graphics RAM at 0x900340, each word's top four bits kept.
   Hands back the count as the loop leaves it (0xFFFF) and zero set. */
void boxer_stage_47::palette_write(uint32_t colours, uint32_t &p_count, bool &p_zero)
{
	uint32_t palette = 0x900340u;
	uint16_t count = 7u;

	cycles(20);
	do
	{
		const uint32_t colour = (io_read32(palette) & ~0xFFF0FFFu) | mem_read32(colours);
		io_write32(palette, colour);
		palette += 4u;
		count--;
		colours += 4u;
		cycles((count != 0xFFFFu) ? 64 : 68);
	} while (count != 0xFFFFu);
	cycles(20);
	set_low_word(p_count, count);
	p_zero = true;
}
