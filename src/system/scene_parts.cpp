/**
 *    Name:        system/scene_parts.cpp
 *    Description: the scene parts (the task that clears the tile layers and the objects between scenes, a
 *                 part for each of its arg0s, most of them after a sub-task they post has done) and the
 *                 blink task
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"
#include "game/blink.h"

namespace {

/* The three tile layers' maps and their blank tiles. */
constexpr uint32_t SCROLL1_MAP = 0x90C000u;
constexpr uint32_t SCROLL2_MAP = 0x904000u;
constexpr uint32_t SCROLL3_MAP = 0x908000u;
constexpr uint16_t SCROLL1_BLANK = 0x20u;
constexpr uint16_t SCROLL2_BLANK = 0x2000u;
constexpr uint16_t SCROLL3_BLANK = 0x5600u;

/* The scene parts by the task's arg0 / 2 (the index of scene_part_dispatch_table). */
enum scene_part : uint8_t
{
	PART_FADE_CLEAR_ALL = 0,       /* arg0 0x00 */
	PART_CLEAR_OBJECTS = 1,        /* arg0 0x02 */
	PART_CLEAR_SCROLL1 = 2,        /* arg0 0x04 */
	PART_CLEAR_SCROLL2 = 3,        /* arg0 0x06 */
	PART_CLEAR_SCROLL3 = 4,        /* arg0 0x08 */
	PART_TOGGLE_LAYER_10 = 5,      /* arg0 0x0A */
	PART_TOGGLE_LAYER_20 = 6,      /* arg0 0x0C */
	PART_TOGGLE_LAYER_30 = 7,      /* arg0 0x0E */
	PART_POST_02 = 8,              /* arg0 0x10 */
	PART_PAGE0_CLEAR_OBJECTS = 9,  /* arg0 0x12 */
	PART_PAGE1_CLEAR_SCROLL1 = 10, /* arg0 0x14 */
	PART_PAGE2_CLEAR_SCROLL2 = 11, /* arg0 0x16 */
	PART_PAGE3_CLEAR_SCROLL3 = 12, /* arg0 0x18 */
	PART_FADE_CLEAR_REST = 13,     /* arg0 0x1A */
	PART_CLEAR_SCREENS = 14,       /* arg0 0x1C */
	PART_POST_1E_CLEAR_MAPS = 15,  /* arg0 0x1E */
	PART_PAGES_CLEAR_REST = 16,    /* arg0 0x20 */
	PART_POST_2A_CLEAR_REST = 17   /* arg0 0x22 */
};

/* Fills a layer's tile map (0x1000 pairs of words) with its blank tile. */
void fill_layer(uint32_t map, uint16_t blank)
{
	cycles(50);
	gfxram::fill_pair(0xFFFu, blank, 0u, map);
}

/* Posts a spawn request for task entry with the task's arg1. */
void post_request(ram_ptr<struct task> task, uint16_t entry)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const uint16_t task_arg = (uint8_t)task->arg1;
	cycles(42);
	spawn_request_post(entry, task_arg, ignored, ignored_2);
}

/* Sleeps a frame at a time until worker_done is set (or, with until_set false, clear). */
void wait_for_worker(bool until_set)
{
	uint16_t done = 0;
	bool waiting = false;

	do
	{
		cycles(26);
		task_sleep(1u);
		done = worker_done;
		waiting = until_set ? (done == 0u) : (done != 0u);
		cycles(waiting ? 22 : 20);
	} while (waiting);
}

/* Sleeps a frame at a time until the palette page's rows (palette_page0_rows to palette_page3_rows, by
   their address) are all done (-1). */
void wait_for_palette_page(uint32_t rows_address)
{
	uint32_t rows = 0;

	do
	{
		cycles(26);
		task_sleep(1u);
		rows = RAM32(rows_address);
		cycles((rows != 0xFFFFFFFFu) ? 34 : 32);
	} while (rows != 0xFFFFFFFFu);
}

/* Clears the object RAM (0x708000, 0x2BE longs) with its end marker and 0x910000 (0xC8 longs), then asks
   for the object RAM's copy. */
