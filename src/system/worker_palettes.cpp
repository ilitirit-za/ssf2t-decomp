/**
 *    Name:        system/worker_palettes.cpp
 *    Description: the generic worker task (task 0) and the palette jobs it runs: fades of all the palette
 *                 pages, of some of them, of one page or one row, a row's flashing, and two brightness sets
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The palette RAM is pages of 0x400 bytes from 0x900000: pages 0 to 3 of 32 rows, pages 4 and 5 of 8
 *    (a row is 16 colours, 0x20 bytes, each colour's top nibble its brightness). Each page has a mask of the
 *    rows at the end of their fade at 0xFFE14E + 4 * page, and palette_rows_changed (0xFFE14A) adds the six
 *    masks up after a step: 0x1FA (four 0xFFFFFFFF and two 0xFF) when every row is at its end.
 */
#include "game.h"

namespace
{
/* What a step adds to a colour: its brightness nibble down or up by one. */
constexpr uint16_t DARKER = 0xF000u;
constexpr uint16_t BRIGHTER = 0x1000u;

/* palette_rows_changed when every row of the six pages is marked. */
constexpr uint32_t ALL_ROWS_MARKED = 0x1FAu;

/* A palette page's address, and its rows' mask (as the original addresses it, the top byte set). */
constexpr uint32_t page_address(uint32_t page)
{
	return 0x900000u + page * 0x400u;
}

constexpr uint32_t page_mask(uint32_t page)
{
	return 0xFFFFE14Eu + page * 4u;
}

/* The worker's jobs: the task's arg0 is the job times two (the offset into dynamic_task0_jump_table 0x000EC2,
   whose entries lead to the addresses in the comments). */
enum worker_job : int16_t
{
	PALETTES_FADE_OUT = 0,                /* 0x000F00 */
	PALETTES_FADE_IN = 1,                 /* 0x000F54 */
	PALETTE_ROW_FADE_OUT = 2,             /* 0x00115A */
	PALETTE_ROW_FADE_IN = 3,              /* 0x0011C0 */
	PALETTE_ROW_FLASH = 4,                /* 0x00137A */
	PAGE0_FADE_OUT = 5,                   /* 0x0013F0 */
	PAGE1_FADE_OUT = 6,                   /* 0x00141A */
	PAGE2_FADE_OUT = 7,                   /* 0x001444 */
	PAGE3_FADE_OUT = 8,                   /* 0x00146E */
	PAGE0_FADE_IN = 9,                    /* 0x00149A */
	PAGE1_FADE_IN = 10,                   /* 0x0014C2 */
	PAGE2_FADE_IN = 11,                   /* 0x0014F0 */
	PAGE3_FADE_IN = 12,                   /* 0x00151E */
	PALETTES_FADE_OUT_FROM_ROW1 = 13,     /* 0x000FA6 */
	PALETTES_FADE_IN_FROM_ROW1 = 14,      /* 0x000FFA */
	PAGES123_FADE_OUT = 15,               /* 0x001046 */
	PAGES123_FADE_IN = 16,                /* 0x001096 */
	UPPER_PAGES_FADE_OUT_STEPS = 17,      /* 0x00154C */
	PAGE0_FADE_IN_STEPS = 18,             /* 0x0015A2 */
	PAGE2_FADE_IN_STEPS = 19,             /* 0x0015CE */
	PAGE3_FADE_IN_STEPS = 20,             /* 0x0015FC */
	PAGES23_FADE_OUT = 21,                /* 0x0010E2 */
	PAGES23_FADE_IN = 22,                 /* 0x001120 */
	PAGE1_FADE_IN_STEPS = 23,             /* 0x00162A */
	ROWS_BRIGHTNESS_C = 24,               /* 0x001658 */
	ROWS_BRIGHTNESS_F = 25,               /* 0x0016E8 */
	PALETTES_FADE_OUT_FILL = 26,          /* 0x001738 */
	PALETTES_FADE_OUT_FROM_ROW1_FILL = 27,/* 0x001792 */
	PALETTES_FADE_IN_CLAMPED = 28,        /* 0x0017EE */
};

using pages_step = void (*)(uint16_t step);
using page_rows_step = void (*)(uint16_t step, uint16_t last_row, uint32_t page, uint32_t mask);
using fill_setup = void (*)(uint32_t &p_d1, uint32_t &p_d2);

/* Sleeps the task arg1's low byte frames; skip_none: not at all when that is 0 (two shapes of the
   original's copies). */
void sleep_delay(ram_ptr<struct task> task, bool skip_none)
{
	const uint8_t delay = (uint8_t)task->arg1;
	if (!skip_none)
	{
		cycles(34);
		task_sleep(delay);
		return;
	}
	cycles((delay == 0u) ? 26 : 24);
	if (delay != 0u)
	{
		cycles(18);
		task_sleep(delay);
	}
}

/* Counts the steps in arg1's high byte down by one; hands back the count before. */
uint8_t count_down_steps(ram_ptr<struct task> task)
{
	const uint8_t steps = (uint8_t)(task->arg1 >> 8u);
	task->arg1 = (task->arg1 & 0xFFu) | ((steps - 1u & 0xFFu) << 8u);
	return steps;
}

/* Adds step to the rows 0 to last_row of the page from page, marking each in the mask at mask, and adds the
   mask to palette_rows_changed. */
void page_rows_brighten(uint16_t step, uint16_t last_row, uint32_t page, uint32_t mask)
{
	uint16_t row = last_row;
	do
	{
		cycles(18);
		page = gfxram::row_add_mark(step, (uint8_t)row, page, mask);
		row = row - 1u;
		cycles((row != 0xFFFFu) ? 10 : 14);
	} while (row != 0xFFFFu);
	palette_rows_changed += mem_read32(mask);
	cycles(52);
}

/* As page_rows_brighten, but what it adds to palette_rows_changed is page 0's mask (whatever mask it is
   given: it is called for page 0 only), its top bit set when step darkens and cleared when it brightens. */
void page_rows_brighten_signed(uint16_t step, uint16_t last_row, uint32_t page, uint32_t mask)
{
	uint16_t row = last_row;
	do
	{
		cycles(18);
		page = gfxram::row_add_mark(step, (uint8_t)row, page, mask);
		row = row - 1u;
		cycles((row != 0xFFFFu) ? 10 : 14);
	} while (row != 0xFFFFu);
	const uint32_t page0_rows = palette_page0_rows;
	cycles((int16_t)step < 0 ? 26 : 24);
	if ((int16_t)step < 0)
	{
		palette_rows_changed += page0_rows | 0x80000000u;
		cycles(52);
		return;
	}
	palette_rows_changed += page0_rows & 0x7FFFFFFFu;
	cycles(54);
}

/* Adds step to the 16 colours of the row at row_address, unless the row's brightness is 0xF or would
   become 0xC: then it clears the row's bit in the mask at mask instead. Hands back the next row. */
uint32_t row_brighten_clamped(uint16_t step, uint8_t row, uint32_t row_address, uint32_t mask)
{
	const uint16_t brightness = io_read16(row_address) & ~0xFFFu;
	cycles((brightness == 0xF000u) ? 34 : 32);
	if (brightness != 0xF000u)
	{
		const uint16_t next = (io_read16(row_address) + step) & 0xF000u;
		cycles((next == 0xC000u) ? 38 : 36);
		if (next != 0xC000u)
		{
			uint16_t quads = 3u;
			cycles(8);
			do
			{
				io_write16(row_address, io_read16(row_address) + step);
				row_address += 2u;
				io_write16(row_address, io_read16(row_address) + step);
				row_address += 2u;
				io_write16(row_address, io_read16(row_address) + step);
				row_address += 2u;
				io_write16(row_address, io_read16(row_address) + step);
				quads = quads - 1u;
				row_address += 2u;
				cycles((quads != 0xFFFFu) ? 58 : 62);
			} while (quads != 0xFFFFu);
			cycles(16);
			return row_address;
		}
	}
	row_address += 0x20u;
	const uint32_t marked = mem_read32(mask);
	cycles((row & 0x1Fu) > 0xFu ? 2 : 0);
	mem_write32(mask, marked & ~shl32(1u, (int)(row & 0x1Fu)));
	cycles(56);
	return row_address;
}

/* As page_rows_brighten, through row_brighten_clamped. */
void page_rows_brighten_clamped(uint16_t step, uint16_t last_row, uint32_t page, uint32_t mask)
{
	uint16_t row = last_row;
	do
	{
		cycles(18);
		page = row_brighten_clamped(step, (uint8_t)row, page, mask);
		row = row - 1u;
		cycles((row != 0xFFFFu) ? 10 : 14);
	} while (row != 0xFFFFu);
	palette_rows_changed += mem_read32(mask);
	cycles(52);
}

/* Steps pages 1 to 5 by step through rows_step (the tail of palette_pages_brighten_from_row1 and
   palette_pages_brighten_clamped). */
void pages_1_to_5_brighten(uint16_t step, page_rows_step rows_step)
{
	for (uint32_t page = 1u; page <= 3u; page++)
	{
		cycles(46);
		rows_step(step, 0x1Fu, page_address(page), page_mask(page));
	}
	cycles(46);
	rows_step(step, 7u, page_address(4u), page_mask(4u));
	cycles(28);
	rows_step(step, 7u, page_address(5u), page_mask(5u));
}

/* Steps every row of the six pages by step (page_rows_brighten), pages 0 to 3 at 0x924000 on in the other
   graphics mode; palette_rows_changed is the masks' total. */
void palette_pages_brighten(uint16_t step)
{
	palette_rows_changed = 0u;
	for (uint32_t page = 0u; page <= 3u; page++)
	{
		uint32_t address = page_address(page);
		const uint8_t other_mode = gfx_base_mode;
		const uint32_t cost = (page == 0u) ? 56u : 32u;
		cycles((other_mode == 0u) ? cost + 2u : cost);
		if (other_mode != 0u)
		{
			address = GFX_RAM_924000 + page * 0x400u;
			cycles(12);
		}
		cycles(34);
		page_rows_brighten(step, 0x1Fu, address, page_mask(page));
	}
	cycles(46);
	page_rows_brighten(step, 7u, page_address(4u), page_mask(4u));
	cycles(28);
	page_rows_brighten(step, 7u, page_address(5u), page_mask(5u));
}

/* As palette_pages_brighten (in the first graphics mode only), page 0 from its second row (0x900020). */
void palette_pages_brighten_from_row1(uint16_t step)
{
	palette_rows_changed = 0u;
	cycles(70);
	page_rows_brighten_signed(step, 0x1Eu, GFX_RAM_900020, page_mask(0u));
	pages_1_to_5_brighten(step, page_rows_brighten);
}

/* As palette_pages_brighten (in the first graphics mode only), leaving the rows at brightness 0xF or that
   would reach 0xC (row_brighten_clamped). */
void palette_pages_brighten_clamped(uint16_t step)
{
	palette_rows_changed = 0u;
	cycles(70);
	page_rows_brighten_clamped(step, 0x1Fu, page_address(0u), page_mask(0u));
	pages_1_to_5_brighten(step, page_rows_brighten_clamped);
}

/* As palette_pages_brighten, for pages 3, 4 and 5 only. */
void palette_pages_brighten_upper(uint16_t step)
{
	palette_rows_changed = 0u;
	cycles(70);
	page_rows_brighten(step, 0x1Fu, page_address(3u), page_mask(3u));
	cycles(46);
	page_rows_brighten(step, 7u, page_address(4u), page_mask(4u));
	cycles(38);
	page_rows_brighten(step, 7u, page_address(5u), page_mask(5u));
}

/* The fade out of all the pages (worker_done set when it is done): when the screen is faded already
   (worker_done) and page 3's first colour is dark, it only ends (after fill); else it darkens a step every
   arg1 frames until every row is dark, then clears the layer control's six low bits and ends (after
   fill). Four copies in the original (0x000F00, 0x000FA6, 0x001738, 0x001792): brighten is how they step
   the pages, fill what the last two set up before they end. */
void fade_out_all(ram_ptr<struct task> task, pages_step brighten, fill_setup fill)
{
	uint32_t ignored = 0, ignored_2 = 0;
	for (;;)
	{
		const uint16_t faded = worker_done;
		cycles((faded != 0u) ? 22 : 20);
		if (faded == 0u)
			break;
		const uint16_t brightness = io_read16(GFX_RAM_900C00) & ~0xFFFu;
		cycles((brightness != 0u) ? 38 : 36);
		if (brightness == 0u)
		{
			if (fill != nullptr)
			{
				cycles(18);
				fill(ignored, ignored_2);
			}
			cycles(10);
			task_exit_free();
			return;
		}
		worker_done = 0u;
		cycles(16);
	}
	worker_busy = 1u;
	cycles(16);
	uint32_t changed = 0;
	do
	{
		cycles(26);
		brighten(DARKER);
		sleep_delay(task, false);
		changed = palette_rows_changed;
		cycles((changed != ALL_ROWS_MARKED) ? 34 : 32);
	} while (changed != ALL_ROWS_MARKED);
	worker_busy = 0u;
	worker_done = 1u;
	cps_layer_ctrl &= ~0x3Fu;
	if (fill == nullptr)
	{
		cycles(62);
		task_exit_free();
		return;
	}
	cycles(70);
	fill(ignored, ignored_2);
	cycles(10);
	task_exit_free();
}

/* The fade in of all the pages (worker_done cleared when it is done): sets the layer control's bits 1 to
   3; when the screen is not faded (worker_done clear) and page 3's first colour is at full brightness, it
   only ends; else it brightens a step every arg1 frames (skip_none: none when arg1's low byte is 0) until
   no row changes. Three copies in the original (0x000F54, 0x000FFA, 0x0017EE): brighten is how they step
   the pages; 0x000FFA sleeps even 0 frames. */
void fade_in_all(ram_ptr<struct task> task, pages_step brighten, bool skip_none)
{
	for (;;)
	{
		cps_layer_ctrl |= 0xEu;
		const uint16_t faded = worker_done;
		cycles((faded == 0u) ? 42 : 40);
		if (faded != 0u)
			break;
		const uint16_t brighter = (io_read16(GFX_RAM_900C00) + 0x1000u) & 0xF000u;
		cycles((brighter != 0u) ? 46 : 44);
		if (brighter == 0u)
		{
			cycles(10);
			task_exit_free();
			return;
		}
		worker_done = 1u;
		cycles(16);
	}
	worker_busy = 1u;
	cycles(16);
	uint32_t changed = 0;
	do
	{
		cycles(26);
		brighten(BRIGHTER);
		sleep_delay(task, skip_none);
		changed = palette_rows_changed;
		cycles((changed != 0u) ? 26 : 24);
	} while (changed != 0u);
	worker_busy = 0u;
	worker_done = 0u;
	cycles(42);
	task_exit_free();
}

/* The fade of the pages first to last (gfxram::rows_add_mark, all their 32 rows), a step every arg1 frames
   until the last page's mask says all its rows are dark (step DARKER) or none is marked (BRIGHTER). A fade
   in sets layer_bit in the layer control before each test, when it has one. Eight copies in the original:
   pages 1 to 3 (0x001046, 0x001096), 2 and 3 (0x0010E2, 0x001120), and each page alone (0x0013F0 to
   0x00151E). */
void pages_fade(ram_ptr<struct task> task, uint32_t first, uint32_t last, uint16_t step, uint16_t layer_bit)
{
	for (;;)
	{
		if (layer_bit != 0u)
			cps_layer_ctrl |= layer_bit;
		const uint32_t last_rows = RAM32(palette_page0_rows_ADDRESS + last * 4u);
		if (step == DARKER)
		{
			cycles((last_rows == 0xFFFFFFFFu) ? 34 : 32);
			if (last_rows == 0xFFFFFFFFu)
				break;
		}
		else
		{
			const uint32_t cost = (layer_bit != 0u) ? 44u : 24u;
			cycles((last_rows == 0u) ? cost + 2u : cost);
			if (last_rows == 0u)
				break;
		}
		for (uint32_t page = first; page <= last; page++)
		{
			cycles(46);
			gfxram::rows_add_mark(step, page_address(page), page_mask(page));
		}
		sleep_delay(task, false);
		cycles(10);
	}
	cycles(10);
	task_exit_free();
}

/* The fade in of one page in arg1's high byte of steps at most, as pages_fade, ending early when no row of
   the page is marked. Four copies in the original (0x0015A2, 0x0015CE, 0x0015FC, 0x00162A); page 0's
   sleeps even 0 frames. */
void page_fade_in_steps(ram_ptr<struct task> task, uint32_t page)
{
	uint8_t steps = 0;
	do
	{
		const uint32_t rows = RAM32(palette_page0_rows_ADDRESS + page * 4u);
		cycles((rows == 0u) ? 26 : 24);
		if (rows == 0u)
			break;
		cycles(46);
		gfxram::rows_add_mark(BRIGHTER, page_address(page), page_mask(page));
		sleep_delay(task, page != 0u);
		steps = count_down_steps(task);
		cycles((steps != 1u) ? 26 : 24);
	} while (steps != 1u);
	cycles(10);
	task_exit_free();
}

/* The darkening of pages 3 to 5 in arg1's high byte of steps, a step every arg1 frames. */
void upper_pages_fade_out_steps(ram_ptr<struct task> task)
{
	uint8_t steps = 0;
	do
	{
		cycles(26);
		palette_pages_brighten_upper(DARKER);
		sleep_delay(task, false);
		steps = count_down_steps(task);
		cycles((steps != 1u) ? 26 : 24);
	} while (steps != 1u);
	cycles(10);
	task_exit_free();
}

/* The palette row arg1's high byte names: its top three bits the page, its low five the row (also kept in
   the task's scratch_14 and scratch_15). No time of its own. */
void row_of_arg1(ram_ptr<struct task> task, uint16_t &p_row, uint32_t &p_page, uint32_t &p_mask)
{
	const uint32_t selector = (uint8_t)(task->arg1 >> 8u);
	const uint32_t page_bits = selector & 0xE0u;
	p_page = 0x900000u + (uint16_t)(page_bits << 5);
	p_row = (uint16_t)selector & 0x1Fu;
	task->scratch_14 = (uint8_t)(p_row >> 8u);
	task->scratch_15 = (uint8_t)p_row;
	p_mask = 0xFFFFE14Eu + (page_bits >> 3);
}

/* Adds step to palette row row of the page at page, marking it in the mask at mask. */
void palette_row_brighten(uint16_t step, uint16_t row, uint32_t page, uint32_t mask)
{
	page += (uint16_t)((uint32_t)row << 5);
	cycles(32);
	gfxram::row_add_mark(step, (uint8_t)row, page, mask);
}

/* Sets the layer control's bits of the page arg1's high byte names (the table 0x0011B8 by its top three
   bits). */
void worker_layer_ctrl_set(ram_ptr<struct task> task)
{
	cps_layer_ctrl |= worker_layer_ctrl_set_data[(((uint8_t)(task->arg1 >> 8u) & 0xE0u) >> 4) / 2u];
	cycles(84);
}

/* The fade of the row arg1's high byte names (row_of_arg1), a step every arg1 frames, until it is marked
   (step DARKER) or unmarked (BRIGHTER, which first sets the page's layer bits each time). Two copies in
   the original (0x00115A, 0x0011C0). */
void palette_row_fade(ram_ptr<struct task> task, uint16_t step)
{
	for (;;)
	{
		if (step == BRIGHTER)
		{
			cycles(18);
			worker_layer_ctrl_set(task);
		}
		uint16_t row = 0;
		uint32_t page = 0, mask = 0;
		row_of_arg1(task, row, page, mask);
		const uint32_t marked = mem_read32(mask) & shl32(1u, (int)row);
		const bool done = (step == DARKER) ? marked != 0u : marked == 0u;
		cycles(done ? 156 : 154);
		if (done)
			break;
		cycles(18);
		palette_row_brighten(step, row, page, mask);
		sleep_delay(task, false);
		cycles(10);
	}
	cycles(10);
	task_exit_free();
}

/* The row arg1's high byte names (row_of_arg1), for the flash. */
void worker_palette_row_select(ram_ptr<struct task> task, uint32_t &p_row, uint32_t &p_page, uint32_t &p_mask)
{
	uint16_t row = 0;
	row_of_arg1(task, row, p_page, p_mask);
	cycles(136);
	set_low_word(p_row, row);
}

/* Flashes the row arg1's high byte names, for good: darkens it a step every arg1 frames until it is marked,
   then brightens it until it is not, and again (the row is looked up again before each step). */
void palette_row_flash(ram_ptr<struct task> task)
{
	uint32_t row = 0, page = 0, mask = 0;
	task->tag = 1u;
	cycles(16);
	for (;;)
	{
		cycles(18);
		worker_palette_row_select(task, row, page, mask);
		const uint32_t dark = mem_read32(mask) & shl32(1u, (int)((uint8_t)row));
		cycles(dark != 0u ? 36 : 34);
		if (dark != 0u)
		{
			for (;;)
			{
				cycles(18);
				worker_palette_row_select(task, row, page, mask);
				const uint32_t still_dark = mem_read32(mask) & shl32(1u, (int)((uint8_t)row));
				cycles(still_dark == 0u ? 36 : 34);
				if (still_dark == 0u)
					break;
				cycles(18);
				palette_row_brighten(BRIGHTER, (uint16_t)row, page, mask);
				sleep_delay(task, false);
				cycles(10);
			}
			cycles(10);
			continue;
		}
		cycles(18);
		palette_row_brighten(DARKER, (uint16_t)row, page, mask);
		sleep_delay(task, false);
		cycles(10);
	}
}
}

