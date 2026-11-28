/**
 *    Name:        scenes/credits.cpp
 *    Description: the credits after an ending: their scene's steps, palettes (and a palette's step toward
 *                 grey) and objects, the ending pictures' next set, and the return to the match scene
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
/* The credits scene's steps (game_step_b), the order credits_scene_dispatch_table 0x018050 runs them in. */
enum : uint16_t
{
	START = 0,              /* task 0x36 and sound 0x37 */
	STAGE_LOAD = 2,         /* the tiles and layers, once the worker is done */
	SPAWN_TASKS = 4,        /* the tasks, the objects and the text */
	WAIT_FREE = 6,
	WAIT_TIMER = 8,
	WAIT_PLAYERS_OUT = 10,  /* object 0x97 once no player is in play */
	TEXT_TASK = 12,         /* text 0x41F */
	WAIT_THEN_TIME = 14,    /* the palette, 0x78 frames */
	HOLD = 16,
	OBJECT_FREE = 18,
	LIST_SHOW = 20,         /* list 0x27 and sound 0x39 */
	END_SPAWN = 22,
	RETURN_TO_MATCH = 24
};
}

/* Applies palettes from a list at `list` of three bytes each (a set, a palette in it, the page), ended by a
   negative byte: the palette's 32 bytes of credits_palette_pages_apply_from_table_data (0x400 bytes a set)
   go into the page at 0x900000 + page * 0x20, each long's bits 0xFFF0FFF from the table, the rest kept.
   'palette_number' the palette read, 0 at the end (the original's D1). 'cleared' 0 (the original's D2). */
void palette_pages_apply_from_table(uint32_t list, uint32_t &palette_number, uint32_t &cleared)
{
	for (;;)
	{
		palette_number = 0u;
		cleared = 0u;
		const uint8_t set = mem_read8(list);
		list++;
		cycles((int8_t)set < 0 ? 30 : 28);
		if ((int8_t)set < 0)
			break;
		palette_number = mem_read8(list);    /* the palette */
		list++;
		uint32_t source = credits_palette_pages_apply_from_table_data_ADDRESS + (((uint32_t)set << 8) << 2) + (palette_number << 5);
		uint32_t destination = 0x900000u + ((uint32_t)mem_read8(list) << 5);
		for (int i = 0; i < 8; i++)
		{
			mem_write32(destination, (mem_read32(destination) & ~0xFFF0FFFu) | mem_read32(source));
			destination += 4u;
			source += 4u;
		}
		list++;
		cycles(578);
	}
	cycles(16);
}