void objram_full_clear(void)
{
	uint32_t address = 0x708000u;
	const uint32_t zero = 0u;
	uint16_t count = 0x2BDu;
	uint16_t left = 0;

	cycles(24);
	do
	{
		io_write32(address, zero);
		address += 4u;
		io_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 34 : 38);
	} while (left != 0xFFFFu);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	address = 0x910000u;
	count = 0xC7u;
	cycles(40);
	do
	{
		io_write32(address, zero);
		address += 4u;
		io_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 34 : 38);
	} while (left != 0xFFFFu);
	objram_clear_req = 1u;
	cycles(26);
	objram_copy_req_post();
}

/* The end most parts share (0x006084): blanks scroll 2 and 3, clears the objects, a frame later clears the
   planes at 0x920000, sleeps arg1 + 4 frames, frees the spawn queue and ends the task. */
void clear_rest_and_end(ram_ptr<struct task> task)
{
	uint32_t ignored = 0, ignored_2 = 0;

	fill_layer(SCROLL2_MAP, SCROLL2_BLANK);
	fill_layer(SCROLL3_MAP, SCROLL3_BLANK);
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(46);
	objram_full_clear();
	cycles(26);
	task_sleep(1u);
	cycles(18);
	fill_planes(ignored, ignored_2);
	const uint16_t sleep_frames = (uint16_t)((uint8_t)task->arg1 + 4u);
	cycles(38);
	task_sleep(sleep_frames);
	spawn_busy = 0u;
	cycles(26);
	task_exit_free();
}

/* Posts request 0x1A, and when the worker is done blanks the three layers, clears the objects but the
   players' (clear_others, whose code the original has a copy of here), and ends as clear_rest_and_end
   does. */
void clear_screens(ram_ptr<struct task> task)
{
	uint32_t ignored = 0, ignored_2 = 0;

	post_request(task, 0x1Au);
	wait_for_worker(true);
	fill_layer(SCROLL1_MAP, SCROLL1_BLANK);
	fill_layer(SCROLL2_MAP, SCROLL2_BLANK);
	fill_layer(SCROLL3_MAP, SCROLL3_BLANK);
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(46);
	clear_others();
	cycles(26);
	task_sleep(1u);
	cycles(18);
	fill_planes(ignored, ignored_2);
	const uint16_t sleep_frames = (uint16_t)((uint8_t)task->arg1 + 4u);
	cycles(38);
	task_sleep(sleep_frames);
	spawn_busy = 0u;
	cycles(26);
	task_exit_free();
}

/* Posts request 0, and when the worker is done blanks scroll 1 and clears the rest. */
void fade_clear_all(ram_ptr<struct task> task)
{
	post_request(task, 0u);
	wait_for_worker(true);
	fill_layer(SCROLL1_MAP, SCROLL1_BLANK);
	clear_rest_and_end(task);
}

/* Clears the objects. */
void part_clear_objects(void)
{
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(28);
	objram_full_clear();
}

/* Blanks a layer and ends the task (scroll 1 and scroll 3's parts). */
void clear_layer_and_end(uint32_t map, uint16_t blank)
{
	fill_layer(map, blank);
	cycles(10);
	task_exit_free();
}

/* Blanks scroll 2, a frame later clears the planes at 0x920000, and ends the task. */
void clear_scroll2_and_end(void)
{
	uint32_t ignored = 0, ignored_2 = 0;

	fill_layer(SCROLL2_MAP, SCROLL2_BLANK);
	cycles(26);
	task_sleep(1u);
	cycles(18);
	fill_planes(ignored, ignored_2);
	cycles(10);
	task_exit_free();
}

/* Toggles layer bits of cps_layer_ctrl and ends the task (the three parts 0x0A, 0x0C and 0x0E). */
void toggle_layers(uint16_t bits)
{
	cps_layer_ctrl ^= bits;
	cycles(30);
	task_exit_free();
}

/* Posts request 2, waits until worker_done is clear, sleeps arg1 frames, frees the spawn queue and ends the
   task. */
void post_02(ram_ptr<struct task> task)
{
	post_request(task, 2u);
	wait_for_worker(false);
	const uint16_t sleep_frames = (uint8_t)task->arg1;
	cycles(34);
	task_sleep(sleep_frames);
	spawn_busy = 0u;
	cycles(26);
	task_exit_free();
}

