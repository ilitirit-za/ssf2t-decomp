/**
 *    Name:        sound.h
 *    Description: the sound program's ports, variables, tables, structures and functions
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    14-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the Z80 sound program, decompiled into C++.
 */
#ifndef SSF2T_SOUND_H
#define SSF2T_SOUND_H

#include "sound/support.h"

/* the sound program's variables: the RAM it shares with the 68000 (C000-CFFF) and its own (F000-FFFF) */
#define reported_pan_ADDRESS 0xC005u
#define reported_pan SOUND_RAM8(reported_pan_ADDRESS)
#define command_waiting_ADDRESS 0xC00Fu
#define command_waiting SOUND_RAM8(command_waiting_ADDRESS)
#define game_ready_ADDRESS 0xCFFDu
#define game_ready SOUND_RAM8(game_ready_ADDRESS)
#define stereo_setting_ADDRESS 0xCFFEu
#define stereo_setting SOUND_RAM8(stereo_setting_ADDRESS)
#define sound_handshake_ADDRESS 0xCFFFu
#define sound_handshake SOUND_RAM8(sound_handshake_ADDRESS)
#define multiplicand_low_ADDRESS 0xF000u
#define multiplicand_low SOUND_RAM8(multiplicand_low_ADDRESS)
#define multiplicand_high_ADDRESS 0xF001u
#define multiplicand_high SOUND_RAM8(multiplicand_high_ADDRESS)
#define multiplier_low_ADDRESS 0xF002u
#define multiplier_low SOUND_RAM8(multiplier_low_ADDRESS)
#define multiplier_high_ADDRESS 0xF003u
#define multiplier_high SOUND_RAM8(multiplier_high_ADDRESS)
#define ticks_ADDRESS 0xF004u
#define ticks SOUND_RAM8(ticks_ADDRESS)
#define ticks_run_ADDRESS 0xF005u
#define ticks_run SOUND_RAM8(ticks_run_ADDRESS)
#define running_music_ADDRESS 0xF006u
#define running_music SOUND_RAM8(running_music_ADDRESS)
#define command_head_ADDRESS 0xF007u
#define command_head SOUND_RAM8(command_head_ADDRESS)
#define command_tail_ADDRESS 0xF008u
#define command_tail SOUND_RAM8(command_tail_ADDRESS)
#define sound_bank_ADDRESS 0xF009u
#define sound_bank SOUND_RAM8(sound_bank_ADDRESS)
#define sound_header_ADDRESS 0xF00Au
#define sound_header SOUND_RAM16(sound_header_ADDRESS)
#define sound_priority_ADDRESS 0xF00Cu
#define sound_priority SOUND_RAM8(sound_priority_ADDRESS)
#define voice_ADDRESS 0xF00Du
#define voice SOUND_RAM8(voice_ADDRESS)
#define voice_registers_ADDRESS 0xF00Eu
#define voice_registers SOUND_RAM8(voice_registers_ADDRESS)
#define adpcm_registers_ADDRESS 0xF00Fu
#define adpcm_registers SOUND_RAM8(adpcm_registers_ADDRESS)
#define tempo_ADDRESS 0xF010u
#define tempo SOUND_RAM16(tempo_ADDRESS)
#define music_tempo_ADDRESS 0xF012u
#define music_tempo SOUND_RAM16(music_tempo_ADDRESS)
#define music_tempo_shift_ADDRESS 0xF014u
#define music_tempo_shift SOUND_RAM16(music_tempo_shift_ADDRESS)
#define base_volume_ADDRESS 0xF016u
#define base_volume SOUND_RAM16(base_volume_ADDRESS)
#define music_volume_ADDRESS 0xF018u
#define music_volume SOUND_RAM16(music_volume_ADDRESS)
#define music_transpose_ADDRESS 0xF01Au
#define music_transpose SOUND_RAM8(music_transpose_ADDRESS)
#define music_pitch_shift_ADDRESS 0xF01Bu
#define music_pitch_shift SOUND_RAM16(music_pitch_shift_ADDRESS)
#define voice_taken_ADDRESS 0xF020u
#define voice_taken SOUND_RAM8(voice_taken_ADDRESS)
#define fade_ADDRESS 0xF030u
#define fade SOUND_RAM8(fade_ADDRESS)
#define fade_step_ADDRESS 0xF031u
#define fade_step SOUND_RAM16(fade_step_ADDRESS)
#define fade_level_ADDRESS 0xF033u
#define fade_level SOUND_RAM16(fade_level_ADDRESS)
#define music_fade_ADDRESS 0xF035u
#define music_fade SOUND_RAM8(music_fade_ADDRESS)
#define music_fade_step_ADDRESS 0xF036u
#define music_fade_step SOUND_RAM16(music_fade_step_ADDRESS)
#define music_fade_level_ADDRESS 0xF038u
#define music_fade_level SOUND_RAM16(music_fade_level_ADDRESS)
#define stereo_ADDRESS 0xF040u
#define stereo SOUND_RAM8(stereo_ADDRESS)
#define report_pan_ADDRESS 0xF041u
#define report_pan SOUND_RAM8(report_pan_ADDRESS)
#define volume_scale_ADDRESS 0xF042u
#define volume_scale SOUND_RAM16(volume_scale_ADDRESS)
#define unk_F200_ADDRESS 0xF200u
#define unk_F200 SOUND_RAM8(unk_F200_ADDRESS)
#define unk_FA00_ADDRESS 0xFA00u
#define unk_FA00 SOUND_RAM8(unk_FA00_ADDRESS)

