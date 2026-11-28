/**
 *    Name:        objects/ending/ending_director_5d.cpp
 *    Description: the object of type 0x5D (class 0x08): an ending's director, which times its scene: waits,
 *                 sounds, flashes between the first scroll layer's two pictures (the scene's cues 5 and 0),
 *                 loads the next pictures' palettes and graphics, and gives the scene its cues 1 and 2
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Puts the palette longs from 0x00BA00 into the graphics RAM at 0x900340, 0x9009C0 and 0x900DC0 (sixteen
   longs each, eight at a time). Hands back the count as the copies leave it. */
uint32_t ending_director_5d::palettes_put_a(uint32_t count)
{
	uint32_t to = 0x900340u;
	uint32_t from = 0xBA00u;
	cycles(38);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x9009C0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x900DC0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	cycles(10);
	gfxram::eight_longs_put(count, to, from);
	return count;
}

/* The same from 0x00BAC0 (the original counts no cycles before its last copy). */
uint32_t ending_director_5d::palettes_put_b(uint32_t count)
{
	uint32_t to = 0x900340u;
	uint32_t from = 0xBAC0u;
	cycles(38);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x9009C0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x900DC0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	gfxram::eight_longs_put(count, to, from);
	return count;
}

/* The state handler, called by the class-0x08 object loop through its table at 0x05C530: sets up, runs the
   scene, and frees its slot. 'unused' 0 from the object loop, unused (the original's D0). 'kept_word' the jump word,
   then the sound id handed to the run (the original's D1). 'sound_pan' the sound pan handed to the run (the
   original's D2). 'third' the sound request's third word handed to the run (the original's D3). 'kept_pointer' the
   sound ring pointer handed to the run (the original's A4). */
