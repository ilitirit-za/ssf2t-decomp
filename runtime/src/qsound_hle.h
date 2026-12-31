/**
 *    Name:        qsound_hle.h
 *    Description: the CPS2 sound board's clocks and its QSound chip (MAME's high-level model), for the boards that
 *                 run the sound program: the timed one (sound_board.cpp) and the sequencer (sound_sequencer.cpp)
 *    Version:     0.1.0
 *    Created:     10-11-2026
 *    Modified:    10-11-2026
 *
 *    license:BSD-3-Clause
 *    The QSound chip is MAME 0.289's qsound_hle_device (src/devices/sound/qsoundhle.cpp, by superctr with thanks to
 *    Valley Bell, BSD-3-Clause), as the reference has it written out (csound.cpp), copied unchanged but for the
 *    window's changes to its mixing (game/audio_tweaks.h), each marked and each doing nothing while they are off:
 *    the voices heard and their echo sends, their placing, the FIR, the echo's feedback and length, and the
 *    levels. Nothing of the chip's registers is written: what the sound program and the 68000 see is the chip's
 *    own.
 */
#ifndef SOUND_QSOUND_HLE_H
#define SOUND_QSOUND_HLE_H

#include "game/audio_tweaks.h"
#include "game/data.h"
#include "game/usage.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>

namespace sound_chip
{

// the board's clock (the 68000's at MAME's pace) against the Z80's: 11.8 MHz to 8 MHz, 59 to 40
constexpr uint64_t kBoardRatio = 59;
constexpr uint64_t kZ80Ratio = 40;
constexpr uint64_t kZ80Clock = 8000000;
constexpr uint64_t kIrqPeriod = 32000;                 // the Z80's cycles between its interrupts (250 Hz)
// the QSound chip's samples: one every 1248 of its DSP's cycles at 30 MHz, 332.8 Z80 cycles (1664 / 5)
constexpr uint64_t kSampleNum = 1664;
constexpr uint64_t kSampleDen = 5;

inline uint64_t z80_time(uint64_t time)
{
	return (time * kZ80Ratio + kBoardRatio - 1) / kBoardRatio;
}

// how many of the chip's samples start before Z80 cycle 'cycle'
inline uint64_t samples_before(uint64_t cycle)
{
	return (cycle * kSampleDen + kSampleNum - 1) / kSampleNum;
}

// ---- the QSound chip: MAME's qsound_hle_device ----

// (game/usage.h's, while recording: each PCM voice's sound last marked whole, by its bank and end, and where it was
// from; not the chip's own state, which a saved state copies byte for byte)
inline uint32_t qsound_usage_key[16] = { 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu };
inline uint16_t qsound_usage_from[16];

class qsound_hle
{
public:
	void reset()
	{
		m_ready_flag = 0;
		m_out[0] = m_out[1] = 0;
		m_state = STATE_BOOT;
		m_state_counter = 0;
	}

	void start()
	{
		init_register_map();
		m_data_latch = 0;
	}

	void write(int offset, uint8_t data)
	{
		switch (offset)
		{
		case 0:
			m_data_latch = uint16_t((m_data_latch & 0x00ff) | (data << 8));
			break;
		case 1:
			m_data_latch = uint16_t((m_data_latch & 0xff00) | data);
			break;
		case 2:
			write_data(data, m_data_latch);
			break;
		default:
			break;
		}
	}

	uint8_t ready() const { return uint8_t(m_ready_flag); }

	// one sample of the DSP program, its two outputs
	void update_sample(int16_t out[2])
	{
		switch (m_state)
		{
		default:
		case STATE_INIT1:
		case STATE_INIT2:
			state_init();
			break;
		case STATE_REFRESH1:
			state_refresh_filter_1();
			break;
		case STATE_REFRESH2:
			state_refresh_filter_2();
			break;
		case STATE_NORMAL1:
		case STATE_NORMAL2:
			state_normal_update();
			break;
		}
		out[0] = m_out[0];
		out[1] = m_out[1];
	}

private:
	// DSP ROM sample map
	enum
	{
		DATA_PAN_TAB        = 0x110,
		DATA_ADPCM_TAB      = 0x9dc,
		DATA_FILTER_TAB     = 0xd53,    // dual filter mode, 5 tables * 95 taps each
		DATA_FILTER_TAB2    = 0xf2e,    // overlapping data (95+15+95)

