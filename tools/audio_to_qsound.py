#!/usr/bin/env python3
"""
audio_to_qsound.py - make a QSound song pack for Super Street Fighter II Turbo's Z80 sound ROM.

The output is a small directory, not a game-format codec:

  sequence.bin      the music header and its one track for the game's sound driver
  instruments.bin   N 8-byte instrument descriptors (event 08)
  descriptors.bin   N 8-byte sample descriptors
  samples.bin       N consecutive 8-bit signed PCM chunks
  lengths.bin       optional per-chunk sample counts (used with partial chunks)
  pack.ini          where they go (song ID, sound-ROM offset, bases, chunk size, loop info)

There are two ways to make a loop. With --loop-start and --loop-end the audio before the start is
an intro played once and that region is the loop; this is for sources such as extended versions
that already repeat. Without them, the source's beginning is an intro and the rest is a loop whose
tail is crossfaded into its head. In both cases the audio is folded to mono and stored at the
QSound chip's own 8-bit/sample rate. Chunks use 64 track updates, with a partial chunk and its own
tempo when a region is not a whole number of chunks.

Needs Python 3, numpy, scipy and ffmpeg on PATH.
"""
import argparse
import math
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

import numpy as np
from scipy import signal

# The QSound chip's native rate: 8 MHz / (1664 / 5)
QSOUND_RATE = 8_000_000 * 5 / 1664
# The tracker runs a track every fourth 250 Hz sound tick. One track update is 384.615 QSound
# samples (5000 / 13). 64 updates are exactly 24,615.384..., so 24,615 stored samples is the
# closest integer and a chunk always lasts 64 track updates. The 64-update duration comes from
# 0x8000 / 0x0200, using the 0x80 entry of the normal note-length table.
CHUNK_TICKS = 64
CHUNK_SAMPLES = round(CHUNK_TICKS * 5000 / 13)
# The intro plays the first 53 track updates of the source once. With the 0x80 note length and
# 0x8000 wait, tempo 0x026c makes that 53 updates; the loop's tempo is the 0x0200 that makes 64.
INTRO_TICKS = 53
INTRO_TEMPO = 0x026C
LOOP_TEMPO = 0x0200
INTRO_SAMPLES = round(INTRO_TICKS * 5000 / 13)
SAMPLE_KEY = 0x3B
INSTRUMENT_BASE = 0
SAMPLE_BASE = 0
MAX_SAMPLES = 255
MAX_INSTRUMENTS = 128
MAX_SAMPLE_BANK = 64
SAMPLE_HALF = 0x8000

# Where the game sound image keeps what the sound driver reads.
Z80_SOUND_TABLE = 0x9006       # Z80 address of the 4-byte sound-id records
Z80_INSTRUMENT_TABLE = 0x7000  # Z80 address of the 8-byte instrument records
Z80_SAMPLE_TABLE = 0x8000      # Z80 address of the 8-byte sample descriptors


def die(message):
    print(f"audio_to_qsound: {message}", file=sys.stderr)
    raise SystemExit(1)


def read_zip_member(archive, name):
    with zipfile.ZipFile(archive) as zf:
        try:
            return zf.read(name)
        except KeyError:
            # MAME sets sometimes put files in a subdirectory.
            matches = [n for n in zf.namelist() if n.rsplit("/", 1)[-1] == name]
            if not matches:
                die(f"{archive}: no {name} in the archive")
            return zf.read(matches[0])


def load_sound(args):
    """The game_sound region (program + banked music/SFX data) as the driver sees it."""
    if args.assets:
        path = Path(args.assets) / "sound.bin"
        if not path.is_file():
            die(f"no {path} (run ssf2t_extract ROMSET DIR first, or use --rom)")
        sound = bytearray(path.read_bytes())
    else:
        src = Path(args.rom)
        if src.is_dir():
            s01 = (src / "sfx.01").read_bytes()
            s02 = (src / "sfx.02").read_bytes()
        elif src.is_file():
            s01 = read_zip_member(src, "sfx.01")
            s02 = read_zip_member(src, "sfx.02")
        else:
            die(f"no such ROM source: {src}")
        if len(s01) != 0x20000 or len(s02) != 0x20000:
            die("sfx.01/sfx.02 are not the SSF2T sound ROMs (20000 bytes each)")
        sound = bytearray(0x50000)
        sound[0x00000:0x08000] = s01[:0x8000]
        sound[0x10000:0x28000] = s01[0x8000:]
        sound[0x28000:0x48000] = s02
    if len(sound) < 0x50000:
        die(f"the sound image is {len(sound)} bytes; expected at least 327680")
    return sound


