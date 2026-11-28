/**
 *    Name:        sound_sequencer.cpp
 *    Description: the CPS2's sound board as a sequencer: the decompiled sound program (src/sound/) run a tick at a
 *                 time, with no Z80 (no cycles, no interrupt line, no task of its own), and the QSound chip
 *    Version:     0.1.0
 *    Created:     10-11-2026
 *    Modified:    10-11-2026
 *
 *    license:BSD-3-Clause
 *    The interface is the reference sound board's (csound.h), as the timed board's (sound_board.cpp) is. The program
 *    is the same C; what the Z80 gave it, this file gives it at once:
 *
 *    - Its time is the board's ticks only: 250 a second (every 32000 of the Z80's cycles, as the timed board's
 *      interrupt). At each one the interrupt's handler runs (sound_interrupt: it counts the tick and takes the
 *      68000's command), then what the main loop does for it (sound_tick), to its end. The cycles the C counts
 *      (z80_block) count nothing, and the interrupts' enables are not needed: nothing comes in between.
 *    - The QSound chip is always ready: a register write is taken as it is made, at the tick's time.
 *    - The start (sound_reset's, which waits for ticks and for the 68000) is done here: the board says it is there
 *      (0x77 in the shared RAM's last byte, which the 68000 waits for), lets 8 ticks go by with the bank select
 *      changed as the program changes it, clears its RAM, sets the chip up (qsound_init) and reads the bank's two
 *      volume settings; then it waits for the 68000's answer (0xFF in that byte) and runs a tick for the one the
 *      interrupt line held meanwhile.
 *
 *    That is the program on a Z80 that is never behind. The board's own is: the track work every fourth tick takes
 *    33,000 of its cycles on average (and up to five ticks), so a command often waits there, and the chip's
 *    writes are spread over the tick. Against the timed board with a Z80 that keeps up (SSF2T_SOUND_FAST), the
 *    chip's register writes are the same, tick by tick (SSF2T_QSOUND_WRITES).
 */
#include "csound.h"

#include "game/audio_tweaks.h"

#include "cps2/machine.h"
#include "game/data.h"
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

enum class phase
{
	held,          // the 68000 holds the board in reset
	settling,      // the first 8 ticks
	handshake,     // waiting for the 68000's 0xFF
	running
};

qsound_hle g_qsound;

phase g_phase = phase::held;
int g_settle = 0;                // the ticks still to settle
bool g_tick_held = false;        // a tick came while the board waited for the 68000
uint64_t g_time = 0;             // the Z80's cycles since the board's reset: the ticks' time, and the samples'
uint64_t g_next_tick = kIrqPeriod;
uint64_t g_ticks = 0;            // the main loop's ticks run

uint64_t g_samples_made = 0;
std::vector<int16_t> g_frame_samples;
std::vector<int16_t> g_mix;
uint64_t g_frame_samples_hash = 0;
uint16_t g_data = 0;             // the chip's data latch, for the log
uint64_t g_qsound_writes = 0;
FILE *g_write_log = std::getenv("SSF2T_QSOUND_WRITES") ? std::fopen(std::getenv("SSF2T_QSOUND_WRITES"), "w") : nullptr;

constexpr uint16_t kHandshake = 0xCFFFu;    // the shared RAM's last byte: 0x77 the board's, 0xFF the 68000's

// the chip's samples up to the present
int16_t g_voice_peak[GAME_AUDIO_VOICES] = { 0 };    // (the window's meters: the loudest each voice
                                                    //  has been since they were last taken)

