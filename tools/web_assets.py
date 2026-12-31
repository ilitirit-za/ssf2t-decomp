#!/usr/bin/env python3
"""web_assets.py: the browser build's data folder, trimmed to what its series draws and plays.

From the extracted data folder (ssf2t_extract's: program.bin, fetch.bin, sound.bin, graphics.bin, samples.bin,
qsound.bin, assets.txt) and the marks of ssf2t_web_usage (tools/web_usage.cpp: the bytes of the graphics and the
samples its series read), a folder like it whose graphics.bin and samples.bin keep only the bytes marked, the rest
zeros: the same files at the same sizes, so the game finds everything where it was, and the zeros pack to nothing.
Only the renderer and the QSound chip read those two, never the game's program, so the game runs the same on them
(a replay's hashes match), and a byte left out that was wanted is a tile drawn blank or a sound silent, no more.

Kept as well: the two fonts the page draws its own text in (ports/web/letters.js: the text layer's 8x8 and the name
entry's 16x16), and a sound's bytes between two runs kept when the gap is small (the ends of one sample and the next).
The program, its fetch view and the sound board's programs are copied whole. assets.txt gets the new files' CRCs.
The stage pack (--pack) is copied in as stage_poc.bin, where the game looks for it.

The folder holds the game's data: it is not to be committed. Point the web build at it:
  cmake build-wasm -DSSF2T_WEB_ASSETS_DIR=FOLDER

Usage: python3 tools/web_assets.py --assets FOLDER --out FOLDER [--pack stage_poc.bin] USAGE.bin...
Needs NumPy.
"""

import argparse
import gzip
import os
import shutil
import sys
import zlib

import numpy as np

GRAPHICS_SIZE = 16 * 1024 * 1024
SAMPLES_SIZE = 4 * 1024 * 1024
MAGIC = b"USAGE1"
WHOLE = ["program.bin", "fetch.bin", "sound.bin", "qsound.bin"]
SAMPLE_GAP = 64       # bytes between two kept runs of the samples kept too


def marks(paths):
    graphics = np.zeros(GRAPHICS_SIZE // 8, dtype=np.uint8)
    samples = np.zeros(SAMPLES_SIZE // 8, dtype=np.uint8)
    for path in paths:
        data = open(path, "rb").read()
        if not data.startswith(MAGIC) or len(data) != len(MAGIC) + graphics.size + samples.size:
            sys.exit("%s: not ssf2t_web_usage's marks" % path)
        graphics |= np.frombuffer(data, np.uint8, graphics.size, len(MAGIC))
        samples |= np.frombuffer(data, np.uint8, samples.size, len(MAGIC) + graphics.size)
    return (np.unpackbits(graphics, bitorder="little").astype(bool),
            np.unpackbits(samples, bitorder="little").astype(bool))


def keep_fonts(graphics):
    """the page's two fonts (main.cpp's web_font): 8x8 tiles 0x20000 + 20h-7Fh, 64 bytes each; 16x16 0x8080 +
    20h-7Fh, 128 bytes each"""
    for char in range(0x20, 0x80):
        at = (0x20000 + char) * 64
        graphics[at:at + 64] = True
        at = (0x8080 + char) * 128
        graphics[at:at + 128] = True


def close_gaps(kept, gap):
    """runs of kept bytes less than 'gap' apart joined"""
    at = np.flatnonzero(kept)
    for left, right in zip(at[:-1], at[1:]):
        if 1 < right - left <= gap:
            kept[left + 1:right] = True


def crc(data):
    return zlib.crc32(data) & 0xFFFFFFFF


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--assets", required=True, help="the extracted data folder (ssf2t_extract's)")
    ap.add_argument("--out", required=True, help="the trimmed folder to write (not in the repository)")
    ap.add_argument("--pack", help="the stage pack to put in it as stage_poc.bin")
    ap.add_argument("usage", nargs="+", help="ssf2t_web_usage's marks")
    args = ap.parse_args()

    graphics_kept, samples_kept = marks(args.usage)
    keep_fonts(graphics_kept)
    close_gaps(samples_kept, SAMPLE_GAP)

    os.makedirs(args.out, exist_ok=True)
    listed = []
    for name in WHOLE:
        shutil.copyfile(os.path.join(args.assets, name), os.path.join(args.out, name))
    for name, kept, size in (("graphics.bin", graphics_kept, GRAPHICS_SIZE), ("samples.bin", samples_kept, SAMPLES_SIZE)):
        data = np.fromfile(os.path.join(args.assets, name), dtype=np.uint8)
        if data.size != size:
            sys.exit("%s: %d bytes, not %d" % (name, data.size, size))
        trimmed = np.where(kept, data, 0).astype(np.uint8).tobytes()
        with open(os.path.join(args.out, name), "wb") as f:
            f.write(trimmed)
        print("%-12s kept %8d of %8d bytes (%4.1f%%), %7d gzipped (the whole: %7d)" % (
            name, kept.sum(), size, 100.0 * kept.mean(), len(gzip.compress(trimmed, 6)),
            len(gzip.compress(data.tobytes(), 6))))
    # assets.txt, as game_assets_write has it (assets.cpp): the files in the original's order, their sizes and CRCs
    order = [line.split()[0] for line in open(os.path.join(args.assets, "assets.txt"))
             if line.strip() and not line.startswith("#") and not line.startswith("version")]
    lines = ["# ssf2t assets (game/assets.h): FILE SIZE CRC32, trimmed for the browser build (tools/web_assets.py)",
             "version 1"]
    for name in order:
        data = open(os.path.join(args.out, name), "rb").read()
        lines.append("%s %d %08X" % (name, len(data), crc(data)))
    with open(os.path.join(args.out, "assets.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    if args.pack:
        shutil.copyfile(args.pack, os.path.join(args.out, "stage_poc.bin"))
    total = sum(len(gzip.compress(open(os.path.join(args.out, n), "rb").read(), 6)) for n in order)
    print("the folder's data gzipped: %d bytes; written to %s" % (total, args.out))


if __name__ == "__main__":
    main()
