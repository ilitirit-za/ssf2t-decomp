/**
 *    Name:        machine.h
 *    Description: the CPS2 board as the 68000 program sees it: memory map, inputs, interrupts, the settings
 *                 EEPROM, the video chips' memories and registers, the RAM it shares with the sound CPU
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    Behavior follows MAME: src/mame/capcom/cps2.cpp, cps1.cpp and cps1_v.cpp (Paul Leaman, Andreas Naive,
 *    Nicola Salmoria, Charles MacDonald and others) and src/devices/machine/eepromser.cpp and eeprom.cpp
 *    (Aaron Giles), all BSD-3-Clause (THIRD_PARTY.md).
 *
 *    The 68000 side is reached through cps2_read16 / cps2_write16: a big-endian 16-bit bus with 24 address
 *    lines, every access a word at an even address with MAME's mem_mask (0xFF00 for the even byte, 0x00FF
 *    for the odd one, 0xFFFF for both). What no device answers reads 0, MAME's default. The ROM's
 *    instructions are the deciphered ones (game/data.h's game_opcodes): cps2_fetch16 reads what the 68000
 *    fetches with its program function codes.
 *
 *    Time: the caller advances cps2_board.cycles as the CPU runs and calls the lines' and the frame's events
 *    itself (to follow the real CPU's pace, or at the frame's end).
 *
 *    The work RAM is kept the other way round: the byte at its last address (FFFFFF) first. A big-endian value
 *    of any width at any address is then a little-endian value of the host's at cps2_work_ram_at(), which the
 *    decompiled program reads and writes as plain C variables; the bus and the state hash see the bytes at
 *    their addresses.
 */
#ifndef CPS2_MACHINE_H
#define CPS2_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The 68000 on a 16 MHz crystal, which MAME runs at 0.7375 of its pace (init_cps2nc: the board's waits for
   memory, which it does not count) */
#define CPS2_CPU_CLOCK        16000000u
#define CPS2_PIXEL_CLOCK      8000000u
#define CPS2_LINE_PIXELS      512          /* CPS_HTOTAL: a line is 64 us */
#define CPS2_LINES            262          /* CPS_VTOTAL */
#define CPS2_VBLANK_START     240          /* CPS_VBSTART: the visible lines are 16-239 */
#define CPS2_VBLANK_END       16           /* CPS_VBEND */
/* The 68000's cycles to the start of line 'line' of a frame, at MAME's pace: 64 us of 16 MHz scaled by
   0.7375, 755.2 cycles a line */
#define CPS2_LINE_START(line) ((uint64_t)(line) * 7552u / 10u)
#define CPS2_FRAME_CYCLES     CPS2_LINE_START(CPS2_LINES)
#define CPS2_CYCLES_PER_SECOND 11800000u   /* 16 MHz x 0.7375 */

#define CPS2_WORK_RAM         0xFF0000u
#define CPS2_WORK_RAM_SIZE    0x10000      /* FF0000-FFFFFF */
#define CPS2_GFX_RAM          0x900000u
#define CPS2_GFX_RAM_SIZE     0x30000      /* 900000-92FFFF: tile maps, row scroll, the palette's source */
#define CPS2_OBJ_RAM_SIZE     0x2000       /* each of the two object RAMs: 1024 entries of four words */
#define CPS2_EXTRA_RAM_SIZE   0x4000       /* 660000-663FFF */
#define CPS2_QSOUND_RAM_SIZE  0x1000       /* each of the two RAMs the Z80 shares: C000-CFFF and F000-FFFF */
#define CPS2_EEPROM_WORDS     64           /* a 93C46 of 16-bit words */
#define CPS2_PALETTE_ENTRIES  0xC00

/* The CPS-A's registers (cps_a, by word) and the CPS-B's the "cps2" configuration uses (cps_b) */
enum
{
	CPS_A_OBJ_BASE = 0x00 / 2, CPS_A_SCROLL1_BASE = 0x02 / 2, CPS_A_SCROLL2_BASE = 0x04 / 2,
	CPS_A_SCROLL3_BASE = 0x06 / 2, CPS_A_OTHER_BASE = 0x08 / 2, CPS_A_PALETTE_BASE = 0x0A / 2,
	CPS_A_SCROLL1_X = 0x0C / 2, CPS_A_SCROLL1_Y = 0x0E / 2, CPS_A_SCROLL2_X = 0x10 / 2, CPS_A_SCROLL2_Y = 0x12 / 2,
	CPS_A_SCROLL3_X = 0x14 / 2, CPS_A_SCROLL3_Y = 0x16 / 2, CPS_A_ROWSCROLL_OFFS = 0x20 / 2,
	CPS_A_VIDEOCONTROL = 0x22 / 2,
	CPS_B_LAYER_CONTROL = 0x26 / 2, CPS_B_PRIORITY = 0x28 / 2,    /* four masks, 28-2E */
	CPS_B_PALETTE_CONTROL = 0x30 / 2
};