void qsound_catch_up()
{
	const uint64_t due = samples_before(g_time);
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

uint8_t qsound_read()
{
	return 0x80;    // (always ready)
}

void qsound_write(int offset, uint8_t data)
{
	if (offset < 2)
		g_data = uint16_t(offset == 0 ? (g_data & 0x00FF) | data << 8 : (g_data & 0xFF00) | data);
	else if (offset == 2 && g_write_log)
		std::fprintf(g_write_log, "%llu %02X %04X\n", (unsigned long long)(g_phase == phase::running ? g_ticks : 0), data,
			g_data);
	if (offset == 2)
	{
		qsound_catch_up();
		g_qsound_writes++;
	}
	g_qsound.write(offset, data);
}

// sound_reset's start, past its waits: the RAM cleared, the chip set up, the bank's volume settings
void start()
{
	z80_write8(SOUND_BANK_SELECT, 0x80u);
	std::memset(cps2_board.qsound_ram[1], 0, sizeof(cps2_board.qsound_ram[1]));
	qsound_init();
	volume_scale = SOUND_ROM16(z80_read8(SOUND_SCALE_SETTING) * 2u + 0x25C3u);
	base_volume = SOUND_ROM16(z80_read8(SOUND_VOLUME_SETTING) * 2u + 0x25C3u);
}

// a tick of the board's: the interrupt's handler, and what the main loop does for it
void run_tick()
{
	sound_interrupt();
	g_ticks++;
	sound_tick(ticks_run_ADDRESS);
}

void tick()
{
	switch (g_phase)
	{
	case phase::held:
		break;
	case phase::settling:
		sound_interrupt();
		g_settle--;
		// (the program's bank select: 0x80 for the first 4 ticks, 0 for the next 4)
		z80_write8(SOUND_BANK_SELECT, g_settle > 4 ? 0x80u : 0u);
		if (g_settle == 0)
		{
			start();
			g_phase = phase::handshake;
		}
		break;
	case phase::handshake:
		g_tick_held = true;
		break;
	case phase::running:
		run_tick();
		break;
	}
}

// the 68000's answer, as soon as it is there: the board runs, and takes the tick the line held meanwhile
void check_handshake()
{
	if (g_phase == phase::handshake && SOUND_RAM8(kHandshake) == 0xFFu)
	{
		g_phase = phase::running;
		if (g_tick_held)
		{
			g_tick_held = false;
			run_tick();
		}
	}
}

// the ticks before Z80 cycle 'until' (one that falls on it comes after what the 68000 does then, as the timed board
// hands the 68000 its time before it takes an interrupt)
void run_to(uint64_t until)
{
	check_handshake();
	while (g_next_tick < until)
	{
		g_time = g_next_tick;
		g_next_tick += kIrqPeriod;
		tick();
		check_handshake();
	}
	g_time = std::max(g_time, until);
}

void sound_reset_line(bool held)
{
	if (held == (g_phase == phase::held))
		return;
	if (held)
	{
		g_phase = phase::held;
		return;
	}
	// let go: the board says it is there, and settles for 8 ticks
	SOUND_RAM8(kHandshake) = 0x77u;
	ticks = 0;
	ticks_run = 0;
	z80_write8(SOUND_BANK_SELECT, 0x80u);
	g_phase = phase::settling;
	g_settle = 8;
	g_tick_held = false;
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
namespace sequencer
{

// ---- what the sound program calls (sound/support.h): no time, no interrupts ----

uint8_t z80_read8(uint16_t address)
{
	return cps2_z80_read(address);
}

void z80_write8(uint16_t address, uint8_t value)
{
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

void z80_block(uint32_t, uint32_t)
{
}

void z80_cycles(uint32_t)
{
}

void interrupts_off(void)
{
}

void interrupts_on(void)
{
}

void interrupts_on_after_block(void)
{
}

void move_block(uint16_t source, uint16_t destination, uint16_t count, uint8_t upward)
{
	uint32_t remaining = count ? count : 0x10000u;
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
	g_time = z80_time(cps2_board.cycles);
	g_next_tick = (g_time / kIrqPeriod + 1) * kIrqPeriod;
	g_samples_made = samples_before(g_time);
	g_phase = phase::held;
	sound_reset_line((cps2_board.control & 0x08u) == 0);
}

uint64_t cs_run_ahead(uint64_t most, uint16_t address, uint8_t value)
{
	// (what the 68000 waits for as the board starts is there at once: the start writes it)
	const uint64_t start_time = g_time;
	while (g_time - start_time < most && cps2_z80_read(address) != value)
		run_to(std::min(g_next_tick, start_time + most));
	return g_time - start_time;
}

void cs_run_until(uint64_t time)
{
	run_to(z80_time(time));
}

void cs_end_frame(uint64_t time)
{
	run_to(z80_time(time));
	qsound_catch_up();
	g_frame_samples_hash = hash_bytes(g_frame_samples.data(), g_frame_samples.size() * sizeof(int16_t), 0xcbf29ce484222325ull);
	g_mix.swap(g_frame_samples);
	g_frame_samples.clear();
	// (a development aid: SSF2T_SOUND_PCM=FILE appends each frame's samples, 16-bit stereo at cs_mix_rate)
	static FILE *pcm = std::getenv("SSF2T_SOUND_PCM") ? std::fopen(std::getenv("SSF2T_SOUND_PCM"), "wb") : nullptr;
	if (pcm)
		std::fwrite(g_mix.data(), sizeof(int16_t), g_mix.size(), pcm);
}

// ---- save states (game/state.h): the chip, the board's time, and the frame's samples so far ----

size_t cs_state_save(void *into, size_t room)
{
	unsigned char *out = static_cast<unsigned char *>(into);
	size_t size = 0;
	auto put = [&](const void *data, size_t bytes) {
		if (out && size + bytes <= room)
			std::memcpy(out + size, data, bytes);
		size += bytes;
	};
	auto put_samples = [&](const std::vector<int16_t> &samples) {
		const size_t count = samples.size();
		put(&count, sizeof(count));
		put(samples.data(), count * sizeof(int16_t));
	};
	put(&g_qsound, sizeof(g_qsound));
	put(&g_phase, sizeof(g_phase));
	put(&g_settle, sizeof(g_settle));
	put(&g_tick_held, sizeof(g_tick_held));
	put(&g_time, sizeof(g_time));
	put(&g_next_tick, sizeof(g_next_tick));
	put(&g_ticks, sizeof(g_ticks));
	put(&g_samples_made, sizeof(g_samples_made));
	put(&g_frame_samples_hash, sizeof(g_frame_samples_hash));
	put(&g_data, sizeof(g_data));
	put(&g_qsound_writes, sizeof(g_qsound_writes));
	put_samples(g_frame_samples);
	put_samples(g_mix);
	return size;
}

void cs_state_load(const void *from)
{
	const unsigned char *in = static_cast<const unsigned char *>(from);
	auto get = [&](void *data, size_t bytes) {
		std::memcpy(data, in, bytes);
		in += bytes;
	};
	auto get_samples = [&](std::vector<int16_t> &samples) {
		size_t count = 0;
		get(&count, sizeof(count));
		samples.resize(count);
		get(samples.data(), count * sizeof(int16_t));
	};
	// (the chip's object is the same one, so the pointers into itself it keeps stay good)
	get(&g_qsound, sizeof(g_qsound));
	get(&g_phase, sizeof(g_phase));
	get(&g_settle, sizeof(g_settle));
	get(&g_tick_held, sizeof(g_tick_held));
	get(&g_time, sizeof(g_time));
	get(&g_next_tick, sizeof(g_next_tick));
	get(&g_ticks, sizeof(g_ticks));
	get(&g_samples_made, sizeof(g_samples_made));
	get(&g_frame_samples_hash, sizeof(g_frame_samples_hash));
	get(&g_data, sizeof(g_data));
	get(&g_qsound_writes, sizeof(g_qsound_writes));
	get_samples(g_frame_samples);
	get_samples(g_mix);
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
	return 0;    // (no Z80)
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

} // namespace sequencer
