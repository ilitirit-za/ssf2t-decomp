/**
 *    Name:        scenes/boot_scene.cpp
 *    Description: the boot scene (the kernel's first task): the start-up settings, the warning and region
 *                 texts, and the hand-over to the match scene or the link's teardown
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The boot scene's steps (scene_step), the order boot_scene_task_table 0x008FB6 runs them in. */
enum : uint16_t
{
	START = 0,              /* sleeps 16 frames, seeds the random number */
	LOAD_SETTINGS = 2,      /* the settings, the add-on's counters, the tiles */
	WARNING_SHOW = 4,       /* the warning texts, 0xB4 frames */
	WARNING_WAIT_FREE = 6,  /* until the scene is free */
	WARNING_WAIT = 8,       /* the warning's timer */
	REGION_TEXT_SHOW = 10,  /* the region's text, 0x3C frames */
	REGION_WAIT_FREE = 12,  /* until the scene is free, the turbo mode off */
	REGION_WAIT = 14,       /* the region text's timer */
	EXIT = 16               /* the match scene (or the link's teardown) */
};
}

/* TCB slot 0, the first task the kernel creates: runs one step of the boot scene a frame. D1 and D2 go
   from step to step as the original's registers do (the exit hands them to the next task). */
void boot_scene::task(void)
{
	uint32_t result_word = 0, spawn_cursor = 0, spawn_ring = 0;
	result_word = 0; spawn_cursor = 0; uint32_t ignored = 0;

	cycles(18);
	spawn_request_c00_gfx_mode0(result_word, spawn_cursor, spawn_ring);
	for (;;)
	{
		const uint16_t step = scene_step;
		const uint16_t offset = boot_scene_task_table[(int16_t)step / 2];
		cycles(48);
		switch (step)
		{
		case START:
			boot_scene::start();
			break;
		case LOAD_SETTINGS:
			spawn_cursor = boot_scene::load_settings(offset, result_word);
			break;
		case WARNING_WAIT_FREE:
			boot_scene::wait_free();
			break;
		case WARNING_WAIT:
		case REGION_WAIT:
			boot_scene::wait_timer(result_word, spawn_cursor);
			break;
		case REGION_WAIT_FREE:
			result_word = boot_scene::wait_free_turbo_off(result_word);
			break;
		case WARNING_SHOW:
			spawn_cursor = boot_scene::warning_show(result_word);
			break;
		case REGION_TEXT_SHOW:
			spawn_cursor = boot_scene::region_text_show(result_word);
			break;
		case EXIT:
			boot_scene::hand_over((uint16_t)result_word, (uint16_t)spawn_cursor);
			break;
		default:
			invalid_jump(boot_scene_task_table_ADDRESS + (int16_t)offset);
		}
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		cycles(10);
	}
}

/* The first step (0x008FC8): sleeps 16 frames, seeds the random number, turns the turbo mode off and,
   with the add-on there and the panel's mark 0x37, resets the add-on's counters. */
void boot_scene::start(void)
{
	scene_step += 2u;
	const uint16_t sleep_frames = 0x10u;
	cycles(38);
	task_sleep(sleep_frames);
	rng_state = 0x2472u;
	turbo_mode = 0u;
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 54 : 52);
	if (addon != 0u)
	{
		const uint8_t panel_mark = (uint8_t)(panel_state >> 24u);
		cycles((panel_mark != 0x37u) ? 26 : 24);
		if (panel_mark == 0x37u)
		{
			cycles(20);
			addon_counters_reset();
		}
	}
	cycles(16);
}

/* The settings step (0x008FF2): loads the settings, mirrors the add-on counters (and reads the EEPROM's
   with option 3 on and no add-on), turns the demo mode on, sets the sprite marks and loads the tiles at
   0x900400. `sessions` is the step's offset in the table, the D0 the original's calls go on with. 'tile_count'
   handed back as the tile load's loop counter leaves it (the original's D1). 'last_word' handed back as the settings
   load (and the EEPROM read) leave it (the original's D2). */
uint32_t boot_scene::load_settings(uint32_t sessions, uint32_t &tile_count)
{
	uint32_t last_word = 0;
	scene_step += 2u;
	cycles(36);
	last_word = boot_settings_load(sessions);
	cycles(20);
	addon_counters_mirror(sessions, last_word);
	const uint8_t option_3 = rom_option_3;
	cycles((option_3 == 0u) ? 22 : 20);
	if (option_3 != 0u)
	{
		const uint8_t addon = addon_present;
		cycles((addon != 0u) ? 22 : 20);
		if (addon == 0u)
		{
			cycles(20);
			last_word = eeprom_counters_read(sessions, last_word);
		}
	}
	demo_input_mode = 1u;
	unread_82be = 0x1F4u;
	unread_82c0 = 0x1F4u;
	cycles(58);
	tile_count = gfxram_900400_tiles_load(tile_count);
	return last_word;
}

/* Steps the boot scene on once the scene is free (its text task done). */
void boot_scene::wait_free(void)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		scene_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Counts the boot scene's timer down (a button held turns the turbo mode on meanwhile), then steps on
   and asks for graphics mode 0. 'result_word' low word handed back as the buttons held, or the graphics request's
   argument when the timer runs out (the original's D1). 'spawn_cursor' low word handed back as it was, or the spawn
   ring's write cursor when the timer runs out (the original's D2). */
