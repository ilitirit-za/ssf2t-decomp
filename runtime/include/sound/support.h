/**
 *    Name:        support.h
 *    Description: what the decompiled sound program (src/sound/) calls: the Z80's memory,
 *                 its time and its interrupts, on the sound board of runtime/src/sound_board.cpp
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    09-11-2026
 *
 *    license:BSD-3-Clause
 *    The program's variables are lvalues over the RAM the Z80 shares with the 68000 (C000-CFFF) and its own
 *    (F000-FFFF), the board's (cps2/machine.h's qsound_ram), little-endian as the Z80 keeps its words; its tables
 *    are read from its ROM (game/data.h's game_sound); the rest goes over the board's bus (cps2_z80_read and
 *    _write: the banked window, the QSound chip). Each block the C runs says first how long it takes (z80_block):
 *    the board's interrupt is taken there, and the board's time handed back to when the block runs past it.
 */
#ifndef SOUND_SUPPORT_H
#define SOUND_SUPPORT_H

#include <stdint.h>

#include "game/data.h"

#ifdef __cplusplus
extern "C" {
#endif

/* (C11's _Static_assert, which src/sound/sound.h's checks of the structures' sizes use, is static_assert in C++) */
#if defined(__cplusplus) && !defined(_Static_assert)
#define _Static_assert static_assert
#endif

/* the place of a byte of the Z80's two RAMs */
uint8_t *sound_ram_at(uint16_t address);

#define SOUND_RAM8(address) (*sound_ram_at((uint16_t)(address)))
#define SOUND_RAM16(address) (*(uint16_t *)sound_ram_at((uint16_t)(address)))
#define SOUND_ROM8(address) (game_sound[(uint16_t)(address) & 0x7FFFu])
#define SOUND_ROM16(address) ((uint16_t)(SOUND_ROM8(address) | SOUND_ROM8((address) + 1u) << 8))

static inline const uint8_t *sound_rom_at(uint16_t address)
{
	return &game_sound[address & 0x7FFFu];
}

/* a value with its low byte replaced, within its 256-byte page (as the main program's support.h has it) */
#ifndef IN_PAGE
#define IN_PAGE(base, low) (((base) & ~0xFFu) | (low))
#endif

/* the bus: the banked window (8000-BFFF), the QSound chip (D000-D002, D007), the RAMs */
uint8_t z80_read8(uint16_t address);
void z80_write8(uint16_t address, uint8_t value);
uint16_t z80_read16(uint16_t address);
void z80_write16(uint16_t address, uint16_t value);

/* time: a block's cycles (and its opcode fetches) as it starts, and a branch's or a repeat's extra ones */
void z80_block(uint32_t cycles, uint32_t fetches);
void z80_cycles(uint32_t cycles);

/* the interrupts: DI, EI, and EI as a block's last instruction (the interrupt waits a block) */
void interrupts_off(void);
void interrupts_on(void);
void interrupts_on_after_block(void);

/* LDIR / LDDR: 'count' bytes from 'source' to 'destination', up or down */
void move_block(uint16_t source, uint16_t destination, uint16_t count, uint8_t upward);

uint8_t refresh_read(uint32_t fetches);
void port_out(uint8_t port, uint8_t value);

/* code the program never reaches (past a switch whose every case returns): it stops the board */
#if defined(__cplusplus)
[[noreturn]] void unreachable(void);
#elif defined(_MSC_VER)
__declspec(noreturn) void unreachable(void);
#else
_Noreturn void unreachable(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
