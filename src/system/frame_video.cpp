/**
 *    Name:        system/frame_video.cpp
 *    Description: the frame's interrupts: the debug overlay's column fills, the vblank and raster interrupt
 *                 handlers, the frame service (video registers, inputs, coins, task sleeps), the object RAM
 *                 upload, the scroll registers' publishing and the stages' raster splits
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The stage numbers are the fighters' (CHAR_BOXER's stage is Balrog's); four stages split the screen
 *    with a raster interrupt: at the frame the scroll registers are written for the top of the screen,
 *    and at the split's line for the rest (the other way round when the screen is flipped).
 */
#include "game.h"
#include "game/frame_delay.h"

/* 0x0018E6-0x00197C: three entry points over one shared body (overlay_band_tile_fill), a tile map strip:
   this one with tile 0x41. 'cell_attributes' the attribute word written to the cells (the original's D1). 'scratch'
   a register passed through untouched (the original's D2). */
void scroll1_column_fill_fixed(uint32_t &cell_attributes, uint32_t &p_count)
{
	uint32_t attr_word = cell_attributes;
	uint32_t count = p_count;
	const uint16_t tile = 0x41u;
	cycles(18);
	overlay_band_tile_fill(tile, attr_word, count);
	set_low_word(cell_attributes, attr_word);
	set_low_word(p_count, count);
}

/* tile_index is a word offset into the 8-word tile table at 0x1940; then the shared body fills 32 cells of
   the scroll 1 tile map at 0x90D780 (column 47, rows 0 to 31) and rewrites the scroll and layer
   registers. 'cell_attributes' the attribute word written to the cells (the original's D1). 'scratch' a register
   passed through untouched (the original's D2). */
void scroll1_column_fill(uint16_t tile_index, uint32_t &cell_attributes, uint32_t &p_count)
{
	uint32_t count = p_count;
	const uint16_t tile = scroll1_column_fill_data[tile_index & 0x7FFFu];
	cycles(18);
	overlay_band_tile_fill(tile, cell_attributes, count);
	set_low_word(p_count, count);
}

/* In the debug mode, with the scene service on and the debug switch 0x20 set: writes scroll 1's registers
   (x 0xFFC0, y 0) and the layer control (its low nibble, 0x12C0 on), and fills the 32 tile cells at
   0x90D780 with tile and attributes 0. 'cell_attributes' the attribute word written to the cells (the original's
   D1). */
void overlay_band_tile_fill(uint16_t tile, uint32_t &cell_attributes, uint32_t &p_count)
{
	uint16_t attr_word = (uint16_t)cell_attributes;
	uint16_t count = (uint16_t)p_count;
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t service_off = scene_service_off;
		cycles((service_off != 0u) ? 22 : 20);
		if (service_off == 0u)
		{
			const uint8_t switches = debug_switches_c;
			cycles((switches & 0x20u) == 0u ? 26 : 24);
			if ((switches & 0x20u) != 0u)
			{
				io_write16(IO_80410C, 0xFFC0u);
				io_write16(IO_80410E, 0u);
				io_write16(IO_804166, (cps_layer_ctrl & 0xFu) | 0x12C0u);
				attr_word = 0u;
				uint32_t cell = 0x90D780u;
				count = 0x1Fu;
				cycles(112);
				do
				{
					io_write16(cell, tile);
					cell += 2u;
					io_write16(cell, attr_word);
					count = count - 1u;
					cell += 2u;
					cycles((count != 0xFFFFu) ? 26 : 30);
				} while (count != 0xFFFFu);
			}
		}
	}
	cycles(16);
	set_low_word(cell_attributes, attr_word);
	set_low_word(p_count, count);
}

/* In the debug mode with the debug switch 0x20 set: restores scroll 1's registers from scroll1_x/y
   (0xFF805C/5E) and the whole layer control (0xFF804E), and refills the column at 0x90D780 with tile 0x20
   (a space). 'cell_attributes' the attribute word written to the cells (the original's D1). 'cells_left' the cell
   loop's counter (the original's D2). */
void scroll1_column_restore(uint32_t &cell_attributes, uint32_t &cells_left)
{
	uint16_t attr_word = (uint16_t)cell_attributes;
	uint16_t count = (uint16_t)cells_left;
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_c;
		cycles((switches & 0x20u) == 0u ? 26 : 24);
		if ((switches & 0x20u) != 0u)
		{
			io_write16(IO_80410C, scroll1_x);
			io_write16(IO_80410E, scroll1_y);
			io_write16(IO_804166, cps_layer_ctrl);
			const uint16_t tile = 0x20u;
			cycles(90);
			attr_word = 0u;
			uint32_t cell = 0x90D780u;
			count = 0x1Fu;
			cycles(28);
			do
			{
				io_write16(cell, tile);
				cell += 2u;
				io_write16(cell, attr_word);
				count = count - 1u;
				cell += 2u;
				cycles((count != 0xFFFFu) ? 26 : 30);
			} while (count != 0xFFFFu);
		}
	}
	cycles(16);
	set_low_word(cell_attributes, attr_word);
	set_low_word(cells_left, count);
}

