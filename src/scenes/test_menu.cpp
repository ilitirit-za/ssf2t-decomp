/**
 *    Name:        scenes/test_menu.cpp
 *    Description: the operator's test menu (namespace test_menu::): its task and frame, the link handshake,
 *                 the menu's row cursor and its pages: the input, output, configuration, memory, sound,
 *                 colour and grid tests and the four tile viewers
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
	/* The menu's pages, by the scene_substep the menu's row cursor chose (test_menu_dispatch_table). */
	enum page : uint16_t
	{
		INPUT_PAGE = 0x0, OUTPUT_PAGE = 0x2, CONFIG_PAGE = 0x4, MEMORY_PAGE = 0x6, SOUND_PAGE = 0x8,
		COLOR_PAGE = 0xA, GRID_PAGE = 0xC, VIEWER_PAGE = 0xE, EXIT_PAGE = 0x10
	};

	/* A page's (or a viewer's) steps: draw it, run it until its exit is pressed, leave it
	   (curr_gamestate, or game_step_c for the sound page and the viewers). */
	enum page_step : uint16_t { OPEN = 0x0, RUN = 0x2, CLOSE = 0x4 };

	/* The memory page's steps: draw it, then check the memories and leave. */
	enum memory_step : uint16_t { MEMORY_OPEN = 0x0, MEMORY_CHECK = 0x2 };

	/* The colour page's steps: clear the screen, draw the colour bars, wait for the exit. */
	enum color_step : uint16_t { COLOR_OPEN = 0x0, COLOR_DRAW = 0x2, COLOR_RUN = 0x4 };

	/* The viewer page's steps: draw its list, choose a viewer, run it (curr_gamestate). */
	enum viewer_page_step : uint16_t { VIEWER_LIST_OPEN = 0x0, VIEWER_LIST_CHOOSE = 0x2, VIEWER_RUN = 0x4 };

	/* The viewers, by the list's row (game_step_b): A shows the objects, B, C and D the tile maps at
	   0x90C000, 0x904000 and 0x908000; the last row leaves. */
	enum viewer : uint16_t { VIEWER_A = 0x0, VIEWER_B = 0x2, VIEWER_C = 0x4, VIEWER_D = 0x6, VIEWER_EXIT = 0x8 };

	/* The configuration page's rows (test_option_cursor). */
	enum option_row : uint16_t
	{
		OPTION_COINAGE = 0x0, OPTION_DIFFICULTY = 0x2, OPTION_STEREO = 0x4, OPTION_DEMO_SOUND = 0x6,
		OPTION_CONTINUE = 0x8, OPTION_FREE_PLAY = 0xA, OPTION_FLIP_SCREEN = 0xC, OPTION_TURBO = 0xE,
		OPTION_DEFAULTS = 0x10, OPTION_SAVE_EXIT = 0x12
	};
}

/* Viewer C's palettes: ORs block `block` of the program's data at 0x2E8000 (0x400 bytes each) into the
   graphics RAM at 0x900800 (gfxram::or_masked_copy). gfxram::tile_block_copy is the same code with
   0x0D3E3C and 0x900000. */
uint32_t test_menu::viewer_c_tile_block_copy(uint16_t block)
{
	const uint32_t dest = 0x900800u;
	const uint32_t source = 0x2E8000u + (((uint32_t)block << 8) << 2);

	cycles(94);
	return gfxram::or_masked_copy(source, dest);
}

/* Slot 7's test menu task: refuses the overlay, clears the turbo and coin outputs, loads the menu's
   palette and tiles, sets the layers, shakes hands with a linked board, then runs the menu for good
   (test_menu_scene_step does not return). 'sound_id' the sound request's id the menu starts with (the original's
   D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third long (the
   original's D3). 'kept_pointer' the pointer the sound request keeps (the original's A4). */
void test_menu::task(uint32_t sound_id, uint32_t sound_pan, uint32_t third, uint32_t kept_pointer)
{
	uint32_t kept_id = sound_id;
	uint32_t kept_pan = sound_pan;
	uint32_t kept_third = third;
	uint32_t ring = kept_pointer;
	uint32_t fill_tile = 0, fill_attr = 0;

	scene_service_off = 1u;
	demo_input_mode = 1u;
	panel_flip = 0u;
	test_menu_open = 0u;
	turbo_mode = 0u;
	unread_29a6 = 0u;
	cycles(116);
	coin_outputs_clear_c();
	cycles(18);
	sound_req_command(kept_id, kept_pan, kept_third, ring);
	cycles(18);
	spawn_request_c00_and_wait(kept_id);
	stage_number = 0x13u;
	cycles(34);
	palette_page_load();
	cycles(18);
	gfxram::block_load_at_0400_14();
	cycles(18);
	fill_planes(fill_tile, fill_attr);
	layer1_cam_y = 0x100u;
	layer2_cam_y = 0x300u;
	layer3_cam_y = 0x700u;
	uint32_t work = 0u;
	layer1_cam_x = 0u;
	layer2_cam_x = 0u;
	layer3_cam_x = 0u;
	cps_layer_ctrl = 0x12CEu;
	obj_pri = 0x4570u;
	put_bank = 0xC000u;
	link_test_latch = link_test_request;
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 178 : 176);
	if (linked != 0u)
	{
		const uint8_t link_test = link_test_latch;
		cycles((link_test == 0u) ? 22 : 20);
		if (link_test != 0u)
		{
			const uint16_t sleep_frames = 8u;
			cycles(22);
			task_sleep(sleep_frames);
			unread_e388 = 0u;
			cycles(34);
			fill_tile = test_menu::link_handshake((uint16_t)fill_attr, work);
		}
	}
	cycles(12);
	test_menu_scene_step(work, fill_tile, fill_attr, kept_third);
}

/* Each frame's head after the menu's step: counts the frame, then leaves the menu for the match
   scene (match_scene::task_start) when, unlinked, the debug mode's switch 0x80 is on and the panel's
   bit 0x40 is down; or, linked in a link test with no page open, brings up the scene the other board
   asked for, or the match scene unless a scene exit is pending. 'work' the menu's scratch long, handed on to the
   scene started (the original's D0). 'task_arg' the argument of the scene task started (the original's D1). */
void test_menu::frame_head(uint16_t arg1, uint32_t &work, uint32_t &task_arg)
{
	frame_number++;
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 38 : 36);
	if (linked == 0u)
	{
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t panel = (uint8_t)(panel_state >> 24u);
			cycles((panel & 0x40u) != 0u ? 26 : 24);
			if ((panel & 0x40u) == 0u)
			{
				const uint8_t switches = debug_switches_a;
				cycles((switches & 0x80u) == 0u ? 26 : 24);
				if ((switches & 0x80u) != 0u)
				{
					cycles(10);
					match_scene::task_start(arg1, work, task_arg);
					return;
				}
			}
		}
		cycles(16);
	}
	else
	{
		const uint8_t link_test = link_test_latch;
		cycles((link_test == 0u) ? 22 : 20);
		if (link_test != 0u)
		{
			const uint8_t page_open = test_menu_open;
			cycles((page_open != 0u) ? 22 : 20);
			if (page_open == 0u)
			{
				const uint8_t scene_request = link_scene_request;
				cycles((scene_request == 0u) ? 22 : 20);
				if (scene_request != 0u)
				{
					uint32_t new_task = 0;
					cycles(10);
					scene_bringup((uint16_t)task_arg, arg1, work, new_task);
					return;
				}
				const uint8_t exit_pending = scene_exit_pending;
				cycles((exit_pending == 0u) ? 22 : 20);
				if (exit_pending == 0u)
				{
					cycles(10);
					match_scene::task_start(arg1, work, task_arg);
					return;
				}
			}
		}
		cycles(16);
	}
}

/* The test menu's handshake over the link: the master (link_board_id 0) waits a second, posts 3 and
   waits for the slots' answers, then posts 4; the other drains its slots and answers with its board id. 'posted'
   receives the last command posted (4) or the slot wait's leftover (the original's D0). Returns the last slot
   waited for (the original's D1). */
uint32_t test_menu::link_handshake(uint16_t arg1, uint32_t &posted)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t board_id = link_board_id;
	cycles((board_id == 0u) ? 22 : 20);
	if (board_id == 0u)
	{
		const uint16_t sleep_frames = 0x3Cu;
		cycles(26);
		task_sleep(sleep_frames);
		const uint8_t command = 3u;
		cycles(26);
		net_link_post(command);
		uint32_t wanted = 1u;
		cycles(26);
		net_slot_drain_wait_1((uint16_t)wanted, arg1, ignored, ignored_2);
		wanted = 2u;
		cycles(26);
		channel_wait_command((uint16_t)wanted, arg1, ignored_2);
		wanted = 3u;
		cycles(26);
		channel_wait_command_b((uint16_t)wanted, arg1, ignored, ignored_2);
		posted = 4u;
		cycles(18);
		net_link_post((uint8_t)posted);
		const uint32_t last_wanted = wanted;
		return last_wanted;
	}
	const uint16_t slot = 3u;
	cycles(22);
	net_slot_drain_wait_4(slot, arg1, ignored, ignored_2);
	link_tx_byte = link_board_id;
	link_tx_full = 1u;
	const uint32_t wanted = 4u;
	uint32_t last_ring = 0;
	cycles(54);
	net_slot_drain_wait_4((uint16_t)wanted, arg1, posted, last_ring);
	const uint32_t last_wanted = wanted;
	return last_wanted;
}

/* The menu's first step (scene_step 0): with the screen's spawn requests around it, draws the menu's
   list (text 0), puts the row cursor on the last page chosen, clears the pages' steps and loads the
   palette. 'work' receives the palette load's result, the row cursor's input (the original's D0). */
void test_menu::start(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	work = 0;

	scene_step += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	work = 0u;
	cycles(22);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	test_menu_saved_step = scene_substep;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	game_step_e = 0u;
	stage_number = 0x13u;
	cycles(118);
	work = palette_page_load();
	const uint32_t rows = test_menu_data_ADDRESS;    /* the rows' tile map addresses */
	bool zero = false;
	cycles(26);
	row_cursor_mark((uint8_t)work, rows, request_arg, zero);
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The menu's second step (scene_step 2): moves the row cursor over the nine pages and, on player 1's
   button 0x10, opens the page it is on (scene_substep) as the third step. 'row_limit' the menu's last row; comes
   back as the marked row's offset (the original's D1). */
uint32_t test_menu::cursor_step(uint32_t row_limit)
{
	uint32_t marked_row = row_limit;
	bool not_fired = false;

	const uint32_t rows = test_menu_data_ADDRESS;
	set_low_word(marked_row, 0x10u);    /* the last row */
	cycles(34);
	row_cursor_step(rows, marked_row, not_fired);
	cycles(not_fired ? 10 : 8);
	if (!not_fired)
	{
		scene_substep = test_menu_saved_step;
		scene_step += 2u;
		cycles(36);
	}
	cycles(16);
	return marked_row;
}

/* The menu's third step (scene_step 4): runs the page chosen (scene_substep) by the table at 0x0CE6E0.
   'work' goes on to the page with the table's word in its low half. 'work' the menu's scratch long, its low word the
   page's jump word (the original's D0). 'request_arg' the spawn request's argument the page hands on (the original's
   D1). */
void test_menu::dispatch(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &tile_count)
{
	const uint16_t page = scene_substep;

	set_low_word(work, test_menu_dispatch_table[(int16_t)page / 2]);
	cycles(40);
	switch (page)
	{
	case INPUT_PAGE:
		test_menu::input_page(work, request_arg, ring_cursor, tile_count);
		return;
	case OUTPUT_PAGE:
		test_menu::output_page(work, request_arg, ring_cursor);
		return;
	case CONFIG_PAGE:
		test_menu::config_page(work, request_arg, ring_cursor);
		return;
	case MEMORY_PAGE:
		test_menu::memory_page(work, request_arg, ring_cursor);
		return;
	case SOUND_PAGE:
		test_menu::sound_page(work, request_arg, ring_cursor, tile_count);
		return;
	case COLOR_PAGE:
		test_menu::color_page(work, request_arg, ring_cursor);
		return;
	case GRID_PAGE:
		test_menu::grid_page(request_arg, ring_cursor);
		return;
	case VIEWER_PAGE:
		test_menu::viewer_page(work, request_arg, ring_cursor);
		return;
	case EXIT_PAGE:
		ring_cursor = test_menu::exit_page(work, request_arg);
		return;
	default:
		invalid_jump(test_menu_dispatch_table_ADDRESS + (int16_t)work);
	}
}

/* The input page (page 0x0): the players' inputs, the panel's bits and, with the add-on board, its
   counters, until both of the panel's buttons 0x10 and 0x20 are pressed. Its steps by curr_gamestate
   (the table at 0x0CE6FE). 'scratch' the menu's scratch long, handed back as the step leaves it (the original's D0).
   'tile_count' the add-on counters' BCD one, handed on (the original's D3). */