		STATE_BOOT          = 0x000,
		STATE_INIT1         = 0x288,
		STATE_INIT2         = 0x61a,
		STATE_REFRESH1      = 0x039,
		STATE_REFRESH2      = 0x04f,
		STATE_NORMAL1       = 0x314,
		STATE_NORMAL2       = 0x6b2
	};

	static constexpr uint16_t PAN_TABLE_DRY = 0;
	static constexpr uint16_t PAN_TABLE_WET = 98;
	static constexpr uint16_t PAN_TABLE_CH_OFFSET = 196;
	static constexpr uint16_t FILTER_ENTRY_SIZE = 95;
	static constexpr uint16_t DELAY_BASE_OFFSET = 0x554;
	static constexpr uint16_t DELAY_BASE_OFFSET2 = 0x53c;

	struct qsound_voice
	{
		uint16_t m_bank = 0;
		int16_t m_addr = 0;     // top word is the sample address
		uint16_t m_phase = 0;
		uint16_t m_rate = 0;
		int16_t m_loop_len = 0;
		int16_t m_end_addr = 0;
		int16_t m_volume = 0;
		int16_t m_echo = 0;
		int16_t update(qsound_hle &dsp, int32_t *echo_out)
		{
			// (game/usage.h: a sound's whole range marked as it starts, from its start to its end, the loop in it,
			//  so that a sound cut short by another is kept whole; a silent voice's reads are not a sound's. What
			//  was marked last is kept outside the voice, which a saved state copies byte for byte)
			if (game_usage_samples && m_volume != 0)
			{
				const unsigned which = unsigned(this - &dsp.m_voice[0]) % 16u;
				const uint32_t key = uint32_t(m_bank & 0x7fff) << 16 | uint16_t(m_end_addr);
				const uint32_t base = uint32_t(m_bank & 0x7fff) << 16;
				const uint16_t now = uint16_t(m_addr);
				// (each byte marked once a sound: its range from where it starts (or its loop, if that is
				//  earlier) to its end when it starts, then only what lies before that, if it goes back further)
				uint32_t first = 0, last = 0;
				if (key != qsound_usage_key[which])
				{
					qsound_usage_key[which] = key;
					first = std::min<uint32_t>(now, uint16_t(uint16_t(m_end_addr) - uint16_t(m_loop_len)));
					last = uint16_t(m_end_addr);
					qsound_usage_from[which] = uint16_t(first);
				}
				else if (now < qsound_usage_from[which])
				{
					first = now;
					last = qsound_usage_from[which];
					qsound_usage_from[which] = now;
				}
				for (uint32_t at = first; at < last; at++)
					game_usage_mark(game_usage_samples, ((base | at) & 0xffffff) % GAME_SAMPLES_SIZE);
			}

			// read sample from rom and apply volume
			const int16_t output = int16_t((m_volume * dsp.read_sample(m_bank, uint16_t(m_addr), m_volume != 0)) >> 14);

			*echo_out += (output * m_echo) << 2;

			// add delta to the phase and loop back if required
			int32_t new_phase = m_rate + ((m_addr << 12) | (m_phase >> 4));

			if ((new_phase >> 12) >= m_end_addr)
				new_phase -= (m_loop_len << 12);

			new_phase = std::clamp<int32_t>(new_phase, -0x8000000, 0x7FFFFFF);
			m_addr = int16_t(new_phase >> 12);
			m_phase = uint16_t((new_phase << 4) & 0xffff);

			return output;
		}
	};

	struct qsound_adpcm
	{
		uint16_t m_start_addr = 0;
		uint16_t m_end_addr = 0;
		uint16_t m_bank = 0;
		int16_t m_volume = 0;
		uint16_t m_flag = 0;
		int16_t m_cur_vol = 0;
		int16_t m_step_size = 0;
		uint16_t m_cur_addr = 0;