/* The inputs, as MAME's cps2_2p6b ports have them: every bit active low but the EEPROM's */
enum
{
	CPS2_RIGHT = 0x01, CPS2_LEFT = 0x02, CPS2_DOWN = 0x04, CPS2_UP = 0x08,
	CPS2_BUTTON1 = 0x10, CPS2_BUTTON2 = 0x20, CPS2_BUTTON3 = 0x40    /* IN0: player 1 low byte, 2 high */
};
enum
{
	/* IN1 */
	CPS2_P1_BUTTON4 = 0x0001, CPS2_P1_BUTTON5 = 0x0002, CPS2_P1_BUTTON6 = 0x0004,
	CPS2_P2_BUTTON4 = 0x0010, CPS2_P2_BUTTON5 = 0x0020,
	/* IN2 */
	CPS2_EEPROM_DO = 0x0001,      /* active high: the EEPROM's data out */
	CPS2_TEST = 0x0002, CPS2_SERVICE1 = 0x0004,
	CPS2_START1 = 0x0100, CPS2_START2 = 0x0200,
	CPS2_COIN1 = 0x1000, CPS2_COIN2 = 0x2000,
	CPS2_P2_BUTTON6 = 0x4000
};
/* Idle: IN0 and IN1 all ones; IN2 all ones but the EEPROM's bit, which the board reads from it */
#define CPS2_IN_IDLE          0xFFFFu

/* The EEPROM's lines in the high byte written to 804040 (MAME's EEPROMOUT port) */
#define CPS2_EEPROM_DI        0x1000u
#define CPS2_EEPROM_CLK       0x2000u
#define CPS2_EEPROM_CS        0x4000u

/* The 93C46 as MAME's eeprom_serial_93cxx_device runs it */
typedef struct
{
	uint16_t cells[CPS2_EEPROM_WORDS];
	int state;                     /* eeprom_serial_base_device's states */
	bool cs, clk, di;
	bool locked;
	int bits;                      /* bits clocked in or out of the current command */
	uint32_t command_address;
	int command;
	uint32_t address;
	uint32_t shift;
	uint64_t completion;           /* the board's cycle a write or an erase ends at */
	uint32_t writes;               /* the 68000's writes of its lines so far */
	uint32_t cs_rising;            /* the write CS last went high in */
} cps2_eeprom;

typedef struct
{
	uint8_t work_ram[CPS2_WORK_RAM_SIZE];    /* the other way round: cps2_work_ram_at */
	uint8_t gfx_ram[CPS2_GFX_RAM_SIZE];
	uint8_t obj_ram[2][CPS2_OBJ_RAM_SIZE];   /* 700000 writes the first; 708000 the bank's, the other */
	uint8_t extra_ram[CPS2_EXTRA_RAM_SIZE];  /* 660000 */
	uint16_t extra_word;                     /* 664000 */
	uint16_t output[6];                      /* 400000-40000B: the objects' base, priorities and offsets */
	uint16_t cps_a[0x20];                    /* 804100-80413F (and 800100) */
	uint16_t cps_b[0x20];                    /* 804140-80417F (and 800140) */
	uint8_t obj_bank;                        /* 8040E0 bit 0 */
	/* The palette the CPS-B copies out of the video RAM when the program writes its base (CPS-A register 0A):
	   6 pages of 512 colors, 4 bits of brightness and 4 each of red, green and blue (cps1_build_palette) */
	uint16_t palette[CPS2_PALETTE_ENTRIES];

	/* What the video takes when VBLANK starts (cps2_objram_latch): the object list and the priorities */
	uint8_t obj_buffer[CPS2_OBJ_RAM_SIZE];
	uint16_t pri_ctrl;

	/* The raster counters of the CPS-B (raster_scanline): two counted down a line at a time, which raise
	   IRQ4 when they reach 0, as far into the line as the third says */
	uint16_t raster_counter[3];
	uint16_t raster_reload[3];

	/* The interrupt lines: IPL1 is VBLANK's (IRQ2), IPL2 the raster counters' (IRQ4); both, IRQ6. The
	   acknowledge clears both */
	bool vblank_irq, raster_irq;

	cps2_eeprom eeprom;
	uint16_t eeprom_lines;         /* the last high byte written to 804040 */
	uint8_t control;               /* the last low byte: coin counters, the Z80's reset, coin locks */
	uint8_t volume;                /* the digital volume, 0-39 (MAME's default 39, the most) */
	/* With frame timing nothing takes time: a write or an erase of the EEPROM is done when it is asked */
	bool eeprom_instant;

	/* The RAM the Z80 shares: the 68000 sees the first at 618000-619FFF, a byte in each word's low half */
	uint8_t qsound_ram[2][CPS2_QSOUND_RAM_SIZE];
	uint8_t z80_bank;              /* D003: the 16 KB of the Z80's ROM at 8000-BFFF, past its first 64 KB */
	/* What the sound board's model (the reference's) does: brings the sound board up to the 68000's present
	   before the 68000 reads or changes what the Z80 sees; holds the Z80 in reset or lets it run; reads and
	   writes the QSound chip (D007; D000-D002). Unset, the sound board stands still */
	void (*sound_sync)(void);
	void (*sound_reset)(bool held);
	uint8_t (*qsound_read)(void);
	void (*qsound_write)(int offset, uint8_t data);

	/* A development aid: called with every write the 68000 makes on the bus */
	void (*write_watch)(uint32_t address, uint16_t data, uint16_t mem_mask);
	uint32_t coin_counters[2];

	/* the inputs, active low (IN2's EEPROM bit is the EEPROM's) */
	uint16_t in0, in1, in2;

	uint64_t cycles;               /* the 68000's, since reset, at MAME's pace */
	uint64_t frame;                /* VBLANKs since reset */
} cps2_machine;