def zread_bank0(sound, address):
    """A byte of the Z80's banked ROM window with bank 0 selected."""
    return sound[0x10000 + (address - 0x8000)]


def target_header(sound, song_id):
    """game_sound offset of the music header the driver will read for this sound ID."""
    count = (zread_bank0(sound, 0x9000) << 8) | zread_bank0(sound, 0x9001)
    if count == 0:
        die("the sound ROM says it has no sound IDs")
    index = song_id % count
    entry = Z80_SOUND_TABLE + index * 4
    page = zread_bank0(sound, entry)
    offset = (zread_bank0(sound, entry + 1) << 8) | zread_bank0(sound, entry + 2)
    position = 0x10000 + page * 0x10000 + offset - 0x8000
    if position < 0x10000 or position + 0x40 > len(sound):
        die(f"the sound table's entry for ID {song_id} points past the sound ROM")
    if zread_bank0(sound, entry) == 0 and zread_bank0(sound, entry + 1) == 0 and zread_bank0(sound, entry + 2) == 0:
        die(f"sound ID {song_id} has no header")
    return position, count


def next_header_after(sound, position, count):
    """The nearest other header, to keep the new song inside the space the old one had."""
    other = None
    for index in range(count):
        entry = Z80_SOUND_TABLE + index * 4
        page = zread_bank0(sound, entry)
        offset = (zread_bank0(sound, entry + 1) << 8) | zread_bank0(sound, entry + 2)
        if page == 0 and offset == 0:
            continue
        at = 0x10000 + page * 0x10000 + offset - 0x8000
        if at > position and (other is None or at < other):
            other = at
    return other


def decode_audio(path, limit=None):
    try:
        command = ["ffmpeg", "-v", "error", "-i", str(path)]
        if limit is not None:
            command += ["-t", f"{limit:.6f}"]
        command += ["-ac", "1", "-ar", "44100", "-f", "f32le", "-"]
        run = subprocess.run(command, capture_output=True)
    except FileNotFoundError:
        die("ffmpeg is not installed or not on PATH")
    if run.returncode != 0:
        die(f"ffmpeg could not decode {path}: {run.stderr.decode(errors='replace').strip()}")
    samples = np.frombuffer(run.stdout, dtype=np.float32).astype(np.float64)
    if samples.size == 0:
        die(f"ffmpeg decoded no samples from {path}")
    return samples


def build_audio(source):
    """The intro sample, the crossfaded loop and the chunk records for the driver."""
    resampled = signal.resample_poly(source, 3125, 5733)
    total = len(resampled)
    if total < INTRO_SAMPLES + CHUNK_SAMPLES:
        die("the input is shorter than the intro plus one loop chunk")
    loop_chunks = (total - INTRO_SAMPLES) // CHUNK_SAMPLES
    if loop_chunks < 1:
        die("the input has no loop chunk after its intro")
    total_records = loop_chunks + 1
    if total_records > MAX_INSTRUMENTS:
        die(f"the input needs {total_records} chunks; this pack format holds {MAX_INSTRUMENTS}")
    if total_records > MAX_SAMPLES:
        die(f"the input needs {total_records} samples; the sample table holds {MAX_SAMPLES}")
    effective_total = INTRO_SAMPLES + loop_chunks * CHUNK_SAMPLES
    dropped = total - effective_total
    audio = resampled[:effective_total]

    loop_samples = loop_chunks * CHUNK_SAMPLES
    loop = np.empty(loop_samples, dtype=np.float64)
    main = loop_samples - INTRO_SAMPLES
    loop[:main] = audio[INTRO_SAMPLES:INTRO_SAMPLES + main]
    u = np.arange(INTRO_SAMPLES, dtype=np.float64)
    if INTRO_SAMPLES > 1:
        angle = 0.5 * np.pi * u / (INTRO_SAMPLES - 1)
        weight_in = np.sin(angle)
        weight_out = np.cos(angle)
    else:
        weight_in = np.ones(INTRO_SAMPLES)
        weight_out = np.zeros(INTRO_SAMPLES)
    # The loop starts at audio[INTRO_SAMPLES]; its end is the source tail fading into the intro's
    # head, and the next sample after that fade is audio[INTRO_SAMPLES] again.
    loop[main:] = (audio[loop_samples:effective_total] * weight_out
                   + audio[:INTRO_SAMPLES] * weight_in)
    intro = audio[:INTRO_SAMPLES]

    peak = max(float(np.max(np.abs(intro))), float(np.max(np.abs(loop))))
    if not np.isfinite(peak) or peak == 0:
        die("the decoded audio is silent")
    # QSound voices take signed 8-bit samples. Keep a little headroom for the chip's filter.
    gain = 0.95 / peak
    intro_q = np.clip(np.rint(intro * gain * 127.0), -128, 127).astype(np.int8)
    loop_q = np.clip(np.rint(loop * gain * 127.0), -128, 127).astype(np.int8)
    records = np.zeros((total_records, CHUNK_SAMPLES), dtype=np.int8)
    records[0, :INTRO_SAMPLES] = intro_q
    records[1:, :] = loop_q.reshape(loop_chunks, CHUNK_SAMPLES)
    return records, loop_chunks, len(resampled), dropped, gain, peak


