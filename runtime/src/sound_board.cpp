/**
 *    Name:        sound_board.cpp
 *    Description: the CPS2's sound board with the decompiled sound program (src/sound/) in place of the Z80: its
 *                 memory, time and interrupts, and the QSound chip (MAME's high-level model), on the board model
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    09-11-2026
 *
 *    license:BSD-3-Clause
 *    The interface is the sound board's (csound.h: cs_attach,
 *    cs_run_until, the frame's hashes and samples), so the headless checker and the port take either. The
 *    QSound chip is MAME's high-level model (qsound_hle.h).
 *
 *    The sound program runs on a host task of its own (host/tasks.h) from its reset (sound_reset, then its main
 *    loop). Each block of it says its cycles as it starts (z80_block): the Z80's time moves on by them, the
 *    board's periodic interrupt (250 Hz, every 32000 of the Z80's cycles, held until it is taken, as MAME's
 *    irq0_line_hold) is taken there when the program lets it in (sound_interrupt, as the Z80's interrupt mode 1
 *    calls 0x0038), and the task hands the board back its time once the block has run past the time the board
 *    asked for. While the 68000 holds the Z80 in reset (804041 bit 3 clear) the program does not run; let go, it
 *    starts again from its reset.
 */
#include "csound.h"

#include "game/audio_tweaks.h"

#include "cps2/machine.h"
#include "game/data.h"
#include "host/tasks.h"
#include "sound/sound.h"

#include "qsound_hle.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{

using namespace sound_chip;

// ---- the sound program's board ----

qsound_hle g_qsound;

uint64_t g_time = 0;             // the Z80's cycles, since the board's reset (also while it is held)
uint64_t g_access = 0;           // when the running block's accesses happen: its start
uint64_t g_ran = 0;              // the cycles the program ran
uint64_t g_until = 0;            // the time the board asked for: the program hands it back past this
bool g_held = true;              // in reset
bool g_irq_held = false;         // the periodic interrupt's line: up until the program takes it
uint64_t g_next_irq = kIrqPeriod;
bool g_interrupts = false;       // IFF1
bool g_enable_after_block = false;    // EI as a block's last instruction: in at the block after next
bool g_in_interrupt = false;
bool g_handler_start = false;    // the interrupt handler's first block is about to start

host_task *g_board = nullptr;    // the board's task (the caller's), and the program's
host_task *g_program = nullptr;

int g_watch_address = -1;        // cs_run_ahead: the write it waits for
uint8_t g_watch_value = 0;
bool g_watch_hit = false;

uint64_t g_samples_made = 0;
std::vector<int16_t> g_frame_samples;
std::vector<int16_t> g_mix;
uint64_t g_frame_samples_hash = 0;
uint64_t g_qsound_writes = 0;

int16_t g_voice_peak[GAME_AUDIO_VOICES] = { 0 };    // (the window's meters: the loudest each voice
                                                    //  has been since they were last taken)

void qsound_catch_up()
{
	const uint64_t due = samples_before(g_access);
	while (g_samples_made < due)
	{
		int16_t out[2];
		g_qsound.update_sample(out);
		g_frame_samples.push_back(out[0]);
		g_frame_samples.push_back(out[1]);
		g_samples_made++;
		const int16_t *voices = g_qsound.voice_outputs();
		for (int which = 0; which < GAME_AUDIO_VOICES; which++)
		{
			const int level = voices[which] < 0 ? -int(voices[which]) : int(voices[which]);

			if (level > g_voice_peak[which])
				g_voice_peak[which] = int16_t(level < 0x7FFF ? level : 0x7FFF);
		}
	}
}

// (development aids, for the sequencer's check (sound_sequencer.cpp): SSF2T_SOUND_FAST=N runs the program on a Z80 N
// times as fast (16 if N is not a number) with a QSound chip always ready, so that it is never behind its ticks, and
// takes each interrupt's handler to its end before the 68000 runs on;
// SSF2T_QSOUND_WRITES=FILE
// writes each of the chip's register writes, "TICK REGISTER VALUE", TICK the main loop's tick it is made in (0: at
// the start)
const bool g_fast = std::getenv("SSF2T_SOUND_FAST") != nullptr;
const uint32_t kFaster = g_fast && std::atoi(std::getenv("SSF2T_SOUND_FAST")) > 1 ? uint32_t(std::atoi(std::getenv("SSF2T_SOUND_FAST"))) : 16u;
FILE *g_write_log = std::getenv("SSF2T_QSOUND_WRITES") ? std::fopen(std::getenv("SSF2T_QSOUND_WRITES"), "w") : nullptr;
uint64_t g_ticks_run = 0;    // the main loop's ticks done
bool g_in_main_loop = false;
uint16_t g_data = 0;         // the chip's data latch, for the log

