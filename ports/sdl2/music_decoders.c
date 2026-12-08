/**
 *    Name:        music_decoders.c
 *    Description: the audio decoders' code (ports/sdl2/third_party), compiled once here for music_stream.cpp
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Only decoding from memory is used: the files are read by SDL (UTF-8 names on Windows too), so the decoders' own
 *    file reading is left out.
 */
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "third_party/stb_vorbis.c"

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "third_party/dr_mp3.h"

#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#include "third_party/dr_flac.h"
