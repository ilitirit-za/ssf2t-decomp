/**
 *    Name:        music.h
 *    Description: a port's way into the game's choice of a round's music
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    25-11-2026
 *
 *    license:BSD-3-Clause
 *    As a round opens the game posts the stage's music (sound_req_d5_if_akuma, src/system/sound_requests.cpp: its
 *    table by the stage, or 0xD5, Akuma's, on M. Bison's stage when Akuma is in). The hook is asked there with the
 *    game's choice and what it answers is posted instead. NULL, as in every run but Training Mode's, the game is as
 *    it was: the hook takes no time of the 68000's.
 */
#ifndef GAME_MUSIC_H
#define GAME_MUSIC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Asked with the sound id of the music the game is about to post: the id to post */
typedef uint16_t (*game_music_choice)(uint16_t sound_id);
extern game_music_choice game_music_hook;

#ifdef __cplusplus
}
#endif
#endif