uint8_t qsound_read()
{
	qsound_catch_up();
	return g_fast ? 0x80 : g_qsound.ready();
}

void qsound_write(int offset, uint8_t data)
{
	if (offset < 2)
		g_data = uint16_t(offset == 0 ? (g_data & 0x00FF) | data << 8 : (g_data & 0xFF00) | data);
	else if (offset == 2 && g_write_log)
		std::fprintf(g_write_log, "%llu %02X %04X\n", (unsigned long long)(g_in_main_loop ? g_ticks_run + 1 : 0), data,
			g_data);
	if (offset == 2)
	{
		qsound_catch_up();
		g_qsound_writes++;
	}
	g_qsound.write(offset, data);
}

// the periodic interrupt's line, up to the present
void raise_due_interrupts()
{
	while (g_time >= g_next_irq)
	{
		g_irq_held = true;
		g_next_irq += kIrqPeriod;
	}
}

[[noreturn]] void run_program()
{
	::sound_reset();
	g_in_main_loop = true;
	for (;;)
	{
		::sound_main_loop();
		g_ticks_run++;
	}
}

void hand_back()
{
	host_task_switch(g_board);
}

// the program up to Z80 cycle 'until' (the board's caller is the board's task)
void run_to(uint64_t until)
{
	if (g_held || !g_program)
	{
		g_time = std::max(g_time, until);
		g_access = g_time;
		raise_due_interrupts();
		return;
	}
	if (g_time >= until)
		return;
	g_until = until;
	g_board = host_task_current();
	host_task_switch(g_program);
}

void sound_reset_line(bool held)
{
	if (held == g_held)
		return;
	g_held = held;
	if (g_program && host_task_current() != g_program)
	{
		host_task_destroy(g_program);
		g_program = nullptr;
	}
	if (!held)
	{
		// let go: the program starts from its reset, interrupts off
		g_interrupts = false;
		g_enable_after_block = false;
		g_in_interrupt = false;
		g_program = host_task_create(run_program);
	}
}

uint64_t hash_bytes(const void *data, size_t size, uint64_t hash)
{
	const uint8_t *bytes = static_cast<const uint8_t *>(data);
	for (size_t index = 0; index < size; index++)
		hash = (hash ^ bytes[index]) * 0x100000001b3ull;
	return hash;
}

} // namespace

