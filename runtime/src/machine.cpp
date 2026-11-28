/**
 *    Name:        machine.c
 *    Description: the CPS2 board's model (cps2/machine.h)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    The memory map is cps2_state::cps2_map and cps2_base_map (src/mame/capcom/cps2.cpp), the CPS-B's
 *    registers cps_state::cps1_cps_b_r and _w (cps1_v.cpp, the "cps2" configuration: CPS_B_21_DEF), the
 *    interrupts cps_state::raster_scanline and irqack_r (cps1.cpp), the EEPROM eeprom_serial_93cxx_device
 *    (src/devices/machine/eepromser.cpp, eeprom.cpp). MAME's terms: THIRD_PARTY.md.
 */
#include "cps2/machine.h"

#include "game/data.h"

#include <string.h>

cps2_machine cps2_board;

/* The CPS-B-21's registers in the "cps2" configuration (CPS_B_21_DEF): the multiplier's factors and its
   result, and the raster counters */
#define CPS_B_MULT_FACTOR1    (0x00 / 2)
#define CPS_B_MULT_FACTOR2    (0x02 / 2)
#define CPS_B_MULT_RESULT_LO  (0x04 / 2)
#define CPS_B_MULT_RESULT_HI  (0x06 / 2)
#define CPS_B_RASTER_POSITION (0x0E / 2)
#define CPS_B_RASTER1         (0x10 / 2)
#define CPS_B_RASTER2         (0x12 / 2)

/* The digital volume's readings by level (cps2_qsound_volume_r) */
static const uint16_t volume_states[40] = {
	0xf010, 0xf008, 0xf004, 0xf002, 0xf001, 0xe810, 0xe808, 0xe804, 0xe802, 0xe801,
	0xe410, 0xe408, 0xe404, 0xe402, 0xe401, 0xe210, 0xe208, 0xe204, 0xe202, 0xe201,
	0xe110, 0xe108, 0xe104, 0xe102, 0xe101, 0xe090, 0xe088, 0xe084, 0xe082, 0xe081,
	0xe050, 0xe048, 0xe044, 0xe042, 0xe041, 0xe030, 0xe028, 0xe024, 0xe022, 0xe021
};

/* ---- the EEPROM: eeprom_serial_base_device's state machine with the 93Cxx's commands ---- */

enum
{
	STATE_IN_RESET,
	STATE_WAIT_FOR_START_BIT,
	STATE_WAIT_FOR_COMMAND,
	STATE_READING_DATA,
	STATE_WAIT_FOR_DATA,
	STATE_WAIT_FOR_COMPLETION
};

enum
{
	COMMAND_INVALID,
	COMMAND_READ,
	COMMAND_WRITE,
	COMMAND_ERASE,
	COMMAND_LOCK,
	COMMAND_UNLOCK,
	COMMAND_WRITEALL,
	COMMAND_ERASEALL
};

#define EEPROM_ADDRESS_BITS   6
#define EEPROM_DATA_BITS      16
/* eeprom_base_device's times, in the board's cycles */
#define EEPROM_WRITE_CYCLES     ((uint64_t)CPS2_CYCLES_PER_SECOND * 1750u / 1000000u)
#define EEPROM_WRITE_ALL_CYCLES ((uint64_t)CPS2_CYCLES_PER_SECOND * 8000u / 1000000u)
#define EEPROM_ERASE_CYCLES     ((uint64_t)CPS2_CYCLES_PER_SECOND * 1000u / 1000000u)

static bool eeprom_ready(void)
{
	return cps2_board.eeprom_instant || cps2_board.cycles >= cps2_board.eeprom.completion;
}

static void eeprom_busy(uint64_t cycles)
{
	cps2_board.eeprom.completion = cps2_board.cycles + cycles;
}

/* The DO line: READY/BUSY while waiting for a start bit, the shift register's top bit while reading data,
   else high (do_read, base_do_read, base_ready_read) */
static bool eeprom_do(void)
{
	const cps2_eeprom *eeprom = &cps2_board.eeprom;

	if (eeprom->state == STATE_WAIT_FOR_START_BIT)
		return eeprom_ready();
	if (eeprom->state == STATE_READING_DATA)
		return (eeprom->shift & 0x80000000u) != 0;
	return true;
}