/* 0x000EB2-0x000F00: task_entry_table entry 0, the generic worker, the task fifteen of scene_part_dispatch
   0x005EB8's handlers post their palette jobs to: runs the job arg0 / 2 (worker_job). */
void worker_task_dispatch(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	const int16_t job = (int16_t)task->arg0 / 2;
	const uint16_t offset = dynamic_task0_jump_table[job];
	cycles(56);
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	switch (job)
	{
	case PALETTES_FADE_OUT:
		fade_out_all(task, palette_pages_brighten, nullptr);
		return;
	case PALETTES_FADE_IN:
		fade_in_all(task, palette_pages_brighten, true);
		return;
	case PALETTES_FADE_OUT_FROM_ROW1:
		fade_out_all(task, palette_pages_brighten_from_row1, nullptr);
		return;
	case PALETTES_FADE_IN_FROM_ROW1:
		fade_in_all(task, palette_pages_brighten_from_row1, false);
		return;
	case PAGES123_FADE_OUT:
		pages_fade(task, 1u, 3u, DARKER, 0u);
		return;
	case PAGES123_FADE_IN:
		pages_fade(task, 1u, 3u, BRIGHTER, 0u);
		return;
	case PAGES23_FADE_OUT:
		pages_fade(task, 2u, 3u, DARKER, 0u);
		return;
	case PAGES23_FADE_IN:
		pages_fade(task, 2u, 3u, BRIGHTER, 0u);
		return;
	case PALETTE_ROW_FADE_OUT:
		palette_row_fade(task, DARKER);
		return;
	case PALETTE_ROW_FADE_IN:
		palette_row_fade(task, BRIGHTER);
		return;
	case PALETTE_ROW_FLASH:
		palette_row_flash(task);
		return;
	case PAGE0_FADE_OUT:
		pages_fade(task, 0u, 0u, DARKER, 0u);
		return;
	case PAGE1_FADE_OUT:
		pages_fade(task, 1u, 1u, DARKER, 0u);
		return;
	case PAGE2_FADE_OUT:
		pages_fade(task, 2u, 2u, DARKER, 0u);
		return;
	case PAGE3_FADE_OUT:
		pages_fade(task, 3u, 3u, DARKER, 0u);
		return;
	case PAGE0_FADE_IN:
		pages_fade(task, 0u, 0u, BRIGHTER, 0u);
		return;
	case PAGE1_FADE_IN:
		pages_fade(task, 1u, 1u, BRIGHTER, 2u);
		return;
	case PAGE2_FADE_IN:
		pages_fade(task, 2u, 2u, BRIGHTER, 4u);
		return;
	case PAGE3_FADE_IN:
		pages_fade(task, 3u, 3u, BRIGHTER, 8u);
		return;
	case UPPER_PAGES_FADE_OUT_STEPS:
		upper_pages_fade_out_steps(task);
		return;
	case PAGE0_FADE_IN_STEPS:
		page_fade_in_steps(task, 0u);
		return;
	case PAGE2_FADE_IN_STEPS:
		page_fade_in_steps(task, 2u);
		return;
	case PAGE3_FADE_IN_STEPS:
		page_fade_in_steps(task, 3u);
		return;
	case PAGE1_FADE_IN_STEPS:
		page_fade_in_steps(task, 1u);
		return;
	case ROWS_BRIGHTNESS_C:
		palette_rows_brightness_c(ignored, ignored_2, ignored_3);
		return;
	case ROWS_BRIGHTNESS_F:
		palette_rows_brightness_f(ignored, ignored_2, ignored_3);
		return;
	case PALETTES_FADE_OUT_FILL:
		fade_out_all(task, palette_pages_brighten, fill_setup76_bc);
		return;
	case PALETTES_FADE_OUT_FROM_ROW1_FILL:
		fade_out_all(task, palette_pages_brighten_from_row1, fill_setup750_a);
		return;
	case PALETTES_FADE_IN_CLAMPED:
		fade_in_all(task, palette_pages_brighten_clamped, true);
		return;
	default:
		invalid_jump(dynamic_task0_jump_table_ADDRESS + (int16_t)offset);
	}
}