		int16_t update(qsound_hle &dsp, int16_t curr_sample, int nibble)
		{
			int8_t step;
			if (!nibble)
			{
				// mute voice when it reaches the end address
				if (m_cur_addr == m_end_addr)
					m_cur_vol = 0;

				// playback start flag
				if (m_flag)
				{
					curr_sample = 0;
					m_flag = 0;
					m_step_size = 10;
					m_cur_vol = m_volume;
					m_cur_addr = m_start_addr;
				}

				// get top nibble
				step = int8_t(dsp.read_sample(m_bank, m_cur_addr) >> 8);
			}
			else
			{
				// get bottom nibble
				step = int8_t(dsp.read_sample(m_bank, m_cur_addr++) >> 4);
			}

			// shift with sign extend
			step >>= 4;

			// delta = (0.5 + abs(step)) * m_step_size
			int32_t delta = ((1 + std::abs(step << 1)) * m_step_size) >> 1;
			if (step <= 0)
				delta = -delta;
			delta += curr_sample;
			delta = std::clamp<int32_t>(delta, -32768, 32767);

			m_step_size = int16_t((dsp.read_dsp_rom(uint16_t(DATA_ADPCM_TAB + 8 + step)) * m_step_size) >> 6);
			m_step_size = std::clamp<int16_t>(m_step_size, 1, 2000);

			return int16_t((delta * m_cur_vol) >> 16);
		}
	};

	// Q1 filter
	struct qsound_fir
	{
		int m_tap_count = 0;    // usually 95
		int m_delay_pos = 0;
		uint16_t m_table_pos = 0;
		int16_t m_taps[95] = { 0 };
		int16_t m_delay_line[95] = { 0 };

		int32_t apply(int16_t input)
		{
			int32_t output = 0, tap = 0;
			for (; tap < (m_tap_count - 1); tap++)
			{
				output -= (m_taps[tap] * m_delay_line[m_delay_pos++]) << 2;

				if (m_delay_pos >= m_tap_count - 1)
					m_delay_pos = 0;
			}

			output -= (m_taps[tap] * input) << 2;

			m_delay_line[m_delay_pos++] = input;
			if (m_delay_pos >= m_tap_count - 1)
				m_delay_pos = 0;

			return output;
		}
	};

	// delay line
	struct qsound_delay
	{
		int16_t m_delay = 0;
		int16_t m_volume = 0;
		int16_t m_write_pos = 0;
		int16_t m_read_pos = 0;
		int16_t m_delay_line[51] = { 0 };

		int32_t apply(const int32_t input)
		{
			m_delay_line[m_write_pos++] = int16_t(input >> 16);
			if (m_write_pos >= 51)
				m_write_pos = 0;

			const int32_t output = m_delay_line[m_read_pos++] * m_volume;
			if (m_read_pos >= 51)
				m_read_pos = 0;

			return output;
		}

		// the read position to match a new delay length
		void update()
		{
			const int16_t new_read_pos = int16_t((m_write_pos - m_delay) % 51);
			if (new_read_pos < 0)
				m_read_pos = int16_t(new_read_pos + 51);
			else
				m_read_pos = new_read_pos;
		}
	};

	struct qsound_echo
	{
		uint16_t m_end_pos = 0;

		int16_t m_feedback = 0;
		int16_t m_length = 0;
		int16_t m_last_sample = 0;
		int16_t m_delay_line[1024] = { 0 };
		int16_t m_delay_pos = 0;

		// a moving average over the output of the delay line
		int16_t apply(int32_t input)
		{
			// (the window's echo: the chip's own feedback and length while it is off)
			const int16_t feedback = game_audio.on ? game_audio_echo_feedback(m_feedback) : m_feedback;
			const int16_t length = game_audio.on ? game_audio_echo_length(m_length) : m_length;

			// get average of last 2 samples from the delay line
			int32_t old_sample = m_delay_line[m_delay_pos];
			const int32_t last_sample = m_last_sample;
			m_last_sample = int16_t(old_sample);
			old_sample = (old_sample + last_sample) >> 1;

			// add current sample to the delay line
			int32_t new_sample = input + ((old_sample * feedback) << 2);
			m_delay_line[m_delay_pos++] = int16_t(new_sample >> 16);

			if (m_delay_pos >= length)
				m_delay_pos = 0;

			return int16_t(old_sample);
		}
	};

public:
	// the 19 voices' outputs of the sample just made (the window's meters: game/audio_tweaks.h)
	const int16_t *voice_outputs() const
	{
		return m_voice_output;
	}

private:
	uint16_t read_dsp_rom(uint16_t addr) const
	{
		const uint32_t at = uint32_t(addr & 0xfff) * 2;
		return uint16_t(game_qsound_dsp[at] | game_qsound_dsp[at + 1] << 8);
	}

