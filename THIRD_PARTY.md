# Third-party code and data

## MAME

Parts of the board's runtime follow MAME's sources (https://github.com/mamedev/mame), which these files are under
the BSD 3-Clause licence:

| Here | After MAME's | Copyright holders |
|---|---|---|
| `runtime/src/crypt.cpp`, `runtime/include/cps2/crypt.h` (the CPS2 program cipher) | `src/mame/capcom/cps2crypt.cpp` | Paul Leaman, Andreas Naive, Nicola Salmoria, Charles MacDonald |
| `runtime/src/machine.cpp`, `runtime/include/cps2/machine.h` (the board's memory map, CPS-B, interrupts) | `src/mame/capcom/cps2.cpp`, `cps1.cpp`, `cps1_v.cpp` | Paul Leaman, Andreas Naive, Nicola Salmoria, Charles MacDonald, and others |
| the same (the 93C46 EEPROM) | `src/devices/machine/eepromser.cpp`, `eeprom.cpp` | Aaron Giles |
| `runtime/src/qsound_hle.h` (the QSound chip) | `src/devices/sound/qsoundhle.cpp` | superctr (with thanks to Valley Bell) |
| `runtime/include/m68000/ops.h` (the 68000's arithmetic as the C needs it) | `src/devices/cpu/m68000` | Olivier Galibert |
| `runtime/src/video.cpp` (the picture) | `src/mame/capcom/cps1_v.cpp` | Paul Leaman, and others |

MAME's BSD 3-Clause licence:

```
Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
   disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
   following disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
   products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Other

- **Kenney Mini font** (`ports/sdl2/font/font.bmp`): Kenney, CC0 (`ports/sdl2/font/License.txt`).
- **MMPX** (the MMPX display shader, in `ports/sdl2/shaders/game.frag`): Copyright 2020 Morgan McGuire & Mara Gagiu,
  under the MIT licence:

  ```
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
  documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
  rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
  permit persons to whom the Software is furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
  Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
  WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
  COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
  OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
  ```
- **Audio decoders** (custom music, `ports/sdl2/third_party/`, their sources and revisions in its README.md):
  `stb_vorbis.c` (Ogg Vorbis), Sean Barrett, public domain or MIT; `dr_mp3.h` (MP3) and `dr_flac.h` (FLAC), David
  Reid, public domain (Unlicense) or MIT No Attribution. Each file's own licence is at its end.
- **Noto Color Emoji** (the browser build's STATS flags, `ports/web/flags.webp`, drawn from the font by
  `tools/flag_sheet.js`): Copyright 2021 Google Inc., under the SIL Open Font License 1.1
  (https://openfontlicense.org).
- **Vulkan headers** (`ports/sdl2/third_party/vulkan-headers/`, vulkan-sdk-1.4.363.0): The Khronos Group, Apache-2.0
  OR MIT (its `LICENSE.md` and the two licence texts beside it).

## The game

*Super Street Fighter II Turbo* is © Capcom. None of its data is included: the program, graphics and sound come from
the player's own ROM set at run time.