def build_sequence(loop_chunks):
    """The 33-byte music header and its single track's sequence."""
    header = bytearray(33)
    header[0] = 0x00                    # a music header
    header[1:3] = (0x21).to_bytes(2, "big")  # track 0 begins right after the header
    track = bytearray()
    track += bytes([0x05, (INTRO_TEMPO >> 8) & 0xFF, INTRO_TEMPO & 0xFF])
    track += bytes([0x06, 0x00])        # gate ratio 0: do not release the note
    track += bytes([0x07, 0x7F])        # track volume index (the loudest in the 0..127 range)
    track += bytes([0x09, 0x04])        # flags low 3 bits: octave table index 4 (+0x30)
    track += bytes([0x00])              # flags ^= 0x20: note lengths come from table 0xD04
    track += bytes([0x08, 0x00, 0xEC])  # instrument 0 (the intro sample), note 0xEC
    track += bytes([0x05, (LOOP_TEMPO >> 8) & 0xFF, LOOP_TEMPO & 0xFF])
    first_loop_instrument = len(track)
    for index in range(loop_chunks):
        track += bytes([0x08, (index + 1) & 0xFF, 0xEC])
        # 0x08 selects an instrument; 0xEC is note 12 with length table entry 0x80 (high 3 bits 7).
        # With sample key 0x3B and the flags set above the note's voice rate works out to 0x1000.
    # Jump back to the first loop instrument event, not to the intro: after this jump's operands.
    back = first_loop_instrument - (len(track) + 3)
    if not -32768 <= back < 0:
        die("song is too long for its loop jump")
    track += bytes([0x16, (back >> 8) & 0xFF, back & 0xFF])
    return bytes(header) + bytes(track)


def build_instruments(chunks):
    out = bytearray()
    for index in range(chunks):
        # sample ID (little endian), instrument key 0, then the envelope bytes:
        # 0x3F makes the attack start at full scale, 0x00 at +1 makes the decay step 0, and
        # sustain index 0 (level 0) leaves the decay phase holding 0xFFFF. Envelope stays flat.
        out += struct.pack("<H", index) + bytes([0x00, 0x3F, 0x00, 0x00, 0x00, 0x00])
    return bytes(out)


def build_descriptors(total_records, intro_samples):
    out = bytearray()
    for index in range(total_records):
        bank = index // 2
        start = SAMPLE_HALF if index % 2 else 0
        length = intro_samples if index == 0 else CHUNK_SAMPLES
        end = start + length
        if bank >= MAX_SAMPLE_BANK or end > 0x10000:
            die("the sample chunks do not fit their QSound sample banks")
        # bank, start, loop start, end, key. The driver writes end-loopStart as the voice's
        # loop length; ending at the same address shortens it to zero. The next note retriggers.
        out += bytes([bank]) + struct.pack("<HHH", start, end, end) + bytes([SAMPLE_KEY])
    return bytes(out)


