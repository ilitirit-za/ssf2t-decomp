# Audio decoders for custom music

Single-file decoders the window uses to play the player's own music files (ports/sdl2/music_stream.cpp), as they
are upstream, unchanged:

| File | What | From | Revision | Licence |
|---|---|---|---|---|
| `stb_vorbis.c` | Ogg Vorbis, v1.25 | https://github.com/nothings/stb | 033efa1bcb750136ac98e997d53833b758e0089b | public domain or MIT (the file's end) |
| `dr_mp3.h` | MP3, v0.7.5 | https://github.com/mackron/dr_libs | 7f032b984ae5dd3ab8a58721375aca9200f91965 | public domain (Unlicense) or MIT No Attribution (the file's end) |
| `dr_flac.h` | FLAC, v0.13.5 | https://github.com/mackron/dr_libs | 09e1d68709127b32e74c0029e04198df6ee0b4b2 | public domain (Unlicense) or MIT No Attribution (the file's end) |

WAV files are read by SDL (SDL_LoadWAV_RW).