/* The vblank interrupt handler, autovector 26 (0x00197C). When the sprite pass has not finished the frame
   (with the frame tick running: not marked done; without it: not armed), it latches the object RAM bank to
   the video (0x8040E0), clears the pending flip and asks for the object RAM upload; then it runs the frame
   service (frame_service) and the two hooks. */
void irq2_handler(void)
{
	const uint8_t ticking = frame_tick_enabled;
	cycles((ticking != 0u) ? 22 : 20);
	if (ticking != 0u)
	{
		const uint8_t pass_done = sprite_pass_done;
		cycles((pass_done != 0u) ? 22 : 20);
		if (pass_done == 0u)
		{
			io_write16(IO_8040E0, objram_bank);
			objram_flip_pending = 0u;
			objram_upload_req = 1u;
			cycles(56);
		}
		sprite_pass_done = 0u;
		cycles(162);
		frame_service();
		cycles(20);
		irq_hook_stub();
		cycles(20);
		irq_hook_stub();
		return_from_exception();
		cycles(152);
		return;
	}
	const uint8_t pass_armed = sprite_pass_armed;
	cycles((pass_armed != 0u) ? 22 : 20);
	if (pass_armed == 0u)
	{
		io_write16(IO_8040E0, objram_bank);
		objram_flip_pending = 0u;
		objram_upload_req = 1u;
		cycles(56);
	}
	cycles(146);
	frame_service();
	cycles(20);
	irq_hook_stub();
	cycles(20);
	irq_hook_stub();
	return_from_exception();
	cycles(152);
}

/* The raster interrupt handler, autovector 28 (0x0019EA): the stage's raster split (raster_dispatch) and
   the hook. */
void irq4_handler(void)
{
	cycles(146);
	raster_dispatch();
	cycles(20);
	irq_hook_stub();
	return_from_exception();
	cycles(152);
}

/* The handler of autovector 30 (0x0019FE), raised when the raster and vblank interrupts coincide: the same
   as irq2_handler (a copy in the original). */
void irq6_handler(void)
{
	const uint8_t ticking = frame_tick_enabled;
	cycles((ticking != 0u) ? 22 : 20);
	if (ticking != 0u)
	{
		const uint8_t pass_done = sprite_pass_done;
		cycles((pass_done != 0u) ? 22 : 20);
		if (pass_done == 0u)
		{
			io_write16(IO_8040E0, objram_bank);
			objram_flip_pending = 0u;
			objram_upload_req = 1u;
			cycles(56);
		}
		sprite_pass_done = 0u;
		cycles(162);
		frame_service();
		cycles(20);
		irq_hook_stub();
		cycles(20);
		irq_hook_stub();
		return_from_exception();
		cycles(152);
		return;
	}
	const uint8_t pass_armed = sprite_pass_armed;
	cycles((pass_armed != 0u) ? 22 : 20);
	if (pass_armed == 0u)
	{
		io_write16(IO_8040E0, objram_bank);
		objram_flip_pending = 0u;
		objram_upload_req = 1u;
		cycles(56);
	}
	cycles(146);
	frame_service();
	cycles(20);
	irq_hook_stub();
	cycles(20);
	irq_hook_stub();
	return_from_exception();
	cycles(152);
}

/* A port's reduced frame delay (game/frame_delay.h): the scroll registers' values (the layers', the row scroll's,
   the stars', the split's shift on Dee Jay's stage) taken from the cameras as the frame left them, before frame_service writes them, rather than the ones
   kept at the vblank before; frame_service then keeps the same values again. No cycles are charged: the game's
   timing is the same. */
static void scroll_values_from_cameras(void)
{
	scroll1_x = layer1_cam_x - 0x40u;
	scroll2_x = layer2_cam_x - 0x40u;
	scroll3_x = layer3_cam_x - 0x40u;
	scroll1_y = 0x100u - layer1_cam_y;
	scroll2_y = 0x300u - layer2_cam_y;
	scroll3_y = 0x700u - layer3_cam_y;
	cps_rowscroll_offs = 0x300u - rowscroll_cam_y;
	scroll2_shift_1 = scroll2_shift;    /* (Dee Jay's split: its shift's chain one step shorter, as the scroll's) */
	const bool flipped = (int8_t)flip_screen_xor < 0;
	star1_x = flipped ? (uint16_t)((star1_x_base ^ 0x1E0u) + 0x20u) : star1_x_base;
	star2_x = flipped ? (uint16_t)((star2_x_base ^ 0x1E0u) + 0x20u) : star2_x_base;
	star1_y = flipped ? (uint16_t)(star1_y_base ^ 0x100u) : star1_y_base;
	star2_y = flipped ? (uint16_t)(star2_y_base ^ 0x100u) : star2_y_base;
}