	int16_t read_sample(uint16_t bank, uint16_t address, bool heard = true) const
	{
		bank &= 0x7fff;
		const uint32_t rom_addr = (uint32_t(bank) << 16) | (uint32_t(address) << 0);
		// (a 24-bit space over the samples' region, which repeats over it; game/usage.h: what is heard marked)
		if (heard)
			game_usage_mark(game_usage_samples, (rom_addr & 0xffffff) % GAME_SAMPLES_SIZE);
		const uint8_t sample_data = game_samples[(rom_addr & 0xffffff) % GAME_SAMPLES_SIZE];
		return int16_t(sample_data << 8);    // bit0-7 is tied to ground
	}

	void write_data(uint8_t address, uint16_t data)
	{
		uint16_t *destination = m_register_map[address];
		if (destination)
			*destination = data;
		m_ready_flag = 0;
	}

	void init_register_map()
	{
		// unused registers
		std::fill(std::begin(m_register_map), std::end(m_register_map), nullptr);

		// PCM registers
		for (int i = 0; i < 16; i++)    // PCM voices
		{
			m_register_map[(i << 3) + 0] = (uint16_t *)&m_voice[(i + 1) % 16].m_bank;    // bank applies to the next channel
			m_register_map[(i << 3) + 1] = (uint16_t *)&m_voice[i].m_addr;    // current sample position and start position
			m_register_map[(i << 3) + 2] = (uint16_t *)&m_voice[i].m_rate;    // 4.12 fixed point decimal
			m_register_map[(i << 3) + 3] = (uint16_t *)&m_voice[i].m_phase;
			m_register_map[(i << 3) + 4] = (uint16_t *)&m_voice[i].m_loop_len;
			m_register_map[(i << 3) + 5] = (uint16_t *)&m_voice[i].m_end_addr;
			m_register_map[(i << 3) + 6] = (uint16_t *)&m_voice[i].m_volume;
			m_register_map[(i << 3) + 7] = nullptr;    // unused
			m_register_map[i + 0x80] = (uint16_t *)&m_voice_pan[i];
			m_register_map[i + 0xba] = (uint16_t *)&m_voice[i].m_echo;
		}

		// ADPCM registers
		for (int i = 0; i < 3; i++)    // ADPCM voices
		{
			// ADPCM sample rate is fixed to 8khz (one channel is updated every third sample)
			m_register_map[(i << 2) + 0xca] = (uint16_t *)&m_adpcm[i].m_start_addr;
			m_register_map[(i << 2) + 0xcb] = (uint16_t *)&m_adpcm[i].m_end_addr;
			m_register_map[(i << 2) + 0xcc] = (uint16_t *)&m_adpcm[i].m_bank;
			m_register_map[(i << 2) + 0xcd] = (uint16_t *)&m_adpcm[i].m_volume;
			m_register_map[i + 0xd6] = (uint16_t *)&m_adpcm[i].m_flag;    // non-zero to start ADPCM playback
			m_register_map[i + 0x90] = (uint16_t *)&m_voice_pan[16 + i];
		}

		// QSound registers
		m_register_map[0x93] = (uint16_t *)&m_echo.m_feedback;
		m_register_map[0xd9] = (uint16_t *)&m_echo.m_end_pos;
		m_register_map[0xe2] = (uint16_t *)&m_delay_update;    // non-zero to update delays
		m_register_map[0xe3] = (uint16_t *)&m_next_state;
		for (int i = 0; i < 2; i++)    // left, right
		{
			// wet
			m_register_map[(i << 1) + 0xda] = (uint16_t *)&m_filter[i].m_table_pos;
			m_register_map[(i << 1) + 0xde] = (uint16_t *)&m_wet[i].m_delay;
			m_register_map[(i << 1) + 0xe4] = (uint16_t *)&m_wet[i].m_volume;
			// dry
			m_register_map[(i << 1) + 0xdb] = (uint16_t *)&m_alt_filter[i].m_table_pos;
			m_register_map[(i << 1) + 0xdf] = (uint16_t *)&m_dry[i].m_delay;
			m_register_map[(i << 1) + 0xe5] = (uint16_t *)&m_dry[i].m_volume;
		}
	}

