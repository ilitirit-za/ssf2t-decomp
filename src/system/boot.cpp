/**
 *    Name:        system/boot.cpp
 *    Description: power-on: the reset (the board's registers, the RAM tests and clears, with their
 *                 messages on the screen), the board's video, the kernel's start (its tasks, queues and
 *                 the ROM's options) and the round-robin scheduler; the default exception handler
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The top of the task kernel: fills the spawn requests' ring with 0xFF and clears the 0x100 bytes after it
   and the sound requests' ring, gives the sixteen tasks their stacks (from 0x000BA2), sets up the scores,
   stacks the eight free task blocks (from 0x000BE2), reads the ROM's region and options (and, with the
   service switch alone held, the service mode's), starts the sound, creates the boot scene's task and the
   kernel's service task, then runs the scheduler with the interrupts on. 'scheduler_result' what the scheduler hands
   back (it never returns) (the original's A0). 'task_blocks' the leftover handed to task creation, the task blocks'
   base after it (the original's A1). */
uint32_t kernel_init(uint16_t arg0, uint16_t arg1)
{
	uint32_t task_blocks = 0;
	uint32_t scheduler_result = 0;
	uint32_t address = 0, task_entry = 0, free_blocks = 0;
	ram_ptr<struct task> task;
	uint16_t count = 0, left = 0, priority = 0;

	unread_8022 = 0u;
	spawn_write_cursor = 0u;
	spawn_read_cursor = 0u;
	sound_req_write = 0u;
	sound_req_read = 0u;
	address = 0xFFFF80AAu;    /* spawn_request_ring */
	count = 0x1Fu;
	cycles(108);
	do
	{
		mem_write32(address, 0xFFFFFFFFu);
		address += 4u;
		mem_write32(address, 0xFFFFFFFFu);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	address = 0xFFFF81AAu;
	count = 0x1Fu;
	cycles(16);
	do
	{
		mem_write32(address, 0u);
		address += 4u;
		mem_write32(address, 0u);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	address = 0xFFFF0A7Eu;    /* sound_req_ring */
	count = 0x1FFu;
	cycles(16);
	do
	{
		mem_write32(address, 0u);
		address += 4u;
		mem_write32(address, 0u);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	address = 0xBA2u;
	task = pointer_to(0xFFFF0000u);
	count = 0xFu;
	cycles(24);
	do
	{
		task->stack_init = DATA32(address);
		left = count - 1u;
		count = left;
		address += 4u;
		task = task + 1;
		cycles((left != 0xFFFFu) ? 58 : 62);
	} while (left != 0xFFFFu);
	cycles(18);
	score_table_init();
	address = 0xBE2u;
	free_blocks = 0xFFFF0A30u;
	count = 7u;
	cycles(24);
	do
	{
		const uint32_t block = DATA32(address);
		free_blocks -= 4u;
		mem_write16(free_blocks + 2u, block);
		mem_write16(free_blocks, block >> 16);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	free_tcb_sp = free_blocks;
	free_tcb_count = 8u;
	unread_8356 = 0u;
	overlay_pause_enable = 0u;
	address = 0x1CCu;    /* the ROM's options */
	region = mem_read16(0x1CCu);
	rom_option_2 = mem_read8(0x1CEu);
	rom_option_3 = mem_read8(0x1CFu);
	rom_option_4 = mem_read8(0x1D0u);
	rom_option_5 = mem_read8(0x1D1u);
	rom_option_6 = mem_read8(0x1D2u);
	const uint8_t held = (uint8_t)~io_read8(IO_804000);
	cycles((held != 0x10u) ? 230 : 228);
	if (held == 0x10u)
	{
		service_mode_enable = mem_read8(address + 8u);
		cycles(20);
	}
	cycles(10);
	io_write8(QSOUND_RAM_619FFB, 0x88u);
	io_write8(QSOUND_RAM_619FFD, 0u);
	io_write8(QSOUND_RAM_619FFF, 0xFFu);
	boot_pending = 1u;
	priority = 0u;
	task_entry = boot_scene_task_ADDRESS;
	cycles(114);
	task_create(priority, arg0, arg1, task_entry, task_blocks);
	priority = 0xC0u;
	task_entry = kernel_service_task_ADDRESS;
	cycles(38);
	task_create(priority, arg0, arg1, task_entry, task_blocks);
	set_low_byte(panel_state, 0xFFu);
	panel_state = (panel_state & 0xFFFF00FFu) | 0xFF00u;
	panel_state = (panel_state & 0xFF00FFFFu) | 0xFF0000u;
	panel_state = (panel_state & 0xFFFFFFu) | 0xFF000000u;
	write_status(0x2000u);
	take_interrupts();
	cycles(80);
	scheduler_result = scheduler();
	return scheduler_result;
}

/* The round-robin task scheduler, and the bottom of the kernel: each frame, after the frame's wait, runs
   every task whose state is 4 or more, the interrupts masked while it looks at a task; a task that sets
   rescan_flag starts the round over. Between rounds it waits while the overlay's pause holds, and in
   service mode while its latch holds. */
uint32_t scheduler(void)
{
	bool rescan = false;
	ram_ptr<struct task> task;
	uint16_t count = 0, left = 0;

	for (;;)
	{
		do
		{
			rescan_flag = 0u;
			cycles(16);
			frame_wait();
			task = pointer_to(0xFFFF0000u);
			take_interrupts();
			cycles(8);
			count = 0xFu;
			cycles(8);
			do
			{
				write_status(0x2300u);
				take_interrupts();
				const uint8_t flag = rescan_flag;
				cycles((flag != 0u) ? 38 : 36);
				rescan = flag != 0u;
				if (rescan)
					break;
				const uint8_t state = task->state;
				cycles((state >= 4u) ? 30 : 28);
				if (state >= 4u)
					kernel_dispatch(address_of(task));
				write_status(0x2000u);
				take_interrupts();
				task = task + 1;
				left = count - 1u;
				count = left;
				cycles((left != 0xFFFFu) ? 34 : 38);
			} while (left != 0xFFFFu);
		} while (rescan);
		for (;;)
		{
			const uint8_t paused = overlay_pause;
			cycles((paused != 0u) ? 22 : 20);
			if (paused != 0u)
				continue;
			const uint8_t service = service_mode_enable;
			cycles((service == 0u) ? 22 : 20);
			if (service == 0u)
				break;
			const uint8_t latched = service_mode_latch;
			cycles((latched != 0u) ? 22 : 20);
			if (latched == 0u)
				break;
		}
		cycles(10);
	}
	unreachable();
}

/* Builds a six-entry pointer array at 0xFFD6F2 over the six 8-byte score records at 0xFFD6A2, copies the
   default records from the ROM (0x000C02) into them and keeps the first one's score as the top score. */
void score_table_init(void)
{
	uint32_t record = 0, to = 0;
	uint16_t count = 0, left = 0;

	record = 0xFFFFD6A2u;
	to = 0xFFFFD6F2u;
	count = 5u;
	cycles(20);
	do
	{
		mem_write32(to, record);
		left = count - 1u;
		count = left;
		to += 4u;
		record += 8u;
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	to = 0xFFFFD6A2u;
	uint32_t from = score_table_init_data_ADDRESS;
	high_score_top = score_table_init_data;
	count = 5u;
	cycles(44);
	do
	{
		mem_write32(to, DATA32(from));
		from += 4u;
		to += 4u;
		mem_write32(to, DATA32(from));
		left = count - 1u;
		count = left;
		from += 4u;
		to += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* The default exception handler (vectors 2 to 11): masks the interrupts, clears the object RAM, the three
   tile maps and the work RAM, and starts the board over from its video (board_video_init). 'second_arg' the boot's
   second argument, handed on (the original's D2). 'pattern_offset' receives the RAM test's pattern offset (the
   original's D3). 'clear_count' receives the work RAM clear's spent count (the original's D4). 'resume_at' receives
   the address the original resumes at (the original's A4). */
void exc_default(uint32_t &attributes, uint32_t &second_arg, uint32_t &pattern_offset, uint32_t &clear_count, uint32_t &resume_at)
{
	uint32_t kept_first = 0, kept_last = 0;
	uint32_t first = 0, map_end = 0; clear_count = 0;

	write_status(0x600u);
	take_interrupts();
	cycles(42);
	object_ram_clear_both();
	cycles(18);
	scroll1_map_clear();
	cycles(18);
	scroll2_map_clear();
	cycles(18);
	scroll3_map_clear(attributes, map_end);
	resume_at = 0x32Eu;
	cycles(18);
	work_ram_clear(clear_count);
	cycles(10);
	pattern_offset = board_video_init(first, map_end, 0u, attributes, second_arg);
}

/* The reset (the program's start, vector 1): sets the board's video, object and layer registers, loads the
   boot palette, clears the object RAM, the tile maps and the work RAM, waits, then tests each RAM (the
   tile maps of scroll 1, 2 and 3, the other video RAM at 0x910000, the object RAM and the work RAM) with
   its name, error and OK messages on the screen (boot_text_print), waits for the sound CPU's 0x77, tests
   the sound's shared RAM, and goes on to board_video_init. */
void reset(void)
{
	uint32_t spare = 0, saved_long = 0, pattern_offset = 0, clear_spare = 0, first = 0, last = 0;
	first = 0; last = 0; spare = 0; saved_long = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0, ignored_5 = 0, ignored_6 = 0, text = 0;
	uint16_t count = 0, left = 0;

	write_status(0x600u);
	take_interrupts();
	io_write16(0x400000u, 0x7080u);
	io_write16(IO_8040A0, 0u);
	cycles(74);
	gfxram::clear_low();
	cycles(18);
	boot_palette_load();
	io_write16(IO_804100, 0x9180u);
	io_write16(IO_80410C, 0xFFC0u);
	io_write16(IO_80410E, 0u);
	io_write16(OBJECT_OUTPUT_400002, 0x807Du);
	io_write16(OBJECT_OUTPUT_400008, 0x40u);
	io_write16(OBJECT_OUTPUT_40000A, 0x10u);
	io_write16(IO_804102, 0x90C0u);
	io_write16(IO_804104, 0x9040u);
	io_write16(IO_804106, 0x9080u);
	io_write16(IO_804108, 0x9200u);
	io_write16(IO_80414E, 0u);
	io_write16(IO_804150, 0x106u);
	io_write16(IO_804152, 0x106u);
	cycles(278);
	object_ram_clear_both();
	cycles(18);
	scroll1_map_clear();
	cycles(18);
	scroll2_map_clear();
	cycles(18);
	scroll3_map_clear(spare, last);
	cycles(18);
	work_ram_clear(ignored_3);
	io_write16(IO_804040, 0xF08u);
	io_write16(IO_804166, 0x12C2u);
	io_write16(OBJECT_OUTPUT_400004, 0x4570u);
	io_write16(OBJECT_OUTPUT_400006, 0x1101u);
	io_write16(IO_804122, 0x3Eu);
	io_write16(IO_804170, 0x3Fu);
	io_write16(IO_80410A, 0x9000u);
	count = 0x4000u;
	cycles(148);
	do
	{
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	/* scroll 1's tile map */
	text = 0xC51u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x90C000u;
	text = 0xC5Bu;
	last = 0x90FFFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, ignored_5, ignored_6);
	text = 0xC66u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	/* scroll 2's tile map */
	text = 0xC71u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x904000u;
	text = 0xC7Cu;
	last = 0x907FFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, ignored_5, ignored_6);
	text = 0xC87u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	cycles(18);
	scroll2_map_clear();
	/* scroll 3's tile map */
	text = 0xC92u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x908000u;
	text = 0xC9Cu;
	last = 0x90BFFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, ignored_5, ignored_6);
	text = 0xCA7u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	cycles(18);
	scroll3_map_clear(spare, last);
	/* the other video RAM at 0x910000 */
	text = 0xCB2u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x910000u;
	text = 0xCBDu;
	last = 0x910FFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, ignored_5, ignored_6);
	text = 0xCC8u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	/* the object RAM (with the same messages as 0x910000's) */
	text = 0xCB2u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x708000u;
	text = 0xCBDu;
	last = 0x709FFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, ignored_5, ignored_6);
	text = 0xCC8u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	/* the work RAM */
	text = 0xC32u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0xFF0000u;
	text = 0xC3Bu;
	last = 0xFFFFFCu;
	cycles(58);
	ram_test_range(first, last, text, ignored, saved_long, pattern_offset);
	text = 0xC46u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	/* the sound CPU's ready and the RAM it shares */
	io_write16(IO_804040, 0xF08u);
	cycles(20);
	uint8_t sound_ready = 0;
	do
	{
		sound_ready = io_read8(QSOUND_RAM_619FFF);
		cycles((sound_ready != 0x77u) ? 46 : 44);
	} while (sound_ready != 0x77u);
	text = 0xCD4u;
	cycles(26);
	boot_text_print(text, ignored, ignored_2);
	first = 0x618000u;
	text = 0xCDFu;
	last = 0x619FFEu;
	cycles(58);
	boot_ram_pattern_test(first, last, text);
	text = 0xCEAu;
	cycles(26);
	boot_text_print(text, spare, last);
	pattern_offset = board_video_init(first, last, text, spare, saved_long);
}

/* Writes the board's video, layer, object and coin registers (0x804100-0x804108, 0x400008/0x40000A,
   0x804040) and their copies in the work RAM, reads the network's and the add-on's presence from 0x804030
   (bits 15 and 14 clear: there), clears the layers' scrolls and boots the main program (boot_to_main, which
   does not return: the ram_test_range after it is where the original's code runs on into). 'first' the boot's
   scheduler result slot, then the first long tested (the original's A0). 'last' the boot's leftover, then the last
   long tested (the original's A1). 'first_arg' the boot's first argument (the original's D1). 'second_arg' the
   boot's second argument; receives the RAM test's saved long (the original's D2). 'pattern_offset' receives the RAM
   test's pattern offset (the original's D3). 'kept_first' an address slot handed through (unused) (the original's
   A0). 'kept_last' an address slot handed through (unused) (the original's A1). */
uint32_t board_video_init(uint32_t first, uint32_t last, uint32_t text, uint32_t &first_arg, uint32_t &second_arg)
{
	uint32_t kept_first = 0;
	uint32_t kept_last = 0;
	uint32_t pattern_offset = 0;
	uint16_t arg_word = (uint16_t)second_arg;
	bool carry = false;
	uint32_t work_base = 0, saved_long = 0;

	work_base = 0xFFFF8000u;
	io_write16(IO_804122, 0x3Fu);
	videocontrol_low = 0x3Fu;
	io_write16(OBJECT_OUTPUT_400002, 0x807Du);
	obj_unk1_or = 0x8000u;
	io_write16(IO_804166, 0x12CEu);
	cps_layer_ctrl = 0x12CEu;
	io_write16(OBJECT_OUTPUT_400004, 0x4570u);
	obj_pri = 0x4570u;
	io_write16(OBJECT_OUTPUT_400006, 0x1101u);
	obj_unk2 = 0x1101u;
	put_bank = 0xC000u;
	objram_bank = 0u;
	io_write16(IO_8040E0, 0u);
	cps_palette_ctrl = 0x3Fu;
	cps_palette_base = 0x9000u;
	io_write16(IO_804100, 0x7080u);
	cps_obj_base = 0x7080u;
	io_write16(IO_804102, 0x90C0u);
	cps_scroll1_base = 0x90C0u;
	io_write16(IO_804104, 0x9040u);
	cps_scroll2_base = 0x9040u;
	io_write16(IO_804106, 0x9080u);
	cps_scroll3_base = 0x9080u;
	io_write16(IO_804108, 0x9200u);
	cps_other_base = 0x9200u;
	io_write16(OBJECT_OUTPUT_400008, 0x40u);
	obj_xoffs = 0x40u;
	io_write16(OBJECT_OUTPUT_40000A, 0x10u);
	obj_yoffs = 0x10u;
	io_write16(IO_804040, 0xF08u);
	coin_output_bits_a = 0xF00u;
	coin_output_bits_b = 8u;
	network_present = 0u;
	carry = io_read16(IO_804030) >> 15;
	cycles(carry ? 642 : 640);
	if (!carry)
	{
		network_present = 1u;
		cycles(16);
	}
	addon_present = 0u;
	carry = (io_read16(IO_804030) >> 14) & 1u;
	cycles(carry ? 52 : 50);
	if (!carry)
	{
		addon_present = 1u;
		cycles(16);
	}
	layer1_cam_x = 0u;
	scroll1_x = 0u;
	layer2_cam_x = 0u;
	scroll2_x = 0u;
	layer3_cam_x = 0u;
	scroll3_x = 0u;
	star1_x_base = 0u;
	star1_x = 0u;
	star2_x_base = 0u;
	star2_x = 0u;
	rowscroll_cam_y = 0u;
	cps_rowscroll_offs = 0u;
	layer1_cam_y = 0x100u;
	scroll1_y = 0x100u;
	layer2_cam_y = 0u;
	scroll2_y = 0u;
	layer3_cam_y = 0u;
	scroll3_y = 0u;
	star1_y_base = 0u;
	star1_y = 0u;
	star2_y_base = 0u;
	star2_y = 0u;
	sprite_pass_armed = 0u;
	objram_upload_req = 0u;
	cycles(358);
	if (1u)
		first = boot_to_main((uint16_t)first_arg, arg_word);
	second_arg = saved_long;
	ram_test_range(first, last, text, first_arg, second_arg, pattern_offset);
	return pattern_offset;
}

/* Tests the RAM from 'first' to 'last' a long at a time: writes each of the two test longs at 0x000772 over the
   long, reads it back and puts the long's value back; a long that does not keep it prints the text and
   hangs. 'first' the first long tested (the original's A0). 'last' the last long tested (the original's A1). 'spare'
   a slot handed through (unused) (the original's D1). 'saved_long' receives the last long's saved value (the
   original's D2). 'pattern_offset' receives the patterns' offset (the original's D3). 'kept_first' an address slot
   handed through (unused) (the original's A0). 'kept_last' an address slot handed through (unused) (the original's
   A1). */
void ram_test_range(uint32_t first, uint32_t last, uint32_t text, uint32_t &p_count, uint32_t &saved_long, uint32_t &pattern_offset)
{
	uint32_t kept_first = 0;
	uint32_t kept_last = 0;
	uint32_t address = 0, count = 0, pattern = 0, offset = 0, ignored = 0, ignored_2 = 0, ignored_3 = 0;
	uint16_t left = 0;

	const uint32_t start = first;
	count = 1u;
	offset = 0u;
	cycles(16);
	do
	{
		pattern = PROGRAM32(ram_test_range_data_ADDRESS + (int16_t)offset);
		address = start;
		cycles(22);
		do
		{
			saved_long = mem_read32(address);
			mem_write32(address, pattern);
			const uint32_t read_back = mem_read32(address);
			cycles((pattern != read_back) ? 64 : 62);
			if (pattern != read_back)
			{
				cycles(18);
				boot_text_print(text, ignored, ignored_3);
				cycles(16);
				for (;;)
				{
					cycles(10);
				}
			}
			mem_write32(address, saved_long);
			address += 4u;
			cycles((address <= last) ? 28 : 26);
		} while (address <= last);
		offset = (uint16_t)(offset + 4u);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(8);
	p_count = count;
	pattern_offset = offset;
}

/* Tests the odd bytes (the sound's shared RAM) from 'first' to 'last': writes each of the two test bytes at
   0x0007BE over each byte and reads it back (a byte that does not keep it prints the text and hangs), then
   sets the bytes up to 'last' - 4 to 0xFF. 'first' the first byte pair tested (the original's A0). 'last' the end of the
   bytes tested (the original's A1). */
void boot_ram_pattern_test(uint32_t first, uint32_t last, uint32_t text)
{
	uint32_t first_pair = 0, last_pair = 0;
	first_pair = first;
	last_pair = last;
	uint32_t address = 0, ignored = 0, ignored_2 = 0, ignored_3 = 0;
	uint16_t count = 0, offset = 0, left = 0;

	const uint32_t start = first_pair;
	count = 1u;
	offset = 0u;
	cycles(16);
	do
	{
		const uint8_t pattern = (uint8_t)boot_ram_pattern_test_data[(int16_t)offset / 2];
		address = start;
		cycles(18);
		do
		{
			io_write8(address + 1u, pattern);
			const uint8_t read_back = io_read8(address + 1u);
			cycles(pattern != read_back ? 50 : 48);
			if (pattern != read_back)
			{
				cycles(18);
				boot_text_print(text, ignored, ignored_3);
				cycles(16);
				for (;;)
				{
					cycles(10);
				}
			}
			address += 2u;
			cycles((address <= last_pair) ? 24 : 22);
		} while (address <= last_pair);
		offset += 2u;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	address = start;
	last_pair -= 4u;
	cycles(12);
	do
	{
		io_write8(address + 1u, 0xFFu);
		address += 2u;
		cycles((address <= last_pair) ? 56 : 54);
	} while (address <= last_pair);
	cycles(8);
}

/* Prints a boot message to scroll 1's tile map (0x90C000): its column and row bytes, an attribute byte,
   then its characters to a zero, one tile column (0x80 bytes) apart. Hands back the last character (D1)
   and where the text and the map were left (A0, A1). 'last_char' the last character read (the closing zero) (the
   original's D1). 'text_end' where the text was left, past its zero (the original's A0). 'map_end' the map cell
   after the last character (the original's A1). */
void boot_text_print(uint32_t text, uint32_t &last_char, uint32_t &map_end)
{
	uint32_t text_end = 0;
	uint32_t cursor = text;
	uint32_t column_offset = DATA8(cursor);
	column_offset = (uint16_t)(column_offset << 7);
	cursor++;
	uint32_t cell = 0x90C000u + (uint16_t)(column_offset + ((uint32_t)DATA8(cursor) << 2));
	cursor++;
	const uint16_t attributes = DATA8(cursor);
	cursor++;
	cycles(94);
	for (;;)
	{
		const uint8_t character = DATA8(cursor);
		last_char = character;
		cursor++;
		cycles((character == 0u) ? 38 : 36);
		if (character == 0u)
			break;
		io_write16(cell, last_char);
		io_write16(cell + 2u, attributes);
		cell += 0x80u;
		cycles(50);
	}
	cycles(8);
	text_end = cursor;
	map_end = cell;
}

/* Clears the work RAM from 0xFF0000, 0x10000 bytes. 'spare' a slot handed through (unused) (the original's D4). */
void work_ram_clear(uint32_t &p_count)
{
	uint32_t end_at = 0;
	uint16_t count = 0, left = 0;
	uint32_t address = 0, zero = 0;

	address = TASK_ADDRESS(0);
	count = 0x1FFFu;
	zero = 0u;
	cycles(24);
	do
	{
		mem_write32(address, zero);
		address += 4u;
		mem_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 50 : 54);
	} while (left != 0xFFFFu);
	cycles(8);
	set_low_word(p_count, count);
	end_at = address;
}

/* Fills the first tile layer's map (0x90C000-0x90FFFF) with blank tile 0x20. */
void scroll1_map_clear(void)
{
	uint16_t tile = 0, attributes = 0;
	uint32_t address = 0, end = 0;

	address = 0x90C000u;
	end = 0x90FFFFu;
	tile = 0x20u;
	attributes = 0u;
	cycles(46);
	do
	{
		io_write16(address, tile);
		address += 2u;
		io_write16(address, attributes);
		address += 2u;
		cycles((address <= end) ? 48 : 46);
	} while (address <= end);
	cycles(8);
}

/* Fills the second tile layer's map (0x904000-0x907FFF) with blank tile 0x2000. */
void scroll2_map_clear(void)
{
	uint16_t tile = 0, attributes = 0;
	uint32_t address = 0, end = 0;

	address = 0x904000u;
	end = 0x907FFFu;
	tile = 0x2000u;
	attributes = 0u;
	cycles(46);
	do
	{
		io_write16(address, tile);
		address += 2u;
		io_write16(address, attributes);
		address += 2u;
		cycles((address <= end) ? 48 : 46);
	} while (address <= end);
	cycles(8);
}

/* Fills the third tile layer's map (0x908000-0x90BFFF) with blank tile 0x5600. Hands back the attributes
   written (0, D1) and the map's end (A1). 'attributes' the attribute word written (0) (the original's D1). 'map_end'
   the map's end address (the original's A1). */
void scroll3_map_clear(uint32_t &attributes, uint32_t &map_end)
{
	uint16_t tile = 0;
	uint32_t address = 0, end = 0;

	address = 0x908000u;
	end = 0x90BFFFu;
	tile = 0x5600u;
	attributes = 0u;
	cycles(36);
	do
	{
		io_write16(address, tile);
		address += 2u;
		io_write16(address, attributes);
		address += 2u;
		cycles((address <= end) ? 48 : 46);
	} while (address <= end);
	cycles(8);
	map_end = end;
}

/* Clears both object RAM banks (0x708000, the bank selected at 0x8040E0), each ended by the end marker
   0x8000 at 0x7095F2, then 0x910000-0x910FFF. */
void object_ram_clear_both(void)
{
	uint16_t count = 0, left = 0, zero_word = 0, zero_word_2 = 0;
	uint32_t address = 0, end = 0, zero = 0;

	io_write16(IO_8040E0, 0u);
	address = 0x708000u;
	zero_word = 0u;
	zero = 0u;
	count = 0x389u;
	cycles(52);
	do
	{
		io_write16(address, zero_word);
		address += 2u;
		io_write16(address, zero);
		address += 2u;
		io_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 54 : 58);
	} while (left != 0xFFFFu);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	address = 0x708000u;
	io_write16(IO_8040E0, 1u);
	zero_word = 0u;
	zero = 0u;
	count = 0x389u;
	cycles(72);
	do
	{
		io_write16(address, zero_word);
		address += 2u;
		io_write16(address, zero);
		address += 2u;
		io_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 54 : 58);
	} while (left != 0xFFFFu);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	io_write16(IO_8040E0, 0u);
	address = 0x910000u;
	end = 0x910FFFu;
	zero_word = 0u;
	zero_word_2 = 0u;
	cycles(82);
	do
	{
		io_write16(address, zero_word);
		address += 2u;
		io_write16(address, zero_word_2);
		address += 2u;
		cycles((address <= end) ? 48 : 46);
	} while (address <= end);
	cycles(8);
}

/* Writes the boot screen's palette (0x000CF6) to the graphics RAM at 0x900400, full brightness. */
void boot_palette_load(void)
{
	io_write32(GFX_RAM_900400, boot_palette_load_data | 0xF000F000u);
	io_write32(GFX_RAM_900404, boot_palette_load_data_2 | 0xF000F000u);
	io_write32(GFX_RAM_900408, boot_palette_load_data_3 | 0xF000F000u);
	io_write32(GFX_RAM_90040C, boot_palette_load_data_4 | 0xF000F000u);
	io_write32(GFX_RAM_900410, boot_palette_load_data_5 | 0xF000F000u);
	io_write32(GFX_RAM_900414, boot_palette_load_data_6 | 0xF000F000u);
	io_write32(GFX_RAM_900418, boot_palette_load_data_7 | 0xF000F000u);
	io_write32(GFX_RAM_90041C, boot_palette_load_data_8 | 0xF000F000u);
	cycles(364);
}
