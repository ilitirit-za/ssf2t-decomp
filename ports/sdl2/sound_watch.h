/**
 *    Name:        sound_watch.h
 *    Description: the sound program's state as custom music reads it (soundtrack.cpp): the requests it has taken, its
 *                 tracks, and its music's fade
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Read only, from the sound program's RAM (sound/sound.h), kept here apart: its names are macros of that RAM.
 */
#ifndef SSF2T_SDL2_SOUND_WATCH_H
#define SSF2T_SDL2_SOUND_WATCH_H

#include <stdint.h>

#define SOUND_WATCH_TRACKS 32    /* 0-15 the effects', 16-31 the music's: track n and 16 + n on voice n */
#define SOUND_WATCH_REQUESTS 16  /* the ring of requests (0xF100 on, 16 bytes each) */

/* The ring's place past the last request the sound program took (command_tail: a byte, 16 a request) */
uint8_t sound_watch_tail(void);
/* The request at the ring's place 'at': its code, 0xFFxx a command (FF00 all stopped, FF07 the music faded) */
uint16_t sound_watch_request(uint8_t at);
bool sound_watch_track_active(int track);
/* The music's loudness by its fade: 0x10000 whole (no fade), down to 0 */
uint32_t sound_watch_music_gain(void);

#endif
