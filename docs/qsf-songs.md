# QSound songs and song packs

The arcade game's stage music is not a stream like an MP3. A stage theme is a **QSound music
sequence** in the Z80 sound ROM, which drives the QSound chip's 16 PCM voices, and a set of shared
**8-bit samples** in the QSound sample ROM. The sequence is small (the 16 stage themes total about
40 KB); the samples it refers to are shared between songs.

The Z80 sound program runs a track every fourth of its 250 Hz sound ticks. A track has note
durations, instruments, volume, pan, echo, vibrato and loops, and each instrument picks an 8-byte
sample descriptor (`bank`, `start`, `loop start`, `end`, `key`). The QSound chip reads its samples
as signed 8-bit mono at 24,038.46 Hz and changes pitch by varying the voice's sample rate.

## A song pack

A pack is a directory of native song data and the instructions for putting it in the game's sound
image:

| file | content |
|---|---|
| `sequence.bin` | the music header (byte 0 = music, then 16 big-endian track offsets) and its tracks |
| `instruments.bin` | 8-byte instrument records, one per instrument |
| `descriptors.bin` | 8-byte sample descriptors, one per sample record |
| `samples.bin` | the 8-bit signed PCM records |
| `lengths.bin` | optional: one little-endian 32-bit sample count per sample record |
| `pack.ini` | the sound ID, where the sequence goes in the sound ROM, the table bases and counts, the record stride, and the loop information |

The pack is applied to the **loaded** sound and sample images by `qsf_player`; the ROM files on
disk are not changed. The player checks that the pack's sequence offset is the header the sound
table gives for its sound ID, then writes the sequence, instruments, sample descriptors and sample
data into memory. It then starts the game's real sound program and posts that sound ID.

Converted packs use `chunk_count` as both the instrument count and the sample record count. A pack
may add `instrument_count` when those differ, and `original=1` for extracted ROM sample data.
Original packs store their sample records tightly in `samples.bin` (using `lengths.bin`), keep each
sample's native loop, and add no guard bytes. Converted packs instead pad each sample record to
`chunk_samples` and may add a guard byte at a one-shot sample's end.

The packs under `converted/` that this page describes are examples made with these tools. They are not in
the repository, being made from the ROM set and from a recording.

### Converted packs

`converted/army-girl-hd-remix-extended/` is the conversion of the 21:28 extended MP3. That file is
an intro followed by the same 79.44 s loop many times. The converter keeps 0:00 to 0:13.44 once,
then loops 0:13.44 to the first repeat at 1:32.88, so it converts only the intro and one loop. It
has 92 records: 14 intro records and 78 loop records, the last of each a partial chunk. Its records
have different lengths, so it has `lengths.bin`; the real sample bytes are 2,232,692 (the file pads
each record to the 24,616-byte stride, 2,264,672 bytes). It targets sound ID 14.

### The original theme export

`converted/original-cammy-theme/` is the original arcade Cammy stage theme, extracted from sound ID
14 rather than converted from an audio file. It contains the original 2,118-byte sequence, a full
256-entry instrument table, and the 13 samples that sequence selects, with their original loop
lengths and sample keys. The sample data is 228,979 bytes and the pack is marked `original=1`; it
does not need the guard bytes or the sample remapping that a converted pack uses. It plays the same
output as `qsf_player --song 14` (the two are byte-identical over at least 300 seconds). Its native
loop is about 55.312 s; that time appears in `pack.ini` for the player's display and default WAV
length, while the original sequence itself performs the loop.

## Why one 1.024 s chunk

The QSound sample clock is 8 MHz × 5 / 1664 = 24,038.46 Hz, and a track runs at 250 / 4 = 62.5 Hz, so
one track update is 5,000 / 13 = 384.615 samples. A note of length value `0x80` at music tempo
`0x0200` lasts `0x8000 / 0x0200 = 64` track updates, which is 24,615.38 samples. The converter
therefore retriggers the next loop chunk every 24,615.38 samples; it stores a whole number of
samples and lets the last one hold for the remaining fraction of a sample.

When an intro or loop is not a whole number of 64-update chunks, the converter appends a partial
chunk (for the extended pack, 8 updates at the end of the intro and 37 at the end of the loop) and
gives it its own tempo. A note of length value `0x80` at tempo `t` lasts `ceil(0x8000 / t)` track
updates, so `t = 0x1000` makes 8 updates and `t = 0x0376` makes 37. The sequence emits a tempo
change before each chunk and jumps back to the first loop chunk.