/* The vblank's frame service: the layers' bases (and, when the graphics mode changes, the scrolls of layers
   2 and 3 from their cameras), the object and video control registers (the screen flip), the coin
   outputs, the panel's and players' inputs, the scroll registers (frame_video_regs_dispatch), the palette
   base, the debug column, the sound queue, the coins, the add-on, the object RAM upload, the add-on's
   seconds, a coin's pulse (and its demo interruption), the debug pauses, the frame counter, and a frame
   off every sleeping task's count (a task whose count runs out made ready, state 4). */
void frame_service(void)
{
	if (game_frame_delay_reduced)
		scroll_values_from_cameras();
	uint32_t work_long = 0, fill_scratch = 0;
	uint8_t panel_sample = 0;
	uint16_t work = 0, panel_bits = 0;
	work_long = 0; uint32_t ignored = 0, ignored_2 = 0;

	/* the layers' bases */
	io_write16(IO_804108, cps_other_base);
	io_write16(IO_804102, cps_scroll1_base);
	const uint8_t mode = gfx_base_mode;
	cycles((mode == 0u) ? 94 : 92);
	if (mode == 0u)
	{
		const uint8_t prev_mode = gfx_base_mode_prev;
		cycles((prev_mode == 0u) ? 22 : 20);
		if (prev_mode != 0u)
		{
			scroll2_x = layer2_cam_x - 0x40u;
			scroll3_x = layer3_cam_x - 0x40u;
			scroll2_y = 0x300u - layer2_cam_y;
			scroll3_y = 0x700u - layer3_cam_y;
			cycles(128);
		}
		io_write16(IO_804104, cps_scroll2_base);
		io_write16(IO_804106, cps_scroll3_base);
		cycles(48);
	}
	else
	{
		const uint8_t prev_mode = gfx_base_mode_prev;
		cycles((prev_mode != 0u) ? 22 : 20);
		if (prev_mode == 0u)
		{
			scroll2_x = layer2_cam_x - 0x40u;
			scroll3_x = layer3_cam_x - 0x40u;
			scroll2_y = 0x300u - layer2_cam_y;
			scroll3_y = 0x700u - layer3_cam_y;
			cycles(128);
		}
		io_write16(IO_804104, 0x9180u);
		io_write16(IO_804106, 0x91C0u);
		cycles(50);
	}

	/* the objects' offsets, the video control (the screen flipped by the panel or the settings) */
	io_write16(IO_804120, cps_rowscroll_offs);
	io_write16(OBJECT_OUTPUT_400008, obj_xoffs);
	io_write16(OBJECT_OUTPUT_40000A, obj_yoffs);
	work_long = panel_flip;
	work = cfg_flip_screen ^ work_long;
	flip_screen_xor = (uint8_t)work;
	work = (uint16_t)(((uint32_t)work << 8) | videocontrol_low);
	work_long = 0x7Du;
	cycles((work & 0x8000u) == 0u ? 174 : 172);
	if ((work & 0x8000u) != 0u)
	{
		work_long = 0x8Eu;
		cycles(8);
	}
	io_write16(IO_804122, work);
	work_long = work_long | obj_unk1_or;
	io_write16(OBJECT_OUTPUT_400002, work_long);
	io_write16(IO_804166, cps_layer_ctrl);
	io_write16(OBJECT_OUTPUT_400004, obj_pri);
	io_write16(OBJECT_OUTPUT_400006, obj_unk2);

	/* the coin outputs (counters and lockouts), unless inhibited */
	work = coin_outputs;
	work_long = (work_long & ~0xFFu) | work;
	set_low_byte(work_long, work_long << 2);
	work_long = work_long & 0x30u;
	work = (work & 3u) | work_long | coin_output_bits_a | coin_output_bits_b;
	const uint8_t inhibit = hw_output_inhibit;
	cycles((inhibit != 0u) ? 208 : 206);
	if (inhibit == 0u)
	{
		io_write16(IO_804040, work);
		cycles(16);
	}

	/* the panel's inputs (the volume, the service and test buttons, the coins) into panel_state's top
	   byte, the previous frame's moved down */
	panel_state = panel_state >> 8;
	volume_detect = io_read16(IO_804030);
	work = (uint16_t)~io_read16(IO_804020);
	work_long = work;
	panel_bits = (uint16_t)work;
	work_long = work_long >> 8;
	work_long = work_long >> 4;
	work_long = work_long & 3u;
	panel_sample = (uint8_t)(((work >> 4) & 0x30u) | work_long);
	bool carry = (panel_bits >> 1) & 1u;
	panel_bits = panel_bits >> 2;
	cycles((!carry) ? 202 : 200);
	if (carry)
	{
		panel_sample |= 0x40u;
		cycles(8);
	}
	carry = panel_bits & 1u;
	panel_bits = panel_bits >> 1;
	cycles((!carry) ? 18 : 16);
	if (carry)
	{
		panel_sample |= 4u;
		cycles(8);
	}
	panel_state = (panel_state & 0xFFFFFFu) | ((panel_sample & 0xFFu) << 24u);
	panel_bits = ((panel_bits >> 8) >> 1) & 4u;
	const uint8_t service_enabled = service_mode_enable;
	cycles((service_enabled == 0u) ? 72 : 70);
	if (service_enabled != 0u)
	{
		service_mode_latch = 0u;
		const uint8_t panel = (uint8_t)(panel_state >> 24u);
		cycles((panel & 0x40u) == 0u ? 42 : 40);
		if ((panel & 0x40u) != 0u)
		{
			service_mode_latch = 1u;
			cycles(16);
		}
	}

	/* the players' inputs: the sticks and three buttons from 0x804000, the other buttons from 0x804010 */
	p1_input_prev = p1_input;
	p2_input_prev = p2_input;
	work = (uint16_t)~io_read16(IO_804000);
	p2_input = (p2_input & 0xFF00u) | (work >> 8 & 0xFFu);
	p1_input = (p1_input & 0xFF00u) | (work & 0xFFu);
	const uint8_t kicks = (uint8_t)(uint16_t)~io_read16(IO_804010);
	p1_input = (p1_input & 0xFFu) | ((kicks & 7u & 0xFFu) << 8u);
	p2_input = (p2_input & 0xFFu) | ((((kicks & 0x30u) >> 4) | panel_bits & 0xFFu) << 8u);
	cycles(210);

	/* the scroll registers and the palette base (0x9240 in the other graphics mode) */
	frame_video_regs_dispatch();
	io_write16(IO_804170, cps_palette_ctrl);
	const uint8_t mode_now = gfx_base_mode;
	cycles((mode_now != 0u) ? 46 : 44);
	if (mode_now != 0u)
	{
		const uint8_t prev_mode = gfx_base_mode_prev;
		cycles((prev_mode == 0u) ? 22 : 20);
		if (prev_mode == 0u)
		{
			io_write16(IO_80410A, cps_palette_base);
			cycles(34);
		}
		else
		{
			io_write16(IO_80410A, 0x9240u);
			cycles(20);
		}
	}
	else
	{
		const uint8_t prev_mode = gfx_base_mode_prev;
		cycles((prev_mode != 0u) ? 22 : 20);
		if (prev_mode != 0u)
		{
			io_write16(IO_80410A, 0x9240u);
			cycles(20);
		}
		else
		{
			io_write16(IO_80410A, cps_palette_base);
			cycles(34);
		}
	}
	gfx_base_mode_prev = gfx_base_mode;

	/* the debug column, the sound queue, the coins, the add-on and the object RAM */
	cycles(38);
	scroll1_column_fill_fixed(work_long, ignored);
	cycles(18);
	sound_ring_drain();
	cycles(18);
	work_long = coin_pass(work_long);
	cycles(20);
	addon_ctrl_arm();
	cycles(18);
	objram_upload();

	/* the add-on's second, every 0x3C frames while its task (4) runs */
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon == 0u)
	{
		addon_tick_frames = 0u;
		cycles(16);
	}
	else
	{
		const uint8_t addon_task_state = tasks[4]->state;
		cycles((addon_task_state == 0u) ? 22 : 20);
		if (addon_task_state == 0u)
		{
			addon_tick_frames = 0u;
			cycles(16);
		}
		else
		{
			addon_tick_frames++;
			const uint8_t frames = addon_tick_frames;
			cycles((frames != 0x3Cu) ? 42 : 40);
			if (frames == 0x3Cu)
			{
				cycles(20);
				work_long = addon_counters_second_tick();
				addon_tick_frames = 0u;
				cycles(16);
			}
		}
	}

	/* a coin's pulse: its sound, and in a demo (outside free play, the scene service on and the game not
	   cleared) the request 0x1000 that ends the demo */
	const uint8_t pulses = coin_pulses_pending;
	cycles((pulses == 0u) ? 22 : 20);
	if (pulses != 0u)
	{
		coin_pulses_pending--;
		cycles(34);
		work_long = sound_req_direct(work_long);
		const uint8_t demo = demo_input_mode;
		cycles((demo == 0u) ? 22 : 20);
		if (demo != 0u)
		{
			const uint8_t service_off = scene_service_off;
			cycles((service_off != 0u) ? 22 : 20);
			if (service_off == 0u)
			{
				const uint8_t free_play_on = free_play;
				cycles((free_play_on != 0u) ? 22 : 20);
				if (free_play_on == 0u)
				{
					const uint8_t cleared = game_cleared;
					cycles((cleared != 0u) ? 22 : 20);
					if (cleared == 0u)
					{
						/* (the original tests demo_input_mode a second time) */
						const uint8_t demo_again = demo_input_mode;
						cycles((demo_again == 0u) ? 22 : 20);
						if (demo_again != 0u)
						{
							const uint16_t task_entry = 0x1000u;
							cycles(26);
							spawn_request_post(task_entry, (uint16_t)work_long, ignored, ignored_2);
						}
					}
				}
			}
		}
	}

	/* the debug switches' pauses, and the debug frame step */
	overlay_pause = (debug_switches_c & 8u) >> 3;
	const uint8_t tick_pause = (uint8_t)((debug_switches_c & 0x80u) >> 7);
	overlay_tick_pause = tick_pause;
	const uint8_t pause_enabled = overlay_pause_enable;
	cycles((pause_enabled == 0u) ? 118 : 116);
	if (pause_enabled != 0u)
	{
		debug_mode = tick_pause;
		cycles(12);
	}
	frame_service_counter = 0u;
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 38 : 36);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_c;
		cycles((switches & 2u) == 0u ? 26 : 24);
		if ((switches & 2u) != 0u)
		{
			frame_service_counter++;
			cycles(16);
		}
	}
	frame_counter++;
	rescan_flag = 0xFFu;
	frame_heartbeat = 0u;

	/* a frame off each of the 16 tasks' sleeps */
	ram_ptr<struct task> task = pointer_to(0xFFFF0000u);
	uint16_t count = 0xFu;
	cycles(64);
	do
	{
		const uint8_t state = task->state;
		cycles((state != 1u) ? 26 : 24);
		if (state == 1u)
		{
			const uint8_t sleep_count = task->sleep_count;
			task->sleep_count = sleep_count - 1u;
			cycles((sleep_count != 1u) ? 26 : 24);
			if (sleep_count == 1u)
			{
				task->state = 4u;
				cycles(16);
			}
		}
		count = count - 1u;
		task = task + 1;
		cycles((count != 0xFFFFu) ? 18 : 22);
	} while (count != 0xFFFFu);

	/* a delay loop of 0x51 turns */
	count = 0x50u;
	cycles(8);
	do
	{
		count = count - 1u;
		cycles((count != 0xFFFFu) ? 10 : 14);
	} while (count != 0xFFFFu);
	cycles(16);
}