extern cps2_machine cps2_board;

/* The host's place of the 'size' bytes of work RAM from 'address' (a big-endian value there is a little-endian
   one at this place) */
static inline void *cps2_work_ram_at(uint32_t address, uint32_t size)
{
	return &cps2_board.work_ram[CPS2_WORK_RAM_SIZE - size - ((address - CPS2_WORK_RAM) & (CPS2_WORK_RAM_SIZE - 1u))];
}

/* The work RAM's byte at 'address' */
static inline uint8_t *cps2_work_ram_byte(uint32_t address)
{
	return (uint8_t *)cps2_work_ram_at(address, 1u);
}

/* The board after its reset, the inputs idle, the EEPROM blank (all ones, as MAME starts it without its
   NVRAM file) */
void cps2_reset(void);

uint16_t cps2_read16(uint32_t address, uint16_t mem_mask);
void cps2_write16(uint32_t address, uint16_t data, uint16_t mem_mask);
/* What the 68000 reads with its program function codes: the deciphered ROM, the rest as the bus has it */
uint16_t cps2_fetch16(uint32_t address, uint16_t mem_mask);

/* The interrupt level the 68000 sees: 2 VBLANK's, 4 the raster counters', 6 both, else 0 */
int cps2_irq_level(void);
/* The 68000 takes an interrupt: the acknowledge clears both lines (irqack_r) */
void cps2_irq_acknowledge(void);

/* Line 'line' (0-261) begins: the raster counters count, and VBLANK's interrupt comes at line 240. Returns
   -1, or the 68000 cycles into the line a raster interrupt is due at (cps2_raster_irq then) */
int cps2_scanline(int line);
void cps2_raster_irq(void);

/* The screen's VBLANK begins (line 240): the object list and the priorities latched for the video */
void cps2_vblank_start(void);

/* The byte offset in the video RAM a CPS-A base register points at, aligned to 'boundary' bytes
   (cps1_base: the register's value times 256, its address bits below the boundary dropped) */
uint32_t cps2_gfx_base(int reg, uint32_t boundary);

/* A hash of the state the program keeps: work RAM, the video's memories and registers, the palette, the
   object RAMs and the EEPROM; but the work RAM's ranges given to cps2_state_hash_skip, [first, after the last):
   what only the 68000 keeps there, its stacks and its saved registers, which a decompiled program does not
   (game/frame.h) */
uint64_t cps2_state_hash(void);
void cps2_state_hash_skip(const uint32_t (*ranges)[2], uint32_t count);
/* And the work RAM's bytes 'unread' says nothing reads as the state stands (game/frame.h), left out too */
void cps2_state_hash_unread(bool (*unread)(uint32_t address));

/* The Z80's memory map (MAME's qsound_sub_map): its program, the bank, the two RAMs it shares, the QSound
   chip. What no device answers reads 0 */
uint8_t cps2_z80_read(uint16_t address);
void cps2_z80_write(uint16_t address, uint8_t data);

#ifdef __cplusplus
}
#endif

#endif