def region_chunk_durations(updates):
    """Split a stretch of track updates into chunks of 64 updates plus one remainder."""
    full, remainder = divmod(updates, CHUNK_TICKS)
    return [CHUNK_TICKS] * full + ([remainder] if remainder else [])


def cumulative_lengths(durations):
    """Integer sample lengths whose running total follows durations exactly, within half a sample."""
    lengths = []
    exact = 0.0
    previous = 0
    for duration in durations:
        exact += duration * 5000 / 13
        now = int(round(exact))
        lengths.append(now - previous)
        previous = now
    return lengths


def tempo_for_updates(updates):
    """A tempo at which the 0x80 note length lasts exactly this many track updates."""
    if not 1 <= updates <= CHUNK_TICKS:
        die(f"no tempo for {updates} track updates")
    low = max(1, 32768 // updates - 2)
    high = 32768 // max(1, updates - 1) + 4
    for tempo in range(low, high + 1):
        if (32768 + tempo - 1) // tempo == updates:
            return tempo
    die(f"no tempo for {updates} track updates")


def build_region_sequence(intro_durations, loop_durations):
    """A header and one track: intro chunks played once, then the loop chunks, jumped back to."""
    header = bytearray(33)
    header[0] = 0x00
    header[1:3] = (0x21).to_bytes(2, "big")
    track = bytearray()
    track += bytes([0x06, 0x00])        # gate ratio 0: do not release the notes
    track += bytes([0x07, 0x7F])        # track volume index
    track += bytes([0x09, 0x04])        # flags low 3 bits: octave table index 4
    track += bytes([0x00])              # flags ^= 0x20: note lengths come from table 0xD04
    index = 0
    for duration in intro_durations:
        tempo = tempo_for_updates(duration)
        track += bytes([0x05, (tempo >> 8) & 0xFF, tempo & 0xFF])
        track += bytes([0x08, index & 0xFF, 0xEC])
        index += 1
    first_loop = len(track)
    for duration in loop_durations:
        tempo = tempo_for_updates(duration)
        track += bytes([0x05, (tempo >> 8) & 0xFF, tempo & 0xFF])
        track += bytes([0x08, index & 0xFF, 0xEC])
        index += 1
    back = first_loop - (len(track) + 3)
    if not -32768 <= back < 0:
        die("song is too long for its loop jump")
    track += bytes([0x16, (back >> 8) & 0xFF, back & 0xFF])
    return bytes(header) + bytes(track)


def build_region_descriptors(lengths):
    out = bytearray()
    for index, length in enumerate(lengths):
        bank = index // 2
        start = SAMPLE_HALF if index % 2 else 0
        end = start + length
        if bank >= MAX_SAMPLE_BANK or end > 0x10000 or length > 0x7FFF:
            die("the sample chunks do not fit their QSound sample banks")
        out += bytes([bank]) + struct.pack("<HHH", start, end, end) + bytes([SAMPLE_KEY])
    return bytes(out)


def build_region_audio(resampled, intro_durations, loop_durations):
    intro_lengths = cumulative_lengths(intro_durations)
    loop_lengths = cumulative_lengths(loop_durations)
    intro_total = sum(intro_lengths)
    loop_total = sum(loop_lengths)
    needed = intro_total + loop_total
    if len(resampled) < needed:
        die(f"the source is too short for the requested intro and loop ({len(resampled)} < {needed} samples)")
    intro_audio = resampled[:intro_total]
    loop_audio = resampled[intro_total:needed]
    peak = max(float(np.max(np.abs(intro_audio))) if len(intro_audio) else 0.0,
               float(np.max(np.abs(loop_audio))))
    if not np.isfinite(peak) or peak == 0:
        die("the decoded audio is silent")
    gain = 0.95 / peak
    intro_q = np.clip(np.rint(intro_audio * gain * 127.0), -128, 127).astype(np.int8)
    loop_q = np.clip(np.rint(loop_audio * gain * 127.0), -128, 127).astype(np.int8)
    lengths = intro_lengths + loop_lengths
    stride = max(lengths)
    records = np.zeros((len(lengths), stride), dtype=np.int8)
    record = 0
    at = 0
    for length in intro_lengths:
        records[record, :length] = intro_q[at:at + length]
        at += length
        record += 1
    at = 0
    for length in loop_lengths:
        records[record, :length] = loop_q[at:at + length]
        at += length
        record += 1
    return records, intro_lengths, loop_lengths, gain, peak


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("input", help="audio file ffmpeg can read (m4a, mp3, flac, ...)")
    src = parser.add_mutually_exclusive_group(required=True)
    src.add_argument("--assets", help="a game assets folder containing sound.bin")
    src.add_argument("--rom", help="an extracted ssf2t ROM folder, or its .zip")
    parser.add_argument("--out", required=True, help="directory to write the song pack into")
    parser.add_argument("--song-id", type=int, default=1, help="sound ID to replace (default: 1)")
    parser.add_argument("--title", default=None, help="title recorded in pack.ini")
    parser.add_argument("--loop-start", type=float, default=None,
                        help="seconds where the intro ends and the loop starts (region mode)")
    parser.add_argument("--loop-end", type=float, default=None,
                        help="seconds where the loop repeats back to loop-start (region mode)")
    args = parser.parse_args()

    source_path = Path(args.input)
    if not source_path.is_file():
        die(f"no such input file: {source_path}")
    title = args.title if args.title is not None else source_path.stem

    sound = load_sound(args)
    header, count = target_header(sound, args.song_id)
    if not 0 < args.song_id < count:
        die(f"sound ID {args.song_id} is outside the ROM's 0..{count - 1} range")
    after = next_header_after(sound, header, count)
    if (args.loop_start is None) != (args.loop_end is None):
        die("--loop-start and --loop-end must be given together")
    if args.loop_start is not None:
        if args.loop_start < 0 or args.loop_end <= args.loop_start:
            die("--loop-start must be before --loop-end")
        intro_updates = int(round(args.loop_start * 62.5))
        loop_updates = int(round((args.loop_end - args.loop_start) * 62.5))
        if intro_updates < 0 or loop_updates <= 0:
            die("the loop region is too short")
        intro_durations = region_chunk_durations(intro_updates)
        loop_durations = region_chunk_durations(loop_updates)
        total_records = len(intro_durations) + len(loop_durations)
        if total_records > MAX_INSTRUMENTS:
            die(f"the region needs {total_records} chunks; the instrument table holds {MAX_INSTRUMENTS}")
        if total_records > MAX_SAMPLES:
            die(f"the region needs {total_records} samples; the sample table holds {MAX_SAMPLES}")
        source = decode_audio(source_path, args.loop_end + 2.0)
        resampled = signal.resample_poly(source, 3125, 5733)
        records, intro_lengths, loop_lengths, gain, peak = build_region_audio(
            resampled, intro_durations, loop_durations)
        sequence = build_region_sequence(intro_durations, loop_durations)
        if after is not None and header + len(sequence) > after:
            die(f"the new song ({len(sequence)} bytes) does not fit before the next header at 0x{after:x}")
        if header + len(sequence) > len(sound):
            die("the new song does not fit the sound ROM")
        instruments = build_instruments(total_records)
        descriptors = build_region_descriptors(intro_lengths + loop_lengths)
        if SAMPLE_BASE + total_records > MAX_SAMPLES:
            die("the pack would run past the sample descriptor table")
        if INSTRUMENT_BASE + total_records > MAX_INSTRUMENTS:
            die("the pack would run past the instrument table")
        out = Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        (out / "sequence.bin").write_bytes(sequence)
        (out / "instruments.bin").write_bytes(instruments)
        (out / "descriptors.bin").write_bytes(descriptors)
        (out / "samples.bin").write_bytes(records.tobytes())
        (out / "lengths.bin").write_bytes(b"".join(struct.pack("<I", length)
                                                   for length in intro_lengths + loop_lengths))
        intro_seconds = intro_updates / 62.5
        loop_seconds = loop_updates / 62.5
        lines = [
            f"title={title}",
            f"source={source_path.name}",
            f"sound_id={args.song_id}",
            f"sequence_linear={header}",
            f"instrument_base={INSTRUMENT_BASE}",
            f"sample_base={SAMPLE_BASE}",
            f"chunk_count={total_records}",
            f"chunk_samples={records.shape[1]}",
            f"chunk_ticks={CHUNK_TICKS}",
            f"record_lengths=lengths.bin",
            f"intro_chunks={len(intro_durations)}",
            f"intro_seconds={intro_seconds:.6f}",
            f"loop_chunks={len(loop_durations)}",
            f"loop_seconds={loop_seconds:.6f}",
            f"loop_start={intro_seconds:.6f}",
            f"loop_end={intro_seconds + loop_seconds:.6f}",
            f"sample_rate={QSOUND_RATE:.6f}",
        ]
        (out / "pack.ini").write_text("\n".join(lines) + "\n")
        print(f"source: {source_path} (region ends at {args.loop_end:.3f} s)")
        print(f"sound ID {args.song_id}: header in the sound ROM at 0x{header:x}, sequence {len(sequence)} bytes")
        print(f"intro: {intro_seconds:.3f} s ({len(intro_durations)} records); "
              f"then loop {loop_seconds:.3f} s ({len(loop_durations)} records), "
              f"returning to {intro_seconds:.3f} s at {intro_seconds + loop_seconds:.3f} s")
        print(f"samples: {records.shape[0] * records.shape[1]} bytes (strides), "
              f"gain {gain:.4f}; real sample bytes {sum(intro_lengths) + sum(loop_lengths)}")
        print(f"wrote: {out}")
        return

    source = decode_audio(source_path)
    chunks, loop_chunks, source_samples, dropped, gain, peak = build_audio(source)
    total_records = len(chunks)
    sequence = build_sequence(loop_chunks)
    if after is not None and header + len(sequence) > after:
        die(f"the new song ({len(sequence)} bytes) does not fit before the next header at 0x{after:x}")
    if header + len(sequence) > len(sound):
        die("the new song does not fit the sound ROM")

    instruments = build_instruments(total_records)
    descriptors = build_descriptors(total_records, INTRO_SAMPLES)
    sample_count = total_records
    if SAMPLE_BASE + sample_count > MAX_SAMPLES:
        die("the pack would run past the sample descriptor table")
    if INSTRUMENT_BASE + sample_count > MAX_INSTRUMENTS:
        die("the pack would run past the instrument table")

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "sequence.bin").write_bytes(sequence)
    (out / "instruments.bin").write_bytes(instruments)
    (out / "descriptors.bin").write_bytes(descriptors)
    (out / "samples.bin").write_bytes(chunks.tobytes())

    loop_seconds = loop_chunks * CHUNK_TICKS / 62.5
    intro_seconds = INTRO_TICKS / 62.5
    lines = [
        f"title={title}",
        f"source={source_path.name}",
        f"sound_id={args.song_id}",
        f"sequence_linear={header}",
        f"instrument_base={INSTRUMENT_BASE}",
        f"sample_base={SAMPLE_BASE}",
        f"chunk_count={total_records}",
        f"chunk_samples={CHUNK_SAMPLES}",
        f"chunk_ticks={CHUNK_TICKS}",
        f"intro_chunks=1",
        f"intro_samples={INTRO_SAMPLES}",
        f"intro_ticks={INTRO_TICKS}",
        f"intro_seconds={intro_seconds:.6f}",
        f"loop_chunks={loop_chunks}",
        f"loop_seconds={loop_seconds:.6f}",
        f"crossfade_seconds={INTRO_SAMPLES / QSOUND_RATE:.6f}",
        f"sample_rate={QSOUND_RATE:.6f}",
    ]
    (out / "pack.ini").write_text("\n".join(lines) + "\n")

    print(f"source: {source_path} ({source_samples / QSOUND_RATE:.3f} s at QSound's rate; {dropped} samples trimmed)")
    print(f"sound ID {args.song_id}: header in the sound ROM at 0x{header:x}, sequence {len(sequence)} bytes")
    print(f"intro: {intro_seconds:.3f} s ({INTRO_SAMPLES} samples); then loop {loop_seconds:.3f} s, {loop_chunks} chunks x {CHUNK_SAMPLES} samples")
    print(f"samples: {total_records * CHUNK_SAMPLES} bytes of signed 8-bit mono at {QSOUND_RATE:.3f} Hz (gain {gain:.4f})")
    print(f"wrote: {out}")


if __name__ == "__main__":
    main()