/* When the object RAM upload was asked for (the vblank found the sprite pass unfinished), refills the
   object RAM (obj_ram_refill). */
void objram_upload(void)
{
	const uint8_t requested = objram_upload_req;
	cycles((requested == 0u) ? 22 : 20);
	if (requested == 0u)
	{
		cycles(16);
		return;
	}
	objram_upload_req = 0u;
	cycles(16);
	obj_ram_refill(0u);
}

/* Refills the object RAM at 0x708000: when asked to clear it, zeroes its first 502 objects, writes 0x1F40
   at 0x7095F2 and then copies; when asked to copy, copies the 201 objects from 0x910000 (the texts' and
   digits' second copy) to 0x708FB0. Hands back 'fill_value' (0 after a clear). 'fill_value' the clear's fill value (0 after a
   clear) (the original's D0). */
uint32_t obj_ram_refill(uint32_t fill_value)
{
	const uint8_t clear = objram_clear_req;
	cycles((clear == 0u) ? 22 : 20);
	if (clear != 0u)
	{
		objram_clear_req = 0u;
		uint32_t object = 0x708000u;
		uint16_t count = 0x1F5u;
		fill_value = 0u;
		cycles(40);
		do
		{
			io_write32(object, fill_value);
			object += 4u;
			io_write32(object, fill_value);
			count = count - 1u;
			object += 4u;
			cycles((count != 0xFFFFu) ? 34 : 38);
		} while (count != 0xFFFFu);
		io_write16(OBJECT_RAM_7095F2, 0x1F40u);
		cycles(30);
		objram_copy_req = 0u;
		uint32_t target = 0x708FB0u;
		uint32_t source = 0x910000u;
		count = 0xC8u;
		cycles(48);
		do
		{
			io_write32(target, io_read32(source));
			target += 4u;
			source += 4u;
			io_write32(target, io_read32(source));
			target += 4u;
			count = count - 1u;
			source += 4u;
			cycles((count != 0xFFFFu) ? 50 : 54);
		} while (count != 0xFFFFu);
		cycles(16);
		return fill_value;
	}
	const uint8_t copy = objram_copy_req;
	cycles((copy == 0u) ? 22 : 20);
	if (copy != 0u)
	{
		objram_copy_req = 0u;
		uint32_t target = 0x708FB0u;
		uint32_t source = 0x910000u;
		uint16_t count = 0xC8u;
		cycles(48);
		do
		{
			io_write32(target, io_read32(source));
			target += 4u;
			source += 4u;
			io_write32(target, io_read32(source));
			target += 4u;
			count = count - 1u;
			source += 4u;
			cycles((count != 0xFFFFu) ? 50 : 54);
		} while (count != 0xFFFFu);
	}
	cycles(16);
	return fill_value;
}