/* Writes 0xF000F000 into the eight longs of the graphics RAM at 0x9002C0. */
void gfxram_9002c0_words_set_f000(void)
{
	uint16_t count = 7u;
	uint32_t at = 0x9002C0u;
	uint16_t left = 0;

	cycles(20);
	do
	{
		io_write32(at, 0xF000F000u);
		left = count - 1u;
		count = left;
		at += 4u;
		cycles((left != 0xFFFFu) ? 30 : 34);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* The ending pictures' next set: steps ending_pictures_step on, picks the stage's object set (the sets
   shown plus the first, 0 to 15), sets the set's timer to 0xB4 frames and spawns the set's objects. 'kept_word'
   handed on to the stage objects' spawn (the original's D1). 'kept_pointer' the caller's A4, handed back as the last
   object the spawn allocated (the original's A4). */
void stage_set_pick_spawn_objects(uint32_t &kept_word, uint32_t &kept_pointer)
{
	ending_pictures_step += 2u;
	stage_object_set = ending_sets_shown + ending_first_set;
	stage_object_set &= 0xFu;
	ending_set_timer = 0xB4u;
	cycles(112);
	stage_objects_spawn_b(kept_word, kept_pointer);
}

/* Runs the credits scene's step (game_step_b through credits_scene_dispatch_table 0x018050). 'step_base' its
   high word kept with game_step_b in the step (the original's D0). 'kept_word' its low word the step's jump
   offset, handed on to the step (the original's D1). 'kept_pointer' handed on to the step and back as it leaves it
   (the original's A4). */
void credits_scene_dispatch(uint32_t step_base, uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint32_t step = (step_base & ~0xFFFFu) | game_step_b;
	set_low_word(kept_word, credits_scene_dispatch_table[(int16_t)step / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)step)
	{
	case START:
		kept_word = credits_start(fill_count, tile_columns, kept_pointer);
		return;
	case STAGE_LOAD:
		credits_stage_load(step, kept_word, kept_pointer);
		return;
	case SPAWN_TASKS:
		credits_spawn_tasks(fill_count, tile_columns, kept_pointer);
		return;
	case WAIT_FREE:
		credits_wait_free(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case WAIT_TIMER:
		credits_wait_timer(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case WAIT_PLAYERS_OUT:
		credits_wait_players_out(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case TEXT_TASK:
		credits_spawn_text_task(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case WAIT_THEN_TIME:
		credits_wait_then_time(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case HOLD:
		credits_hold_step(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case OBJECT_FREE:
		credits_object_free_step(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case LIST_SHOW:
		credits_list_show(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case END_SPAWN:
		credits_end_spawn(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	case RETURN_TO_MATCH:
		credits_return_to_match(kept_word, fill_count, kept_pointer);
		return;
	default:
		invalid_jump(credits_scene_dispatch_table_ADDRESS + (int16_t)kept_word);
	}
}

/* The credits' first step: clears the word before credits_free_step and the worker's mark, spawns task 0x36 (argument
   1) and asks for sound 0x37. 'task_arg' set to the task's argument 1, then saved around the sound request (the
   original's D1). 'fill_count' handed on to the task spawn and saved around the sound request (the original's D2).
   'tile_columns' handed on to the task spawn and saved around the sound request (the original's D3). */
uint32_t credits_start(uint32_t &fill_count, uint32_t &tile_columns, uint32_t &kept_pointer)
{
	game_step_b += 2u;
	AT16(credits_free_step, -1) = 0u;
	worker_done = 0u;
	uint32_t task_arg = 1u;
	cycles(78);
	task_spawn_when_free(0x36u, (uint16_t)task_arg, fill_count, tile_columns);
	cycles(18);
	sound_req_id(0x37u, task_arg, fill_count, tile_columns, kept_pointer);
	return task_arg;
}

/* Once the worker is done, loads tile set 0x15 and the credits' layers and resets the world. 'kept_word' handed on
   to the world reset (the original's D1). */
void credits_stage_load(uint32_t step, uint32_t &kept_word, uint32_t &cleared_end)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	scroll_tiles_scene = 0x15u;
	cycles(50);
	stage_tiles_load(step);
	cps_layer_ctrl = 0x9C0u;
	obj_pri = 0x4650u;
	put_bank = 0xE000u;
	cycles(58);
	world_reset(kept_word, cleared_end);
}

/* Marks the credits started, spawns task 0x2400 (argument 0x74, the scene busy) in region 0, the
   credits' objects, and task 2 (argument 3). 'kept_pointer' handed back as the last object the credits' spawn
   allocated (the original's A4). */
void credits_spawn_tasks(uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &kept_pointer)
{
	game_step_b += 2u;
	ending_pending = 0u;
	credits_started = 1u;
	scene_busy = 0u;
	const uint16_t region_now = region;
	cycles((region_now != 0u) ? 86 : 84);
	if (region_now == 0u)
	{
		scene_busy = 1u;
		cycles(50);
		task_spawn_when_free(0x2400u, 0x74u, entry_offset, kept_entry);
	}
	cycles(18);
	credits_objects_spawn(entry_offset, kept_entry, kept_pointer);
	cycles(26);
	task_spawn_when_free(2u, 3u, entry_offset, kept_entry);
}

/* Once the scene is free steps on (credits_free_step 1) with a 0xB4 frame timer; each frame the
   announcer's objects run (overlay_announce_obj8), as in the steps after it. */
void credits_wait_free(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		game_step_b += 2u;
		credits_free_step = 1u;
		game_timer_b = 0xB4u;
		cycles(48);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the credits' timer down, then steps on; in region 0 spawns task 0x2400 again (argument 0x8074)
   and sleeps 3 frames. 'kept_word' handed on to the announcer's objects; its low word the task's argument when the
   timer runs out (the original's D1). 'fill_count' handed on to the announcer's objects or the task spawn (the
   original's D2). 'tile_columns' handed on to the announcer's objects or the task spawn (the original's D3). */
void credits_wait_timer(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(12);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_b += 2u;
	const uint16_t region_now = region;
	cycles((region_now != 0u) ? 38 : 36);
	if (region_now != 0u)
	{
		cycles(12);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	set_low_word(kept_word, 0x8074u);
	cycles(36);
	task_spawn_when_free(0x2400u, (uint16_t)kept_word, fill_count, tile_columns);
	cycles(14);
	task_sleep(3u);
}

/* Once no player is in play, steps on (0xA frames) and takes the credits' object 0x97, variant 1 (the
   scene busy). 'p_object' handed back as the object allocated (the original's A4). */
void credits_wait_players_out(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t free_sp = 0;

	const uint8_t in_play = players_in_play;
	cycles((in_play != 0u) ? 22 : 20);
	if (in_play == 0u)
	{
		game_step_b += 2u;
		game_timer_b = 0xAu;
		cycles(50);
		obj8_alloc(free_sp, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			scene_busy = 1u;
			object->active = 1u;
			object->obj_type = OBJ_CREDITS_OBJ_97;
			object->variant = 1u;
			cycles(64);
		}
	}
	cycles(12);
	p_object = object;
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, p_object.address);
}

/* Once the scene is free, spawns the text task 0x41F (argument 0x109, the scene busy). 'kept_word' handed on to the
   announcer's objects; its low word the text task's argument when spawned (the original's D1). 'fill_count' handed
   on to the task spawn and the announcer's objects (the original's D2). 'tile_columns' handed on to the task spawn
   and the announcer's objects (the original's D3). */
void credits_spawn_text_task(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		game_step_b += 2u;
		scene_busy = 1u;
		set_low_word(kept_word, 0x109u);
		cycles(66);
		task_spawn_when_free(0x41Fu, (uint16_t)kept_word, fill_count, tile_columns);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Once the scene is free, loads the credits' palette and steps on with a 0x78 frame timer. */
void credits_wait_then_time(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		game_step_b += 2u;
		cycles(34);
		credits_palette_load();
		game_timer_b = 0x78u;
		cycles(16);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the timer down and steps on with a new 0x78 frame timer, unless this frame ends the timer:
   the original's test is the other way round from its neighbours' (it steps on at once, not when the
   timer runs out). */
void credits_hold_step(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer != 1u)
	{
		game_step_b += 2u;
		game_timer_b = 0x78u;
		cycles(32);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* When the timer runs out, frees the credits' object (ending_object, the stage prop) and steps on
   (credits_free_step 2) with a 0xB4 frame timer. */
void credits_object_free_step(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		credits_free_step = 2u;
		game_timer_b = 0xB4u;
		const uint32_t prop = (int16_t)ending_object;
		cycles(78);
		obj8_free(prop);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* When the timer runs out, turns the side labels off, puts list 0x27 and asks for sound 0x39, then
   0x12C frames. 'kept_word' handed on to the list put, the sound request and the announcer's objects (the original's
   D1). 'fill_count' handed on to the list put, the sound request and the announcer's objects (the original's D2).
   'tile_columns' handed on to the sound request and the announcer's objects (the original's D3). 'kept_pointer' the
   caller's A4, saved around the sound request and handed on to the announcer's objects (the original's A4). */
void credits_list_show(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		side_labels_off = 1u;
		game_timer_b = 0x12Cu;
		uint32_t list = 0x27u;
		cycles(74);
		fill_count = put_list(list, kept_word);
		cycles(26);
		sound_req_id(0x39u, kept_word, fill_count, tile_columns, kept_pointer);
	}
	cycles(12);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* When the timer runs out, steps on, clears the worker's mark and spawns task 0 (argument 2), the
   worker the next step waits for. 'kept_word' handed on to the announcer's objects; its low word the task's argument
   when the timer runs out (the original's D1). 'fill_count' handed on to the announcer's objects or the task spawn
   (the original's D2). 'tile_columns' handed on to the announcer's objects or the task spawn (the original's D3). */
void credits_end_spawn(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(12);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_b += 2u;
	worker_done = 0u;
	set_low_word(kept_word, 2u);
	cycles(58);
	task_spawn_when_free(0u, (uint16_t)kept_word, fill_count, tile_columns);
}

/* Once the worker is done: resets the world and the scene's steps, the spawn queue and the tasks (the
   dynamic ones, 0x60 and 0xA0), asks for graphics mode 0, creates the match scene's task (0x009D92) in
   slot 0x20 and ends this task. 'posted_arg' handed back as the spawn queue reset, the graphics request and the task
   kills leave it (the original's D1). 'spawn_cursor' handed back as the fill setup and the graphics request leave it
   (the spawn ring's write cursor) (the original's D2). 'task_blocks' handed back as the graphics request and the
   task kills leave it (the original's A4). */
void credits_return_to_match(uint32_t &posted_arg, uint32_t &spawn_cursor, uint32_t &task_blocks)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_4 = 0, ignored_5 = 0;
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	world_reset(ignored, ignored_2);
	turbo_mode = 0u;
	cycles(34);
	fill_setup76_bc(ignored, spawn_cursor);
	scene_step = 0u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	ending_fight = 0u;
	cycles(106);
	posted_arg = spawn_queue_reset();
	cycles(18);
	task_kill_dynamic(ignored_2);
	cycles(18);
	spawn_request_c00_gfx_mode0(posted_arg, spawn_cursor, task_blocks);
	cycles(26);
	task_blocks = task_kill(0x60u, posted_arg);
	cycles(26);
	task_blocks = task_kill(0xA0u, posted_arg);
	cycles(38);
	task_create(0x20u, (uint16_t)posted_arg, (uint16_t)spawn_cursor, match_scene_task_b_ADDRESS, 0u);
	cycles(10);
	task_exit(ignored_4, ignored_5);
}

/* Writes the credits' palette (eight longs of credits_palette_load_data, 0x0182E2) to 0x900420, then three
   columns of 16 longs from 0x08300001 up at 0x90C860, 0x90C864 and 0x90C868. */
void credits_palette_load(void)
{
	io_write32(GFX_RAM_900420, credits_palette_load_data);
	io_write32(GFX_RAM_900424, credits_palette_load_data_2);
	io_write32(GFX_RAM_900428, credits_palette_load_data_3);
	io_write32(GFX_RAM_90042C, credits_palette_load_data_4);
	io_write32(GFX_RAM_900430, credits_palette_load_data_5);
	io_write32(GFX_RAM_900434, credits_palette_load_data_6);
	io_write32(GFX_RAM_900438, credits_palette_load_data_7);
	io_write32(GFX_RAM_90043C, credits_palette_load_data_8);
	cycles(242);
	uint32_t tile = gfx_column_longs_put(0xFu, 0x8300001u, 0x90C860u);
	cycles(38);
	tile = gfx_column_longs_put(0xFu, tile, 0x90C864u);
	cycles(20);
	gfx_column_longs_put(0xFu, tile, 0x90C868u);
}

/* Writes 'tile' down a column at 'at', 0x80 bytes apart, adding 0x10000 each time, count+1 times; hands back
   'tile' past the last. 'tile' the long written first (the tile in its high word, the next past each) (the original's
   D5). 'at' the column's address (the original's A1). */
uint32_t gfx_column_longs_put(uint16_t count, uint32_t tile, uint32_t at)
{
	uint16_t left = 0;

	do
	{
		io_write32(at, tile);
		tile += 0x10000u;
		at += 0x80u;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	cycles(16);
	return tile;
}

/* Resets the layers' cameras and spawns the credits' objects: the stage prop (type 0x6B at 0x80, 0xD0,
   kept as ending_object), palette rows 8, and object 0x97 (variant 0) at the same place, given the
   record of the player on the stage's screen side (player 1's, or player 2's). 'entry_offset' handed back as the
   palette rows' load leaves it (the original's D2). 'kept_entry' handed back with its low byte 8, the palette rows'
   index (the original's D3). 'p_object' handed back as the last object allocated (the original's A4). */
void credits_objects_spawn(uint32_t &entry_offset, uint32_t &kept_entry, ram_ref<struct object> p_object)
{
	uint32_t row_count = entry_offset;
	uint16_t palette_index = (uint16_t)kept_entry;
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t free_sp = 0;

	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	cycles(82);
	obj8_alloc(free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_STAGE_PROP_6B;
		object->pos_x = 0x80;
		object->pos_y = 0xD0;
		ending_object = address_of(object);
		cycles(76);
	}
	set_low_byte(palette_index, 8u);
	row_count &= ~0xFFu;
	cycles(36);
	row_count = palette_rows_load_by_index(row_count, palette_index);
	cycles(18);
	obj8_alloc(free_sp, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_CREDITS_OBJ_97;
		object->variant = 0u;
		object->obj_work_80 = 8u;
		object->pos_x = 0x80;
		object->pos_y = 0xD0;
		object->obj_work_84 &= 0xFFu;
		uint16_t record = 0x844Eu;
		const uint8_t side = stage_screen_side;
		cycles((side == 0u) ? 142 : 140);
		if (side != 0u)
		{
			record = 0x884Eu;
			cycles(8);
		}
		object->obj_work_88 = record;
		cycles(12);
	}
	cycles(16);
	entry_offset = row_count;
	set_low_byte(kept_entry, palette_index);
	p_object = object;
}

/* Puts the credits' sprite (a header at 0xAC, 0xB8; its tile from credits_sprites_put_data by the
   object's timer_b, palette 0x1F) at 0x709270 and in its copy, and posts the object RAM copy. Hands back
   'tile_base' with the tile in its low word (the original's D1). */
uint32_t credits_sprites_put(uint32_t tile_base, ram_ptr<struct object> object)
{
	cycles(46);
	const uint32_t header = sprite::header(0xACu, 0xB8u);
	uint32_t tile = tile_base;
	set_low_byte(tile, object->timer_b);
	set_low_word(tile, (uint16_t)(int8_t)tile);
	set_low_word(tile, tile * 2u);
	set_low_word(tile, credits_sprites_put_data[(int16_t)tile / 2]);
	io_write32(OBJECT_RAM_709270, header);
	io_write16(OBJECT_RAM_709274, tile);
	io_write16(OBJECT_RAM_709276, 0x1Fu);
	io_write32(GFX_RAM_9102C0, header);
	io_write16(GFX_RAM_9102C4, tile);
	io_write16(GFX_RAM_9102C6, 0x1Fu);
	cycles(148);
	objram_copy_req_post();
	return tile;
}

/* Moves each of the 16 colours of the palette at 'palette' a step toward grey: the smallest of its red, green
   and blue channels goes up by one and the others come down toward it by the step
   tables (credits_palette_grey_step_data, _data_2) at their distance from it. The flags L_0186CA (red
   the smallest) and L_0186FE (blue the smallest) are the original's jumps into the shared code. 'palette' the
   palette's address, walked colour by colour (the original's A1). 'red_word' low word handed back as the last
   colour's red channel, shifted into place (the original's D1). 'green_word' low word handed back as the last
   colour's green channel, shifted into place (the original's D2). 'blue_word' low word handed back as the last
   colour's blue channel (the original's D3). */
void credits_palette_grey_step(uint32_t palette, uint32_t &red_word, uint32_t &green_word, uint32_t &blue_word)
{
	bool L_0186CA = false, L_0186FE = false;
	uint16_t count = 0, work = 0, red = 0, green = 0, blue = 0;
	uint32_t step_table = 0;
	uint16_t t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0, t7 = 0;

	count = 0xFu;
	step_table = credits_palette_grey_step_data_2_ADDRESS;
	cycles(16);
	do
	{
		work = io_read16(palette);
		red = (work & 0xF00u) >> 8;
		green = (work & 0xF0u) >> 4;
		blue = work & 0xFu;
		cycles((green == red) ? 94 : 92);
		do
		{
			do
			{
				do
				{
					do
					{
						if (L_0186FE || L_0186CA || L_0186FE || L_0186CA || green == red)
						{
							if (!L_0186FE)
							{
								if (!L_0186CA)
								{
									if (!L_0186FE)
									{
										if (!L_0186CA)
											cycles((blue == green) ? 14 : 16);
									}
								}
							}
							if (L_0186FE || L_0186CA || L_0186FE || L_0186CA || blue != green)
							{
								if (!L_0186FE)
								{
									if (!L_0186CA)
									{
										if (!L_0186FE)
										{
											if (!L_0186CA)
												cycles((blue < green) ? 10 : 8);
										}
									}
								}
								if (L_0186FE || (!L_0186CA && (L_0186FE || (!L_0186CA && blue < green))))
								{
									L_0186FE = false;
									blue++;
									t1 = red;
									work = (uint16_t)(t1 - blue);
									cycles((t1 <= blue) ? 22 : 20);
									if (blue < t1)
									{
										red = (uint8_t)(red - credits_palette_grey_step_data[(int16_t)work]);
										cycles(14);
									}
									t2 = green;
									work = (uint16_t)(t2 - blue);
									cycles((t2 <= blue) ? 18 : 16);
									if (blue < t2)
									{
										green = (uint8_t)(green - credits_palette_grey_step_data[(int16_t)work]);
										cycles(14);
									}
								}
								else
								{
									L_0186CA = false;
									red++;
									t3 = green;
									work = (uint16_t)(t3 - red);
									cycles((t3 <= red) ? 22 : 20);
									if (red < t3)
									{
										green = (uint8_t)(green - DATA8(step_table + (int16_t)work));
										cycles(14);
									}
									t4 = blue;
									work = (uint16_t)(t4 - red);
									cycles((t4 <= red) ? 18 : 20);
									if (red < t4)
									{
										blue = (uint8_t)(blue - DATA8(step_table + (int16_t)work));
										cycles(24);
									}
								}
								red = (uint16_t)((uint32_t)red << 8);
								green = (uint16_t)((uint32_t)green << 4);
								io_write16(palette, (io_read16(palette) & ~0xFFFu) | red | green | blue);
								cycles(72);
							}
						}
						else
						{
							cycles((green < red) ? 10 : 8);
							if (red <= green)
							{
								cycles((blue < red) ? 14 : 12);
								L_0186FE = blue < red;
								if (!L_0186FE)
								{
									cycles(10);
									L_0186CA = true;
								}
							}
							if (!L_0186FE)
							{
								if (!L_0186CA)
								{
									cycles((green < blue) ? 14 : 12);
									if (blue <= green)
									{
										cycles((blue < red) ? 14 : 12);
										L_0186FE = blue < red;
										if (!L_0186FE)
										{
											cycles(10);
											L_0186CA = true;
										}
									}
									if (!L_0186FE)
									{
										if (!L_0186CA)
										{
											green++;
											t5 = red;
											work = (uint16_t)(t5 - green);
											cycles((t5 <= green) ? 22 : 20);
											if (green < t5)
											{
												red = (uint8_t)(red - DATA8(step_table + (int16_t)work));
												cycles(14);
											}
											t6 = blue;
											work = (uint16_t)(t6 - green);
											cycles((t6 <= green) ? 18 : 16);
											if (t6 <= green)
											{
												red = (uint16_t)((uint32_t)red << 8);
												green = (uint16_t)((uint32_t)green << 4);
												io_write16(palette, (io_read16(palette) & ~0xFFFu) | red | green | blue);
												cycles(72);
											}
											else
											{
												blue = (uint8_t)(blue - credits_palette_grey_step_data[(int16_t)work]);
												cycles(24);
												red = (uint16_t)((uint32_t)red << 8);
												green = (uint16_t)((uint32_t)green << 4);
												io_write16(palette, (io_read16(palette) & ~0xFFFu) | red | green | blue);
												cycles(72);
											}
										}
									}
								}
							}
						}
					} while (L_0186FE);
				} while (L_0186CA);
			} while (L_0186FE);
		} while (L_0186CA);
		palette += 2u;
		t7 = count - 1u;
		count = t7;
		cycles((t7 != 0xFFFFu) ? 18 : 22);
	} while (t7 != 0xFFFFu);
	cycles(16);
	set_low_word(red_word, red);
	set_low_word(green_word, green);
	set_low_word(blue_word, blue);
}