void boot_scene::wait_timer(uint32_t &result_word, uint32_t &spawn_cursor)
{
	const uint16_t kept_low = (uint16_t)spawn_cursor;

	const uint16_t timer = scene_timer;
	scene_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		const uint32_t inputs = input_any_button_held(0u);
		set_low_word(result_word, inputs);
		set_low_word(spawn_cursor, kept_low);
		return;
	}
	scene_step += 2u;
	turbo_mode = 0u;
	cycles(42);
	result_word = 0; uint32_t new_cursor = 0, ignored = 0;
	spawn_request_c00_gfx_mode0(result_word, new_cursor, ignored);
	set_low_word(spawn_cursor, new_cursor);
}

/* Steps the boot scene on, the turbo mode off, once the scene is free; a button held turns the turbo mode
   on again. 'input_word' the caller's D1, handed on to the button check (the original's D1). */
uint32_t boot_scene::wait_free_turbo_off(uint32_t input_word)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		turbo_mode = 0u;
		scene_step += 2u;
		cycles(32);
	}
	cycles(10);
	return input_any_button_held(input_word);
}

/* Shows the boot scene's warning texts for 0xB4 frames: the region's (boot_scene_warning_show_task_entry
   0x00909C; text 0x43C for region 0 with option 2 on), then text 0x43D outside region 2 with option 6 on,
   and text 0x43E when the word at 0x0001D4 of the program is not zero. 'text_word' low word: the text spawn's
   argument (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). */
uint32_t boot_scene::warning_show(uint32_t &text_word)
{
	uint32_t spawn_cursor = 0;
	spawn_cursor = 0; uint32_t ignored = 0, ignored_2 = 0;

	scene_step += 2u;
	scene_timer = 0xB4u;
	uint16_t task_entry = 2u;
	const uint16_t task_arg = 5u;
	cycles(66);
	spawn_request_post(task_entry, task_arg, ignored, ignored_2);
	const uint16_t region_x2 = region;
	cycles((region_x2 != 0u) ? 22 : 20);
	if (region_x2 != 0u)
	{
		task_entry = boot_scene_warning_show_task_entry[(int16_t)region_x2 / 2];
		cycles(14);
	}
	else
	{
		const uint8_t option_2 = rom_option_2;
		cycles((option_2 == 0u) ? 22 : 20);
		if (option_2 == 0u)
		{
			task_entry = boot_scene_warning_show_task_entry[(int16_t)region_x2 / 2];
			cycles(14);
		}
		else
		{
			task_entry = 0x43Cu;
			cycles(18);
		}
	}
	scene_busy = 1u;
	const uint16_t text_arg = 0x100u;
	cycles(42);
	spawn_request_post(task_entry, text_arg, spawn_cursor, ignored_2);
	cycles(10);
	const uint16_t region_now = region;
	cycles((region_now == 2u) ? 26 : 24);
	if (region_now != 2u)
	{
		const uint8_t option_6 = rom_option_6;
		cycles((option_6 == 0u) ? 22 : 20);
		if (option_6 != 0u)
		{
			task_entry = 0x43Du;
			cycles(34);
			spawn_request_post(task_entry, text_arg, spawn_cursor, ignored_2);
		}
	}
	const uint16_t program_mark = mem_read16(0x1D4u);
	cycles((program_mark == 0u) ? 34 : 32);
	if (program_mark != 0u)
	{
		task_entry = 0x43Eu;
		cycles(34);
		spawn_request_post(task_entry, text_arg, spawn_cursor, ignored_2);
	}
	cycles(16);
	text_word = (text_word & 0xFFFF0000u) | text_arg;
	return spawn_cursor;
}

/* Shows the region's text (boot_scene_region_text_show_task_entry 0x009108) for 0x3C frames. 'text_word' low word:
   the text spawn's argument (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). */
uint32_t boot_scene::region_text_show(uint32_t &text_word)
{
	uint32_t spawn_cursor = 0;
	spawn_cursor = 0; uint32_t ignored = 0, ignored_2 = 0;

	scene_step += 2u;
	scene_timer = 0x3Cu;
	uint16_t task_entry = 2u;
	uint16_t task_arg = 5u;
	cycles(66);
	spawn_request_post(task_entry, task_arg, ignored, ignored_2);
	task_entry = boot_scene_region_text_show_task_entry[(int16_t)region / 2];
	scene_busy = 1u;
	task_arg = 0x101u;
	cycles(60);
	spawn_request_post(task_entry, task_arg, spawn_cursor, ignored_2);
	set_low_word(text_word, task_arg);
	return spawn_cursor;
}

/* The last step (0x009114): boots the match scene's task, or with the link on restarts this task as the
   scene teardown. */
void boot_scene::hand_over(uint16_t arg0, uint16_t arg1)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
	{
		const uint32_t entry = match_scene_task_b_ADDRESS;
		cycles(12);
		scene_reset_and_boot_task(arg0, arg1, entry);
		return;
	}
	const uint32_t saved_pc = scene_teardown_task_ADDRESS;
	cycles(18);
	task_restart(saved_pc);
}