void test_menu::input_page(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &tile_count)
{
	const uint16_t step = curr_gamestate;
	uint32_t work = scratch;
	set_low_word(work, test_menu_input_page_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::input_page_open(work, request_arg, ring_cursor, tile_count);
		break;
	case RUN:
		test_menu::input_page_run(work, request_arg, ring_cursor, tile_count);
		break;
	case CLOSE:
		test_menu::input_page_close();
		break;
	default:
		invalid_jump(test_menu_input_page_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* The input page's first step: draws its text (record 4, and with the add-on board record 0x62, or
   0x7C outside region 2 without ROM option 6) and its values. 'work' receives the text records drawn and the panel
   bits (the original's D0). 'tile_count' receives the add-on counters' BCD one (the original's D3). */
void test_menu::input_page_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &tile_count)
{
	work = 0;

	curr_gamestate += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	work = 4u;
	cycles(26);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		work = 0x62u;
		const uint16_t board_region = region;
		cycles((board_region == 2u) ? 34 : 32);
		if (board_region != 2u)
		{
			work = 0x7Cu;
			const uint8_t option_6 = rom_option_6;
			cycles((option_6 == 0u) ? 30 : 28);
			if (option_6 != 0u)
			{
				work = 0x62u;
				cycles(8);
			}
		}
		cycles(18);
		tilemap_band_effect_fill(work, request_arg, ring_cursor);
	}
	cycles(18);
	test_menu::inputs_draw(work);
	cycles(18);
	work = test_menu::panel_label_put(work);
	cycles(18);
	test_menu::panel_draw(work, request_arg, ring_cursor);
	cycles(18);
	test_menu::addon_counters_draw(work, request_arg, ring_cursor, tile_count);
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The input page's second step: redraws the values each frame; both panel buttons leave. 'work' the panel bits drawn
   (the original's D0). 'request_arg' receives the digits the counters last drew (the original's D1). 'ring_cursor'
   receives the counters' last count (the original's D2). 'tile_count' receives the add-on counters' BCD one (the
   original's D3). */
void test_menu::input_page_run(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &tile_count)
{
	cycles(18);
	const bool both_pressed = input_start_fresh_both();
	cycles((!both_pressed) ? 10 : 8);
	if (both_pressed)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(18);
	test_menu::inputs_draw(work);
	cycles(18);
	work = test_menu::panel_label_put(work);
	cycles(18);
	test_menu::panel_draw(work, request_arg, ring_cursor);
	cycles(10);
	test_menu::addon_counters_draw(work, request_arg, ring_cursor, tile_count);
}

/* The input page's last step: back to the menu. */
void test_menu::input_page_close(void)
{
	scene_step = 0u;
	cycles(32);
}

/* The input page's add-on counters, with the add-on board only: counters 0x20, 0x28 and (with ROM
   option 6 or in region 2) 0x40 as BCD totals in hex at 0x90CF54 on; then the times counter 0x38 goes
   into counter 0x31, and the BCD total of that less the BCD number at test_menu_addon_counters_draw_data as a
   count in base 60 (BCD, at most 99 59) with its remainder, at 0x90CF60 on. 'quotient' receives the BCD quotient,
   then its last byte (the original's D0). 'shown_byte' receives the last byte put in hex (the original's D1).
   'sixties' receives the BCD count of sixties (the original's D2). 'bcd_one' receives the BCD one the count steps by
   (the original's D3). */
void test_menu::addon_counters_draw(uint32_t &quotient, uint32_t &shown_byte, uint32_t &sixties, uint32_t &bcd_one)
{
	bool zero = false, negative = false, overflow = false, carry = false, extend = false;

	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 24);
	if (addon == 0u)
		test_menu::nop();
	else
	{
		const uint16_t digit_attr = 3u;    /* the digits' attribute */
		uint32_t cell = 0x90CF54u;
		uint32_t counter_value = addon_counter_20;
		cycles(54);
		test_menu::bcd_total_by_bits(counter_value);
		uint32_t total_end = 0xFFFF29AAu;
		cycles(26);
		test_menu::long_hex_put(digit_attr, cell, total_end);
		cell = 0x90CF58u;
		counter_value = addon_counter_28;
		cycles(46);
		test_menu::bcd_total_by_bits(counter_value);
		total_end = 0xFFFF29AAu;
		cycles(26);
		test_menu::long_hex_put(digit_attr, cell, total_end);
		const uint8_t option_6 = rom_option_6;
		cycles((option_6 != 0u) ? 22 : 20);
		if (option_6 != 0u)
		{
			cell = 0x90CF5Cu;
			counter_value = addon_counter_40;
			cycles(46);
			test_menu::bcd_total_by_bits(counter_value);
			total_end = 0xFFFF29AAu;
			cycles(26);
			test_menu::long_hex_put(digit_attr, cell, total_end);
		}
		else
		{
			const uint16_t board_region = region;
			cycles((board_region != 2u) ? 26 : 24);
			if (board_region == 2u)
			{
				cell = 0x90CF5Cu;
				counter_value = addon_counter_40;
				cycles(46);
				test_menu::bcd_total_by_bits(counter_value);
				total_end = 0xFFFF29AAu;
				cycles(26);
				test_menu::long_hex_put(digit_attr, cell, total_end);
			}
		}
		cell = 0x90CF60u;
		quotient = 0u;    /* counter 0x31 divided by counter 0x38, by subtraction */
		const uint32_t counter_31 = addon_counter_31;
		uint32_t remainder = counter_31;
		cycles((counter_31 == 0u) ? 42 : 40);
		if (counter_31 != 0u)
		{
			const uint32_t counter_38 = addon_counter_38;
			const uint32_t divisor = counter_38;
			cycles((counter_38 == 0u) ? 26 : 24);
			if (counter_38 != 0u)
			{
				for (;;)
				{
					const uint32_t t6 = remainder;
					remainder = t6 - divisor;
					cycles((t6 < divisor) ? 18 : 16);
					if (t6 < divisor)
						break;
					quotient++;
					cycles(18);
				}
			}
		}
		cycles(18);
		quotient = test_menu::bcd_total_by_bits(quotient);
		remainder = 0u;
		sixties = 0u;
		bcd_one = 1u;
		cycles(12);
		for (;;)
		{
			extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
			const uint8_t t7 = test_menu_addon_counters_draw_data_6;
			const uint8_t t8 = test_menu_bcd_total_5;
			const uint8_t t9 = m68k_sbcd(t8, t7, extend);
			carry = m68k_sbcd_cy(t8, t7, extend);
			extend = carry;
			test_menu_bcd_total_5 = t9;
			const uint8_t t10 = test_menu_addon_counters_draw_data_5;
			const uint8_t t11 = test_menu_bcd_total_4;
			const uint8_t t12 = m68k_sbcd(t11, t10, extend);
			carry = m68k_sbcd_cy(t11, t10, extend);
			extend = carry;
			test_menu_bcd_total_4 = t12;
			const uint8_t t13 = test_menu_addon_counters_draw_data_4;
			const uint8_t t14 = test_menu_bcd_total_3;
			const uint8_t t15 = m68k_sbcd(t14, t13, extend);
			carry = m68k_sbcd_cy(t14, t13, extend);
			extend = carry;
			test_menu_bcd_total_3 = t15;
			const uint8_t t16 = test_menu_addon_counters_draw_data_3;
			const uint8_t t17 = test_menu_bcd_total_2;
			const uint8_t t18 = m68k_sbcd(t17, t16, extend);
			carry = m68k_sbcd_cy(t17, t16, extend);
			extend = carry;
			test_menu_bcd_total_2 = t18;
			const uint8_t t19 = test_menu_addon_counters_draw_data_2;
			const uint8_t t20 = test_menu_bcd_total_1;
			const uint8_t t21 = m68k_sbcd(t20, t19, extend);
			carry = m68k_sbcd_cy(t20, t19, extend);
			extend = carry;
			test_menu_bcd_total_1 = t21;
			const uint8_t t22 = test_menu_addon_counters_draw_data;
			const uint8_t t23 = test_menu_bcd_total_0;
			carry = m68k_sbcd_cy(t23, t22, extend);
			test_menu_bcd_total_0 = m68k_sbcd(t23, t22, extend);
			cycles(carry ? 154 : 152);
			if (carry)
			{
				extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
				test_menu_bcd_total_5 = m68k_abcd(test_menu_bcd_total_5, test_menu_addon_counters_draw_data_6, extend);
				set_low_byte(quotient, test_menu_bcd_total_5);
				cycles(62);
				break;
			}
			extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
			remainder = m68k_abcd(remainder, bcd_one, extend);
			cycles((remainder != 0x60u) ? 44 : 42);
			if (remainder != 0x60u)
				continue;
			remainder = 0u;
			extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
			carry = m68k_abcd_cy(sixties, bcd_one, extend);
			sixties = m68k_abcd(sixties, bcd_one, extend);
			cycles((!carry) ? 40 : 38);
			if (carry)
			{
				sixties = 0x99u;
				remainder = 0x59u;
				set_low_byte(quotient, 0x59u);
				cycles(34);
				break;
			}
		}
		test_menu_bcd_total_3 = sixties;
		test_menu_bcd_total_4 = remainder;
		test_menu_bcd_total_5 = quotient;
		shown_byte = test_menu_bcd_total_3;
		cycles(70);
		test_menu::word_hex_put(digit_attr, shown_byte, sixties, cell);
		set_low_byte(shown_byte, test_menu_bcd_total_4);
		cell += 0x80u;
		cycles(34);
		test_menu::word_hex_put(digit_attr, shown_byte, sixties, cell);
		set_low_byte(shown_byte, test_menu_bcd_total_5);
		cell += 0x80u;
		cycles(26);
		test_menu::word_hex_put(digit_attr, shown_byte, sixties, cell);
	}
}

/* Clears the 6-byte BCD total at 0xFF29A8 and adds into it, for each of 'number's 32 bits that is set
   (the lowest first), its 6-byte BCD number from the table by 0x0CE8A4: 'number' in decimal (the original's D0). */
uint32_t test_menu::bcd_total_by_bits(uint32_t number)
{
	uint32_t bit_source = number;
	uint16_t t1 = 0;

	test_menu_bcd_total_0 = 0u;
	test_menu_bcd_total_1 = 0u;
	test_menu_bcd_total_2 = 0u;
	test_menu_bcd_total_3 = 0u;
	test_menu_bcd_total_4 = 0u;
	test_menu_bcd_total_5 = 0u;
	uint32_t entry = test_menu_bcd_total_by_bits_data_2_ADDRESS;
	uint32_t total_at = 0xFFFF29AEu;
	uint16_t count = 0x1Fu;
	cycles(56);
	do
	{
		const bool carry = bit_source & 1u;
		bit_source = bit_source >> 1;
		cycles((!carry) ? 20 : 18);
		if (carry)
		{
			cycles(18);
			test_menu::bcd_add6(entry, total_at);
		}
		t1 = count - 1u;
		count = t1;
		entry += 6u;
		cycles((t1 != 0xFFFFu) ? 18 : 22);
	} while (t1 != 0xFFFFu);
	cycles(16);
	return bit_source;
}

/* Adds the 6-byte BCD number ending at 'addend_end' into the one ending at 'sum_end'. 'addend_end' the end of the
   number added (the original's A1). 'sum_end' the end of the number added into (the original's A2). */
void test_menu::bcd_add6(uint32_t &addend_end, uint32_t &sum_end)
{
	bool zero = false, negative = false, overflow = false, carry = false, extend = false;

	extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
	addend_end--;
	const uint8_t t1 = mem_read8(addend_end);
	sum_end--;
	const uint8_t t2 = mem_read8(sum_end);
	const uint8_t t3 = m68k_abcd(t2, t1, extend);
	carry = m68k_abcd_cy(t2, t1, extend);
	extend = carry;
	mem_write8(sum_end, t3);
	addend_end--;
	const uint8_t t4 = mem_read8(addend_end);
	sum_end--;
	const uint8_t t5 = mem_read8(sum_end);
	const uint8_t t6 = m68k_abcd(t5, t4, extend);
	carry = m68k_abcd_cy(t5, t4, extend);
	extend = carry;
	mem_write8(sum_end, t6);
	addend_end--;
	const uint8_t t7 = mem_read8(addend_end);
	sum_end--;
	const uint8_t t8 = mem_read8(sum_end);
	const uint8_t t9 = m68k_abcd(t8, t7, extend);
	carry = m68k_abcd_cy(t8, t7, extend);
	extend = carry;
	mem_write8(sum_end, t9);
	addend_end--;
	const uint8_t t10 = mem_read8(addend_end);
	sum_end--;
	const uint8_t t11 = mem_read8(sum_end);
	const uint8_t t12 = m68k_abcd(t11, t10, extend);
	carry = m68k_abcd_cy(t11, t10, extend);
	extend = carry;
	mem_write8(sum_end, t12);
	addend_end--;
	const uint8_t t13 = mem_read8(addend_end);
	sum_end--;
	const uint8_t t14 = mem_read8(sum_end);
	const uint8_t t15 = m68k_abcd(t14, t13, extend);
	carry = m68k_abcd_cy(t14, t13, extend);
	extend = carry;
	mem_write8(sum_end, t15);
	addend_end--;
	sum_end--;
	mem_write8(sum_end, m68k_abcd(mem_read8(sum_end), mem_read8(addend_end), extend));
	addend_end += 6u;
	sum_end += 6u;
	cycles(160);
}

/* Puts the low three bytes of the long that ends at test_menu_bcd_total_2 (the BCD total's first three bytes) as
   six hex digits from 'cell', attribute 'attribute'. 'attribute' the digits' attribute (the original's D4). 'cell'
   where the first digit goes in the tile map (the original's A0). 'total_end' the end of the BCD total (unused)
   (the original's A1). */
void test_menu::long_hex_put(uint16_t attribute, uint32_t cell, uint32_t total_end)
{
	uint32_t kept_byte = 0;
	uint32_t put_at = cell;

	uint32_t total_long = AT32(test_menu_bcd_total_2, -3);
	total_long = (total_long << 16) | (total_long >> 16);
	uint32_t digit_byte = (uint16_t)total_long;
	cycles(38);
	test_menu::word_hex_put(attribute, digit_byte, kept_byte, put_at);
	total_long = (total_long << 16) | (total_long >> 16);
	digit_byte = (uint16_t)total_long >> 8;
	cycles(48);
	test_menu::word_hex_put(attribute, digit_byte, kept_byte, put_at);
	digit_byte = (uint16_t)total_long;
	cycles(4);
	test_menu::word_hex_put(attribute, digit_byte, kept_byte, put_at);
}

/* Puts 'value's low byte as two hex digits from 'cell' (attribute 'attribute'). 'attribute' the digits'
   attribute (the original's D4). 'value' the byte put as two hex digits; comes back as its low nibble (the
   original's D1). 'kept_value' receives the byte put (the original's D2). 'cell' where the first digit goes; comes
   back after the last (the original's A0). */
void test_menu::word_hex_put(uint16_t attribute, uint32_t &value, uint32_t &kept_value, uint32_t &cell)
{
	const uint16_t digits = (uint16_t)value;
	value = (uint16_t)value >> 4;
	cycles(36);
	test_menu::hex_digit_put(attribute, value, cell);
	uint32_t low_nibble = digits;
	cycles(4);
	test_menu::hex_digit_put(attribute, low_nibble, cell);
	set_low_word(value, low_nibble);
	set_low_word(kept_value, digits);
}

/* Puts the low nibble of 'digit' as a tile (its tile code is the nibble) with attribute 'attribute' at 'at', then
   steps 'at' to the next character (0x80 on). 'attribute' the digit's attribute (the original's D4). 'digit' the
   nibble put; comes back masked to it (the original's D1). 'at' where the digit goes; comes back a character on
   (the original's A0). */
void test_menu::hex_digit_put(uint16_t attribute, uint32_t &digit, uint32_t &at)
{
	uint16_t nibble = (uint16_t)digit;
	uint32_t cell = at;

	nibble &= 0xFu;
	io_write16(cell, nibble);
	io_write16(cell + 2u, attribute);
	cell += 0x80u;
	cycles(44);
	test_menu::nop();
	set_low_word(digit, nibble);
	at = cell;
}

/* Does nothing (the add-on counters' draw without the add-on board, and the hex digits' tail). */
void test_menu::nop(void)
{
	cycles(16);
}

/* Draws four characters at 0x90C9A4, each 0x31 (attribute 0x1B) when its panel bit from the table 0x0CE9C4 is set,
   else 0x30. 'panel_bits' the long whose low byte takes the panel's bits (the original's D0). 'loop_count' receives
   the loop's spent count (the original's D1). 'last_tile' receives the last tile drawn (the original's D2). */
void test_menu::panel_draw(uint32_t panel_bits, uint32_t &loop_count, uint32_t &last_tile)
{
	uint16_t tile = 0, attribute = 0;
	uint16_t t2 = 0;

	uint32_t cell = 0x90C9A4u;
	uint32_t bit_numbers = test_menu_panel_draw_data_2_ADDRESS;
	set_low_byte(panel_bits, panel_state >> 24u);
	uint16_t count = 3u;
	cycles(40);
	do
	{
		tile = 0x30u;
		attribute = 3u;
		const uint32_t t1 = shl32(1u, (int)(DATA16(bit_numbers) & 0x1Fu));
		bit_numbers += 2u;
		cycles((panel_bits & t1) == 0u ? 40 : 38);
		if ((panel_bits & t1) != 0u)
		{
			tile = 0x31u;
			attribute = 0x1Bu;
			cycles(16);
		}
		io_write16(cell, tile);
		cell += 2u;
		io_write16(cell, attribute);
		t2 = count - 1u;
		count = t2;
		cell += 2u;
		cycles((t2 != 0xFFFFu) ? 26 : 30);
	} while (t2 != 0xFFFFu);
	cycles(16);
	set_low_word(loop_count, count);
	set_low_word(last_tile, tile);
}

/* Draws the panel's bits 0x10 and 0x20 (of the previous panel_state byte) at 0x90CFA4 and 0x90D1A4:
   '1' (attribute 0x1B) when set, else '0'. 'panel_bits' the long whose low word takes the previous panel bits (the
   original's D0). */
uint32_t test_menu::panel_label_put(uint32_t panel_bits)
{
	uint32_t panel_word = panel_bits;

	uint32_t cell = 0x90CFA4u;
	uint16_t tile = 0x30u;
	uint16_t attribute = 3u;
	set_low_word(panel_word, panel_state >> 16u);
	cycles((panel_word & 0x10u) == 0u ? 60 : 58);
	if ((panel_word & 0x10u) != 0u)
	{
		tile = 0x31u;
		attribute = 0x1Bu;
		cycles(16);
	}
	io_write16(cell, tile);
	io_write16(cell + 2u, attribute);
	cell = 0x90D1A4u;
	tile = 0x30u;
	attribute = 3u;
	cycles((panel_word & 0x20u) == 0u ? 64 : 62);
	if ((panel_word & 0x20u) != 0u)
	{
		tile = 0x31u;
		attribute = 0x1Bu;
		cycles(16);
	}
	io_write16(cell, tile);
	io_write16(cell + 2u, attribute);
	cycles(32);
	return panel_word;
}

/* Draws player 1's and player 2's inputs at 0x90CFA8 and 0x90D1A8. 'inputs' the long whose low word takes each
   player's inputs (the original's D0). */
void test_menu::inputs_draw(uint32_t inputs)
{
	uint32_t cell = 0x90CFA8u;
	set_low_word(inputs, p1_input);
	cycles(42);
	test_menu::input_bits_draw(inputs, cell);
	cell = 0x90D1A8u;
	set_low_word(inputs, p2_input);
	cycles(24);
	test_menu::input_bits_draw(inputs, cell);
}

/* Draws ten input bits of 'inputs' at 'cell', by the table 0x0CEA52. 'inputs' the input bits drawn (the original's
   D0). 'cell' where the bits are drawn (the original's A0). */
void test_menu::input_bits_draw(uint32_t inputs, uint32_t cell)
{
	const uint32_t bits = inputs;
	uint32_t put_at = cell;
	uint16_t t2 = 0;

	uint32_t bit_table = test_menu_input_bits_draw_data_2_ADDRESS;
	uint16_t count = 9u;
	cycles(16);
	do
	{
		uint16_t tile = 0x30u;
		uint16_t attribute = 3u;
		const uint32_t t1 = shl32(1u, (int)(DATA16(bit_table) & 0x1Fu));
		bit_table += 2u;
		cycles((bits & t1) == 0u ? 40 : 38);
		if ((bits & t1) != 0u)
		{
			tile = 0x31u;
			attribute = 0x1Bu;
			cycles(16);
		}
		io_write16(put_at, tile);
		put_at += 2u;
		io_write16(put_at, attribute);
		t2 = count - 1u;
		count = t2;
		put_at += 2u;
		cycles((t2 != 0xFFFFu) ? 26 : 30);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* The output page (page 0x2): the coin outputs and the panel's flip flag, driven by the players'
   buttons. Its steps by curr_gamestate (the table at 0x0CEA72). 'scratch' the menu's scratch long, handed back as
   the step leaves it (the original's D0). */
void test_menu::output_page(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;
	uint32_t work = scratch;
	set_low_word(work, test_menu_output_page_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::output_page_open(work, request_arg, ring_cursor);
		break;
	case RUN:
		test_menu::output_page_run();
		break;
	case CLOSE:
		test_menu::output_page_close();
		break;
	default:
		invalid_jump(test_menu_output_page_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* The output page's first step: clears the coin outputs' bits 1 and 2, sets 4 and 8, and draws its
   text (record 0x55). 'text_record' receives the text record drawn (the original's D0). */
void test_menu::output_page_open(uint32_t &text_record, uint32_t &request_arg, uint32_t &ring_cursor)
{
	curr_gamestate += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	coin_outputs &= ~1u;
	coin_outputs &= ~2u;
	coin_outputs |= 4u;
	coin_outputs |= 8u;
	text_record = 0x55u;
	cycles(106);
	tilemap_band_effect_fill(text_record, request_arg, ring_cursor);
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The output page's second step: both panel buttons leave; the panel's bit 0x10 sets the flip flag,
   player 1's buttons 0x10 and 0x20 toggle the outputs' bits 4 and 8, and player 2's button 0x10
   sets bit 1 (while bit 4 is set) when pressed and clears it when let go. */
void test_menu::output_page_run(void)
{
	cycles(18);
	const bool both_pressed = input_start_fresh_both();
	cycles((!both_pressed) ? 10 : 8);
	if (both_pressed)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(18);
	test_menu::panel_flag_set();
	cycles(18);
	test_menu::coin_outputs_toggle();
	cycles(10);
	uint8_t edge = (uint8_t)(~p2_input_prev & p2_input);    /* player 2's fresh presses */
	const uint8_t outputs = coin_outputs;
	cycles((outputs & 4u) == 0u ? 54 : 52);
	if ((outputs & 4u) != 0u)
	{
		cycles((edge & 0x10u) == 0u ? 20 : 18);
		if ((edge & 0x10u) != 0u)
		{
			coin_outputs |= 1u;
			cycles(20);
		}
	}
	edge = (uint8_t)(~p2_input & p2_input_prev);    /* and releases */
	cycles((edge & 0x10u) == 0u ? 48 : 46);
	if ((edge & 0x10u) != 0u)
	{
		coin_outputs &= ~1u;
		cycles(20);
	}
	cycles(16);
}

/* The output page's last step: back to the menu, the flip flag and the four outputs cleared. */
void test_menu::output_page_close(void)
{
	scene_step = 0u;
	panel_flip = 0u;
	coin_outputs &= ~1u;
	coin_outputs &= ~2u;
	coin_outputs &= ~4u;
	coin_outputs &= ~8u;
	cycles(128);
}

/* Toggles the coin outputs' bits 4 and 8 on player 1's newly pressed buttons 0x10 and 0x20. */
void test_menu::coin_outputs_toggle(void)
{
	const uint8_t pressed = (uint8_t)(~p1_input_prev & p1_input);
	cycles((pressed & 0x10u) == 0u ? 48 : 46);
	if ((pressed & 0x10u) != 0u)
	{
		coin_outputs ^= 4u;
		cycles(20);
	}
	cycles((pressed & 0x20u) == 0u ? 20 : 18);
	if ((pressed & 0x20u) != 0u)
	{
		coin_outputs ^= 8u;
		cycles(20);
	}
	cycles(16);
}

/* Sets panel_flip to 0x80 while the panel's bit 0x10 (bit 0x10000000 of panel_state) is set, else
   clears it. */
void test_menu::panel_flag_set(void)
{
	const uint8_t panel = (uint8_t)(panel_state >> 24u);
	cycles((panel & 0x10u) == 0u ? 32 : 30);
	if ((panel & 0x10u) == 0u)
	{
		panel_flip = 0u;
		cycles(32);
		return;
	}
	panel_flip = 0x80u;
	cycles(32);
}

/* The configuration page (page 0x4): the coinage, difficulty, sound, continue, free play, flip
   screen and turbo settings, the region's defaults, and the row that saves them and leaves. Its
   steps by curr_gamestate (the table at 0x0CEB5A). 'work' the menu's scratch long (the original's D0). 'request_arg'
   the spawn request's argument the steps hand on (the original's D1). 'ring_cursor' the spawn request's ring cursor
   the steps hand on (the original's D2). */
void test_menu::config_page(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;
	const uint16_t jump_word = test_menu_config_page_table[(int16_t)step / 2];

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::config_page_open(work, request_arg, ring_cursor);
		return;
	case RUN:
		test_menu::config_page_run(work, request_arg, ring_cursor);
		return;
	case CLOSE:
		test_menu::config_page_save(work, request_arg, ring_cursor);
		return;
	default:
		invalid_jump(test_menu_config_page_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The configuration page's first step: marks a page open, puts the cursor on the first row, draws
   the page's text (record 0x18), keeps a copy of each setting and draws their values. 'text_record' receives the
   text record drawn (the original's D0). */
void test_menu::config_page_open(uint32_t &text_record, uint32_t &request_arg, uint32_t &ring_cursor)
{
	curr_gamestate += 2u;
	test_menu_open = 1u;
	test_option_cursor = 0u;
	cycles(66);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	text_record = 0x18u;
	cycles(26);
	tilemap_band_effect_fill(text_record, request_arg, ring_cursor);
	test_saved_region_option = region8_option;
	test_saved_continue = continue_enable;
	test_saved_82de = cfg_flip_screen;
	test_saved_demo_sound = cfg_demo_sound;
	test_saved_sound_stereo = cfg_sound_stereo;
	test_saved_82d2 = (uint8_t)difficulty_setting;
	test_saved_turbo = turbo;
	test_saved_free_play = cfg_free_play;
	cycles(178);
	test_option_values_draw(text_record, request_arg, ring_cursor);
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The configuration page's second step: player 1's input (with key repeat) moves the cursor and
   changes the setting on its row (by the table at 0x0CEBE6), the values are redrawn, and the panel's
   button 0x10 on the last row saves and leaves. 'work' receives the panel's fresh bits (the original's D0).
   'request_arg' receives the last text line's attribute (the original's D1). 'ring_cursor' receives the last text
   tile (the original's D2). */
void test_menu::config_page_run(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	uint32_t input_word = 0, panel_bits = 0;

	cycles(18);
	input_word = input_p1_repeat_filter(input_word);
	const uint8_t input = (uint8_t)(uint16_t)input_word;
	cycles(22);
	test_option_cursor_step(input);
	const uint16_t row = test_option_cursor;
	const uint16_t jump_word = test_menu_config_page_run_table[(int16_t)row / 2];
	cycles(48);
	switch (row)
	{
	case OPTION_COINAGE:
		test_menu::coinage_option_step(input);
		break;
	case OPTION_CONTINUE:
		test_option_toggle_continue(input);
		break;
	case OPTION_FREE_PLAY:
		test_option_toggle_free_play(input);
		break;
	case OPTION_DIFFICULTY:
		test_option_difficulty_step(input);
		break;
	case OPTION_TURBO:
		test_option_step_turbo(input);
		break;
	case OPTION_FLIP_SCREEN:
		test_option_toggle_flip_screen(input);
		break;
	case OPTION_STEREO:
		test_option_toggle_stereo(input);
		break;
	case OPTION_DEMO_SOUND:
		test_option_toggle_demo_sound(input);
		break;
	case OPTION_DEFAULTS:
		test_option_load_defaults();
		break;
	case OPTION_SAVE_EXIT:
		test_menu::config_save_row_nop();
		break;
	default:
		invalid_jump(test_menu_config_page_run_table_ADDRESS + (int16_t)jump_word);
	}
	cycles(18);
	test_option_values_draw(panel_bits, request_arg, ring_cursor);
	const uint16_t row_now = test_option_cursor;
	cycles((row_now != OPTION_SAVE_EXIT) ? 26 : 24);
	if (row_now == OPTION_SAVE_EXIT)
	{
		cycles(18);
		panel_bits = input_panel_edge(panel_bits);
		cycles((panel_bits & 0x10u) == 0u ? 20 : 18);
		if ((panel_bits & 0x10u) != 0u)
		{
			curr_gamestate += 2u;
			cycles(16);
		}
	}
	cycles(16);
	work = panel_bits;
}

/* The coinage row: steps the coinage setting region8_option (even, wrapping) down on input bit 2 or
   up on bit 1 or 0x10. On a region 8 board it runs to 0x16, the setting 0x12 there only with ROM
   option 6; elsewhere to 0x12 (0x10 outside region 2 without ROM option 6), the last setting being
   free play. The setting 0x12 on region 8, or the last elsewhere, sets free_play; 0x10 makes a start
   cost a credit less and turns the continue on; then both coin slots' coinage come from the table at
   0x008536 by the setting. */
void test_menu::coinage_option_step(uint8_t input)
{
	uint8_t last_setting = 0;

	const uint16_t t1 = region;
	cycles((t1 == 8u) ? 26 : 28);
	if (t1 == 8u)
	{
		last_setting = 0x16u;
		cycles((input & 2u) != 0u ? 28 : 26);
		if ((input & 2u) != 0u)
		{
			const uint8_t t2 = region8_option;
			cycles((int8_t)t2 <= 0 ? 22 : 20);
			if ((int8_t)t2 <= 0)
			{
				region8_option = last_setting;
				cycles(22);
			}
			else
			{
				region8_option -= 2u;
				const uint8_t t3 = region8_option;
				cycles((t3 != 0x12u) ? 42 : 40);
				if (t3 == 0x12u)
				{
					const uint8_t t4 = rom_option_6;
					cycles((t4 != 0u) ? 22 : 20);
					if (t4 == 0u)
					{
						region8_option = 0x10u;
						cycles(16);
					}
				}
				cycles(10);
			}
		}
		else
		{
			cycles((input & 1u) != 0u ? 20 : 18);
			if ((input & 1u) == 0u)
			{
				cycles((input & 0x10u) != 0u ? 20 : 18);
				if ((input & 0x10u) == 0u)
				{
					cycles(16);
					return;
				}
			}
			const uint8_t t5 = region8_option;
			cycles((int8_t)last_setting <= (int8_t)t5 ? 22 : 20);
			if ((int8_t)last_setting <= (int8_t)t5)
			{
				region8_option = 0u;
				cycles(16);
			}
			else
			{
				region8_option += 2u;
				const uint8_t t6 = region8_option;
				cycles((t6 != 0x12u) ? 42 : 40);
				if (t6 == 0x12u)
				{
					const uint8_t t7 = rom_option_6;
					cycles((t7 != 0u) ? 22 : 20);
					if (t7 == 0u)
					{
						region8_option = 0x14u;
						cycles(16);
					}
				}
				cycles(10);
			}
		}
		free_play = 0u;
		const uint8_t t8 = region8_option;
		cycles((t8 != 0x12u) ? 42 : 40);
		if (t8 == 0x12u)
		{
			free_play = 1u;
			cycles(16);
		}
		start_cost_less_1 = 0u;
		const uint8_t t9 = region8_option;
		cycles((t9 != 0x10u) ? 42 : 40);
		if (t9 == 0x10u)
		{
			start_cost_less_1 = 1u;
			continue_enable = 1u;
			cycles(32);
		}
		const uint16_t coinage = TABLE16(test_menu_coinage_option_step_data_2, region8_option);
		coinage_1 = coinage;
		coinage_2 = coinage;
		cycles(82);
		return;
	}
	last_setting = 0x12u;
	const uint16_t t10 = region;
	cycles((t10 == 2u) ? 34 : 32);
	if (t10 != 2u)
	{
		const uint8_t t11 = rom_option_6;
		cycles((t11 != 0u) ? 22 : 20);
		if (t11 == 0u)
		{
			last_setting = 0x10u;
			cycles(8);
		}
	}
	cycles((input & 2u) != 0u ? 20 : 18);
	if ((input & 2u) != 0u)
	{
		const uint8_t t12 = region8_option;
		cycles((int8_t)t12 <= 0 ? 22 : 20);
		if ((int8_t)t12 <= 0)
		{
			region8_option = last_setting;
			cycles(22);
		}
		else
		{
			region8_option -= 2u;
			cycles(26);
		}
	}
	else
	{
		cycles((input & 1u) != 0u ? 20 : 18);
		if ((input & 1u) == 0u)
		{
			cycles((input & 0x10u) != 0u ? 20 : 18);
			if ((input & 0x10u) == 0u)
			{
				cycles(16);
				return;
			}
		}
		const uint8_t t13 = region8_option;
		cycles((int8_t)last_setting <= (int8_t)t13 ? 22 : 20);
		if ((int8_t)last_setting <= (int8_t)t13)
		{
			region8_option = 0u;
			cycles(16);
		}
		else
		{
			region8_option += 2u;
			cycles(26);
		}
	}
	free_play = 0u;
	const uint8_t t14 = region8_option;
	cycles((last_setting != t14) ? 38 : 36);
	if (last_setting == t14)
	{
		free_play = 1u;
		cycles(16);
	}
	start_cost_less_1 = 0u;
	const uint8_t t15 = region8_option;
	cycles((t15 != 0x10u) ? 42 : 40);
	if (t15 == 0x10u)
	{
		start_cost_less_1 = 1u;
		continue_enable = 1u;
		cycles(32);
	}
	const uint16_t coinage = TABLE16(test_menu_coinage_option_step_data_2, region8_option);
	coinage_1 = coinage;
	coinage_2 = coinage;
	cycles(82);
}

/* The last row of the configuration page changes nothing (config_page_run saves and leaves on it). */
void test_menu::config_save_row_nop(void)
{
	cycles(16);
}

/* The configuration page's last step: draws texts 0xC5 and 0x44, saves the settings and goes back to
   the menu. 'coinage_index' the text records drawn, then the settings' coinage index (the original's D0). */
void test_menu::config_page_save(uint32_t &coinage_index, uint32_t &coinage_word, uint32_t &output_word)
{
	uint32_t ignored = 0, ignored_2 = 0;

	coinage_index = 0xC5u;
	cycles(26);
	tilemap_band_effect_fill(coinage_index, ignored, ignored_2);
	coinage_index = 0x44u;
	cycles(26);
	tilemap_band_effect_fill(coinage_index, coinage_word, output_word);
	cycles(20);
	settings_save(coinage_index, coinage_word, output_word);
	test_menu_open = 0u;
	scene_step = 0u;
	cycles(48);
}

/* The memory page (page 0x6): checks the work RAM, the graphics RAM, the QSound RAM, the EEPROM and
   the add-on board's RAM once, then goes back to the menu. Its steps by curr_gamestate (the table at
   0x0CF078). 'work' the menu's scratch long (the original's D0). 'request_arg' the spawn request's argument, its low
   word the step's jump word (the original's D1). */
void test_menu::memory_page(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;

	set_low_word(request_arg, test_menu_memory_page_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case MEMORY_OPEN:
		test_menu::memory_page_open(work, request_arg, ring_cursor);
		return;
	case MEMORY_CHECK:
		test_menu::memory_page_check(work, request_arg, ring_cursor);
		return;
	default:
		invalid_jump(test_menu_memory_page_table_ADDRESS + (int16_t)request_arg);
	}
}

/* The memory page's first step: marks a page open and draws its text (record 2, and 0x63 with the
   add-on board). 'text_record' receives the text record drawn (the original's D0). */
void test_menu::memory_page_open(uint32_t &text_record, uint32_t &request_arg, uint32_t &ring_cursor)
{
	curr_gamestate += 2u;
	test_menu_open = 1u;
	cycles(50);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	text_record = 2u;
	cycles(26);
	tilemap_band_effect_fill(text_record, request_arg, ring_cursor);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		text_record = 0x63u;
		cycles(26);
		tilemap_band_effect_fill(text_record, request_arg, ring_cursor);
	}
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The memory page's second step: each check, from its first word up to its end, puts its result ("OK" or
   "BAD") where its result long says: the work RAM 0xFF0000-0xFFFFFF, the graphics RAM 0x900000-0x92FFFF (words), the
   QSound RAM 0x618000-0x619FFF (bytes, with 0x619FFB cleared first), the EEPROM (0x88 in 0x619FFB
   first) and, with the add-on board, its RAM 0x660000-0x663FFF. Then a second's wait and back to the
   menu. 'work' receives the checks' last pattern, then the wait (the original's D0). 'ring_cursor' receives the
   add-on check's offset, then the spawn request's ring cursor (the original's D2). */
void test_menu::memory_page_check(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	work = 0;

	curr_gamestate += 2u;
	uint32_t start_at = 0xFF0000u;
	uint32_t result_at = test_menu_memory_page_check_data_2_ADDRESS;
	uint32_t end_at = 0x1000000u;
	cycles(74);
	work = test_menu::ram_check(start_at, end_at, result_at);
	start_at = 0x900000u;
	end_at = 0x930000u;
	result_at = test_menu_memory_page_check_data_3_ADDRESS;
	uint8_t mode = 0u;    /* words */
	cycles(54);
	test_menu::ram_check_b(mode, work, start_at, end_at, result_at);
	io_write8(QSOUND_RAM_619FFB, 0u);
	start_at = 0x618000u;
	end_at = 0x61A000u;
	result_at = test_menu_memory_page_check_data_4_ADDRESS;
	mode = 1u;    /* the odd bytes */
	cycles(74);
	test_menu::ram_check_b(mode, work, start_at, end_at, result_at);
	io_write8(QSOUND_RAM_619FFB, 0x88u);
	mode = 0xFFu;    /* the EEPROM */
	cycles(46);
	test_menu::ram_check_b(mode, work, start_at, end_at, result_at);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		start_at = 0x660000u;
		end_at = EXTRA_RAM_664000;
		result_at = test_menu_memory_page_check_data_5_ADDRESS;
		cycles(50);
		ring_cursor = test_menu::ram_pattern_check(start_at, end_at, result_at);
	}
	set_low_word(work, 0x3Cu);
	cycles(26);
	task_sleep((uint16_t)work);
	cycles(18);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	test_menu_open = 0u;
	scene_step = 0u;
	cycles(48);
}

/* The work RAM's check: from 'first' up to 'end_at', four times for each word with the interrupts masked, writes
   1, reads it back and puts the word back; puts "BAD" at the first word that does not hold 1, else
   "OK", where the long at 'result_at' says. 'first' the first word checked (the original's A0). 'end_at' the end of the
   memory checked (the original's A1). 'result_at' the long that says where the result goes (the original's A2). */
uint32_t test_menu::ram_check(uint32_t first, uint32_t end_at, uint32_t result_at)
{
	uint32_t ipl_level = 0;
	uint32_t check_at = first;
	const uint32_t check_end = end_at;
	const uint32_t result_ptr = result_at;
	uint16_t t2 = 0;

	do
	{
		uint16_t count = 3u;
		cycles(12);
		do
		{
			const uint16_t original = mem_read16(check_at);
			ipl_level = 1u;
			cycles(44);
			task_set_ipl(ipl_level);
			mem_write16(check_at, 1u);
			const uint16_t t1 = mem_read16(check_at);
			cycles((1u != t1) ? 26 : 24);
			if (1u != t1)
			{
				ipl_level = 0u;
				cycles(22);
				task_set_ipl(ipl_level);
				test_menu::ram_error_put(result_ptr);
				return ipl_level;
			}
			mem_write16(check_at, original);
			ipl_level = 0u;
			cycles(30);
			task_set_ipl(ipl_level);
			t2 = count - 1u;
			count = t2;
			cycles((t2 != 0xFFFFu) ? 14 : 18);
		} while (t2 != 0xFFFFu);
		check_at += 2u;
		cycles((check_end != check_at) ? 24 : 22);
	} while (check_end != check_at);
	cycles(10);
	uint32_t mark_at = mem_read32(result_ptr);
	mem_write16(mark_at, 0x4Fu);
	mem_write16(mark_at + 2u, 3u);
	mark_at += 0x80u;
	mem_write16(mark_at, 0x4Bu);
	mem_write16(mark_at + 2u, 3u);
	cycles(92);
	return ipl_level;
}

/* A memory check from 'start_at' up to 'end_at': for each word writes the four patterns of test_menu_ram_check_b_data
   in turn (as words for 'mode' 0, into the odd byte otherwise), reads each back and puts the word back.
   For 'mode' negative it is the EEPROM's check instead (eeprom_pattern_test), reported at the place
   test_menu_ram_check_b_data_2 says. Puts "BAD" at the first failure, else "OK", where the long at 'result_at'
   says. 'mode' 0 for words, positive for the odd bytes, negative for the EEPROM (the original's D6). 'pattern'
   receives the last pattern written (the original's D0). 'start_at' the first word checked; comes back as the
   screen address after the mark (the original's A0). 'end_at' the end of the memory checked (the original's A1).
   'result_at' the long that says where the result goes (the original's A2). */
void test_menu::ram_check_b(uint8_t mode, uint32_t &pattern, uint32_t &start_at, uint32_t &end_at, uint32_t &result_at)
{
	uint32_t address = start_at;
	bool zero = false;
	uint32_t mark_at = 0;
	uint16_t t3 = 0;

	do
	{
		cycles((int8_t)mode < 0 ? 14 : 16);
		if ((int8_t)mode < 0)
		{
			cycles(20);
			end_at = eeprom_pattern_test(pattern, zero);
			cycles((!zero) ? 10 : 8);
			if (!zero)
			{
				result_at = test_menu_ram_check_b_data_2_ADDRESS;
				cycles(18);
				mark_at = test_menu::ram_error_put(result_at);
				start_at = mark_at;
				return;
			}
			result_at = test_menu_ram_check_b_data_2_ADDRESS;
			cycles(18);
			break;
		}
		uint16_t count = 3u;
		uint32_t pattern_offset = 0u;
		cycles(12);
		do
		{
			const uint16_t original = io_read16(address);
			set_low_word(pattern, test_menu_ram_check_b_data[(int16_t)pattern_offset / 2]);
			cycles((uint8_t)mode != 0u ? 36 : 34);
			if ((uint8_t)mode != 0u)
			{
				io_write8(address + 1u, pattern);
				const uint8_t t1 = io_read8(address + 1u);
				cycles((uint8_t)pattern == t1 ? 34 : 32);
				if ((uint8_t)pattern != t1)
				{
					cycles(10);
					mark_at = test_menu::ram_error_put(result_at);
					start_at = mark_at;
					return;
				}
			}
			else
			{
				io_write16(address, pattern);
				const uint16_t t2 = io_read16(address);
				cycles((uint16_t)pattern == t2 ? 26 : 24);
				if ((uint16_t)pattern != t2)
				{
					cycles(10);
					mark_at = test_menu::ram_error_put(result_at);
					start_at = mark_at;
					return;
				}
			}
			io_write16(address, original);
			pattern_offset = (uint16_t)(pattern_offset + 2u);
			t3 = count - 1u;
			count = t3;
			cycles((t3 != 0xFFFFu) ? 22 : 26);
		} while (t3 != 0xFFFFu);
		address += 2u;
		cycles((end_at != address) ? 24 : 22);
	} while (end_at != address);
	mark_at = mem_read32(result_at);
	mem_write16(mark_at, 0x4Fu);
	mem_write16(mark_at + 2u, 3u);
	mark_at += 0x80u;
	mem_write16(mark_at, 0x4Bu);
	mem_write16(mark_at + 2u, 3u);
	cycles(92);
	start_at = mark_at;
}

/* Puts the memory checks' "BAD" (attribute 0x1B) where the long at 'result_at' says. 'result_at' the long that says
   where the result goes (the original's A2). */
uint32_t test_menu::ram_error_put(uint32_t result_at)
{
	uint32_t cell = mem_read32(result_at);
	mem_write16(cell, 0x42u);
	mem_write16(cell + 2u, 0x1Bu);
	cell += 0x80u;
	mem_write16(cell, 0x41u);
	mem_write16(cell + 2u, 0x1Bu);
	cell += 0x80u;
	mem_write16(cell, 0x44u);
	mem_write16(cell + 2u, 0x1Bu);
	cycles(128);
	return cell;
}

/* The add-on board's RAM check: from 'first' up to 'end_at', writes the four patterns from 0x0CF202 to each word
   and reads each back (its low byte), putting the word back; puts "BAD" at the first failure, else
   "OK", where the long at 'result_at' says. 'first' the first word checked (the original's A0). 'end_at' the end of the
   memory checked (the original's A1). 'result_at' the long that says where the result goes (the original's A2). */
uint32_t test_menu::ram_pattern_check(uint32_t first, uint32_t end_at, uint32_t result_at)
{
	uint32_t pattern_offset = 0;
	uint32_t check_at = first;
	const uint32_t check_end = end_at;
	const uint32_t result_ptr = result_at;
	uint16_t t1 = 0;

	do
	{
		uint16_t count = 3u;
		pattern_offset = 0u;
		cycles(12);
		do
		{
			const uint16_t original = io_read16(check_at);
			const uint16_t pattern = test_menu_ram_pattern_check_data[(int16_t)pattern_offset / 2];
			io_write16(check_at, pattern);
			const uint8_t read_back = (uint8_t)io_read16(check_at);
			cycles((uint8_t)pattern != (uint8_t)read_back ? 52 : 50);
			if ((uint8_t)pattern != (uint8_t)read_back)
			{
				test_menu::ram_error_put(result_ptr);
				return pattern_offset;
			}
			io_write16(check_at, original);
			pattern_offset = (uint16_t)(pattern_offset + 2u);
			t1 = count - 1u;
			count = t1;
			cycles((t1 != 0xFFFFu) ? 22 : 26);
		} while (t1 != 0xFFFFu);
		check_at += 2u;
		cycles((check_end != check_at) ? 24 : 22);
	} while (check_end != check_at);
	cycles(10);
	uint32_t mark_at = mem_read32(result_ptr);
	mem_write16(mark_at, 0x4Fu);
	mem_write16(mark_at + 2u, 3u);
	mark_at += 0x80u;
	mem_write16(mark_at, 0x4Bu);
	mem_write16(mark_at + 2u, 3u);
	cycles(92);
	return pattern_offset;
}

/* The sound page (page 0x8): player 1 picks a sound code and plays or stops it, until the panel's
   buttons 0x10 and 0x20 are pressed together. Its steps by game_step_c (the table at 0x0D24AA). 'work' the menu's
   scratch long (the original's D0). 'ring_cursor' the spawn request's ring cursor the steps hand on (the original's
   D2). */
void test_menu::sound_page(uint32_t &work, uint32_t &origin_y, uint32_t &ring_cursor, uint32_t &tile_count)
{
	cycles(12);
	const uint16_t step = game_step_c;
	const uint16_t jump_word = test_menu_sound_page_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::sound_page_open(work, origin_y, ring_cursor, tile_count);
		return;
	case RUN:
		test_menu::sound_page_run(work, origin_y, ring_cursor, tile_count);
		return;
	case CLOSE:
		test_menu::sound_page_close(work, origin_y, ring_cursor, tile_count);
		return;
	default:
		invalid_jump(test_menu_sound_page_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The colour page (page 0xA): bars of the sixteen palettes 0x10-0x1F until both panel buttons are
   pressed. Its steps by curr_gamestate (the table at 0x0CF256). 'scratch' the menu's scratch long, handed back as
   the step leaves it (the original's D0). */
void test_menu::color_page(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;
	uint32_t work = scratch;
	set_low_word(work, test_menu_color_page_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case COLOR_OPEN:
		test_menu::color_page_open(work, request_arg, ring_cursor);
		break;
	case COLOR_DRAW:
		test_menu::color_page_draw(request_arg, ring_cursor);
		break;
	case COLOR_RUN:
		test_menu::color_page_run(work, request_arg, ring_cursor);
		break;
	default:
		invalid_jump(test_menu_color_page_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* The colour page's first step: draws its text (record 1) and uploads the tile map
   (tilemap_upload_16lw). 'text_record' receives the text record drawn (the original's D0). */
void test_menu::color_page_open(uint32_t &text_record, uint32_t &request_arg, uint32_t &ring_cursor)
{
	cycles(18);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	text_record = 1u;
	cycles(26);
	tilemap_band_effect_fill(text_record, request_arg, ring_cursor);
	curr_gamestate += 2u;
	cycles(26);
	tilemap_upload_16lw();
}

/* The colour page's second step: from 0x90C524, for each palette 0x10-0x1F two rows of the tiles
   0x11-0x14, four of each. 'request_arg' receives the spawn request's argument's low word (the original's D1).
   'ring_cursor' receives the spawn request's ring cursor's low word (the original's D2). */
void test_menu::color_page_draw(uint32_t &request_arg, uint32_t &ring_cursor)
{
	uint32_t posted_arg = 0;

	uint32_t row = 0x90C524u;
	uint16_t palette = 0x10u;
	uint16_t count = 3u;
	uint16_t count_2 = 3u;
	uint16_t count_3 = 1u;
	uint16_t count_4 = 0xFu;
	cycles(52);
	for (;;)
	{
		uint16_t tile = 0x11u;
		uint32_t cell = row;
		cycles(16);
		for (;;)
		{
			io_write16(cell, tile);
			cell += 2u;
			io_write16(cell, palette);
			const uint16_t t1 = count - 1u;
			count = t1;
			cell += 2u;
			cycles((t1 != 0xFFFFu) ? 26 : 30);
			if (t1 == 0xFFFFu)
			{
				tile++;
				cell += 4u;
				count = 3u;
				const uint16_t t2 = count_2 - 1u;
				count_2 = t2;
				cycles((t2 != 0xFFFFu) ? 30 : 34);
				if (t2 != 0xFFFFu)
					continue;
				break;
			}
		}
		count_2 = 3u;
		row += 0x80u;
		const uint16_t t3 = count_3 - 1u;
		count_3 = t3;
		cycles((t3 != 0xFFFFu) ? 26 : 30);
		if (t3 == 0xFFFFu)
		{
			count_3 = 1u;
			palette++;
			const uint16_t t4 = count_4 - 1u;
			count_4 = t4;
			cycles((t4 != 0xFFFFu) ? 22 : 26);
			if (t4 != 0xFFFFu)
				continue;
			break;
		}
	}
	curr_gamestate += 2u;
	cycles(26);
	const uint32_t new_cursor = spawn_request_c10_and_wait(posted_arg);
	set_low_word(request_arg, posted_arg);
	set_low_word(ring_cursor, new_cursor);
}

/* The colour page's last step: on both panel buttons, back to the menu with the menu's tiles reloaded.
   'block_offset' the loaded block's offset (the original's D0). 'request_arg' the request's argument (2), handed
   back (the original's D1). 'ring_cursor' the spawn ring's write cursor left (the original's D2). */
void test_menu::color_page_run(uint32_t &block_offset, uint32_t &request_arg, uint32_t &ring_cursor)
{
	cycles(18);
	const bool both_pressed = input_start_fresh_both();
	cycles((!both_pressed) ? 10 : 8);
	if (!both_pressed)
		cycles(16);
	else
	{
		scene_step = 0u;
		cycles(34);
		ring_cursor = spawn_request_c00_and_wait(request_arg);
		cycles(10);
		block_offset = gfxram::block_load_at_0400_14();
	}
}

/* The grid page (page 0xC): the tile map at 0x904000 filled with one tile inside a frame of objects,
   until both panel buttons are pressed. Its steps by curr_gamestate (the table at 0x0CF2E6). 'request_arg' the spawn
   request's argument the steps hand on (the original's D1). 'ring_cursor' the spawn request's ring cursor the steps
   hand on (the original's D2). */
void test_menu::grid_page(uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;
	const uint16_t jump_word = test_menu_grid_page_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case OPEN:
		ring_cursor = test_menu::grid_page_open(request_arg);
		break;
	case RUN:
		test_menu::grid_page_run();
		break;
	case CLOSE:
		test_menu::grid_page_close();
		break;
	default:
		invalid_jump(test_menu_grid_page_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The grid page's first step: fills 14 columns of 24 rows of the tile map from 0x904038 with tile
   0x2004, then writes the frame's objects into the object RAM at 0x708FB0 and 0x910000 alike: a row
   of 24 along the top (y 0x10) and one along the bottom (y 0xE0, flipped), a column of 14 down the
   left (x 0x40) and one down the right (x 0x1B0, flipped), and posts the object copy. 'request_arg' the spawn
   request's argument (the original's D1). Returns the spawn request's ring cursor (the original's D2). */
uint32_t test_menu::grid_page_open(uint32_t &request_arg)
{
	uint32_t posted_arg = 0;
	uint16_t t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0;

	curr_gamestate += 2u;
	cycles(34);
	uint32_t ring_cursor = spawn_request_c00_and_wait(request_arg);
	uint32_t at = 0x904038u;
	uint16_t count_2 = 0xDu;
	cycles(20);
	do
	{
		uint16_t count_3 = 0x17u;
		cycles(8);
		do
		{
			io_write16(at, 0x2004u);
			io_write16(at + 2u, 0u);
			t1 = count_3 - 1u;
			count_3 = t1;
			at += 0x40u;
			cycles((t1 != 0xFFFFu) ? 46 : 50);
		} while (t1 != 0xFFFFu);
		t2 = count_2 - 1u;
		count_2 = t2;
		at -= 0x604u;
		cycles((t2 != 0xFFFFu) ? 22 : 26);
	} while (t2 != 0xFFFFu);
	at = 0x708FB0u;
	uint32_t mirror = 0x910000u;
	uint16_t y = 0x10u;
	uint16_t x = 0x40u | put_bank;
	uint16_t count = 0x17u;
	cycles(60);
	do
	{
		io_write16(at, x);
		io_write16(mirror, x);
		at += 2u;
		io_write16(at, y);
		mirror += 2u;
		io_write16(mirror, y);
		at += 2u;
		io_write16(at, 0x809Fu);
		mirror += 2u;
		io_write16(mirror, 0x809Fu);
		at += 2u;
		io_write16(at, 0x1Fu);
		mirror += 2u;
		io_write16(mirror, 0x1Fu);
		x += 0x10u;
		t3 = count - 1u;
		count = t3;
		at += 2u;
		mirror += 2u;
		cycles((t3 != 0xFFFFu) ? 98 : 102);
	} while (t3 != 0xFFFFu);
	y = 0xE0u;
	x = 0x40u | put_bank;
	count = 0x17u;
	cycles(36);
	do
	{
		io_write16(at, x);
		io_write16(mirror, x);
		at += 2u;
		io_write16(at, y);
		mirror += 2u;
		io_write16(mirror, y);
		at += 2u;
		io_write16(at, 0x809Fu);
		mirror += 2u;
		io_write16(mirror, 0x809Fu);
		at += 2u;
		io_write16(at, 0x5Fu);
		mirror += 2u;
		io_write16(mirror, 0x5Fu);
		x += 0x10u;
		t4 = count - 1u;
		count = t4;
		at += 2u;
		mirror += 2u;
		cycles((t4 != 0xFFFFu) ? 98 : 102);
	} while (t4 != 0xFFFFu);
	y = 0x10u;
	x = 0x40u | put_bank;
	count = 0xDu;
	cycles(36);
	do
	{
		io_write16(at, x);
		io_write16(mirror, x);
		at += 2u;
		io_write16(at, y);
		mirror += 2u;
		io_write16(mirror, y);
		at += 2u;
		io_write16(at, 0x809Eu);
		mirror += 2u;
		io_write16(mirror, 0x809Eu);
		at += 2u;
		io_write16(at, 0x1Fu);
		mirror += 2u;
		io_write16(mirror, 0x1Fu);
		y += 0x10u;
		t5 = count - 1u;
		count = t5;
		at += 2u;
		mirror += 2u;
		cycles((t5 != 0xFFFFu) ? 98 : 102);
	} while (t5 != 0xFFFFu);
	y = 0x10u;
	x = 0x1B0u | put_bank;
	count = 0xDu;
	cycles(36);
	do
	{
		io_write16(at, x);
		io_write16(mirror, x);
		at += 2u;
		io_write16(at, y);
		mirror += 2u;
		io_write16(mirror, y);
		at += 2u;
		io_write16(at, 0x809Eu);
		mirror += 2u;
		io_write16(mirror, 0x809Eu);
		at += 2u;
		io_write16(at, 0x3Fu);
		mirror += 2u;
		io_write16(mirror, 0x3Fu);
		y += 0x10u;
		t6 = count - 1u;
		count = t6;
		at += 2u;
		mirror += 2u;
		cycles((t6 != 0xFFFFu) ? 98 : 102);
	} while (t6 != 0xFFFFu);
	cycles(18);
	objram_copy_req_post();
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(posted_arg);
	set_low_word(request_arg, posted_arg);
	return ring_cursor;
}

/* The grid page's second step: waits for both panel buttons. */
void test_menu::grid_page_run(void)
{
	cycles(18);
	const bool both_pressed = input_start_fresh_both();
	cycles((!both_pressed) ? 10 : 8);
	if (both_pressed)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The grid page's last step: back to the menu. */
void test_menu::grid_page_close(void)
{
	scene_step = 0u;
	cycles(32);
}

/* The viewer page (page 0xE): a list of four tile viewers (and a row back to the menu) and the viewer
   chosen. Its steps by curr_gamestate (the table at 0x0CF40E). 'scratch' the menu's scratch long, handed back as the
   step leaves it (the original's D0). 'request_arg' the spawn request's argument the steps hand on (the original's
   D1). */
void test_menu::viewer_page(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = curr_gamestate;
	uint32_t work = scratch;
	set_low_word(work, test_menu_viewer_page_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case VIEWER_LIST_OPEN:
		test_menu::viewer_page_open(work, request_arg, ring_cursor);
		break;
	case VIEWER_LIST_CHOOSE:
		request_arg = test_menu::viewer_page_choose(request_arg);
		break;
	case VIEWER_RUN:
		test_menu::viewer_page_run(work, request_arg, ring_cursor);
		break;
	default:
		invalid_jump(test_menu_viewer_page_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* The viewer page's first step: draws the list (text 7), clears the viewers' cursor, address, flags,
   index and mode, and puts the list's cursor on the last viewer chosen. 'work' receives the text record, then the
   palette load's result (the original's D0). */
void test_menu::viewer_page_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	work = 0;

	curr_gamestate += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	test_viewer_objects_mode = 0u;
	work = 7u;
	cycles(42);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	stage_number = 0x13u;
	cycles(34);
	work = palette_page_load();
	test_viewer_cursor = 0u;
	test_viewer_address = 0u;
	test_viewer_flags = 0u;
	test_viewer_index = 0u;
	test_menu_saved_step = game_step_b;
	game_step_c = 0u;
	test_viewer_mode = 0u;
	const uint32_t rows = test_menu_viewer_page_open_data_2_ADDRESS;
	bool zero = false;
	cycles(142);
	row_cursor_mark((uint8_t)work, rows, request_arg, zero);
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* The viewer page's second step: moves the list's cursor over its five rows and, on player 1's button
   0x10, runs the viewer it is on (game_step_b). A quirk: it reads the rows' addresses from the
   menu's table (test_menu_data, 0x0CE696) where the first step marked the row by the list's own
   (0x0CF45C). 'row_limit' the list's last row; comes back as the marked row's offset (the original's D1). */
uint32_t test_menu::viewer_page_choose(uint32_t row_limit)
{
	uint32_t marked_row = row_limit;
	bool not_fired = false;

	const uint32_t rows = test_menu_data_ADDRESS;
	set_low_word(marked_row, 8u);    /* the last row */
	cycles(34);
	row_cursor_step(rows, marked_row, not_fired);
	cycles(not_fired ? 10 : 8);
	if (!not_fired)
	{
		game_step_b = test_menu_saved_step;
		curr_gamestate += 2u;
		cycles(36);
	}
	cycles(16);
	return marked_row;
}

/* The viewer page's third step: runs the viewer chosen (game_step_b) by the table at 0x0CF496. 'work' the menu's
   scratch long, its low word the viewer's jump word (the original's D0). 'ring_cursor' the spawn request's ring
   cursor the viewers hand on (the original's D2). */
void test_menu::viewer_page_run(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t chosen = game_step_b;

	set_low_word(work, test_menu_viewer_page_run_table[(int16_t)chosen / 2]);
	cycles(40);
	switch (chosen)
	{
	case VIEWER_A:
		test_menu::viewer_a(work, request_arg, ring_cursor);
		return;
	case VIEWER_B:
		test_menu::viewer_b(work, request_arg, ring_cursor);
		return;
	case VIEWER_C:
		test_menu::viewer_c(work, request_arg, ring_cursor);
		return;
	case VIEWER_D:
		test_menu::viewer_d(work, request_arg, ring_cursor);
		return;
	case VIEWER_EXIT:
		test_menu::viewer_page_close();
		return;
	default:
		invalid_jump(test_menu_viewer_page_run_table_ADDRESS + (int16_t)work);
	}
}

/* Viewer A: the objects, a grid of 8 rows of 16 from the address (two layouts by test_viewer_mode), with
   their palettes from block test_viewer_index of 0x0D3E3C. Its steps by game_step_c (the table
   test_menu_viewer_a_table). 'scratch' the menu's scratch long, handed back as the step leaves it
   (the original's D0). 'request_arg' the spawn request's argument the steps hand on (the original's D1).
   'ring_cursor' the spawn request's ring cursor the steps hand on (the original's D2). */
void test_menu::viewer_a(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = game_step_c;
	uint32_t work = scratch;
	set_low_word(work, test_menu_viewer_a_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::viewer_a_open(work, request_arg, ring_cursor);
		break;
	case RUN:
		request_arg = test_menu::viewer_a_run(work, ring_cursor);
		break;
	case CLOSE:
		test_menu::viewer_a_close();
		break;
	default:
		invalid_jump(test_menu_viewer_a_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* Viewer A's first step: sets the layers for the viewer, copies the palette block, draws the viewer's text
   (record 9 in the second layout, else 8), its labels and values, the objects and their addresses, and
   loads the viewer's palette. 'work' receives the text record and the palette block (the original's D0).
   'request_arg' the spawn request's argument (the original's D1). 'ring_cursor' the spawn request's ring cursor (the
   original's D2). */
void test_menu::viewer_a_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	ring_cursor = 0;

	game_step_c += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	work = test_viewer_index;
	cycles(78);
	gfxram::tile_block_copy((uint16_t)work);
	const uint8_t t1 = test_viewer_mode;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		work = 9u;
		cycles(26);
		tilemap_band_effect_fill(work, request_arg, ring_cursor);
		cycles(18);
		test_viewer_a_flag_labels();
		cycles(18);
		ring_cursor = test_viewer_a_byte_a_put(ring_cursor);
		cycles(18);
		ring_cursor = test_viewer_a_byte_b_put(ring_cursor);
		cycles(18);
		test_viewer_a_objects_put_b(request_arg, ring_cursor);
		cycles(18);
		test_viewer_a_header_put(request_arg, ring_cursor);
		cycles(18);
		ring_cursor = test_viewer_palette_load();
		cycles(10);
		ring_cursor = spawn_request_c10_and_wait(request_arg);
		return;
	}
	work = 8u;
	cycles(26);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	cycles(18);
	test_viewer_a_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_a_byte_a_put(ring_cursor);
	cycles(18);
	test_viewer_a_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_a_objects_put();
	cycles(18);
	test_viewer_a_address_column_put(request_arg, ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_palette_load();
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* Viewer A's second step: player 1 (with key repeat) steps the address by 0x10 (0x40 with button 0x10) up
   or down, the palette (test_viewer_cursor) left or right, and the palette block on button 0x20 (0-0x28);
   player 2's buttons 0x10 and 0x20 flip the objects vertically and horizontally, and 0x40 switches the
   layout and starts the viewer again; the panel's buttons 0x10 and 0x20 step the address by 0x100 and
   0x1000, both together leave. Then redraws. 'input' receives the players' and the panel's inputs (the original's
   D0). Returns the address step (the original's D1). 'ring_cursor' the spawn request's ring cursor, as the value
   puts leave it (the original's D2). */
uint32_t test_menu::viewer_a_run(uint32_t &input, uint32_t &ring_cursor)
{
	uint32_t address_step = 0;

	cycles(18);
	input = input_p1_repeat_filter(input);
	cycles(18);
	address_step = test_viewer_a_address_step((uint8_t)input, address_step);
	cycles((input & 2u) == 0u ? 20 : 18);
	if ((input & 2u) != 0u)
	{
		test_viewer_cursor--;
		cycles(20);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		test_viewer_cursor++;
		cycles(20);
	}
	test_viewer_cursor &= 0x1Fu;
	cycles((input & 0x20u) == 0u ? 40 : 38);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_index++;
		const uint16_t t1 = test_viewer_index;
		cycles((t1 != 0x29u) ? 46 : 44);
		if (t1 == 0x29u)
		{
			test_viewer_index = 0u;
			cycles(16);
		}
	}
	cycles(18);
	input = input_p2_repeat_filter(input);
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		test_viewer_flags ^= 0x40u;
		cycles(20);
	}
	cycles((input & 0x20u) == 0u ? 20 : 18);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_flags ^= 0x20u;
		cycles(20);
	}
	cycles((input & 0x40u) == 0u ? 20 : 18);
	if ((input & 0x40u) == 0u)
	{
		cycles(18);
		const bool zero = input_start_fresh_both();
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			game_step_c += 2u;
			cycles(16);
		}
		cycles(18);
		input = input_panel_edge(input);
		uint32_t big_step = 0x100u;
		cycles((input & 0x10u) == 0u ? 28 : 26);
		if ((input & 0x10u) != 0u)
		{
			cycles(18);
			test_viewer_a_address_up(big_step);
		}
		big_step = 0x1000u;
		cycles((input & 0x20u) == 0u ? 28 : 26);
		if ((input & 0x20u) != 0u)
		{
			cycles(18);
			test_viewer_a_address_up(big_step);
		}
		input = test_viewer_index;
		cycles(30);
		input = gfxram::tile_block_copy((uint16_t)input);
		const uint8_t t2 = test_viewer_mode;
		cycles((t2 != 0u) ? 22 : 20);
		if (t2 != 0u)
		{
			cycles(18);
			test_viewer_a_flag_labels();
			cycles(18);
			ring_cursor = test_viewer_a_byte_a_put(ring_cursor);
			cycles(18);
			ring_cursor = test_viewer_a_byte_b_put(ring_cursor);
			cycles(18);
			test_viewer_a_objects_put_b(address_step, ring_cursor);
			cycles(10);
			test_viewer_a_header_put(address_step, ring_cursor);
		}
		else
		{
			cycles(18);
			test_viewer_a_flag_labels();
			cycles(18);
			ring_cursor = test_viewer_a_byte_a_put(ring_cursor);
			cycles(18);
			ring_cursor = test_viewer_a_byte_b_put(ring_cursor);
			cycles(18);
			test_viewer_a_objects_put();
			cycles(10);
			test_viewer_a_address_column_put(address_step, ring_cursor);
		}
	}
	else
	{
		test_viewer_mode ^= 1u;
		game_step_c = 0u;
		cycles(46);
		cycles(16);
	}
	return address_step;
}

/* Viewer A's last step: back to the viewer list, the address's high range (test_viewer_objects_mode)
   cleared. */
void test_menu::viewer_a_close(void)
{
	curr_gamestate = 0u;
	test_viewer_objects_mode = 0u;
	test_viewer_objects_mode_saved = 0u;
	cycles(64);
}

/* Viewer B: the 8x8 tiles in the tile map at 0x90C000, 16 rows of 16 from the address (or 8 rows spaced
   out, by test_viewer_mode), with their palettes from page test_viewer_index of palette_page_load_from_2e.
   Its steps by game_step_c (the table test_menu_viewer_b_table). 'scratch' the menu's scratch long,
   handed back as the step leaves it (the original's D0). 'ring_cursor' the spawn request's ring cursor the steps
   hand on (the original's D2). */
void test_menu::viewer_b(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = game_step_c;
	uint32_t work = scratch;
	set_low_word(work, test_menu_viewer_b_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::viewer_b_open(work, request_arg, ring_cursor);
		break;
	case RUN:
		request_arg = test_menu::viewer_b_run(work, ring_cursor);
		break;
	case CLOSE:
		test_menu::viewer_b_close();
		break;
	default:
		invalid_jump(test_menu_viewer_b_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* Viewer B's first step: sets the layers for the viewer, loads the palette page, draws the viewer's text
   (record 0x27 in the second layout, else 0xA), its labels and values, the tiles and their addresses, and
   loads the viewer's palette. 'work' receives the text record and the palette block (the original's D0).
   'ring_cursor' the spawn request's ring cursor (the original's D2). */
void test_menu::viewer_b_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	ring_cursor = 0;

	game_step_c += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	work = test_viewer_index;
	cycles(78);
	palette_page_load_from_2e((uint16_t)work);
	const uint8_t t1 = test_viewer_mode;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		work = 0x27u;
		cycles(26);
		tilemap_band_effect_fill(work, request_arg, ring_cursor);
		cycles(18);
		test_viewer_b_flag_labels();
		cycles(18);
		ring_cursor = test_viewer_b_byte_a_put(ring_cursor);
		cycles(18);
		test_viewer_b_byte_b_put(ring_cursor);
		cycles(18);
		test_viewer_b_tiles_put_b();
		cycles(18);
		test_viewer_b_address_column_put_b(request_arg, ring_cursor);
		cycles(18);
		ring_cursor = test_viewer_palette_load();
		cycles(10);
		ring_cursor = spawn_request_c10_and_wait(request_arg);
		return;
	}
	work = 0xAu;
	cycles(26);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	cycles(18);
	test_viewer_b_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_b_byte_a_put(ring_cursor);
	cycles(18);
	test_viewer_b_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_b_tiles_put();
	cycles(18);
	test_viewer_b_address_column_put(request_arg, ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_palette_load();
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* Viewer B's second step: player 1 (with key repeat) steps the address by 0x10 (0x40 with button 0x10) up
   or down within 0-0x3FFF, the palette left or right, and the palette page on button 0x20 (0-0x1F); player
   2's buttons flip the tiles as in viewer A, 0x40 switches the layout and starts the viewer again; both
   panel buttons leave. Then redraws. 'input' receives the players' and the panel's inputs (the original's D0).
   Returns the address step (the original's D1). 'ring_cursor' the spawn request's ring cursor, as the value puts
   leave it (the original's D2). */
uint32_t test_menu::viewer_b_run(uint32_t &input, uint32_t &ring_cursor)
{

	cycles(18);
	input = input_p1_repeat_filter(input);
	uint32_t address_step = 0u;
	cycles((input & 8u) == 0u ? 24 : 22);
	if ((input & 8u) != 0u)
	{
		address_step = 0x10u;
		cycles(8);
	}
	cycles((input & 4u) == 0u ? 20 : 18);
	if ((input & 4u) != 0u)
	{
		address_step = 0xFFF0u;
		cycles(8);
	}
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		address_step = (uint16_t)(address_step << 2);
		cycles(10);
	}
	test_viewer_address += address_step;
	test_viewer_address &= 0x3FFFu;
	cycles((input & 2u) == 0u ? 56 : 54);
	if ((input & 2u) != 0u)
	{
		test_viewer_cursor--;
		cycles(20);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		test_viewer_cursor++;
		cycles(20);
	}
	test_viewer_cursor &= 0x1Fu;
	cycles((input & 0x20u) == 0u ? 40 : 38);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_index++;
		test_viewer_index &= 0x1Fu;
		cycles(40);
	}
	cycles(18);
	input = input_p2_repeat_filter(input);
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		test_viewer_flags ^= 0x40u;
		cycles(20);
	}
	cycles((input & 0x20u) == 0u ? 20 : 18);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_flags ^= 0x20u;
		cycles(20);
	}
	cycles((input & 0x40u) == 0u ? 20 : 18);
	if ((input & 0x40u) != 0u)
	{
		test_viewer_mode ^= 1u;
		game_step_c = 0u;
		cycles(46);
		cycles(16);
		return address_step;
	}
	cycles(18);
	const bool zero = input_start_fresh_both();
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		game_step_c += 2u;
		cycles(16);
	}
	uint32_t block = test_viewer_index;
	cycles(30);
	block = palette_page_load_from_2e((uint16_t)block);
	const uint8_t t1 = test_viewer_mode;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		cycles(18);
		test_viewer_b_flag_labels();
		cycles(18);
		ring_cursor = test_viewer_b_byte_a_put(ring_cursor);
		cycles(18);
		ring_cursor = test_viewer_b_byte_b_put(ring_cursor);
		cycles(18);
		test_viewer_b_tiles_put_b();
		cycles(10);
		test_viewer_b_address_column_put_b(address_step, ring_cursor);
		input = block;
		return address_step;
	}
	cycles(18);
	test_viewer_b_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_b_byte_a_put(ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_b_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_b_tiles_put();
	cycles(10);
	test_viewer_b_address_column_put(address_step, ring_cursor);
	input = block;
	return address_step;
}

/* Viewer B's last step: back to the viewer list. */
void test_menu::viewer_b_close(void)
{
	curr_gamestate = 0u;
	cycles(32);
}

/* Viewer C: the 16x16 tiles in the tile map at 0x904000, 8 rows of 16 from the address, with their
   palettes from block test_viewer_index of 0x2E8000. Its steps by game_step_c (the table
   test_menu_viewer_c_table). 'scratch' the menu's scratch long, handed back as the step leaves it
   (the original's D0). 'ring_cursor' the spawn request's ring cursor the steps hand on (the original's D2). */
void test_menu::viewer_c(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = game_step_c;
	uint32_t work = scratch;
	set_low_word(work, test_menu_viewer_c_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::viewer_c_open(work, request_arg, ring_cursor);
		break;
	case RUN:
		test_menu::viewer_c_run(work, request_arg, ring_cursor);
		break;
	case CLOSE:
		test_menu::viewer_c_close();
		break;
	default:
		invalid_jump(test_menu_viewer_c_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* Viewer C's first step: sets the layers for the viewer, draws its text (record 0xB), copies the palette
   block, draws the labels, values, tiles and their addresses, and loads the viewer's palette. 'work' receives the
   text record and the palette block (the original's D0). 'ring_cursor' the spawn request's ring cursor (the
   original's D2). */
void test_menu::viewer_c_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	work = 0;
	ring_cursor = 0;

	game_step_c += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	work = 0xBu;
	cycles(74);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	work = test_viewer_index;
	cycles(30);
	work = test_menu::viewer_c_tile_block_copy((uint16_t)work);
	cycles(18);
	test_viewer_c_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_c_byte_a_put(ring_cursor);
	cycles(18);
	test_viewer_c_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_c_tiles_put();
	cycles(18);
	test_viewer_c_address_column_put(request_arg, ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_palette_load();
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* Viewer C's second step: player 1 (with key repeat) steps the address by 0x10 (0x40 with button 0x10) up
   or down over 0-0x37F0 and 0xF000-0xF7F0 (test_viewer_tiles_mode says which), the palette left or right,
   and the palette block on button 0x20 (0-0x20); player 2's buttons flip the tiles as in viewer A; both
   panel buttons leave. Then redraws. 'input' receives the players' and the panel's inputs (the original's D0).
   'address_step' receives the address step (the original's D1). 'ring_cursor' the spawn request's ring cursor, as
   the value puts leave it (the original's D2). */
void test_menu::viewer_c_run(uint32_t &input, uint32_t &address_step, uint32_t &ring_cursor)
{
	input = 0;
	address_step = 0;

	cycles(18);
	input = input_p1_repeat_filter(input);
	address_step = 0u;
	cycles((input & 8u) == 0u ? 24 : 22);
	if ((input & 8u) != 0u)
	{
		address_step = 0x10u;
		cycles(8);
	}
	cycles((input & 4u) == 0u ? 20 : 18);
	if ((input & 4u) != 0u)
	{
		address_step = 0xFFF0u;
		cycles(8);
	}
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		address_step = (uint16_t)(address_step << 2);
		cycles(10);
	}
	const uint8_t t1 = test_viewer_tiles_mode;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		const uint16_t t2 = test_viewer_address;
		const uint16_t t3 = t2 + address_step;
		const bool overflow = (uint32_t)(int16_t)t2 + (int16_t)address_step != (uint32_t)(int16_t)(t2 + address_step);
		const bool negative = t3 >> 15;
		test_viewer_address = t3;
		cycles((negative ^ overflow) == 0u ? 26 : 24);
		if ((negative ^ overflow) == 0u)
		{
			const uint16_t t4 = test_viewer_address;
			cycles((int16_t)t4 <= 0x37F0 ? 26 : 24);
			if ((int16_t)t4 > 0x37F0)
			{
				test_viewer_tiles_mode = 1u;
				test_viewer_address = 0xF000u;
				cycles(32);
			}
		}
		else
		{
			test_viewer_tiles_mode = 1u;
			test_viewer_address = 0xF7F0u;
			cycles(42);
		}
	}
	else
	{
		test_viewer_address += address_step;
		const uint16_t t5 = test_viewer_address;
		cycles((t5 >= 0xF000u) ? 42 : 40);
		if (t5 >= 0xF000u)
		{
			const uint16_t t6 = test_viewer_address;
			cycles((t6 < 0xF800u) ? 26 : 24);
			if (t6 >= 0xF800u)
			{
				test_viewer_tiles_mode = 0u;
				test_viewer_address = 0u;
				cycles(42);
			}
		}
		else
		{
			test_viewer_tiles_mode = 0u;
			test_viewer_address = 0x37F0u;
			cycles(42);
		}
	}
	cycles((input & 2u) == 0u ? 20 : 18);
	if ((input & 2u) != 0u)
	{
		test_viewer_cursor--;
		cycles(20);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		test_viewer_cursor++;
		cycles(20);
	}
	test_viewer_cursor &= 0x1Fu;
	cycles((input & 0x20u) == 0u ? 40 : 38);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_index++;
		const uint16_t t7 = test_viewer_index;
		cycles((t7 != 0x21u) ? 46 : 44);
		if (t7 == 0x21u)
		{
			test_viewer_index = 0u;
			cycles(16);
		}
	}
	cycles(18);
	input = input_p2_repeat_filter(input);
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		test_viewer_flags ^= 0x40u;
		cycles(20);
	}
	cycles((input & 0x20u) == 0u ? 20 : 18);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_flags ^= 0x20u;
		cycles(20);
	}
	cycles(18);
	const bool zero = input_start_fresh_both();
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		game_step_c += 2u;
		cycles(16);
	}
	uint32_t block = test_viewer_index;
	cycles(30);
	block = test_menu::viewer_c_tile_block_copy((uint16_t)block);
	cycles(18);
	test_viewer_c_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_c_byte_a_put(ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_c_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_c_tiles_put();
	cycles(10);
	test_viewer_c_address_column_put(address_step, ring_cursor);
	input = block;
}

/* Viewer C's last step: back to the viewer list, the address's high range cleared. */
void test_menu::viewer_c_close(void)
{
	curr_gamestate = 0u;
	test_viewer_tiles_mode = 0u;
	test_viewer_tiles_mode_saved = 0u;
	cycles(64);
}

/* Viewer D: the 32x32 tiles in the tile map at 0x908000, 4 rows of 8 from the address, with their palettes
   from page test_viewer_index of palette_page_load_from_2f. Its steps by game_step_c (the table
   test_menu_viewer_d_table). 'scratch' the menu's scratch long, handed back as the step leaves it
   (the original's D0). 'ring_cursor' the spawn request's ring cursor the steps hand on (the original's D2). */
void test_menu::viewer_d(uint32_t &scratch, uint32_t &request_arg, uint32_t &ring_cursor)
{
	const uint16_t step = game_step_c;
	uint32_t work = scratch;
	set_low_word(work, test_menu_viewer_d_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case OPEN:
		test_menu::viewer_d_open(work, request_arg, ring_cursor);
		break;
	case RUN:
		test_menu::viewer_d_run(work, request_arg, ring_cursor);
		break;
	case CLOSE:
		test_menu::viewer_d_close();
		break;
	default:
		invalid_jump(test_menu_viewer_d_table_ADDRESS + (int16_t)work);
	}
	scratch = work;
}

/* Viewer D's first step: sets the layers for the viewer, clears its cursor, address, flags and index,
   draws its text (record 0xC), loads the palette page, draws the labels, values, tiles and their
   addresses, and loads its palette (test_viewer_palette_load_b). 'work' receives the text record and the palette
   block (the original's D0). 'ring_cursor' the spawn request's ring cursor (the original's D2). */
void test_menu::viewer_d_open(uint32_t &work, uint32_t &request_arg, uint32_t &ring_cursor)
{
	work = 0;
	ring_cursor = 0;

	game_step_c += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(request_arg);
	cps_layer_ctrl = 0x780u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	test_viewer_cursor = 0u;
	test_viewer_address = 0u;
	test_viewer_flags = 0u;
	test_viewer_index = 0u;
	work = 0xCu;
	cycles(138);
	tilemap_band_effect_fill(work, request_arg, ring_cursor);
	work = test_viewer_index;
	cycles(30);
	work = palette_page_load_from_2f((uint16_t)work);
	cycles(18);
	test_viewer_d_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_d_byte_a_put(ring_cursor);
	cycles(18);
	test_viewer_d_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_d_tiles_put();
	cycles(18);
	test_viewer_d_address_column_put(request_arg, ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_palette_load_b();
	cycles(10);
	ring_cursor = spawn_request_c10_and_wait(request_arg);
}

/* Viewer D's second step: as viewer C's, the address stepping by 8 (0x20 with button 0x10) over 0-0x9FF
   and 0x3E00-0x3FF8, the palette pages by palette_page_load_from_2f. 'input' receives the players' and the panel's
   inputs (the original's D0). 'address_step' receives the address step (the original's D1). 'ring_cursor' the spawn
   request's ring cursor, as the value puts leave it (the original's D2). */
void test_menu::viewer_d_run(uint32_t &input, uint32_t &address_step, uint32_t &ring_cursor)
{
	input = 0;
	address_step = 0;

	cycles(18);
	input = input_p1_repeat_filter(input);
	address_step = 0u;
	cycles((input & 8u) == 0u ? 24 : 22);
	if ((input & 8u) != 0u)
	{
		address_step = 8u;
		cycles(8);
	}
	cycles((input & 4u) == 0u ? 20 : 18);
	if ((input & 4u) != 0u)
	{
		address_step = 0xFFF8u;
		cycles(8);
	}
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		address_step = (uint16_t)(address_step << 2);
		cycles(10);
	}
	const uint8_t t1 = test_viewer_tiles_mode;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		const uint16_t t2 = test_viewer_address;
		const uint16_t t3 = t2 + address_step;
		const bool overflow = (uint32_t)(int16_t)t2 + (int16_t)address_step != (uint32_t)(int16_t)(t2 + address_step);
		const bool negative = t3 >> 15;
		test_viewer_address = t3;
		cycles((negative ^ overflow) == 0u ? 26 : 24);
		if ((negative ^ overflow) == 0u)
		{
			const uint16_t t4 = test_viewer_address;
			cycles((int16_t)t4 <= 0x9FF ? 26 : 24);
			if ((int16_t)t4 > 0x9FF)
			{
				test_viewer_tiles_mode = 1u;
				test_viewer_address = 0x3E00u;
				cycles(32);
			}
		}
		else
		{
			test_viewer_tiles_mode = 1u;
			test_viewer_address = 0x3FF8u;
			cycles(42);
		}
	}
	else
	{
		test_viewer_address += address_step;
		const uint16_t t5 = test_viewer_address;
		cycles((t5 >= 0x3E00u) ? 42 : 40);
		if (t5 >= 0x3E00u)
		{
			const uint16_t t6 = test_viewer_address;
			cycles((t6 < 0x4000u) ? 26 : 24);
			if (t6 >= 0x4000u)
			{
				test_viewer_tiles_mode = 0u;
				test_viewer_address = 0u;
				cycles(42);
			}
		}
		else
		{
			test_viewer_tiles_mode = 0u;
			test_viewer_address = 0x9F8u;
			cycles(42);
		}
	}
	cycles((input & 2u) == 0u ? 20 : 18);
	if ((input & 2u) != 0u)
	{
		test_viewer_cursor--;
		cycles(20);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		test_viewer_cursor++;
		cycles(20);
	}
	test_viewer_cursor &= 0x1Fu;
	cycles((input & 0x20u) == 0u ? 40 : 38);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_index++;
		const uint16_t t7 = test_viewer_index;
		cycles((t7 != 0x21u) ? 46 : 44);
		if (t7 == 0x21u)
		{
			test_viewer_index = 0u;
			cycles(16);
		}
	}
	cycles(18);
	input = input_p2_repeat_filter(input);
	cycles((input & 0x10u) == 0u ? 20 : 18);
	if ((input & 0x10u) != 0u)
	{
		test_viewer_flags ^= 0x40u;
		cycles(20);
	}
	cycles((input & 0x20u) == 0u ? 20 : 18);
	if ((input & 0x20u) != 0u)
	{
		test_viewer_flags ^= 0x20u;
		cycles(20);
	}
	cycles(18);
	const bool zero = input_start_fresh_both();
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		game_step_c += 2u;
		cycles(16);
	}
	uint32_t block = test_viewer_index;
	cycles(30);
	block = palette_page_load_from_2f((uint16_t)block);
	cycles(18);
	test_viewer_d_flag_labels();
	cycles(18);
	ring_cursor = test_viewer_d_byte_a_put(ring_cursor);
	cycles(18);
	ring_cursor = test_viewer_d_byte_b_put(ring_cursor);
	cycles(18);
	test_viewer_d_tiles_put();
	cycles(10);
	test_viewer_d_address_column_put(address_step, ring_cursor);
	input = block;
}

/* Viewer D's last step: back to the viewer list. */
void test_menu::viewer_d_close(void)
{
	curr_gamestate = 0u;
	cycles(32);
}

/* The viewer list's last row: back to the menu. */
void test_menu::viewer_page_close(void)
{
	scene_step = 0u;
	cycles(32);
}

/* The menu's last row (page 0x10): leaves the test menu, for the scene the link asks for when linked
   outside a link test (scene_bringup), else for the match scene (match_scene::task_start). 'work' the menu's scratch
   long, handed on to the scene started (the original's D0). 'request_arg' the spawn request's argument, then the
   scene task's argument (the original's D1). Returns the spawn request's ring cursor (the original's D2). */
uint32_t test_menu::exit_page(uint32_t &work, uint32_t &request_arg)
{
	cycles(18);
	const uint32_t ring_cursor = spawn_request_c00_and_wait(request_arg);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		const uint8_t link_test = link_test_request;
		cycles((link_test == 0u) ? 22 : 20);
		if (link_test == 0u)
		{
			uint32_t new_task = 0;
			cycles(10);
			scene_bringup((uint16_t)request_arg, (uint16_t)ring_cursor, work, new_task);
			return ring_cursor;
		}
	}
	cycles(10);
	match_scene::task_start((uint16_t)ring_cursor, work, request_arg);
	return ring_cursor;
}

/* The sound page's first step: clears the sound work RAM, resets the world, sets the sound code to 0,
   draws the page's text (record 0x54) and the code, and posts sound request 0xFF0A. 'work' receives the text record,
   then the sprite pass's result (the original's D0). 'origin_y' the spawn request's argument, then the sound code
   put (the original's D1). 'ring_cursor' the spawn request's ring cursor (the original's D2). */
void test_menu::sound_page_open(uint32_t &work, uint32_t &origin_y, uint32_t &ring_cursor, uint32_t &tile_count)
{
	uint32_t kept_pointer = 0, ignored = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_c += 2u;
	cycles(34);
	ring_cursor = spawn_request_c00_and_wait(origin_y);
	cycles(18);
	test_sound_ram_clear();
	cycles(18);
	world_reset(ignored, kept_pointer);
	test_sound_code = 0u;
	input_p1_repeat_count_b = 0u;
	unread_29b5 = 0u;
	work = 0x54u;
	cycles(78);
	tilemap_band_effect_fill(work, origin_y, ring_cursor);
	cycles(18);
	origin_y = test_sound_code_put(ring_cursor, tile_count);
	cycles(26);
	sound_req_ff0a(origin_y, kept_pointer, ring_cursor, tile_count);
	cycles(18);
	test_menu::sound_page_nop();
	cycles(20);
	work = overlay_announce_sprite_pass(origin_y, ring_cursor, tile_count, ignored_3, ignored_4);
	cycles(12);
	ring_cursor = spawn_request_c10_and_wait(origin_y);
}

/* The sound page's second step: player 1 (with key repeat) steps the sound code by 1 left or right and by
   0x10 up or down, button 0x10 plays it and 0x20 stops the sound; the panel's buttons 0x10 and 0x20
   pressed together leave. Then redraws the code. 'input' receives player 1's input with key repeat (the original's
   D0). 'sound_pan' the sound request's pan (the original's D2). 'tile_count' the sound request's third long (the
   original's D3). */
void test_menu::sound_page_run(uint32_t &input, uint32_t &origin_y, uint32_t &sound_pan, uint32_t &tile_count)
{
	input = 0;
	uint32_t ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	input = input_p1_repeat_filter_b(input);
	cycles((input & 2u) == 0u ? 20 : 18);
	if ((input & 2u) != 0u)
	{
		test_sound_code--;
		cycles(20);
	}
	cycles((input & 1u) == 0u ? 20 : 18);
	if ((input & 1u) != 0u)
	{
		test_sound_code++;
		cycles(20);
	}
	cycles((input & 8u) == 0u ? 20 : 18);
	if ((input & 8u) != 0u)
	{
		test_sound_code += 0x10u;
		cycles(20);
	}
	cycles((input & 4u) == 0u ? 20 : 18);
	if ((input & 4u) != 0u)
	{
		test_sound_code -= 0x10u;
		cycles(20);
	}
	uint8_t pressed = (uint8_t)(~p1_input_prev & p1_input);
	cycles((pressed & 0x10u) == 0u ? 48 : 46);
	if ((pressed & 0x10u) != 0u)
	{
		cycles(18);
		test_sound_play(sound_pan, tile_count);
		pressed = 0u;
		cycles(4);
	}
	cycles((pressed & 0x20u) == 0u ? 20 : 18);
	if ((pressed & 0x20u) != 0u)
	{
		cycles(18);
		sound_req_ff00(input, origin_y, sound_pan, tile_count);
		cycles(4);
	}
	pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u) & 0x30u;
	cycles((pressed != 0x30u) ? 54 : 52);
	if (pressed == 0x30u)
	{
		game_step_c += 2u;
		cycles(16);
	}
	cycles(18);
	origin_y = test_sound_code_put(sound_pan, tile_count);
	cycles(18);
	test_menu::sound_page_nop();
	cycles(12);
	input = overlay_announce_sprite_pass(origin_y, sound_pan, tile_count, ignored_2, ignored_3);
}

/* The sound page's last step: stops the sound and goes back to the menu. 'cleared' receives 0 (the original's D0).
   'sound_id' receives the stop request's id (the original's D1). 'sound_pan' receives the stop request's pan (the
   original's D2). 'third' receives the stop request's third long (the original's D3). */
void test_menu::sound_page_close(uint32_t &cleared, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	cycles(18);
	sound_req_ff00(cleared, sound_id, sound_pan, third);
	scene_step = 0u;
	cycles(32);
}

/* Does nothing (called by the sound page's first two steps). */
void test_menu::sound_page_nop(void)
{
	cycles(16);
}