void ending_director_5d::step(uint32_t unused, uint32_t &kept_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(kept_word, ending_director_5d_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_6:
		obj_free();
		return;
	case INIT:
		init();
		return;
	case RUN:
		run(kept_word, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(ending_director_5d_step_table_ADDRESS + (int16_t)kept_word);
	}
}

/* Moves on (state RUN) with its timer at 1. */
void ending_director_5d::init(void)
{
	object->state += 2u;
	object->timer = 0u;
	object->timer_b = 1u;
	cycles(48);
}

/* State RUN, by its substate (the table at 0x05C550): the scene's course. Each SOUND_ substate waits out
   the timer and requests sound 0xC2: panned 0x30020 (the original's copy of obj_sound_on_timer_1e, for A
   and C) or 0x42020 (obj_sound_on_timer_1e, for B and D, the second the original's own copy of it). 'sound_id' the
   substate jump word, then the sound id (the original's D1). 'sound_pan' the sound pan word, or the flash's scratch
   (the original's D2). 'third' the sound request's third word, or the loads' count (the original's D3).
   'kept_pointer' the sound ring pointer (the original's A4). */
void ending_director_5d::run(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;

	set_low_word(sound_id, ending_director_5d_step_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case WAIT:
		wait();
		return;
	case SOUND_A:
		ending_director_5d_obj_sound_on_timer_1e(sound_id, sound_pan, third, kept_pointer);
		return;
	case RESTART_B:
		restart_timer();
		obj_sound_on_timer_1e(object, sound_id, sound_pan, third, kept_pointer);
		return;
	case SOUND_B:
		obj_sound_on_timer_1e(object, sound_id, sound_pan, third, kept_pointer);
		return;
	case RESTART_C:
		restart_timer();
		ending_director_5d_obj_sound_on_timer_1e(sound_id, sound_pan, third, kept_pointer);
		return;
	case SOUND_C:
		ending_director_5d_obj_sound_on_timer_1e(sound_id, sound_pan, third, kept_pointer);
		return;
	case RESTART_D:
		restart_timer();
		obj_sound_on_timer_1e(object, sound_id, sound_pan, third, kept_pointer);
		return;
	case SOUND_D:
		obj_sound_on_timer_1e(object, sound_id, sound_pan, third, kept_pointer);
		return;
	case RESTART_END:
		restart_timer();
		cue_1();
		return;
	case CUE_1:
		cue_1();
		return;
	case CUE_2:
		cue_2();
		return;
	case FLASH_A:
	case FLASH_B:
		flash(sound_id, sound_pan, third);
		return;
	case LOAD_A:
		load_a(sound_id, third);
		return;
	case LOAD_B:
		load_b(sound_id, third);
		return;
	default:
		invalid_jump(ending_director_5d_step_state_2_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Counts its timer (timer, timer_b: a word) down; whether it ended. */
bool ending_director_5d::timer_ends(void)
{
	const uint16_t left = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t left_now = left - 1u;
	object->timer = (uint8_t)(left_now >> 8u);
	object->timer_b = (uint8_t)left_now;
	cycles((left != 1u) ? 26 : 24);
	return left == 1u;
}

/* Counts its step timer down; whether it ended. */
bool ending_director_5d::step_timer_ends(void)
{
	const uint8_t left = my.step_timer;
	my.step_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	return left == 1u;
}

/* Waits out its timer, then moves on (substate SOUND_A) for 0x12C frames. */
void ending_director_5d::wait(void)
{
	if (timer_ends())
	{
		object->substate += 2u;
		object->timer = 1u;
		object->timer_b = 0x2Cu;
		cycles(32);
	}
	cycles(16);
}

/* Moves on (to the next substate) with its timer at 0x78. */
void ending_director_5d::restart_timer(void)
{
	object->substate += 2u;
	object->timer = 0u;
	object->timer_b = 0x78u;
	cycles(32);
}

/* Waits out its timer, then gives the scene its cue 1 and moves on (substate CUE_2) for 8 frames. */
void ending_director_5d::cue_1(void)
{
	if (timer_ends())
	{
		object->substate += 2u;
		scene_cue = 1u;
		object->timer = 0u;
		object->timer_b = 8u;
		cycles(48);
	}
	cycles(16);
}

/* Waits out its timer, then gives the scene its cue 2 and moves on (state FREE). */
void ending_director_5d::cue_2(void)
{
	if (timer_ends())
	{
		object->state += 2u;
		object->substate = 0u;
		scene_cue = 2u;
		cycles(48);
	}
	cycles(16);
}

/* Substates FLASH_A and FLASH_B, by its step (the table at 0x05C67A): the first scroll layer shows its second
   picture (y 0, the scene's cue 5) and its first (y 0x100, cue 0) in turn, a frame or two each, with the
   graphics (gfxram::three_blocks_load) and the palettes (0x00BAC0's) loaded and brightened between. 'jump_word' low
   word: the step jump word as the step leaves it (the original's D1). 'scratch' brightening and loading scratch (the
   original's D2). 'count' the count the brightening and loading leave (the original's D3). */
void ending_director_5d::flash(uint32_t &jump_word, uint32_t &scratch, uint32_t &count)
{
	uint32_t work = ending_director_5d_step_state_2_sub_4_table[object->step / 2u];

	cycles(40);
	switch (object->step)
	{
	case FLASH_SET_UP:
		flash_set_up();
		break;
	case FLASH_GRAPHICS:
		obj_gfxram_load_step(work, scratch, count);
		break;
	case FLASH_FIRST:
		sub_4_4_wait();
		break;
	case FLASH_PALETTES:
		flash_palettes(work, scratch, count);
		break;
	case FLASH_SECOND:
		flash_second();
		break;
	case FLASH_GRAPHICS_2:
		flash_graphics_2(work, scratch, count);
		break;
	case FLASH_FIRST_2:
		flash_first_2();
		break;
	case FLASH_END:
		flash_end(work, scratch, count);
		break;
	default:
		invalid_jump(ending_director_5d_step_state_2_sub_4_table_ADDRESS + (int16_t)work);
	}
	set_low_word(jump_word, work);
}

/* Moves on: the second picture (the layer at y 0, the scene's cue 5) for 2 frames. */
void ending_director_5d::flash_set_up(void)
{
	object->step += 2u;
	layer1_cam_y = 0u;
	my.step_timer = 2u;
	scene_cue = 5u;
	cycles(80);
}

/* At its step timer's end, moves on: the first picture (the layer at y 0x100, the scene's cue 0) for a
   frame. (Also reached from obj_gfxram_load_step.) */
void ending_director_5d::sub_4_4_wait(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		my.step_timer = 1u;
		layer1_cam_y = 0x100u;
		scene_cue = 0u;
		cycles(64);
	}
	cycles(16);
}

/* Moves on, puts 0x00BAC0's palettes and brightens the palette rows (palette_rows_brightness_f), and waits
   (flash_second). 'work' 0, then what the brightening leaves (the original's D1). 'scratch' 0, then what the
   brightening leaves (the original's D2). 'count' 0, then the count the brightening leaves (the original's D3). */
void ending_director_5d::flash_palettes(uint32_t &work, uint32_t &scratch, uint32_t &count)
{
	work = 0; scratch = 0; count = 0;

	object->step += 2u;
	cycles(36);
	palettes_put_b(0u);
	cycles(20);
	palette_rows_brightness_f(work, scratch, count);
	flash_second();
}

/* At its step timer's end, moves on: the second picture (the layer at y 0, the scene's cue 5) for a
   frame. */
void ending_director_5d::flash_second(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		layer1_cam_y = 0u;
		my.step_timer = 1u;
		scene_cue = 5u;
		cycles(64);
	}
	cycles(16);
}

/* Moves on, loads the graphics (gfxram::three_blocks_load) and brightens the palette rows
   (palette_rows_brightness_c), and waits (flash_first_2). 'work' 0, then what the brightening leaves (the original's
   D1). 'scratch' 0, then what the brightening leaves (the original's D2). 'count' 0, then the count the brightening
   leaves (the original's D3). */
void ending_director_5d::flash_graphics_2(uint32_t &work, uint32_t &scratch, uint32_t &count)
{
	work = 0; scratch = 0; count = 0;

	object->step += 2u;
	cycles(36);
	gfxram::three_blocks_load(0u);
	cycles(20);
	palette_rows_brightness_c(work, scratch, count);
	flash_first_2();
}

/* At its step timer's end, moves on: the first picture (the layer at y 0x100, the scene's cue 0). */
void ending_director_5d::flash_first_2(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		layer1_cam_y = 0x100u;
		scene_cue = 0u;
		cycles(48);
	}
	cycles(16);
}

/* Moves on (the next substate, step 0), brightens the palette rows (palette_rows_brightness_f) and puts
   0x00BAC0's palettes. 'work' 0, then what the brightening leaves (the original's D1). 'scratch' 0, then what the
   brightening leaves (the original's D2). 'count' the count the palette put leaves (the original's D3). */
void ending_director_5d::flash_end(uint32_t &work, uint32_t &scratch, uint32_t &count)
{
	work = 0; scratch = 0; count = 0;

	object->substate += 2u;
	object->step = 0u;
	cycles(52);
	palette_rows_brightness_f(work, scratch, count);
	cycles(12);
	count = palettes_put_b(count);
}

/* Substate LOAD_A, by its step (the table at 0x05C742): gives the scene its cue 4, then puts 0x00BA00's
   palettes, loads the graphics, puts the palettes again and loads the graphics again, a few frames apart,
   and moves on. 'jump_word' low word: the step jump word (the original's D1). 'count' the count the palette puts and
   graphics loads leave (the original's D3). */
void ending_director_5d::load_a(uint32_t &jump_word, uint32_t &count)
{
	const uint16_t step_word = ending_director_5d_step_state_2_sub_10_table[object->step / 2u];

	cycles(40);
	switch (object->step)
	{
	case LOAD_CUE:
		object->step += 2u;
		scene_cue = 4u;
		cycles(48);
		break;
	case LOAD_PAUSE:
		object->step += 2u;
		cycles(32);
		break;
	case LOAD_PALETTES:
		object->step += 2u;
		my.step_timer = 3u;
		cycles(44);
		count = palettes_put_a(count);
		break;
	case LOAD_GRAPHICS:
		count = load_graphics(count);
		break;
	case LOAD_PALETTES_2:
		count = load_palettes_2(count);
		break;
	case LOAD_GRAPHICS_2:
		count = load_graphics_2(count);
		break;
	default:
		invalid_jump(ending_director_5d_step_state_2_sub_10_table_ADDRESS + (int16_t)step_word);
	}
	set_low_word(jump_word, step_word);
}

/* At its step timer's end, moves on (a frame) and loads the graphics. Hands back the count. */
uint32_t ending_director_5d::load_graphics(uint32_t count)
{
	if (!step_timer_ends())
	{
		cycles(16);
		return count;
	}
	object->step += 2u;
	my.step_timer = 1u;
	cycles(44);
	return gfxram::three_blocks_load(count);
}

/* At its step timer's end, moves on (2 frames) and puts 0x00BA00's palettes. Hands back the count. */
uint32_t ending_director_5d::load_palettes_2(uint32_t count)
{
	if (!step_timer_ends())
	{
		cycles(16);
		return count;
	}
	object->step += 2u;
	my.step_timer = 2u;
	cycles(44);
	return palettes_put_a(count);
}

/* At its step timer's end, moves on (the next substate, step 0) and loads the graphics. Hands back the
   count. */
uint32_t ending_director_5d::load_graphics_2(uint32_t count)
{
	if (!step_timer_ends())
	{
		cycles(16);
		return count;
	}
	object->substate += 2u;
	object->step = 0u;
	cycles(44);
	return gfxram::three_blocks_load(count);
}

/* Substate LOAD_B, by its step (the table at 0x05C7C2): puts 0x00BA00's palettes, loads the graphics and
   puts the palettes again, the first scroll layer between its second picture (y 0) and its first (y 0x100),
   then loads the graphics and moves on. 'jump_word' low word: the step jump word (the original's D1). 'count' the
   count the palette puts and graphics loads leave (the original's D3). */
void ending_director_5d::load_b(uint32_t &jump_word, uint32_t &count)
{
	const uint16_t step_word = ending_director_5d_step_state_2_sub_16_table[object->step / 2u];

	cycles(40);
	switch (object->step)
	{
	case SWAP_SET_UP:
		object->step += 2u;
		my.step_timer = 3u;
		layer1_cam_y = 0u;
		cycles(64);
		break;
	case SWAP_PALETTES:
		object->step += 2u;
		cycles(36);
		count = palettes_put_a(count);
		swap_first();
		break;
	case SWAP_FIRST:
		swap_first();
		break;
	case SWAP_GRAPHICS:
		object->step += 2u;
		cycles(36);
		count = gfxram::three_blocks_load(count);
		swap_second();
		break;
	case SWAP_SECOND:
		swap_second();
		break;
	case SWAP_PALETTES_2:
		object->step += 2u;
		cycles(36);
		count = palettes_put_a(count);
		swap_first_2();
		break;
	case SWAP_FIRST_2:
		swap_first_2();
		break;
	case SWAP_END:
		object->substate += 2u;
		object->step = 0u;
		cycles(44);
		count = gfxram::three_blocks_load(count);
		break;
	default:
		invalid_jump(ending_director_5d_step_state_2_sub_16_table_ADDRESS + (int16_t)step_word);
	}
	set_low_word(jump_word, step_word);
}

/* At its step timer's end, moves on: the first picture (the layer at y 0x100) for a frame. */
void ending_director_5d::swap_first(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		my.step_timer = 1u;
		layer1_cam_y = 0x100u;
		cycles(48);
	}
	cycles(16);
}

/* At its step timer's end, moves on: the second picture (the layer at y 0) for 2 frames. */
void ending_director_5d::swap_second(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		my.step_timer = 2u;
		layer1_cam_y = 0u;
		cycles(48);
	}
	cycles(16);
}

/* At its step timer's end, moves on: the first picture (the layer at y 0x100). */
void ending_director_5d::swap_first_2(void)
{
	if (step_timer_ends())
	{
		object->step += 2u;
		layer1_cam_y = 0x100u;
		cycles(32);
	}
	cycles(16);
}