/* Posts request 0xA, and when palette page 0 is done clears the objects and ends the task. */
void page0_clear_objects(ram_ptr<struct task> task)
{
	post_request(task, 0xAu);
	wait_for_palette_page(palette_page0_rows_ADDRESS);
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(46);
	objram_full_clear();
	cycles(10);
	task_exit_free();
}

/* Posts a request, and when its palette page is done blanks a layer, frees the spawn queue and ends the
   task (the three parts 0x14, 0x16 and 0x18: pages 1, 2 and 3 with scroll 1, 2 and 3). */
void page_clear_layer(ram_ptr<struct task> task, uint16_t entry, uint32_t rows_address, uint32_t map, uint16_t blank)
{
	post_request(task, entry);
	wait_for_palette_page(rows_address);
	fill_layer(map, blank);
	spawn_busy = 0u;
	cycles(26);
	task_exit_free();
}

/* Posts request 0, and when the worker is done clears the rest (as fade_clear_all, scroll 1 left). */
void fade_clear_rest(ram_ptr<struct task> task)
{
	post_request(task, 0u);
	wait_for_worker(true);
	cycles(10);
	clear_rest_and_end(task);
}

/* Posts request 0x1E, and when palette page 3 is done blanks the three layers and ends the task. */
void post_1e_clear_maps(ram_ptr<struct task> task)
{
	post_request(task, 0x1Eu);
	wait_for_palette_page(palette_page3_rows_ADDRESS);
	cycles(10);
	fill_layer(SCROLL1_MAP, SCROLL1_BLANK);
	fill_layer(SCROLL2_MAP, SCROLL2_BLANK);
	fill_layer(SCROLL3_MAP, SCROLL3_BLANK);
	cycles(10);
	task_exit_free();
}

/* Posts request 0x2A, and when palette page 3 is done clears the rest. */
void post_2a_clear_rest(ram_ptr<struct task> task)
{
	post_request(task, 0x2Au);
	wait_for_palette_page(palette_page3_rows_ADDRESS);
	cycles(10);
	clear_rest_and_end(task);
}

/* Starts palette pages 0, 2 and 3 over and spawns tasks 0xA, 0xE and 0x10 (when there is room), and when
   page 3 is done clears the rest. The wait reads page 3's rows a second time once they are done, as the
   original does. */
void pages_clear_rest(ram_ptr<struct task> task)
{
	uint32_t ignored = 0, ignored_2 = 0;

	palette_page0_rows = 0u;
	palette_page2_rows = 0u;
	palette_page3_rows = 0u;
	uint16_t task_arg = (uint8_t)task->arg1;
	cycles(94);
	task_spawn_when_free(0xAu, task_arg, ignored, ignored_2);
	task_arg = (uint8_t)task->arg1;
	cycles(42);
	task_spawn_when_free(0xEu, task_arg, ignored, ignored_2);
	task_arg = (uint8_t)task->arg1;
	cycles(42);
	task_spawn_when_free(0x10u, task_arg, ignored, ignored_2);
	for (;;)
	{
		cycles(26);
		task_sleep(1u);
		const uint32_t rows = palette_page3_rows;
		cycles((rows != 0xFFFFFFFFu) ? 34 : 32);
		if (rows != 0xFFFFFFFFu)
			continue;
		const uint32_t rows_again = palette_page3_rows;
		cycles((rows_again != 0xFFFFFFFFu) ? 34 : 32);
		if (rows_again == 0xFFFFFFFFu)
			break;
	}
	cycles(10);
	clear_rest_and_end(task);
}

}  /* namespace */

/* The scene parts' task (task_entry_table[3], 0x005EB8): runs the part of its arg0 (through the table at
   0x005EC8). */