/* data in the sound program's ROM the code reads */
#define octave_notes_ADDRESS 0x0D19u
#define octave_notes ((const uint8_t *)sound_rom_at(octave_notes_ADDRESS))
#define pitch_octaves_ADDRESS 0x14F4u
#define pitch_octaves ((const uint8_t *)sound_rom_at(pitch_octaves_ADDRESS))
#define octave_bases_ADDRESS 0x1560u
#define octave_bases ((const uint8_t *)sound_rom_at(octave_bases_ADDRESS))

/* the sound board's registers: the banked window, the QSound chip, the bank select */
#define SOUND_COUNT_HIGH 0x9000u
#define SOUND_COUNT_LOW 0x9001u
#define SOUND_VOLUME_SETTING 0x9002u
#define SOUND_SCALE_SETTING 0x9003u
#define QSOUND_DATA_HIGH 0xD000u
#define QSOUND_DATA_LOW 0xD001u
#define QSOUND_REGISTER 0xD002u
#define SOUND_BANK_SELECT 0xD003u
#define QSOUND_STATUS 0xD007u

/* data in the program ROM */
#define track_pan_starts_ADDRESS 0x02ADu
#define adpcm_pan_starts_ADDRESS 0x05F5u
#define control_commands_ADDRESS 0x07E3u
#define track_events_ADDRESS 0x0D37u
#define track_pan_moves_ADDRESS 0x1130u
#define envelope_phases_ADDRESS 0x1312u
#define adpcm_pan_moves_ADDRESS 0x232Cu

/* the sound program's structures in the shared RAM */
#pragma pack(push, 1)
struct track
{
	uint16_t position;
	uint8_t position_bank;
	uint8_t flags;
	uint16_t wait;
	uint8_t gate_ratio;
	uint16_t gate;
	uint8_t transpose;
	uint8_t detune;
	uint8_t sample_key;
	uint8_t instrument_key;
	uint16_t volume;
	uint8_t echo;
	uint8_t glide;
	uint8_t glide_step_high;
	uint8_t glide_step_low;
	uint8_t pitch_high;
	uint8_t pitch_low;
	uint8_t target_pitch_high;
	uint8_t target_pitch_low;
	uint8_t vibrato_flags;
	uint16_t vibrato_rate;
	uint16_t vibrato_phase;
	uint16_t vibrato_depth;
	uint16_t tremolo_depth;
	uint8_t active;
	uint16_t sample_start;
	uint16_t envelope;
	uint8_t envelope_phase;
	uint16_t sustain;
	uint16_t envelope_step;
	uint16_t envelope_level;
	uint8_t loop_counts[0x4];
	uint16_t sample;
	uint16_t track_tempo;
	uint8_t priority;
	uint8_t silent;
	uint8_t pan_move;
	uint8_t pan;
	uint8_t pan_fraction;
	uint8_t pan_swing;
	uint8_t pan_target;
	uint16_t pan_step;
	uint16_t pan_return_step;
	uint8_t delay;
};

