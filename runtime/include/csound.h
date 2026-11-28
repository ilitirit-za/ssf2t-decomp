/**
 *    Name:        csound.h
 *    Description: the CPS2 sound board's interface: what the board model and the port call on it, whichever board
 *                 runs the sound program
 *    Version:     0.1.0
 *    Created:     11-11-2026
 *    Modified:    11-11-2026
 *
 *    license:BSD-3-Clause
 *    The sound board's interface, which the game's own boards keep (runtime/src/sound_board.cpp, sound_sequencer.cpp;
 *    sound_select.cpp chooses). cs_attach() hooks the board to cps2_board (its sound_reset and the QSound chip's port);
 *    the board's time is the board model's (68000 cycles at MAME's pace, 11.8 MHz: cps2/machine.h), kept against
 *    the Z80's 8 MHz.
 */
#ifndef CPS2_REFERENCE_SOUND_H
#define CPS2_REFERENCE_SOUND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Hooks the sound board to cps2_board (after cps2_reset and the ROM set): the Z80 held in reset until the
   68000 lets it go. The caller sets cps2_board.sound_sync, which knows the 68000's present, to call
   cs_run_until */
void cs_attach(void);

/* Runs the Z80 ahead of the board's time, at most 'most' of its cycles, until it writes 'value' at its
   'address': the start-up the 68000 waits for, which frame timing does at once. Returns the cycles run */
uint64_t cs_run_ahead(uint64_t most, uint16_t address, uint8_t value);

/* Keeps the Z80's time with the game's own sound board's timing model (a table of the sound program's timings),
   after cs_attach: false if the file has none */
bool cs_use_timing(const char *path);

/* Runs the sound board up to board time 'time' */
void cs_run_until(uint64_t time);

/* Runs it up to 'time' and closes the frame's samples */
void cs_end_frame(uint64_t time);

/* FNV-1a hashes of the frame just closed: the QSound chip's samples, and the Z80's side (the RAM it shares
   with the 68000, its bank) */
uint64_t cs_frame_samples_hash(void);
uint64_t cs_state_hash(void);

/* Save states of the sound board (game/state.h): its state into 'into' when it has 'room' bytes (NULL: none written),
   its size returned either way, and one put back; the timed board has none (0) */
size_t cs_state_save(void *into, size_t room);
void cs_state_load(const void *from);

/* The loudest each of the chip's 19 voices has been since this was last called, 0 to 0x7FFF, and starts them
   again: the window's meters (game/audio_tweaks.h). 'into' holds GAME_AUDIO_VOICES of them */
void cs_voice_peaks(int16_t *into);

/* The frame's samples, left and right in turn, at the QSound chip's rate (cs_mix_rate, rounded) */
const int16_t *cs_frame_mix(size_t *count);
uint32_t cs_mix_rate(void);

/* The Z80's progress: the cycles it ran, and the addresses it executed (8 KB, address >> 3, bit address & 7) */
uint64_t cs_z80_cycles(void);
uint64_t cs_qsound_writes(void);    /* the QSound chip's registers the Z80 wrote */
const uint8_t *cs_executed(void);

/* The program ROM's bytes the Z80 reads as data (not its opcode and argument fetches), noted from
   cs_record_rom_reads on: cs_rom_reads gives them sorted, each (instruction address << 16 | address) */
void cs_record_rom_reads(void);
const uint32_t *cs_rom_reads(size_t *count);

#ifdef __cplusplus
}
#endif

#endif