/* Sets the brightness of six palette rows (0x900340, 0x900360, 0x9009C0, 0x9009E0, 0x900DC0, 0x900DE0) to
   0xC (gfxram::tile_attr_masked_or, each colour masked with 0x9FFF first), and of the colours 0x90037A and
   0x90037C to 0xD. 'keep_mask' the last colour mask, in its low word (the original's D1). 'count_left' the last
   row's count as the masking ends, in its low word (the original's D2). 'brightness_word' the brightness bits, in
   its low word (the original's D3). */
void palette_rows_brightness_c(uint32_t &keep_mask, uint32_t &count_left, uint32_t &brightness_word)
{
	constexpr uint16_t brightness = 0xC000u;
	uint32_t keep = 0x9FFFu, last_count = 0, ignored = 0;
	cycles(46);
	gfxram::tile_attr_masked_or(brightness, 0x900340u, keep, ignored);
	keep = 0x9FFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x900360u, keep, ignored);
	io_write16(GFX_RAM_90037A, (io_read16(GFX_RAM_90037A) & 0xFFFu) | 0xD000u);
	io_write16(GFX_RAM_90037C, (io_read16(GFX_RAM_90037C) & 0xFFFu) | 0xD000u);
	keep = 0x9FFFu;
	cycles(114);
	gfxram::tile_attr_masked_or(brightness, 0x9009C0u, keep, ignored);
	keep = 0x9FFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x9009E0u, keep, ignored);
	keep = 0x9FFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x900DC0u, keep, ignored);
	keep = 0x9FFFu;
	cycles(30);
	gfxram::tile_attr_masked_or(brightness, 0x900DE0u, keep, last_count);
	set_low_word(keep_mask, keep);
	set_low_word(count_left, last_count);
	set_low_word(brightness_word, brightness);
}