static void eeprom_execute_command(void)
{
	cps2_eeprom *eeprom = &cps2_board.eeprom;
	uint32_t address = eeprom->command_address & ((1u << EEPROM_ADDRESS_BITS) - 1u);
	int command = COMMAND_INVALID, cell;

	/* parse_command_and_address */
	switch (eeprom->command_address >> EEPROM_ADDRESS_BITS)
	{
	case 0:
		switch (address >> (EEPROM_ADDRESS_BITS - 2))
		{
		case 0: command = COMMAND_LOCK; break;
		case 1: command = COMMAND_WRITEALL; break;
		case 2: command = COMMAND_ERASEALL; break;
		default: command = COMMAND_UNLOCK; break;
		}
		address = 0;
		break;
	case 1: command = COMMAND_WRITE; break;
	case 2: command = COMMAND_READ; break;
	default: command = COMMAND_ERASE; break;
	}
	eeprom->command = command;
	eeprom->address = address;
	eeprom->bits = 0;

	switch (command)
	{
	case COMMAND_READ:
		eeprom->shift = 0;    /* (the dummy 0 bit before the first clock) */
		eeprom->state = STATE_READING_DATA;
		break;
	case COMMAND_WRITE:
	case COMMAND_WRITEALL:
		eeprom->shift = 0;
		eeprom->state = STATE_WAIT_FOR_DATA;
		break;
	case COMMAND_ERASE:
		if (eeprom->locked)
		{
			eeprom->state = STATE_IN_RESET;
			break;
		}
		eeprom->cells[address] = 0xFFFFu;
		eeprom_busy(EEPROM_ERASE_CYCLES);
		eeprom->state = STATE_WAIT_FOR_COMPLETION;
		break;
	case COMMAND_LOCK:
		eeprom->locked = true;
		eeprom->state = STATE_IN_RESET;
		break;
	case COMMAND_UNLOCK:
		eeprom->locked = false;
		eeprom->state = STATE_IN_RESET;
		break;
	default:    /* COMMAND_ERASEALL */
		if (eeprom->locked)
		{
			eeprom->state = STATE_IN_RESET;
			break;
		}
		for (cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
			eeprom->cells[cell] = 0xFFFFu;
		eeprom_busy(EEPROM_WRITE_ALL_CYCLES);    /* (ERASE_ALL_TIME, the same 8 ms) */
		eeprom->state = STATE_WAIT_FOR_COMPLETION;
		break;
	}
}

static void eeprom_execute_write(void)
{
	cps2_eeprom *eeprom = &cps2_board.eeprom;
	int cell;

	if (eeprom->locked)
	{
		eeprom->state = STATE_IN_RESET;
		return;
	}
	if (eeprom->command == COMMAND_WRITE)
	{
		eeprom->cells[eeprom->address] = (uint16_t)eeprom->shift;
		eeprom_busy(EEPROM_WRITE_CYCLES);
	}
	else
	{
		/* WRITEALL ANDs: an ERASEALL comes first */
		for (cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
			eeprom->cells[cell] &= (uint16_t)eeprom->shift;
		eeprom_busy(EEPROM_WRITE_ALL_CYCLES);
	}
	eeprom->state = STATE_WAIT_FOR_COMPLETION;
}

enum
{
	EVENT_CS_RISING,
	EVENT_CS_FALLING,
	EVENT_CLK_RISING,
	EVENT_CLK_FALLING
};

static void eeprom_event(int event)
{
	cps2_eeprom *eeprom = &cps2_board.eeprom;

	switch (eeprom->state)
	{
	case STATE_IN_RESET:
		if (event == EVENT_CS_RISING)
			eeprom->state = STATE_WAIT_FOR_START_BIT;
		break;
	case STATE_WAIT_FOR_START_BIT:
		/* (a clock in the moment CS rises is no start bit: MAME's machine().time() > m_last_cs_rising_edge_time,
		   which a later write of the 68000's always is) */
		if (event == EVENT_CLK_RISING && eeprom->di && eeprom_ready() && eeprom->writes > eeprom->cs_rising)
		{
			eeprom->command_address = 0;
			eeprom->bits = 0;
			eeprom->state = STATE_WAIT_FOR_COMMAND;
		}
		else if (event == EVENT_CS_FALLING)
			eeprom->state = STATE_IN_RESET;
		break;
	case STATE_WAIT_FOR_COMMAND:
		if (event == EVENT_CLK_RISING)
		{
			eeprom->command_address = eeprom->command_address << 1 | (eeprom->di ? 1u : 0u);
			if (++eeprom->bits == 2 + EEPROM_ADDRESS_BITS)
				eeprom_execute_command();
		}
		else if (event == EVENT_CS_FALLING)
			eeprom->state = STATE_IN_RESET;
		break;
	case STATE_READING_DATA:
		if (event == EVENT_CLK_RISING)
		{
			const int bit = eeprom->bits++;

			/* streaming: every 16 bits the next cell, the address wrapping */
			if (bit % EEPROM_DATA_BITS == 0)
				eeprom->shift = (uint32_t)eeprom->cells[(eeprom->address + (uint32_t)eeprom->bits / EEPROM_DATA_BITS)
					& ((1u << EEPROM_ADDRESS_BITS) - 1u)] << (32 - EEPROM_DATA_BITS);
			else
				eeprom->shift = eeprom->shift << 1 | 1u;
		}
		else if (event == EVENT_CS_FALLING)
			eeprom->state = STATE_IN_RESET;
		break;
	case STATE_WAIT_FOR_DATA:
		if (event == EVENT_CLK_RISING)
		{
			eeprom->shift = eeprom->shift << 1 | (eeprom->di ? 1u : 0u);
			if (++eeprom->bits == EEPROM_DATA_BITS)
				eeprom_execute_write();
		}
		else if (event == EVENT_CS_FALLING)
			eeprom->state = STATE_IN_RESET;
		break;
	default:    /* STATE_WAIT_FOR_COMPLETION */
		if (event == EVENT_CS_FALLING)
			eeprom->state = STATE_IN_RESET;
		break;
	}
}

/* The lines as the 68000 writes them (MAME's EEPROMOUT port: DI, then CLK, then CS, each only on a change) */
static void eeprom_write_lines(uint16_t lines)
{
	cps2_eeprom *eeprom = &cps2_board.eeprom;
	const bool di = (lines & CPS2_EEPROM_DI) != 0, clk = (lines & CPS2_EEPROM_CLK) != 0;
	const bool cs = (lines & CPS2_EEPROM_CS) != 0;

	eeprom->writes++;
	eeprom->di = di;
	if (clk != eeprom->clk)
	{
		eeprom->clk = clk;
		eeprom_event(clk ? EVENT_CLK_RISING : EVENT_CLK_FALLING);
	}
	if (cs != eeprom->cs)
	{
		eeprom->cs = cs;
		if (cs)
			eeprom->cs_rising = eeprom->writes;
		eeprom_event(cs ? EVENT_CS_RISING : EVENT_CS_FALLING);
	}
}

/* ---- the board ---- */

void cps2_reset(void)
{
	void (*sound_sync)(void) = cps2_board.sound_sync;
	void (*sound_reset)(bool) = cps2_board.sound_reset;
	uint8_t (*qsound_read)(void) = cps2_board.qsound_read;
	void (*qsound_write)(int, uint8_t) = cps2_board.qsound_write;
	void (*write_watch)(uint32_t, uint16_t, uint16_t) = cps2_board.write_watch;
	const bool instant = cps2_board.eeprom_instant;
	int cell;

	memset(&cps2_board, 0, sizeof(cps2_board));
	cps2_board.sound_sync = sound_sync;
	cps2_board.sound_reset = sound_reset;
	cps2_board.qsound_read = qsound_read;
	cps2_board.qsound_write = qsound_write;
	cps2_board.write_watch = write_watch;
	cps2_board.eeprom_instant = instant;
	cps2_board.in0 = cps2_board.in1 = cps2_board.in2 = CPS2_IN_IDLE;
	cps2_board.volume = 39;
	cps2_board.raster_reload[0] = cps2_board.raster_reload[1] = 0x1FF;    /* init_rasters */
	for (cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
		cps2_board.eeprom.cells[cell] = 0xFFFFu;
	cps2_board.eeprom.locked = true;
	cps2_board.eeprom.command = COMMAND_INVALID;
	/* the Z80 is held in reset until the program lets it go (804041 bit 3) */
	if (cps2_board.sound_reset)
		cps2_board.sound_reset(true);
}

static uint16_t combine(uint16_t old, uint16_t data, uint16_t mem_mask)
{
	return (uint16_t)((old & ~mem_mask) | (data & mem_mask));
}

static uint16_t big16(const uint8_t *bytes)
{
	return (uint16_t)(bytes[0] << 8 | bytes[1]);
}

static void put_big16(uint8_t *bytes, uint16_t data, uint16_t mem_mask)
{
	if (mem_mask & 0xFF00u)
		bytes[0] = (uint8_t)(data >> 8);
	if (mem_mask & 0x00FFu)
		bytes[1] = (uint8_t)data;
}

static uint16_t cps_b_read(uint32_t offset)
{
	const cps2_machine *board = &cps2_board;
	const uint32_t product = (uint32_t)board->cps_b[CPS_B_MULT_FACTOR1] * board->cps_b[CPS_B_MULT_FACTOR2];

	switch (offset)
	{
	case CPS_B_MULT_RESULT_LO:
		return (uint16_t)product;
	case CPS_B_MULT_RESULT_HI:
		return (uint16_t)(product >> 16);
	case CPS_B_RASTER_POSITION:
	{
		/* 2-pixel steps of the line so far, against the third counter */
		const uint64_t line_cycle = board->cycles % CPS2_FRAME_CYCLES;
		uint32_t line = 0;
		int hpos;

		while (line + 1u < CPS2_LINES && CPS2_LINE_START(line + 1u) <= line_cycle)
			line++;
		hpos = (int)((line_cycle - CPS2_LINE_START(line)) * CPS2_PIXEL_CLOCK / CPS2_CYCLES_PER_SECOND);
		return (uint16_t)((((int)board->raster_counter[2] - hpos / 2) << 1 & 0x1FE) | (board->cps_b[offset] & 1u));
	}
	case CPS_B_RASTER1:
	case CPS_B_RASTER2:
		return (uint16_t)(board->raster_counter[offset & 1u] & 0x1FFu);
	default:
		/* (no ID register in this configuration: cpsb_addr 0x32 with no value reads what any other does) */
		return 0xFFFFu;
	}
}

static void cps_b_write(uint32_t offset, uint16_t data, uint16_t mem_mask)
{
	cps2_machine *board = &cps2_board;

	data = board->cps_b[offset] = combine(board->cps_b[offset], data, mem_mask);
	if (offset == CPS_B_RASTER_POSITION)
		board->raster_reload[2] = (uint16_t)(data >> 1 & 0xFFu);
	else if (offset == CPS_B_RASTER1 || offset == CPS_B_RASTER2)
	{
		board->raster_reload[offset & 1u] = (uint16_t)(data & 0x1FFu);
		if (data & 0x8000u)    /* reloaded at once */
			board->raster_counter[offset & 1u] = board->raster_reload[offset & 1u];
	}
}

uint32_t cps2_gfx_base(int reg, uint32_t boundary)
{
	return (uint32_t)(cps2_board.cps_a[reg] * 256u) & ~(boundary - 1u) & 0x3FFFFu;
}

/* cps1_build_palette: the pages the CPS-B's palette control enables, from the base on; a page it skips takes
   its place in the video RAM only once a page has been copied */
static void build_palette(void)
{
	cps2_machine *board = &cps2_board;
	const uint32_t base = cps2_gfx_base(CPS_A_PALETTE_BASE, 0x400u);
	const uint16_t control = board->cps_b[CPS_B_PALETTE_CONTROL];
	uint32_t source = base, entry;
	int page;

	for (page = 0; page < 6; page++)
	{
		if (control & (1u << page))
		{
			for (entry = 0; entry < 0x200u; entry++, source += 2u)
				/* (past the video RAM's end: what MAME's 18-bit window reads there, 0) */
				board->palette[0x200u * (uint32_t)page + entry] = source + 1u < CPS2_GFX_RAM_SIZE
					? big16(&board->gfx_ram[source]) : 0;
		}
		else if (source != base)
			source += 0x400u;
	}
}

static void control_write(uint16_t data, uint16_t mem_mask)
{
	cps2_machine *board = &cps2_board;

	if (mem_mask & 0xFF00u)
	{
		board->eeprom_lines = (uint16_t)(data & 0xFF00u);
		eeprom_write_lines(board->eeprom_lines);
	}
	if (mem_mask & 0x00FFu)
	{
		const uint8_t control = (uint8_t)data;
		const bool was_held = (board->control & 0x08u) == 0;

		/* the coin counters count on a rising bit */
		if ((control & 0x01u) && !(board->control & 0x01u))
			board->coin_counters[0]++;
		if ((control & 0x02u) && !(board->control & 0x02u))
			board->coin_counters[1]++;
		board->control = control;
		/* bit 3: the Z80 runs while it is set */
		if (board->sound_reset && was_held != ((control & 0x08u) == 0))
		{
			if (board->sound_sync)
				board->sound_sync();
			board->sound_reset((control & 0x08u) == 0);
		}
	}
}

uint16_t cps2_read16(uint32_t address, uint16_t mem_mask)
{
	cps2_machine *board = &cps2_board;

	(void)mem_mask;
	address &= 0xFFFFFEu;
	if (address < GAME_PROGRAM_SIZE)
		return big16(&game_program[address]);
	if (address >= CPS2_WORK_RAM)
	{
		const uint8_t *word = (const uint8_t *)cps2_work_ram_at(address, 2u);

		return (uint16_t)(word[0] | word[1] << 8);
	}
	if (address >= CPS2_GFX_RAM && address < CPS2_GFX_RAM + CPS2_GFX_RAM_SIZE)
		return big16(&board->gfx_ram[address - CPS2_GFX_RAM]);
	if (address >= 0x400000u && address < 0x40000Cu)
		return board->output[(address - 0x400000u) / 2u];
	if (address >= 0x618000u && address < 0x61A000u)
	{
		/* the Z80's RAM, a byte in each word's low half */
		if (board->sound_sync)
			board->sound_sync();
		return (uint16_t)(0xFF00u | board->qsound_ram[0][(address - 0x618000u) / 2u]);
	}
	if (address >= 0x660000u && address < 0x664000u)
		return big16(&board->extra_ram[address - 0x660000u]);
	if (address == 0x664000u)
		return board->extra_word;
	if (address >= 0x708000u && address < 0x710000u)
		return big16(&board->obj_ram[board->obj_bank ^ 1u][address & 0x1FFEu]);
	if ((address >= 0x804140u && address < 0x804180u) || (address >= 0x800140u && address < 0x800180u))
		return cps_b_read((address & 0x3Fu) / 2u);
	switch (address)
	{
	case 0x804000u:
		return board->in0;
	case 0x804010u:
		return board->in1;
	case 0x804020u:
		return (uint16_t)((board->in2 & ~CPS2_EEPROM_DO) | (eeprom_do() ? (unsigned)CPS2_EEPROM_DO : 0u));
	case 0x804030u:
		/* the volume; bit 14 set: no extra memory, bit 15 set: no network adapter */
		return volume_states[board->volume];
	default:
		return 0;
	}
}

uint16_t cps2_fetch16(uint32_t address, uint16_t mem_mask)
{
	address &= 0xFFFFFEu;
	if (address < GAME_PROGRAM_SIZE)
		return big16(&game_opcodes[address]);
	return cps2_read16(address, mem_mask);
}

void cps2_write16(uint32_t address, uint16_t data, uint16_t mem_mask)
{
	cps2_machine *board = &cps2_board;

	address &= 0xFFFFFEu;
	if (board->write_watch)
		board->write_watch(address, data, mem_mask);
	if (address >= CPS2_WORK_RAM)
	{
		uint8_t *word = (uint8_t *)cps2_work_ram_at(address, 2u);

		if (mem_mask & 0x00FFu)
			word[0] = (uint8_t)data;
		if (mem_mask & 0xFF00u)
			word[1] = (uint8_t)(data >> 8);
		return;
	}
	if (address >= CPS2_GFX_RAM && address < CPS2_GFX_RAM + CPS2_GFX_RAM_SIZE)
	{
		put_big16(&board->gfx_ram[address - CPS2_GFX_RAM], data, mem_mask);
		return;
	}
	if (address >= 0x400000u && address < 0x40000Cu)
	{
		uint16_t *output = &board->output[(address - 0x400000u) / 2u];

		*output = combine(*output, data, mem_mask);
		return;
	}
	if (address >= 0x618000u && address < 0x61A000u)
	{
		if (mem_mask & 0x00FFu)
		{
			if (board->sound_sync)
				board->sound_sync();
			board->qsound_ram[0][(address - 0x618000u) / 2u] = (uint8_t)data;
		}
		return;
	}
	if (address >= 0x660000u && address < 0x664000u)
	{
		put_big16(&board->extra_ram[address - 0x660000u], data, mem_mask);
		return;
	}
	if (address == 0x664000u)
	{
		board->extra_word = combine(board->extra_word, data, mem_mask);
		return;
	}
	if (address >= 0x700000u && address < 0x702000u)
	{
		put_big16(&board->obj_ram[board->obj_bank][address & 0x1FFEu], data, mem_mask);
		return;
	}
	if (address >= 0x708000u && address < 0x710000u)
	{
		put_big16(&board->obj_ram[board->obj_bank ^ 1u][address & 0x1FFEu], data, mem_mask);
		return;
	}
	if ((address >= 0x804100u && address < 0x804140u) || (address >= 0x800100u && address < 0x800140u))
	{
		/* CPS-A: the palette is copied from the video RAM when its base is written */
		const uint32_t offset = (address & 0x3Fu) / 2u;

		board->cps_a[offset] = combine(board->cps_a[offset], data, mem_mask);
		if (offset == CPS_A_PALETTE_BASE)
			build_palette();
		return;
	}
	if ((address >= 0x804140u && address < 0x804180u) || (address >= 0x800140u && address < 0x800180u))
	{
		cps_b_write((address & 0x3Fu) / 2u, data, mem_mask);
		return;
	}
	if (address == 0x804040u)
	{
		control_write(data, mem_mask);
		return;
	}
	if (address == 0x8040E0u)
	{
		if (mem_mask & 0x00FFu)
			board->obj_bank = (uint8_t)(data & 1u);
		return;
	}
	/* the ROM, 8040A0 and what no device answers: nothing */
}

int cps2_irq_level(void)
{
	return (cps2_board.vblank_irq ? 2 : 0) | (cps2_board.raster_irq ? 4 : 0);
}

void cps2_irq_acknowledge(void)
{
	cps2_board.vblank_irq = false;
	cps2_board.raster_irq = false;
}

int cps2_scanline(int line)
{
	cps2_machine *board = &cps2_board;
	bool raster = false;
	int counter;

	for (counter = 0; counter < 2; counter++)
	{
		if (line == 0)
			board->raster_counter[counter] = board->raster_reload[counter];
		else
			board->raster_counter[counter] = (uint16_t)((board->raster_counter[counter] - 1u) & 0x1FFu);
		if (board->raster_counter[counter] == 0)
			raster = true;
	}
	board->raster_counter[2] = board->raster_reload[2];
	if (line == CPS2_VBLANK_START)
		board->vblank_irq = true;
	/* the third counter's 2-pixel steps into the line, in the 68000's cycles */
	return raster ? (int)((uint64_t)board->raster_counter[2] * 2u * CPS2_CYCLES_PER_SECOND / CPS2_PIXEL_CLOCK) : -1;
}

void cps2_raster_irq(void)
{
	cps2_board.raster_irq = true;
}

void cps2_vblank_start(void)
{
	cps2_machine *board = &cps2_board;

	/* cps2_objram_latch: the object RAM the bank does not show to the 68000 at 708000 */
	board->pri_ctrl = board->output[2];
	memcpy(board->obj_buffer, board->obj_ram[board->obj_bank & 1u ? 1 : 0], CPS2_OBJ_RAM_SIZE);
	board->frame++;
}

uint8_t cps2_z80_read(uint16_t address)
{
	const cps2_machine *board = &cps2_board;

	if (address < 0x8000u)
		return game_sound[address];
	if (address < 0xC000u)
		return game_sound[0x10000u + (uint32_t)board->z80_bank * 0x4000u + (address - 0x8000u)];
	if (address < 0xD000u)
		return board->qsound_ram[0][address - 0xC000u];
	if (address >= 0xF000u)
		return board->qsound_ram[1][address - 0xF000u];
	if (address == 0xD007u)
		return board->qsound_read ? board->qsound_read() : 0x80u;
	return 0;
}

void cps2_z80_write(uint16_t address, uint8_t data)
{
	cps2_machine *board = &cps2_board;

	if (address >= 0xC000u && address < 0xD000u)
		board->qsound_ram[0][address - 0xC000u] = data;
	else if (address >= 0xF000u)
		board->qsound_ram[1][address - 0xF000u] = data;
	else if (address >= 0xD000u && address <= 0xD002u)
	{
		if (board->qsound_write)
			board->qsound_write(address - 0xD000, data);
	}
	else if (address == 0xD003u)
	{
		/* qsound_banksw_w: a bank past the ROM's end is the first */
		uint8_t bank = (uint8_t)(data & 0x0Fu);

		if (0x10000u + (uint32_t)bank * 0x4000u >= GAME_SOUND_SIZE)
			bank = 0;
		board->z80_bank = bank;
	}
}

static uint64_t hash_bytes(uint64_t hash, const void *data, uint32_t size)
{
	const uint8_t *bytes = (const uint8_t *)data;
	uint32_t index;

	for (index = 0; index < size; index++)
	{
		hash ^= bytes[index];
		hash *= 0x100000001B3ull;
	}
	return hash;
}

static const uint32_t (*skipped)[2];
static uint32_t skipped_count;

static bool (*unread_byte)(uint32_t address);

void cps2_state_hash_unread(bool (*unread)(uint32_t address))
{
	unread_byte = unread;
}

static bool skipped_byte[CPS2_WORK_RAM_SIZE];    /* the ranges as a byte each, for the hash's pace */

void cps2_state_hash_skip(const uint32_t (*ranges)[2], uint32_t count)
{
	skipped = ranges;
	skipped_count = count;
	memset(skipped_byte, 0, sizeof(skipped_byte));
	for (uint32_t range = 0; range < count; range++)
		for (uint32_t address = ranges[range][0]; address < ranges[range][1]; address++)
			if (address >= CPS2_WORK_RAM && address < CPS2_WORK_RAM + CPS2_WORK_RAM_SIZE)
				skipped_byte[address - CPS2_WORK_RAM] = true;
}

uint64_t cps2_state_hash(void)
{
	const cps2_machine *board = &cps2_board;
	uint64_t hash = 0xCBF29CE484222325ull;
	uint32_t address, range;

	/* (the work RAM in the order of its addresses, but the skipped ranges) */
	(void)range;
	for (address = CPS2_WORK_RAM; address < CPS2_WORK_RAM + CPS2_WORK_RAM_SIZE; address++)
		if (!skipped_byte[address - CPS2_WORK_RAM] && !(unread_byte && unread_byte(address)))
			hash = hash_bytes(hash, cps2_work_ram_byte(address), 1u);
	hash = hash_bytes(hash, board->gfx_ram, sizeof(board->gfx_ram));
	hash = hash_bytes(hash, board->obj_ram, sizeof(board->obj_ram));
	hash = hash_bytes(hash, board->extra_ram, sizeof(board->extra_ram));
	hash = hash_bytes(hash, board->output, sizeof(board->output));
	hash = hash_bytes(hash, board->cps_a, sizeof(board->cps_a));
	hash = hash_bytes(hash, board->cps_b, sizeof(board->cps_b));
	hash = hash_bytes(hash, &board->obj_bank, sizeof(board->obj_bank));
	hash = hash_bytes(hash, board->palette, sizeof(board->palette));
	hash = hash_bytes(hash, board->eeprom.cells, sizeof(board->eeprom.cells));
	return hash;
}
