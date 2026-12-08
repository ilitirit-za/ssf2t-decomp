/**
 *    Name:        music_stream.h
 *    Description: the player's own music files: the ones in a folder, and one played as 16-bit stereo at a rate,
 *                 from its start again each time it ends
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    WAV (SDL's), Ogg Vorbis (stb_vorbis), MP3 (dr_mp3) and FLAC (dr_flac): ports/sdl2/third_party. A file is told
 *    by what it holds, not by its name's extension. It is read whole into memory (MUSIC_FILE_MOST at the most) and
 *    decoded as it plays; mono is played on both sides and more than two channels are mixed down to two. Nothing
 *    here can stop the game: a file that cannot be played says why.
 */
#ifndef SSF2T_SDL2_MUSIC_STREAM_H
#define SSF2T_SDL2_MUSIC_STREAM_H

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#define MUSIC_FILE_MOST (256u * 1024u * 1024u)    /* bytes: a larger file is not played */

/* The music files in 'folder' (UTF-8): their names with a music file's extension (.wav, .ogg, .mp3 or .flac, in any
   case), in order, not the folder's subfolders or hidden files. None for a folder that is not there */
std::vector<std::string> music_files(const std::string &folder);

typedef struct music_stream music_stream;

/* A file opened to play at 'rate' (samples a second, stereo, 16-bit): NULL with 'error' set to why when it cannot be
   (not there, unreadable, too large, not a music file this reads, damaged, or with no sound in it) */
music_stream *music_open(const std::string &path, int rate, std::string &error);

/* The next 'frames' frames (stereo pairs) into 'into', from the file's start again as it ends. Returns the frames
   given: fewer only where the file stopped giving any (damaged further on than its start): music_error says why, and
   the rest of 'into' is silence */
size_t music_read(music_stream *stream, int16_t *into, size_t frames);

/* Why the stream stopped giving frames ("" while it plays) */
const char *music_error(const music_stream *stream);

/* From its start again */
void music_restart(music_stream *stream);

void music_close(music_stream *stream);

#endif