/* Takes the frame's scroll values as published (for the raster split) and writes the scroll registers:
   with the raster interrupt on (video_layer_mode, copied to raster_irq_enable), the top of the screen's by
   the stage (the tables 0x001F34, and 0x001F5C flipped); else all six directly. Then the next frame's
   scrolls from the layers' cameras, and the starfields' positions (written, then the next from their
   bases, mirrored when the screen is flipped). */
void frame_video_regs_dispatch(void)
{
	const uint8_t layer_mode = video_layer_mode;
	raster_irq_enable = layer_mode;
	cycles((layer_mode != 0u) ? 30 : 32);
	if (layer_mode != 0u)
	{
		scroll1_x_published = scroll1_x;
		scroll1_y_published = scroll1_y;
		scroll2_x_published = scroll2_x;
		scroll2_y_published = scroll2_y;
		scroll3_x_published = scroll3_x;
		scroll3_y_published = scroll3_y;
		scroll2_shift_2 = scroll2_shift_1;
		scroll2_shift_1 = scroll2_shift;
		const int16_t stage = (int16_t)(uint16_t)(stage_pack_row(stage_number_shown) * 2u) / 2;
		const uint8_t flipped = cfg_flip_screen;
		cycles((flipped != 0u) ? 198 : 196);
		if (flipped != 0u)
		{
			const uint16_t offset = frame_video_regs_dispatch_table_2[stage];
			cycles(36);
			switch (stage)
			{
			case CHAR_RYU:
			case CHAR_HONDA:
			case CHAR_BLANKA:
			case CHAR_GUILE:
			case CHAR_KEN:
			case CHAR_CHUN:
			case CHAR_ZANGIEF:
			case CHAR_DHALSIM:
			case CHAR_DICTATOR:
			case CHAR_SAGAT:
			case CHAR_CLAW:
			case CHAR_FEI:
			case 0x10:
			case 0x11:
			case 0x12:
			case 0x13:
				video_regs_publish();
				break;
			case CHAR_BOXER:
				video_regs_publish_boxer_flipped();
				break;
			case CHAR_CAMMY:
				video_regs_publish_cammy_flipped();
				break;
			case CHAR_HAWK:
				video_regs_publish_hawk_flipped();
				break;
			case CHAR_DEEJAY:
				video_regs_publish_deejay_flipped();
				break;
			default:
				invalid_jump(frame_video_regs_dispatch_table_2_ADDRESS + (int16_t)offset);
			}
			cycles(10);
		}
		else
		{
			const uint16_t offset = frame_video_regs_dispatch_table[stage];
			cycles(36);
			switch (stage)
			{
			case CHAR_RYU:
			case CHAR_HONDA:
			case CHAR_BLANKA:
			case CHAR_GUILE:
			case CHAR_KEN:
			case CHAR_CHUN:
			case CHAR_ZANGIEF:
			case CHAR_DHALSIM:
			case CHAR_DICTATOR:
			case CHAR_SAGAT:
			case CHAR_CLAW:
			case CHAR_FEI:
			case 0x10:
			case 0x11:
			case 0x12:
			case 0x13:
				video_regs_publish();
				break;
			case CHAR_BOXER:
				video_regs_publish_boxer();
				break;
			case CHAR_CAMMY:
				video_regs_publish_cammy();
				break;
			case CHAR_HAWK:
				video_regs_publish_hawk();
				break;
			case CHAR_DEEJAY:
				video_regs_publish_deejay();
				break;
			default:
				invalid_jump(frame_video_regs_dispatch_table_ADDRESS + (int16_t)offset);
			}
			cycles(10);
		}
	}
	else
	{
		scroll1_x_published = scroll1_x;
		scroll1_y_published = scroll1_y;
		scroll2_x_published = scroll2_x;
		scroll2_y_published = scroll2_y;
		scroll3_x_published = scroll3_x;
		scroll3_y_published = scroll3_y;
		scroll2_shift_2 = scroll2_shift_1;
		scroll2_shift_1 = scroll2_shift;
		io_write16(IO_804114, scroll3_x);
		io_write16(IO_80410C, scroll1_x);
		io_write16(IO_804110, scroll2_x);
		io_write16(IO_804112, scroll2_y);
		io_write16(IO_80410E, scroll1_y);
		io_write16(IO_804116, scroll3_y);
		cycles(304);
	}
	scroll1_x = layer1_cam_x - 0x40u;
	scroll2_x = layer2_cam_x - 0x40u;
	scroll3_x = layer3_cam_x - 0x40u;
	io_write16(IO_804118, star1_x);
	uint16_t star = star1_x_base;
	const uint8_t flip_1 = flip_screen_xor;
	cycles((int8_t)flip_1 >= 0 ? 150 : 148);
	if ((int8_t)flip_1 < 0)
	{
		star = (uint16_t)((star ^ 0x1E0u) + 0x20u);
		cycles(16);
	}
	star1_x = star;
	io_write16(IO_80411C, star2_x);
	star = star2_x_base;
	const uint8_t flip_2 = flip_screen_xor;
	cycles((int8_t)flip_2 >= 0 ? 70 : 68);
	if ((int8_t)flip_2 < 0)
	{
		star = (uint16_t)((star ^ 0x1E0u) + 0x20u);
		cycles(16);
	}
	star2_x = star;
	scroll1_y = 0x100u - layer1_cam_y;
	scroll2_y = 0x300u - layer2_cam_y;
	scroll3_y = 0x700u - layer3_cam_y;
	cps_rowscroll_offs = 0x300u - rowscroll_cam_y;
	io_write16(IO_80411A, star1_y);
	star = star1_y_base;
	const uint8_t flip_3 = flip_screen_xor;
	cycles((int8_t)flip_3 >= 0 ? 198 : 196);
	if ((int8_t)flip_3 < 0)
	{
		star ^= 0x100u;
		cycles(8);
	}
	star1_y = star;
	io_write16(IO_80411E, star2_y);
	star = star2_y_base;
	const uint8_t flip_4 = flip_screen_xor;
	cycles((int8_t)flip_4 >= 0 ? 70 : 68);
	if ((int8_t)flip_4 < 0)
	{
		star ^= 0x100u;
		cycles(8);
	}
	star2_y = star;
	cycles(28);
}

