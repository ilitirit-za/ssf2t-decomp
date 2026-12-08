# Third-party code the window uses

## Audio decoders for custom music

Single-file decoders the window uses to play the player's own music files (ports/sdl2/music_stream.cpp), as they
are upstream, unchanged:

| File | What | From | Revision | Licence |
|---|---|---|---|---|
| `stb_vorbis.c` | Ogg Vorbis, v1.25 | https://github.com/nothings/stb | 033efa1bcb750136ac98e997d53833b758e0089b | public domain or MIT (the file's end) |
| `dr_mp3.h` | MP3, v0.7.5 | https://github.com/mackron/dr_libs | 7f032b984ae5dd3ab8a58721375aca9200f91965 | public domain (Unlicense) or MIT No Attribution (the file's end) |
| `dr_flac.h` | FLAC, v0.13.5 | https://github.com/mackron/dr_libs | 09e1d68709127b32e74c0029e04198df6ee0b4b2 | public domain (Unlicense) or MIT No Attribution (the file's end) |

WAV files are read by SDL (SDL_LoadWAV_RW).

## Vulkan headers

`vulkan-headers/include` (`vulkan/vulkan.h`, `vk_platform.h`, `vulkan_core.h` and the `vk_video` headers it includes),
as they are upstream, unchanged: https://github.com/KhronosGroup/Vulkan-Headers at vulkan-sdk-1.4.363.0
(6802bb4733b63ed5efd3adb308a6c885ef180ea1), header version 363. Apache-2.0 OR MIT (`LICENSE.md`,
`LICENSE-Apache-2.0.txt`, `LICENSE-MIT.txt`). The display's Vulkan backend (ports/sdl2/display_vulkan.cpp) is built
against them with VK_NO_PROTOTYPES and looks Vulkan's functions up as the window opens, so Vulkan is never linked.