// (each under its namespace: runtime/src/sound_select.cpp gives the C names to the board chosen)
namespace timed_board
{

// ---- what the sound program calls (sound/support.h) ----

uint8_t z80_read8(uint16_t address)
{
	return cps2_z80_read(address);
}

void z80_write8(uint16_t address, uint8_t value)
{
	if (int(address) == g_watch_address && value == g_watch_value)
		g_watch_hit = true;
	cps2_z80_write(address, value);
}

uint16_t z80_read16(uint16_t address)
{
	return uint16_t(z80_read8(address) | z80_read8(uint16_t(address + 1u)) << 8);
}

void z80_write16(uint16_t address, uint16_t value)
{
	z80_write8(address, uint8_t(value));
	z80_write8(uint16_t(address + 1u), uint8_t(value >> 8));
}

void z80_block(uint32_t cycles, uint32_t fetches)
{
	(void)fetches;
	// a block that would start past the board's time: the board takes over, and the block starts when it gives the
	// time back (not the interrupt handler's first block, which starts with the block it was taken at)
	if (g_handler_start)
		g_handler_start = false;
	else if (g_time >= g_until && !(g_fast && g_in_interrupt))
		hand_back();    // (SSF2T_SOUND_FAST: the interrupt's handler runs to its end, as the sequencer's does)
	raise_due_interrupts();
	if (g_enable_after_block)
	{
		g_enable_after_block = false;    // (EI: the block after it starts before the interrupt can come in)
		g_interrupts = true;
	}
	else
	{
		while (g_irq_held && g_interrupts && !g_in_interrupt)
		{
			// interrupt mode 1: the line goes down as it is taken, IFF off, the handler at 0x0038 (13 cycles)
			g_irq_held = false;
			g_interrupts = false;
			g_in_interrupt = true;
			g_handler_start = true;
			g_time += 13;
			g_ran += 13;
			::sound_interrupt();
			g_in_interrupt = false;
			raise_due_interrupts();
		}
	}
	if (g_fast)
		cycles = std::max(cycles / kFaster, 1u);
	g_access = g_time;
	g_time += cycles;
	g_ran += cycles;
}

void z80_cycles(uint32_t cycles)
{
	if (g_fast)
		cycles /= kFaster;
	g_time += cycles;
	g_ran += cycles;
}

void interrupts_off(void)
{
	g_interrupts = false;
	g_enable_after_block = false;
}

void interrupts_on(void)
{
	g_interrupts = true;
}

void interrupts_on_after_block(void)
{
	g_enable_after_block = true;
}

void move_block(uint16_t source, uint16_t destination, uint16_t count, uint8_t upward)
{
	// LDIR / LDDR: its block counts the last round (16 cycles), each other one 21 more
	uint32_t remaining = count ? count : 0x10000u;
	const uint64_t extra = uint64_t(remaining - 1u) * 21u / (g_fast ? kFaster : 1u);
	g_time += extra;
	g_ran += extra;
	while (remaining--)
	{
		z80_write8(destination, z80_read8(source));
		source = uint16_t(upward ? source + 1u : source - 1u);
		destination = uint16_t(upward ? destination + 1u : destination - 1u);
	}
}

uint8_t refresh_read(uint32_t fetches)
{
	return uint8_t(fetches & 0x7Fu);
}

void port_out(uint8_t, uint8_t)
{
}

void unreachable(void)
{
	std::fprintf(stderr, "sound: the program reached code it never reaches\n");
	std::abort();
}

// ---- the reference's interface (csound.h) ----

void cs_attach(void)
{
	g_qsound.start();
	g_qsound.reset();
	cps2_board.sound_reset = sound_reset_line;
	cps2_board.qsound_read = qsound_read;
	cps2_board.qsound_write = qsound_write;
	host_task_main();
	g_time = z80_time(cps2_board.cycles);
	g_next_irq = (g_time / kIrqPeriod + 1) * kIrqPeriod;
	g_samples_made = samples_before(g_time);
	g_held = true;
	sound_reset_line((cps2_board.control & 0x08u) == 0);
}

uint64_t cs_run_ahead(uint64_t most, uint16_t address, uint8_t value)
{
	const uint64_t start = g_time;
	g_watch_address = address;
	g_watch_value = value;
	g_watch_hit = false;
	// (the program writes its variables in place, not over the bus: the byte is looked at after each short slice)
	while (g_time - start < most && !g_watch_hit)
	{
		run_to(std::min(g_time + 64, start + most));
		if (cps2_z80_read(address) == value)
			g_watch_hit = true;
	}
	g_watch_address = -1;
	return g_time - start;
}

void cs_run_until(uint64_t time)
{
	run_to(z80_time(time));
}

void cs_end_frame(uint64_t time)
{
	run_to(z80_time(time));
	g_access = g_time;
	qsound_catch_up();
	g_frame_samples_hash = hash_bytes(g_frame_samples.data(), g_frame_samples.size() * sizeof(int16_t), 0xcbf29ce484222325ull);
	g_mix.swap(g_frame_samples);
	g_frame_samples.clear();
	// (a development aid: SSF2T_SOUND_PCM=FILE appends each frame's samples, 16-bit stereo at cs_mix_rate)
	static FILE *pcm = std::getenv("SSF2T_SOUND_PCM") ? std::fopen(std::getenv("SSF2T_SOUND_PCM"), "wb") : nullptr;
	if (pcm)
		std::fwrite(g_mix.data(), sizeof(int16_t), g_mix.size(), pcm);
}

// (no save states: the board runs its Z80 on a stack of its own, game/state.h saves the sequencer's only)
size_t cs_state_save(void *, size_t)
{
	return 0;
}

void cs_state_load(const void *)
{
}

uint64_t cs_frame_samples_hash(void)
{
	return g_frame_samples_hash;
}

uint64_t cs_state_hash(void)
{
	uint64_t hash = hash_bytes(cps2_board.qsound_ram, sizeof(cps2_board.qsound_ram), 0xcbf29ce484222325ull);
	return hash_bytes(&cps2_board.z80_bank, sizeof(cps2_board.z80_bank), hash);
}

// the loudest each voice has been since the last call, and starts them again (game/audio_tweaks.h)
void cs_voice_peaks(int16_t *into)
{
	for (int which = 0; which < GAME_AUDIO_VOICES; which++)
	{
		into[which] = g_voice_peak[which];
		g_voice_peak[which] = 0;
	}
}

const int16_t *cs_frame_mix(size_t *count)
{
	*count = g_mix.size();
	return g_mix.data();
}

uint32_t cs_mix_rate(void)
{
	return uint32_t(kZ80Clock * kSampleDen / kSampleNum);
}

uint64_t cs_z80_cycles(void)
{
	return g_ran;
}

uint64_t cs_qsound_writes(void)
{
	return g_qsound_writes;
}

const uint8_t *cs_executed(void)
{
	static std::vector<uint8_t> none(0x10000 / 8);
	return none.data();
}

void cs_record_rom_reads(void)
{
}

const uint32_t *cs_rom_reads(size_t *count)
{
	*count = 0;
	return nullptr;
}

} // namespace timed_board