/* 0x001F84: writes the frame's scroll values (scroll1_x on, 0xFF805C to 0xFF8066) to the scroll registers
   0x80410C to 0x804116, the x's first. */
void video_regs_publish(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(160);
}

/* 0x001FB6: the raster interrupt's nothing, for the stages without a split. */
void raster_none(void)
{
	cycles(16);
}

/* 0x001FB8: Balrog's stage at the frame: as video_regs_publish (a copy of its C at its own address). */
void video_regs_publish_boxer(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(160);
}

/* 0x001FEA: Balrog's stage at the split: scroll 1 at scroll 3's published position for the lines below. */
void raster_split_boxer(void)
{
	io_write16(IO_80410C, scroll3_x_published);
	io_write16(IO_80410E, scroll3_y_published);
	cycles(64);
}

/* 0x001FFC: Balrog's stage at the frame, flipped: as video_regs_publish, but scroll 1 from scroll 3's
   values. */
void video_regs_publish_boxer_flipped(void)
{
	io_write16(IO_80410C, scroll3_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll3_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(160);
}

/* 0x00202E: Balrog's stage at the split, flipped: scroll 1 back at its own published position. */
void raster_split_boxer_flipped(void)
{
	io_write16(IO_80410C, scroll1_x_published);
	io_write16(IO_80410E, scroll1_y_published);
	cycles(64);
}

/* 0x002040: Cammy's stage at the frame: the scroll registers, scroll 2 at the fixed 0x17C, 0x300. */
void video_regs_publish_cammy(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, 0x300u);
	io_write16(IO_804110, 0x17Cu);
	io_write16(IO_804116, scroll3_y);
	cycles(152);
}