struct adpcm_voice
{
	uint8_t starting;
	uint8_t repeat;
	uint16_t adpcm_volume;
	uint8_t bank;
	uint16_t start;
	uint16_t end;
	uint16_t length;
	uint8_t pad_0B[0x5];
	uint16_t remaining;
	uint8_t adpcm_priority;
	uint8_t pad_13[0x3];
	uint8_t adpcm_pan_move;
	uint8_t adpcm_pan;
	uint8_t adpcm_pan_fraction;
	uint8_t adpcm_pan_swing;
	uint8_t adpcm_pan_target;
	uint16_t adpcm_pan_step;
	uint16_t adpcm_pan_return_step;
	uint8_t adpcm_delay;
};

struct command
{
	uint8_t code_high;
	uint8_t code_low;
	uint8_t pad_02[0x1];
	uint8_t value_high;
	uint8_t value;
	uint8_t pad_05[0x1];
	uint8_t start_pan_move;
	uint8_t start_pan;
	uint8_t start_pan_swing;
	uint8_t start_pan_step_high;
	uint8_t start_pan_step_low;
	uint8_t start_pan_return_high;
	uint8_t start_pan_return_low;
	uint8_t pad_0D[0x3];
};

#pragma pack(pop)

_Static_assert(sizeof(struct track) == 0x40, "struct track has the size of the game's blocks");
_Static_assert(sizeof(struct adpcm_voice) == 0x20, "struct adpcm_voice has the size of the game's blocks");
_Static_assert(sizeof(struct command) == 0x10, "struct command has the size of the game's blocks");

#define TRACK(address) ((struct track *)sound_ram_at(address))
#define ADPCM_VOICE(address) ((struct adpcm_voice *)sound_ram_at(address))
#define COMMAND(address) ((struct command *)sound_ram_at(address))
#define TRACK_ADDRESS(n) (0xF200u + (n) * 0x40u)    /* the 32 of them, from 0 */
#define ADPCM_VOICE_ADDRESS(n) (0xFA00u + (n) * 0x20u)    /* the 3 of them, from 0 */
#define COMMAND_ADDRESS(n) (0xF100u + (n) * 0x10u)    /* the 16 of them, from 0 */

/* sound_00.cpp: the sound program's functions, part 00 (in the order of their Z80 addresses) */
void sound_reset(void);
void sound_interrupt(void);
void sound_main_loop(void);
void sound_tick(uint16_t hl);
void run_command(void);
uint16_t start_track_pan(uint16_t track, uint16_t command);
void qsound_init(void);
void silence_all(void);
void silence_voices(void);
void silence_voice(uint8_t voice_number);
void silence_adpcm_voices(void);
void silence_adpcm_voice(uint8_t voice_number);
void read_sound_byte(uint16_t *p_bc, uint16_t *p_hl, uint8_t *p_a);
void set_pan_reported(uint8_t pan);
void set_pan(uint8_t pan);
void write_pan(uint16_t pan);
void qsound_write(uint16_t value, uint8_t reg);
void run_track(uint16_t track);
uint8_t run_track_event(uint16_t track, uint8_t a, uint8_t left_caller);
void set_track_loop_flags(uint16_t track);
void track_jump(uint16_t track);
void stop_effect_track(uint16_t track);
void set_voice_sample(uint16_t sample, uint16_t track);
uint8_t read_track_byte(uint16_t track);
void update_voice_if_heard(uint16_t track);
void update_voice(uint16_t track);
void run_adpcm_voices(void);
void run_adpcm_voice(uint16_t adpcm);
uint16_t multiply_bytes(uint16_t bc);
void multiply_words(uint16_t *p_de, uint16_t *p_hl);

#endif
