#!/usr/bin/env python3
"""stage_poc_render.py: renders a stage pack (tools/stage_poc.py) the way the CPS2 board draws it.

Writes a PNG of one screen of the pack's main plane (scroll 2, 16x16 tiles, the layer its picture is on)
from its map window, its tile overlay (4bpp CPS2 planar, as runtime/src/video.cpp unpacks it) and its palette
rows, at a camera place: the main plane's x scroll is the screen's x less 0x100 and its y scroll 0x300 less the
screen's y, as the fight publishes them for the pack's stage. The animated parts are drawn at their first frame
when --frame-0 is given. It checks the converter against what the game draws without running the game:

  python3 tools/stage_poc_render.py [--pack assets/stage_poc.bin] [--out /tmp/stage_poc.png]
                                    [--screen-x 0x1C0] [--screen-y 0] [--frame-0]
"""

import argparse
import struct

from PIL import Image

SCREEN_W, SCREEN_H = 384, 224
VISIBLE_X, VISIBLE_Y = 64, 16           # (video.cpp's visible area: the map from the scroll plus these)
PAGE_MAIN = 0x400                       # the main plane's colours: palette entries 0x400 on
MAIN_BLIT_BASE = 0x2000                 # what the tile animations' blits add to a code
SECTIONS = 9


def be16(b, o):
    return struct.unpack(">H", b[o:o + 2])[0]


def be32(b, o):
    return struct.unpack(">I", b[o:o + 4])[0]


class Pack:
    def __init__(self, path):
        self.bytes = open(path, "rb").read()
        b = self.bytes
        assert b[:4] == b"SPK1", "not a stage pack"
        self.stage, self.music = be16(b, 4), be16(b, 6)
        table = len(b) - (SECTIONS * 8 + 3 * 4)
        self.section = [(be32(b, table + i * 8), be32(b, table + i * 8 + 4)) for i in range(SECTIONS)]
        self.gfx_base = [be32(b, table + SECTIONS * 8 + i * 4) for i in range(3)]

    def data(self, which):
        at, size = self.section[which]
        return self.bytes[at:at + size]

    def colours(self):
        """{palette entry: (r, g, b)} of the main page's rows the pack writes (its last ones), as
        cps1_build_palette makes them"""
        rows = self.data(1)
        first = PAGE_MAIN + (0x400 - len(rows)) // 2
        out = {}
        for i in range(0, len(rows), 2):
            word = be16(rows, i)
            bright = 0x0F + ((word >> 12) << 1)
            out[first + i // 2] = tuple(((word >> s) & 0xF) * 0x11 * bright // 0x2D for s in (8, 4, 0))
        return out

    def tile(self, code):
        """The 16x16 tile's pens, from the pack's overlay (None: a code it does not have)"""
        overlay = self.data(6)
        at = (0x10000 + code) * 128 - self.gfx_base[1]
        if not 0 <= at < len(overlay):
            return None
        pens = []
        for y in range(16):
            line = []
            for x in range(16):
                bit = y * 64 + (x % 8) + (x // 8) * 32
                pen = 0
                for plane in range(4):
                    b = bit + 24 - 8 * plane
                    if overlay[at + b // 8] & (0x80 >> (b % 8)):
                        pen |= 8 >> plane
                line.append(pen)
            pens.append(line)
        return pens


def window_index(column, row):
    return (row & 0x0F) + ((column & 0x3F) << 4) + ((row & 0x30) << 6)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pack", default="assets/stage_poc.bin")
    ap.add_argument("--out", default="/tmp/stage_poc.png")
    ap.add_argument("--screen-x", type=lambda v: int(v, 0), default=0x1C0)
    ap.add_argument("--screen-y", type=lambda v: int(v, 0), default=0)
    ap.add_argument("--frame-0", action="store_true")
    args = ap.parse_args()
    pack = Pack(args.pack)
    raw = pack.data(3)
    window = [(be16(raw, i), be16(raw, i + 2)) for i in range(0, len(raw), 4)]

    if args.frame_0:
        # each anim object's first frame over the window, where its blit puts it (tile_slice_main)
        anim = pack.data(8)
        for k in range(be16(anim, 0) + 1):
            entry = anim[2 + 12 * k: 14 + 12 * k]
            table, pos_x, pos_y = be16(entry, 6), be16(entry, 8), be16(entry, 10)
            column, row = (pos_x >> 4) & 0x3F, ((~pos_y & 0xFFFF) >> 4) & 0x3F
            first = table + struct.unpack(">h", anim[table:table + 2])[0]
            tiles = be32(anim, first + 4) - 0x380000
            columns, rows = be16(anim, tiles), be16(anim, tiles + 2)
            at = tiles + 6
            for c in range(columns):
                for r in range(rows):
                    window[window_index(column + c, row + r)] = (be16(anim, at) + MAIN_BLIT_BASE, be16(anim, at + 2))
                    at += 4

    colours = pack.colours()
    scroll_x = (args.screen_x - 0x100) & 0x3FF
    scroll_y = (0x300 - args.screen_y) & 0x3FF
    image = Image.new("RGB", (SCREEN_W, SCREEN_H), (255, 0, 255))
    px = image.load()
    tiles = {}
    for y in range(SCREEN_H):
        map_y = (y + VISIBLE_Y + scroll_y) & 0x3FF
        for x in range(SCREEN_W):
            map_x = (x + VISIBLE_X + scroll_x) & 0x3FF
            code, attr = window[window_index(map_x // 16, map_y // 16)]
            if code not in tiles:
                tiles[code] = pack.tile(code)
            pens = tiles[code]
            if pens is None:
                continue
            tx, ty = map_x % 16, map_y % 16
            if attr & 0x20:
                tx = 15 - tx
            if attr & 0x40:
                ty = 15 - ty
            pen = pens[ty][tx]
            if pen != 15:
                px[x, y] = colours.get((PAGE_MAIN // 16 + (attr & 0x1F)) * 16 + pen, (255, 0, 255))
    image.save(args.out)
    print("wrote %s (stage %02x, music %04x)" % (args.out, pack.stage, pack.music))


if __name__ == "__main__":
    main()
