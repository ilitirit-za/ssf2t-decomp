/**
 *    Name:        sound_watch.cpp
 *    Description: the sound program's state as custom music reads it
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    run_command takes the request at 0xF100 + command_tail, then moves command_tail on by 16; sound_tick runs the
 *    music's tracks (16-31) with their volume times music_fade_level while music_fade is not 0 (a fade in steps it
 *    up from 0 and ends by clearing music_fade; a fade out steps it down from 0xFFFF and ends at 0 with music_fade
 *    still set: silent).
 */
#include "sound_watch.h"

#include "sound/sound.h"
#include "sound/support.h"

uint8_t sound_watch_tail(void)
{
	return command_tail;
}

uint16_t sound_watch_request(uint8_t at)
{
	const struct command *request = COMMAND((uint16_t)(0xF100u + at));
	return (uint16_t)(request->code_high << 8 | request->code_low);
}

bool sound_watch_track_active(int track)
{
	return track >= 0 && track < SOUND_WATCH_TRACKS && TRACK(TRACK_ADDRESS(track))->active != 0u;
}

uint32_t sound_watch_music_gain(void)
{
	return music_fade != 0u ? music_fade_level : 0x10000u;
}
