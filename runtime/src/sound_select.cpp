/**
 *    Name:        sound_select.cpp
 *    Description: the sound program's two boards in one build: the C names of what the program calls
 *                 (sound/support.h) and of the reference's interface (csound.h), each passed to the board chosen
 *                 (sound/board.h)
 *    Version:     0.1.0
 *    Created:     10-11-2026
 *    Modified:    10-11-2026
 *
 *    license:BSD-3-Clause
 *    The sequencer (sound_sequencer.cpp, namespace sequencer) and the timed board (sound_board.cpp, namespace
 *    timed_board) keep their own state; only the chosen one is ever called. The shared RAM is the board model's
 *    (cps2/machine.h), whichever runs.
 */
#include "csound.h"

#include "cps2/machine.h"
#include "sound/board.h"
#include "sound/sound.h"

#include <cstdint>
#include <cstdlib>

#define BOARD_FUNCTIONS(X) \
	X(uint8_t, z80_read8, (uint16_t address), (address)) \
	X(void, z80_write8, (uint16_t address, uint8_t value), (address, value)) \
	X(uint16_t, z80_read16, (uint16_t address), (address)) \
	X(void, z80_write16, (uint16_t address, uint16_t value), (address, value)) \
	X(void, z80_block, (uint32_t cycles, uint32_t fetches), (cycles, fetches)) \
	X(void, z80_cycles, (uint32_t cycles), (cycles)) \
	X(void, interrupts_off, (void), ()) \
	X(void, interrupts_on, (void), ()) \
	X(void, interrupts_on_after_block, (void), ()) \
	X(void, move_block, (uint16_t source, uint16_t destination, uint16_t count, uint8_t upward), \
		(source, destination, count, upward)) \
	X(uint8_t, refresh_read, (uint32_t fetches), (fetches)) \
	X(void, port_out, (uint8_t port, uint8_t value), (port, value)) \
	X(void, cs_attach, (void), ()) \
	X(uint64_t, cs_run_ahead, (uint64_t most, uint16_t address, uint8_t value), (most, address, value)) \
	X(void, cs_run_until, (uint64_t time), (time)) \
	X(void, cs_end_frame, (uint64_t time), (time)) \
	X(uint64_t, cs_frame_samples_hash, (void), ()) \
	X(uint64_t, cs_state_hash, (void), ()) \
	X(const int16_t *, cs_frame_mix, (size_t *count), (count)) \
	X(void, cs_voice_peaks, (int16_t *into), (into)) \
	X(uint32_t, cs_mix_rate, (void), ()) \
	X(uint64_t, cs_z80_cycles, (void), ()) \
	X(uint64_t, cs_qsound_writes, (void), ()) \
	X(const uint8_t *, cs_executed, (void), ()) \
	X(void, cs_record_rom_reads, (void), ()) \
	X(const uint32_t *, cs_rom_reads, (size_t *count), (count)) \
	X(size_t, cs_state_save, (void *into, size_t room), (into, room)) \
	X(void, cs_state_load, (const void *from), (from))

#define DECLARE(type, name, parameters, arguments) type name parameters;
namespace sequencer
{
BOARD_FUNCTIONS(DECLARE)
void unreachable(void);
}
namespace timed_board
{
BOARD_FUNCTIONS(DECLARE)
void unreachable(void);
}
#undef DECLARE

namespace
{
sound_board_kind g_kind = SOUND_SEQUENCER;
}

extern "C" void sound_board_choose(sound_board_kind kind)
{
	g_kind = kind;
}

extern "C" sound_board_kind sound_board_chosen(void)
{
	return g_kind;
}

#define PASS(type, name, parameters, arguments) \
	extern "C" type name parameters \
	{ \
		if (g_kind == SOUND_TIMED_BOARD) \
			return timed_board::name arguments; \
		return sequencer::name arguments; \
	}
BOARD_FUNCTIONS(PASS)
#undef PASS

extern "C" uint8_t *sound_ram_at(uint16_t address)
{
	if (address >= 0xF000u)
		return &cps2_board.qsound_ram[1][address - 0xF000u];
	return &cps2_board.qsound_ram[0][(address - 0xC000u) & 0xFFFu];
}

extern "C" void unreachable(void)
{
	if (g_kind == SOUND_TIMED_BOARD)
		timed_board::unreachable();
	else
		sequencer::unreachable();
	std::abort();
}