void scene_part_dispatch(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	const int16_t part = (int16_t)task->arg0 / 2;
	const uint16_t offset = scene_part_dispatch_table[part];
	cycles(56);
	switch (part)
	{
	case PART_FADE_CLEAR_ALL:
		fade_clear_all(task);
		return;
	case PART_CLEAR_OBJECTS:
		part_clear_objects();
		return;
	case PART_CLEAR_SCROLL1:
		clear_layer_and_end(SCROLL1_MAP, SCROLL1_BLANK);
		return;
	case PART_CLEAR_SCROLL2:
		clear_scroll2_and_end();
		return;
	case PART_CLEAR_SCROLL3:
		clear_layer_and_end(SCROLL3_MAP, SCROLL3_BLANK);
		return;
	case PART_TOGGLE_LAYER_10:
		toggle_layers(0x10u);
		return;
	case PART_TOGGLE_LAYER_20:
		toggle_layers(0x20u);
		return;
	case PART_TOGGLE_LAYER_30:
		toggle_layers(0x30u);
		return;
	case PART_POST_02:
		post_02(task);
		return;
	case PART_PAGE0_CLEAR_OBJECTS:
		page0_clear_objects(task);
		return;
	case PART_PAGE1_CLEAR_SCROLL1:
		page_clear_layer(task, 0xCu, palette_page1_rows_ADDRESS, SCROLL1_MAP, SCROLL1_BLANK);
		return;
	case PART_PAGE2_CLEAR_SCROLL2:
		page_clear_layer(task, 0xEu, palette_page2_rows_ADDRESS, SCROLL2_MAP, SCROLL2_BLANK);
		return;
	case PART_PAGE3_CLEAR_SCROLL3:
		page_clear_layer(task, 0x10u, palette_page3_rows_ADDRESS, SCROLL3_MAP, SCROLL3_BLANK);
		return;
	case PART_FADE_CLEAR_REST:
		fade_clear_rest(task);
		return;
	case PART_CLEAR_SCREENS:
		clear_screens(task);
		return;
	case PART_POST_1E_CLEAR_MAPS:
		post_1e_clear_maps(task);
		return;
	case PART_PAGES_CLEAR_REST:
		pages_clear_rest(task);
		return;
	case PART_POST_2A_CLEAR_REST:
		post_2a_clear_rest(task);
		return;
	default:
		invalid_jump(scene_part_dispatch_table_ADDRESS + (int16_t)offset);
	}
}

/* The blink task (task_entry_table[2], 0x00635E): keeps its arg1's kind (high byte in tag, low byte the
   kind of item in scratch_15) and its arg0's first value, then draws its item every 0x18 frames with
   arg0's bit 7 toggled each time (shown, then hidden). */
void blink_task(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);

	task->scratch_14 = 1u;
	task->tag = (uint8_t)(task->arg1 >> 8u);
	task->scratch_15 = (uint8_t)task->arg1;
	task->scratch_17 = (uint8_t)task->arg0;
	task->arg0 ^= 0x80u;
	cycles(112);
	for (;;)
	{
		task->arg0 ^= 0x80u;
		cycles(38);
		blink_task_draw(task);
		cycles(22);
		task_sleep(0x18u);
		task->arg0 ^= 0x80u;
		cycles(38);
		blink_task_draw(task);
		cycles(22);
		task_sleep(0x18u);
		cycles(10);
	}
}

/* Draws the blinking item, arg0's low byte its id, by its kind (scratch_15, an entry of the table at
   0x0063B4): tiles of text, an object, a sprite's text, a list or a sprite frame. */
void blink_task_draw(ram_ptr<struct task> task)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	const uint16_t entry = (uint16_t)((uint32_t)(int8_t)task->scratch_15 << 2);
	const uint32_t draw = PROGRAM32(blink_task_draw_table_ADDRESS + (int16_t)entry);
	uint32_t item = (entry & ~0xFFu) | (uint8_t)task->arg0;
	cycles(64);
	/* (a port's choice, game/blink.h: NULL but for the window's menus) */
	if (game_blink_hook && !game_blink_hook((int8_t)task->scratch_15, (uint8_t)task->arg0))
		return;
	switch (draw)
	{
	case blink_text_tiles_put_ADDRESS:
		blink_text_tiles_put((uint16_t)item);
		return;
	case blink_object_put_e000_ADDRESS:
		blink_object_put_e000((uint16_t)item);
		return;
	case sprite_text_put_plain_ADDRESS:
		sprite::text_put_plain((uint16_t)item);
		return;
	case put_list_ADDRESS:
		ignored_2 = put_list(item, ignored);
		return;
	case sprite_frame_put_ADDRESS:
		ignored_2 = sprite::frame_put((uint16_t)item, ignored, ignored_3, ignored_4);
		return;
	default:
		invalid_jump(draw);
	}
}