	// the initialization routine
	void state_init()
	{
		const int mode = (m_state == STATE_INIT2) ? 1 : 0;

		// busy for 4 samples, including the filter refresh
		if (m_state_counter >= 2)
		{
			m_state_counter = 0;
			m_state = m_next_state;
			return;
		}
		else if (m_state_counter == 1)
		{
			m_state_counter++;
			return;
		}

		std::fill(std::begin(m_voice), std::end(m_voice), qsound_voice());
		std::fill(std::begin(m_adpcm), std::end(m_adpcm), qsound_adpcm());
		std::fill(std::begin(m_filter), std::end(m_filter), qsound_fir());
		std::fill(std::begin(m_alt_filter), std::end(m_alt_filter), qsound_fir());
		std::fill(std::begin(m_wet), std::end(m_wet), qsound_delay());
		std::fill(std::begin(m_dry), std::end(m_dry), qsound_delay());
		m_echo = qsound_echo();

		for (int i = 0; i < 19; i++)
		{
			m_voice_pan[i] = DATA_PAN_TAB + 0x10;
			m_voice_output[i] = 0;
		}

		for (int i = 0; i < 16; i++)
			m_voice[i].m_bank = 0x8000;
		for (int i = 0; i < 3; i++)
			m_adpcm[i].m_bank = 0x8000;

		if (mode == 0)
		{
			// mode 1
			m_wet[0].m_delay = 0;
			m_dry[0].m_delay = 46;
			m_wet[1].m_delay = 0;
			m_dry[1].m_delay = 48;
			m_filter[0].m_table_pos = DATA_FILTER_TAB + (FILTER_ENTRY_SIZE * 1);
			m_filter[1].m_table_pos = DATA_FILTER_TAB + (FILTER_ENTRY_SIZE * 2);
			m_echo.m_end_pos = DELAY_BASE_OFFSET + 6;
			m_next_state = STATE_REFRESH1;
		}
		else
		{
			// mode 2
			m_wet[0].m_delay = 1;
			m_dry[0].m_delay = 0;
			m_wet[1].m_delay = 0;
			m_dry[1].m_delay = 0;
			m_filter[0].m_table_pos = 0xf73;
			m_filter[1].m_table_pos = 0xfa4;
			m_alt_filter[0].m_table_pos = 0xf73;
			m_alt_filter[1].m_table_pos = 0xfa4;
			m_echo.m_end_pos = DELAY_BASE_OFFSET2 + 6;
			m_next_state = STATE_REFRESH2;
		}

		m_wet[0].m_volume = 0x3fff;
		m_dry[0].m_volume = 0x3fff;
		m_wet[1].m_volume = 0x3fff;
		m_dry[1].m_volume = 0x3fff;

		m_delay_update = 1;
		m_ready_flag = 0;
		m_state_counter = 1;
	}

	// filter parameters for mode 1
	void state_refresh_filter_1()
	{
		for (int ch = 0; ch < 2; ch++)
		{
			m_filter[ch].m_delay_pos = 0;
			m_filter[ch].m_tap_count = 95;

			for (int i = 0; i < 95; i++)
				m_filter[ch].m_taps[i] = int16_t(read_dsp_rom(uint16_t(m_filter[ch].m_table_pos + i)));
		}

		m_state = m_next_state = STATE_NORMAL1;
	}

	// filter parameters for mode 2
	void state_refresh_filter_2()
	{
		for (int ch = 0; ch < 2; ch++)
		{
			m_filter[ch].m_delay_pos = 0;
			m_filter[ch].m_tap_count = 45;

			for (int i = 0; i < 45; i++)
				m_filter[ch].m_taps[i] = int16_t(read_dsp_rom(uint16_t(m_filter[ch].m_table_pos + i)));

			m_alt_filter[ch].m_delay_pos = 0;
			m_alt_filter[ch].m_tap_count = 44;

			for (int i = 0; i < 44; i++)
				m_alt_filter[ch].m_taps[i] = int16_t(read_dsp_rom(uint16_t(m_alt_filter[ch].m_table_pos + i)));
		}

		m_state = m_next_state = STATE_NORMAL2;
	}