/* Sets the brightness of the same six palette rows to 0xF (each colour masked with 0xFFFF first). 'keep_mask' the
   last colour mask, in its low word (the original's D1). 'count_left' the last row's count as the masking ends, in
   its low word (the original's D2). 'brightness_word' the brightness bits, in its low word (the original's D3). */
void palette_rows_brightness_f(uint32_t &keep_mask, uint32_t &count_left, uint32_t &brightness_word)
{
	constexpr uint16_t brightness = 0xF000u;
	uint32_t keep = 0xFFFFu, last_count = 0, ignored = 0;
	cycles(46);
	gfxram::tile_attr_masked_or(brightness, 0x900340u, keep, ignored);
	keep = 0xFFFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x900360u, keep, ignored);
	keep = 0xFFFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x9009C0u, keep, ignored);
	keep = 0xFFFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x9009E0u, keep, ignored);
	keep = 0xFFFFu;
	cycles(38);
	gfxram::tile_attr_masked_or(brightness, 0x900DC0u, keep, ignored);
	keep = 0xFFFFu;
	cycles(30);
	gfxram::tile_attr_masked_or(brightness, 0x900DE0u, keep, last_count);
	set_low_word(keep_mask, keep);
	set_low_word(count_left, last_count);
	set_low_word(brightness_word, brightness);
}