/* 0x002072: Cammy's stage at the split: scroll 2 at its published position, the layer control 0x9CE. */
void raster_split_cammy(void)
{
	io_write16(IO_804110, scroll2_x_published);
	io_write16(IO_804112, scroll2_y_published);
	io_write16(IO_804166, 0x9CEu);
	cycles(84);
}

/* 0x00208C: Cammy's stage at the frame, flipped: as video_regs_publish, and the layer control 0x9CE. */
void video_regs_publish_cammy_flipped(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	io_write16(IO_804166, 0x9CEu);
	cycles(180);
}

/* 0x0020C6: Cammy's stage at the split, flipped: scroll 2 at the fixed 0x17C, 0x300, the layer control
   0x6CE. */
void raster_split_cammy_flipped(void)
{
	io_write16(IO_804110, 0x17Cu);
	io_write16(IO_804112, 0x300u);
	io_write16(IO_804166, 0x6CEu);
	cycles(76);
}

/* 0x0020E0: T. Hawk's stage at the frame: as video_regs_publish (a copy of its C at its own address). */
void video_regs_publish_hawk(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(160);
}

/* 0x002112: T. Hawk's stage at the split: scroll 1 at scroll 3's published position, 0x10 lower. */
void raster_split_hawk(void)
{
	io_write16(IO_80410C, scroll3_x_published);
	io_write16(IO_80410E, scroll3_y_published + 0x10u);
	cycles(76);
}

/* 0x00212A: T. Hawk's stage at the frame, flipped: as video_regs_publish, but scroll 1 from scroll 3's
   values, 0x10 lower. */
void video_regs_publish_hawk_flipped(void)
{
	io_write16(IO_80410C, scroll3_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll3_y + 0x10u);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(172);
}