	// a sample
	void state_normal_update()
	{
		m_ready_flag = 0x80;

		// recalculate echo length
		if (m_state == STATE_NORMAL2)
			m_echo.m_length = int16_t(m_echo.m_end_pos - DELAY_BASE_OFFSET2);
		else
			m_echo.m_length = int16_t(m_echo.m_end_pos - DELAY_BASE_OFFSET);

		m_echo.m_length = std::clamp<int16_t>(m_echo.m_length, 0, 1024);

		// (a port's custom music: the voices the game's music is on, asked now and then)
		if (m_music_counter++ % GAME_MUSIC_VOICES_EVERY == 0)
			game_music_voices_off = game_music_voices_hook ? game_music_voices_hook() : 0u;

		// update PCM voices
		int32_t echo_input = 0;
		for (int i = 0; i < 16; i++)
		{
			const int32_t echo_before = echo_input;

			m_voice_output[i] = m_voice[i].update(*this, &echo_input);
			// (the window's silenced voices send nothing to the echo; their own output is left for its meter,
			//  and taken out of the mixing below)
			if (game_audio_voice_silenced(i))
				echo_input = echo_before;
		}

		// update ADPCM voices (one every third sample)
		const int adpcm_voice = m_state_counter % 3;
		m_voice_output[16 + adpcm_voice] = m_adpcm[adpcm_voice].update(*this, m_voice_output[16 + adpcm_voice], m_state_counter / 3);

		int16_t echo_output = m_echo.apply(echo_input);

		for (int ch = 0; ch < 2; ch++)
		{
			// echo is output on the unfiltered component of the left channel and the filtered component of
			// the right channel
			int32_t wet = (ch == 1) ? echo_output << 14 : 0;
			int32_t dry = (ch == 0) ? echo_output << 14 : 0;

			for (int i = 0; i < 19; i++)
			{
				if (game_audio_voice_silenced(i))
					continue;
				const uint16_t place = game_audio.on ? game_audio_pan(m_voice_pan[i], DATA_PAN_TAB + 0x10)
					: m_voice_pan[i];
				uint16_t pan_index = uint16_t(place + (ch * PAN_TABLE_CH_OFFSET));

				// different volume tables on the dry and wet inputs
				dry -= (m_voice_output[i] * (int16_t)read_dsp_rom(uint16_t(pan_index + PAN_TABLE_DRY)));
				wet -= (m_voice_output[i] * (int16_t)read_dsp_rom(uint16_t(pan_index + PAN_TABLE_WET)));
			}
			// saturate accumulated voices
			dry = std::clamp<int32_t>(dry, -0x1fffffff, 0x1fffffff) << 2;
			wet = std::clamp<int32_t>(wet, -0x1fffffff, 0x1fffffff) << 2;

			// the FIR filter on the 'wet' input (the window may take the bus unfiltered instead: the filter is
			// still run, so that its delay line holds the sound it would and turning it back on does not jump.
			// The taps' own gain is 1 at Q14 and the sum is shifted by 2, so the bus itself is << 16)
			const int16_t wet_in = int16_t(wet >> 16);
			const int32_t filtered = m_filter[ch].apply(wet_in);
			wet = (game_audio.on && game_audio.filter_off) ? (int32_t(wet_in) << 16) : filtered;

			// in mode 2, on the 'dry' input too
			if (m_state == STATE_NORMAL2)
				dry = m_alt_filter[ch].apply(int16_t(dry >> 16));

			// (the window's two buses)
			if (game_audio.on)
			{
				wet = game_audio_scale(wet, game_audio.wet);
				dry = game_audio_scale(dry, game_audio.dry);
			}

			// output goes through a delay line and attenuation
			int32_t output = (m_wet[ch].apply(wet) + m_dry[ch].apply(dry));
			if (game_audio.on)
				output = game_audio_scale(output, game_audio.volume);    // (and the window's master)

			// DSP round function
			output = (output + 0x2000) & ~0x3fff;
			m_out[ch] = int16_t(std::clamp<int32_t>(output >> 14, -0x7fff, 0x7fff));

			if (m_delay_update)
			{
				m_wet[ch].update();
				m_dry[ch].update();
			}
		}

		m_delay_update = 0;

		// after 6 samples, the next state is executed
		m_state_counter++;
		if (m_state_counter > 5)
		{
			m_state_counter = 0;
			m_state = m_next_state;
		}
	}

	uint16_t m_data_latch = 0;
	int16_t m_out[2] = { 0, 0 };

	qsound_voice m_voice[16];
	qsound_adpcm m_adpcm[3];

	uint16_t m_voice_pan[16 + 3] = { 0 };
	int16_t m_voice_output[16 + 3] = { 0 };

	qsound_echo m_echo;

	qsound_fir m_filter[2];
	qsound_fir m_alt_filter[2];

	qsound_delay m_wet[2];
	qsound_delay m_dry[2];

	uint16_t m_state = STATE_BOOT;
	uint16_t m_next_state = 0;

	uint16_t m_delay_update = 0;

	int m_state_counter = 0;
	uint32_t m_music_counter = 0;    // (the window's custom music: samples since it was last asked)
	int m_ready_flag = 0;

	uint16_t *m_register_map[256] = { nullptr };
};

} // namespace sound_chip

#endif