A QSound sample descriptor's start and end are compared as signed 16-bit addresses. Its usable
sample area is therefore two 32 KB halves (`0x0000–0x7FFF` and `0x8000–0xFFFF`), not one 64 KB
window. Each whole chunk fits in one half, so the converter places records in alternating halves of
successive banks.

## Converting an audio file

The converter is `tools/audio_to_qsound.py`. It needs Python 3, numpy, scipy and ffmpeg on `PATH`.
The sound ROM comes from the game's ROM set or from an assets folder:

```bash
python3 tools/audio_to_qsound.py \
  --rom /path/to/ssf2t/romset --song-id 14 \
  --loop-start 13.44 --loop-end 92.88 \
  --title "Army Girl - SSF2T HD Remix Cammy Theme (Extended)" \
  --out converted/army-girl-hd-remix-extended \
  "Army Girl Super Street Fighter II Turbo HD Remix Cammy Theme Extended (320kbps).mp3"
```

`--rom` may be the extracted ROM folder or the set's `.zip`; `--assets` instead names a folder
containing `sound.bin` (as written by `ssf2t_extract`). The default sound ID is 1.

The boundaries are snapped to the game's 16 ms track updates. Region mode keeps the audio before
`--loop-start` as a one-time intro and repeats `--loop-start` to `--loop-end`; it assumes the source
really is periodic at those boundaries, so no crossfade is made. The extended file decodes only
through the loop end plus two seconds.

Without those options the converter makes a whole-file crossfade loop: it folds the source to mono,
resamples to the QSound rate and quantises to signed 8-bit, keeps the source's beginning as a
one-time intro, then crossfades the end of the rest into the loop. It writes the sequence,
instrument records, sample descriptors, record lengths when needed, and sample records.

## Playing a song or a pack

`qsf_player` plays an original sound ID or a pack through the game's own sound program and QSound
chip model. It is built with the game when SDL2 is available:

```bash
# an original stage theme (the stage themes are sound IDs 1–16), live and looping
build/bin/qsf_player --rom /path/to/romset --song 2

# the extracted original Cammy theme, live, using the native sequence loop
build/bin/qsf_player --rom /path/to/romset \
  --pack converted/original-cammy-theme

# the extended conversion live: 13.44 s intro, then its 79.44 s loop
build/bin/qsf_player --rom /path/to/romset \
  --pack converted/army-girl-hd-remix-extended

# play either once for 20 seconds
build/bin/qsf_player --rom /path/to/romset \
  --pack converted/original-cammy-theme --seconds 20

# write a 48 kHz, 16-bit stereo WAV (default: the pack's loop; two extra seconds are added)
build/bin/qsf_player --rom /path/to/romset \
  --pack converted/original-cammy-theme \
  --wav original-cammy-theme.wav

# an assets folder instead of the ROM set
build/bin/qsf_player --assets /path/to/assets --song 2 --seconds 20
```

`--song ID` takes any normal sound ID. Live playback loops until interrupted; `--seconds S` limits
it. When a WAV is written, `--seconds` defaults to ten seconds for a ROM song, or the pack's intro
plus loop plus two seconds. `--play` uses SDL2; it is the default when `--wav` is absent. Without
SDL2 the player still writes WAV files, and `--play` reports that the build has no SDL2. Ctrl+C
ends live playback.

The player reports the title, the loop information, and what it rendered or wrote. It does not
alter the ROM set or assets.

## Limits

A pack is a test vehicle and a native-format export, not a drop-in replacement for the whole game.
Applying one in memory or to a patched sound image replaces sound ID 14, its instrument entries,
its sample descriptors and its sample data. The extended pack uses 92 sample records and banks
0–45. The original pack uses the full 256-entry instrument table, 13 sample descriptors and banks
0–6; other songs that use those instrument entries or samples would change. The ROM files are left
alone. For a normal game installation, the custom-music feature described in the README plays
MP3/WAV/Ogg/FLAC files directly and keeps the original sound data.

Converted audio is lower quality than the source: it is mono, signed 8-bit and at the QSound chip's
rate. The original pack keeps the arcade data and its native sample loops. Each `pack.ini` records
the exact lengths the player uses.