/* 0x002162: T. Hawk's stage at the split, flipped: scroll 1 back at its own published position. */
void raster_split_hawk_flipped(void)
{
	io_write16(IO_80410C, scroll1_x_published);
	io_write16(IO_80410E, scroll1_y_published);
	cycles(64);
}

/* 0x002174: Dee Jay's stage at the frame: as video_regs_publish (a copy of its C at its own address). */
void video_regs_publish_deejay(void)
{
	io_write16(IO_80410C, scroll1_x);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll1_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(160);
}

/* 0x0021A6: Dee Jay's stage at the split: scroll 1 at scroll 2's published position, its x shifted by
   scroll2_shift_2 (0xFF8FF8). */
void raster_split_deejay(void)
{
	io_write16(IO_80410C, scroll2_x_published + scroll2_shift_2);
	io_write16(IO_80410E, scroll2_y_published);
	cycles(80);
}

/* 0x0021BE: Dee Jay's stage at the frame, flipped: as video_regs_publish, but scroll 1 at scroll 2's
   values, its x shifted by scroll2_shift_2. */
void video_regs_publish_deejay_flipped(void)
{
	io_write16(IO_80410C, scroll2_x + scroll2_shift_2);
	io_write16(IO_804110, scroll2_x);
	io_write16(IO_804114, scroll3_x);
	io_write16(IO_80410E, scroll2_y);
	io_write16(IO_804112, scroll2_y);
	io_write16(IO_804116, scroll3_y);
	cycles(176);
}

/* 0x0021F6: Dee Jay's stage at the split, flipped: scroll 1 back at its own published position. */
void raster_split_deejay_flipped(void)
{
	io_write16(IO_80410C, scroll1_x_published);
	io_write16(IO_80410E, scroll1_y_published);
	cycles(64);
}

/* The raster interrupt's work: when the raster interrupt is on and the video's raster line register
   (0x804152) reads -3 to 0, the stage's split (the tables 0x002238, and 0x002260 flipped). */
void raster_dispatch(void)
{
	const uint8_t enabled = raster_irq_enable;
	cycles((enabled == 0u) ? 22 : 20);
	if (enabled == 0u)
	{
		cycles(16);
		return;
	}
	const uint16_t line = (uint16_t)(io_read16(IO_804152) + 3u);
	cycles((line >= 4u) ? 38 : 36);
	if (line >= 4u)
	{
		cycles(16);
		return;
	}
	const int16_t stage = (int16_t)(uint16_t)(stage_pack_row(stage_number_shown) * 2u) / 2;
	const uint8_t flipped = cfg_flip_screen;
	cycles((flipped != 0u) ? 38 : 36);
	if (flipped != 0u)
	{
		const uint16_t offset = raster_dispatch_table_2[stage];
		cycles(28);
		switch (stage)
		{
		case CHAR_RYU:
		case CHAR_HONDA:
		case CHAR_BLANKA:
		case CHAR_GUILE:
		case CHAR_KEN:
		case CHAR_CHUN:
		case CHAR_ZANGIEF:
		case CHAR_DHALSIM:
		case CHAR_DICTATOR:
		case CHAR_SAGAT:
		case CHAR_CLAW:
		case CHAR_FEI:
		case 0x10:
		case 0x11:
		case 0x12:
		case 0x13:
			raster_none();
			return;
		case CHAR_BOXER:
			raster_split_boxer_flipped();
			return;
		case CHAR_CAMMY:
			raster_split_cammy_flipped();
			return;
		case CHAR_HAWK:
			raster_split_hawk_flipped();
			return;
		case CHAR_DEEJAY:
			raster_split_deejay_flipped();
			return;
		default:
			invalid_jump(raster_dispatch_table_2_ADDRESS + (int16_t)offset);
		}
	}
	else
	{
		const uint16_t offset = raster_dispatch_table[stage];
		cycles(28);
		switch (stage)
		{
		case CHAR_RYU:
		case CHAR_HONDA:
		case CHAR_BLANKA:
		case CHAR_GUILE:
		case CHAR_KEN:
		case CHAR_CHUN:
		case CHAR_ZANGIEF:
		case CHAR_DHALSIM:
		case CHAR_DICTATOR:
		case CHAR_SAGAT:
		case CHAR_CLAW:
		case CHAR_FEI:
		case 0x10:
		case 0x11:
		case 0x12:
		case 0x13:
			raster_none();
			return;
		case CHAR_BOXER:
			raster_split_boxer();
			return;
		case CHAR_CAMMY:
			raster_split_cammy();
			return;
		case CHAR_HAWK:
			raster_split_hawk();
			return;
		case CHAR_DEEJAY:
			raster_split_deejay();
			return;
		default:
			invalid_jump(raster_dispatch_table_ADDRESS + (int16_t)offset);
		}
	}
}
