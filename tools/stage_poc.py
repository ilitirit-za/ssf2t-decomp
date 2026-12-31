#!/usr/bin/env python3
"""stage_poc.py: the stage PoC's converter.

Reads a stage mock (an animated GIF, stage-poc.gif) and writes the stage pack the game's stage pack
loader (src/system/stage_pack.cpp) reads, loaded as stage 0x1F (runtime/include/game/stage_pack.h).

The picture is made 768 pixels wide, the width the fight's camera covers (the main camera's x from 0x100
to 0x280 with the screen 384 wide; --fit says how), and 224 of its rows are what the fight shows (its
bottom ones, or from --view-top); the rows above them go above in the map. In a fight the game's layers are, back to front, layer A (scroll 1, 8x8 tiles), the
main plane (scroll 2, 16x16) and layer B (scroll 3, 32x32, each stage's foreground), and the fighters draw
over all three. The pack puts the whole picture on the main plane and leaves A and B blank:

  - the main plane's tiles (4bpp CPS2 planar) as an overlay for graphics.bin, from tile code 0x2001 on:
    the original stages' main plane tiles (0x2000 is the blank tile they share and stays), which no
    stage shows while the pack's is on; the loader puts the bytes back when another stage loads;
  - the main plane's palette rows 4-31 (gfx RAM 0x900880-0x900BFF; rows 0-3 are left to the reference
    stage's page: the round's intro and some of the fighters' effects write them), fitted to the tiles:
    each tile takes the row of 15 colours that draws it best;
  - the three map windows, 64x64 entries each, written whole at the stage's load (the game's column
    uploads are gated off for it): the main plane's from the picture, A and B all their blank tiles;
  - the picture's animated parts (found from the GIF's frames) as stage objects of type 0xFE
    (src/objects/stage/pack_anim.cpp): tile animations blitted into the main plane, their records and
    tile lists and the stage's object list in the 68000 program's free space (0x380000);
  - the per-stage table rows (camera, bounds, plane follow, layer control, graphics word), Guile's
    (stage 3, the reference stage for the rows the pack does not carry), and the music: Cammy's.

Usage: python3 tools/stage_poc.py [--gif stage-poc.gif] [--out assets/stage_poc.bin] [--crop X,Y,W,H]
                                  [--fit width|squash|shrink] [--pad mirror|edge] [--view-top ROW]

  --crop      cuts a region of the GIF (in its own pixels) before anything else
  --fit       width (default): scaled to 768 wide, its height following, the screen showing 224 of its rows;
              squash: scaled to 768x224 exactly (the proportions not kept);
              shrink: scaled whole into 768x224, the sides filled by --pad (mirror, the default, or edge)
  --view-top  the scaled picture's row at the screen's top (default: the screen at the picture's bottom);
              the rows above it show only as the camera rises on jumps, the rows below it never
Needs Pillow and NumPy.
"""

import argparse
import json
import struct
import sys

try:
    import numpy as np
    from PIL import Image
except ImportError:
    sys.exit("Pillow and NumPy are required")

# --- the fight's layout, as measured on Guile's stage with its rows (src/system/scroll.cpp, frame_video.cpp) ---
# Every layer's x scroll is the screen's x less 0x100 (0 to 0x180) with the pack's flat rows, and the board
# draws the map from (scroll + 64, scroll + 16) (runtime/src/video.cpp's visible area): a picture's column x
# is map x + 64 at every camera place, and the main plane's y scroll stays 0x300, so the screen's row y is
# map y 0x310 + y.
VIDEO_W, VIDEO_H = 384, 224
STAGE_W = 768                         # the picture's width: the screen and the camera's travel (0x180)
MAP_X0 = 64                           # the map's x of the picture's column 0
# (--fit none keeps the picture as it is, up to the map's 1024 wide, its middle where a 768 one's is: map x 448)
STAGE_W_MOST = 1024
MAP_Y_SCREEN = 0x310                  # the main plane's map y of the screen's row 0
TILE = 16
MAP_SIZE = 64                         # a window's columns and rows

PACK_ID = 0x1F                        # the packed stage's id (game/stage_pack.h)
PACK_BASE = 0x380000                  # the program's free space the anim area is copied to

# the tiles the stages share for nothing: the windows' blank entries
BLANK_A, BLANK_MAIN, BLANK_B = 0x0020, 0x2000, 0x5600
# the main plane's tiles: code 0x2001 on, graphics.bin (0x10000 + code) * 128 (video.cpp's layer_tile)
MAIN_FIRST_CODE = 0x2001
MAIN_LAST_CODE = 0x3FFF               # the original stages' main plane tiles end here
GFX_MAIN_BASE = (0x10000 + MAIN_FIRST_CODE) * 128
MAIN_BLIT_BASE = 0x2000               # what the tile animations' blits add to a main plane code (tiles.cpp)

PALETTE_FIRST_ROW = 4                 # the main page's rows the pack writes (4-31)
PALETTE_ROWS = 32 - PALETTE_FIRST_ROW
PENS = 15                             # pen 15 is transparent

# the rows the pack carries: Guile's (stage 3) in the ROM's tables
CAMERA_RECORD = [0x01C0, 0x0000, 0x01C0, 0x0000, 0x01C0, 0x0000]
BOUNDS = [0x0100, 0x0280, 0x0000, 0x0010]
GROUND_Y = 0x28
PLANE_PARAMS = [0, 4, 0, 0, 0, 2]     # layer A / main / layer B x and y follow dispatch ids
LAYER_CTRL = 0x0E40
OBJ_PRI = 0x6540
PUT_BANK = 0xE000
GFX_WORD = 0xF876                     # (palette entry 0x0A0: the fighters' shadows, Guile's grey-brown #887766)
ROWSCROLL = 0x0106                    # the neutral row scroll offset
MUSIC_ID = 0x000E                     # Cammy's BGM (0x007D70's table, stage 0xC's entry)
MUSIC_LATER_ID = 0x001E               # Cammy's BGM in the later rounds (0x007DBA's table, stage 0xC's entry)
REFERENCE_STAGE = 0x03                # the stage whose ROM rows the pack does not carry are read (Guile's)

ANIM_OBJ_TYPE = 0xFE                  # the stage pack's anim objects (src/objects/stage/pack_anim.cpp)
ANIM_POOL = 8                         # the stage object list's pool byte for class 8 (stage_entry_alloc)
ANIM_OBJECTS_MOST = 12
ANIM_LIST_SLOTS = 16                  # the object list's room at the anim area's start
ANIM_THRESHOLD = 12                   # a cell is animated when its pixels move this far from the median
ANIM_GAME_FPS = 60
CAMERA_RISE = 16                      # the rows above the screen the camera shows on jumps (measured: 9)

# a colour's distance: the channels weighted for the eye
WEIGHTS = np.array([2.0, 4.0, 3.0], dtype=np.float32)


def be16(x):
    return struct.pack(">H", x & 0xFFFF)


def be32(x):
    return struct.pack(">I", x & 0xFFFFFFFF)


def fit_picture(rgb, fit, pad):
    """One frame (h, w, 3) made the stage's picture: STAGE_W wide and at least VIDEO_H high.
      width:  scaled to STAGE_W wide (the height follows);
      squash: scaled to STAGE_W x VIDEO_H (the proportions not kept);
      shrink: scaled whole into STAGE_W x VIDEO_H, the sides filled ('pad': mirror or edge);
      none:   kept as it is (at most STAGE_W_MOST wide).
    A picture less than VIDEO_H high has its top row carried up."""
    h, w = rgb.shape[:2]
    if fit == "none":
        if w > STAGE_W_MOST:
            sys.exit("--fit none: the picture is %d wide, at most %d" % (w, STAGE_W_MOST))
        out = rgb.astype(np.int32)
        if h < VIDEO_H:
            out = np.pad(out, ((VIDEO_H - h, 0), (0, 0), (0, 0)), mode="edge")
        return out
    if fit == "squash":
        size = (STAGE_W, VIDEO_H)
    elif fit == "shrink":
        scale = min(STAGE_W / w, VIDEO_H / h)
        size = (max(1, round(w * scale)), max(1, round(h * scale)))
    else:
        size = (STAGE_W, max(1, round(h * STAGE_W / w)))
    out = np.asarray(Image.fromarray(rgb).resize(size, Image.LANCZOS), dtype=np.int32)
    left = (STAGE_W - out.shape[1]) // 2
    right = STAGE_W - out.shape[1] - left
    top = max(0, VIDEO_H - out.shape[0])
    if left or right:
        mode = "symmetric" if pad == "mirror" and max(left, right) <= out.shape[1] else "edge"
        out = np.pad(out, ((0, 0), (left, right), (0, 0)), mode=mode)
    if top:
        out = np.pad(out, ((top, 0), (0, 0), (0, 0)), mode="edge")
    return out


def load_frames(path, crop=None, fit="width", pad="mirror"):
    """The GIF's frames (cut to 'crop', (x, y, w, h), first) made the stage's picture (fit_picture), as 12-bit
    colours (0-15 a channel), and each frame's duration in milliseconds."""
    im = Image.open(path)
    frames, durations = [], []
    for i in range(getattr(im, "n_frames", 1)):
        im.seek(i)
        frame = im.convert("RGB")
        if crop:
            x, y, w, h = crop
            frame = frame.crop((x, y, x + w, y + h))
        rgb = fit_picture(np.asarray(frame, dtype=np.uint8), fit, pad)
        frames.append(((rgb * 15 + 127) // 255).astype(np.uint8))
        durations.append(im.info.get("duration", 100) or 100)
    return np.stack(frames), durations


def animated_cells(frames, view_top):
    """The cells (the picture's 16-pixel grid) the camera reaches whose pixels change, grouped into rectangles:
    (column, row, columns, rows) in cells. A rectangle does not cross the window's 16-row chunk (the blits step a column's
    rows by entry), nor overlap another."""
    median = np.median(frames, axis=0)
    change = np.abs(frames.astype(np.int16) - median).max(-1) * 17    # (back to 8 bits a channel)
    rows, cols = frames.shape[1] // TILE, frames.shape[2] // TILE
    cells = change[:, : rows * TILE, : cols * TILE].reshape(len(frames), rows, TILE, cols, TILE)
    moving = np.percentile(cells.transpose(1, 3, 0, 2, 4).reshape(rows, cols, -1), 99, axis=-1) > ANIM_THRESHOLD
    # (only what the camera reaches: the screen's rows and the rise it takes on jumps; the rest stays still)
    moving[: max(0, (view_top - CAMERA_RISE) // TILE)] = False
    moving[(view_top + VIDEO_H + TILE - 1) // TILE:] = False

    # connected groups, then their boxes merged while any two overlap
    seen = np.zeros_like(moving)
    boxes = []
    for r in range(rows):
        for c in range(cols):
            if not moving[r, c] or seen[r, c]:
                continue
            stack, members = [(r, c)], []
            seen[r, c] = True
            while stack:
                y, x = stack.pop()
                members.append((y, x))
                for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    ny, nx = y + dy, x + dx
                    if 0 <= ny < rows and 0 <= nx < cols and moving[ny, nx] and not seen[ny, nx]:
                        seen[ny, nx] = True
                        stack.append((ny, nx))
            ys = [m[0] for m in members]
            xs = [m[1] for m in members]
            boxes.append([min(xs), min(ys), max(xs) + 1, max(ys) + 1])
    def union(a, b):
        return [min(a[0], b[0]), min(a[1], b[1]), max(a[2], b[2]), max(a[3], b[3])]

    def area(b):
        return (b[2] - b[0]) * (b[3] - b[1])

    def merge_overlapping(boxes):
        merged = True
        while merged:
            merged = False
            for i in range(len(boxes)):
                for j in range(i + 1, len(boxes)):
                    a, b = boxes[i], boxes[j]
                    if a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]:
                        boxes[i] = union(a, b)
                        del boxes[j]
                        merged = True
                        break
                if merged:
                    break
        return boxes

    def split(boxes):
        # at the window's 16-row chunks (map rows 0, 16, 32, 48)
        out = []
        for x0, y0, x1, y1 in sorted(boxes, key=lambda b: (b[1], b[0])):
            y = y0
            while y < y1:
                map_row = (map_y_of(y * TILE, view_top)) // TILE
                chunk_end = y + (16 - map_row % 16)
                out.append((x0, y, x1 - x0, min(y1, chunk_end) - y))
                y = min(y1, chunk_end)
        return out

    # (more parts than objects: the two whose rectangle together adds the fewest still cells are one, until
    #  they fit)
    boxes = merge_overlapping(boxes)
    while len(split(boxes)) > ANIM_OBJECTS_MOST and len(boxes) > 1:
        pairs = [(area(union(boxes[i], boxes[j])) - area(boxes[i]) - area(boxes[j]), i, j)
                 for i in range(len(boxes)) for j in range(i + 1, len(boxes))]
        _, i, j = min(pairs)
        boxes[i] = union(boxes[i], boxes[j])
        del boxes[j]
        boxes = merge_overlapping(boxes)
    return split(boxes)


def map_y_of(picture_y, view_top):
    return picture_y - view_top + MAP_Y_SCREEN


def kmeans(points, weights, k, rng, iterations=12):
    """Weighted k-means of points (n, 3), the weighted distance: k centres."""
    k = min(k, len(points))
    centres = [points[np.argmax(weights)]]
    for _ in range(1, k):
        d = np.min([(((points - c) * WEIGHTS) ** 2).sum(-1) for c in centres], axis=0) * weights
        centres.append(points[np.argmax(d)] if d.max() > 0 else points[rng.integers(len(points))])
    centres = np.array(centres, dtype=np.float32)
    for _ in range(iterations):
        d = (((points[:, None, :] - centres[None]) * WEIGHTS) ** 2).sum(-1)
        nearest = d.argmin(1)
        for i in range(k):
            mask = nearest == i
            if mask.any():
                centres[i] = (points[mask] * weights[mask, None]).sum(0) / weights[mask].sum()
    return centres


def fit_palettes(cells, rng, rounds=5):
    """Rows of 15 colours for the tiles (cells: (n, 256, 3), 12-bit colours) and each tile's row: the tiles
    grouped by colour, each group's row the k-means of its pixels, each tile then drawn with the row that
    draws it best, and again."""
    flat = cells.astype(np.float32)
    means = flat.mean(1)
    centres = kmeans(means, np.ones(len(means), np.float32), PALETTE_ROWS, rng)
    assign = (((means[:, None, :] - centres[None]) * WEIGHTS) ** 2).sum(-1).argmin(1)
    palettes = np.zeros((PALETTE_ROWS, PENS, 3), np.float32)
    for _ in range(rounds):
        errors = np.zeros(len(cells), np.float32)
        for row in range(PALETTE_ROWS):
            members = flat[assign == row].reshape(-1, 3)
            if len(members) == 0:
                # (an empty group: the worst drawn tile's colours)
                members = flat[int(np.argmax(errors))] if errors.any() else flat[rng.integers(len(flat))]
            colours, counts = np.unique(members.astype(np.int32), axis=0, return_counts=True)
            pens = kmeans(colours.astype(np.float32), counts.astype(np.float32), PENS, rng)
            palettes[row, : len(pens)] = pens
            palettes[row, len(pens):] = pens[-1]
        palettes = np.clip(np.rint(palettes), 0, 15)
        cost = np.zeros((len(cells), PALETTE_ROWS), np.float32)
        for row in range(PALETTE_ROWS):
            d = (((flat[:, :, None, :] - palettes[row][None, None]) * WEIGHTS) ** 2).sum(-1)
            cost[:, row] = d.min(-1).sum(-1)
        assign = cost.argmin(1)
        errors = cost.min(1)
    return palettes.astype(np.int32), assign


def pens_of(cell, palette):
    d = (((cell[:, None, :].astype(np.float32) - palette[None].astype(np.float32)) * WEIGHTS) ** 2).sum(-1)
    return d.argmin(1).astype(np.uint8)


def encode_tile(pens):
    """A 16x16 tile in the CPS2's planar layout (runtime/src/video.cpp's tile_set): a row 64 bits, the pixel
    (x, y) at y * 64 + (x % 8) + (x // 8) * 32, its planes 24, 16, 8 and 0 bits on (the first its high bit)."""
    bits = bytearray(128)
    for y in range(TILE):
        for x in range(TILE):
            pen = int(pens[y * TILE + x])
            at = y * 64 + (x % 8) + (x // 8) * 32
            for plane in range(4):
                if pen & (8 >> plane):
                    bit = at + 24 - 8 * plane
                    bits[bit // 8] |= 0x80 >> (bit % 8)
    return bytes(bits)


def window_index(size, column, row):
    """A map window's entry of (column, row) (video.cpp's layer::index)."""
    if size == 8:
        return (row & 0x1F) + ((column & 0x3F) << 5) + ((row & 0x20) << 6)
    if size == 16:
        return (row & 0x0F) + ((column & 0x3F) << 4) + ((row & 0x30) << 6)
    return (row & 0x07) + ((column & 0x3F) << 3) + ((row & 0x38) << 6)


def blank_window(code):
    return (be16(code) + be16(0)) * (MAP_SIZE * MAP_SIZE)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gif", default="stage-poc.gif")
    ap.add_argument("--out", default="assets/stage_poc.bin")
    ap.add_argument("--crop", metavar="X,Y,W,H", help="cut this region of the GIF (its pixels) first")
    ap.add_argument("--fit", choices=("width", "squash", "shrink", "none"), default="width",
                    help="width: scaled to 768 wide; squash: to 768x224; shrink: whole into 768x224, sides padded; "
                    "none: as it is (up to 1024 wide)")
    ap.add_argument("--depths", metavar="JSON",
                    help="each picture row's depth factor ({\"factors\": [...]}, tools/training_stage.py's): what the "
                    "row scroll moves the row by a pixel of the camera's (1: with the camera); the pack is then SPK2")
    ap.add_argument("--pad", choices=("mirror", "edge"), default="mirror", help="how shrink fills the sides")
    ap.add_argument("--view-top", type=int, metavar="ROW",
                    help="the picture's row at the screen's top (default: the screen at the picture's bottom)")
    ap.add_argument("--shadow", metavar="RRGGBB",
                    help="the fighters' shadows' colour (palette entry 0x0A0; default Guile's, 887766)")
    args = ap.parse_args()
    rng = np.random.default_rng(1)
    gfx_word = GFX_WORD
    if args.shadow:
        try:
            r, g, b = (int(args.shadow[i:i + 2], 16) for i in (0, 2, 4))
        except ValueError:
            sys.exit("--shadow takes RRGGBB")
        gfx_word = 0xF000 | (r * 15 + 127) // 255 << 8 | (g * 15 + 127) // 255 << 4 | (b * 15 + 127) // 255

    crop = None
    if args.crop:
        try:
            crop = tuple(int(v) for v in args.crop.split(","))
            assert len(crop) == 4 and crop[2] > 0 and crop[3] > 0
        except (ValueError, AssertionError):
            sys.exit("--crop takes X,Y,W,H")
    frames, durations = load_frames(args.gif, crop, args.fit, args.pad)
    height, stage_w = frames.shape[1], frames.shape[2]
    map_x0 = MAP_X0 - (stage_w - STAGE_W) // 2    # (the picture's middle at a 768 one's)
    factors = None
    if args.depths:
        with open(args.depths) as f:
            factors = json.load(f)["factors"]
        if len(factors) != height:
            sys.exit("--depths: %d factors for a picture %d rows high" % (len(factors), height))
    view_top = height - VIDEO_H if args.view_top is None else args.view_top    # the picture's row at the screen's top
    if not 0 <= view_top <= height - VIDEO_H:
        sys.exit("--view-top: 0 to %d for this picture (%d rows high)" % (height - VIDEO_H, height))
    static = np.median(frames, axis=0).astype(np.uint8)
    print("picture %dx%d, %d frames, the screen from row %d" % (stage_w, height, len(frames), view_top))

    # --- the main window's cells: each map cell's picture cell (the picture's edges carried on past it) ---
    def picture_cell(image, map_column, map_row):
        x0 = map_column * TILE - map_x0
        y0 = map_row * TILE - MAP_Y_SCREEN + view_top
        xs = np.clip(np.arange(x0, x0 + TILE) % (MAP_SIZE * TILE), 0, stage_w - 1)
        ys = np.clip(np.arange(y0, y0 + TILE), 0, height - 1)
        return image[np.ix_(ys, xs)].reshape(-1, 3)

    window_cells = {}
    for column in range(MAP_SIZE):
        for row in range(MAP_SIZE):
            window_cells[(column, row)] = picture_cell(static, column, row)

    # --- the animated parts: every frame's cells, with the frames' game durations ---
    boxes = animated_cells(frames, view_top)
    if len(boxes) > ANIM_OBJECTS_MOST:
        sys.exit("%d animated parts after merging (the window's 16-row chunks split them): at most %d"
                 % (len(boxes), ANIM_OBJECTS_MOST))
    times = np.rint(np.cumsum([0] + durations) * ANIM_GAME_FPS / 1000).astype(int)
    elements = []
    for x0, y0, w, h in boxes:
        map_column, map_row = (x0 + map_x0 // TILE) % MAP_SIZE, map_y_of(y0 * TILE, view_top) // TILE
        sequence = []
        for f in range(len(frames)):
            cells = [picture_cell(frames[f], map_column + c, map_row + r) for c in range(w) for r in range(h)]
            sequence.append((cells, int(times[f + 1] - times[f])))
        elements.append((map_column, map_row, w, h, sequence))

    # --- the palette rows, fitted to every distinct cell ---
    distinct = {}
    for cell in window_cells.values():
        distinct.setdefault(cell.tobytes(), cell)
    for *_, sequence in elements:
        for cells, _ in sequence:
            for cell in cells:
                distinct.setdefault(cell.tobytes(), cell)
    keys = list(distinct)
    palettes, assign = fit_palettes(np.stack([distinct[k] for k in keys]), rng)
    row_of = {k: int(assign[i]) for i, k in enumerate(keys)}
    print("%d distinct cells, %d palette rows" % (len(keys), PALETTE_ROWS))

    # --- the tiles: each distinct (pens) once ---
    tiles, tile_code = [], {}

    def entry_of(cell):
        row = row_of[cell.tobytes()]
        pens = pens_of(cell, palettes[row]).tobytes()
        code = tile_code.get(pens)
        if code is None:
            code = MAIN_FIRST_CODE + len(tiles)
            if code > MAIN_LAST_CODE:
                sys.exit("too many tiles for the main plane's range")
            tile_code[pens] = code
            tiles.append(encode_tile(pens))
        return code, PALETTE_FIRST_ROW + row

    main_entries = [None] * (MAP_SIZE * MAP_SIZE)
    for (column, row), cell in window_cells.items():
        main_entries[window_index(16, column, row)] = entry_of(cell)
    window_main = b"".join(be16(code) + be16(attr) for code, attr in main_entries)

    # --- the anim area: the object list, then each part's tile lists, records and variant table ---
    anim = bytearray(2 + ANIM_LIST_SLOTS * 12)
    objects = []
    for map_column, map_row, w, h, sequence in elements:
        # (frames the same as the one before them are one record, their durations added)
        frames_kept = []
        for cells, duration in sequence:
            entries = [entry_of(cell) for cell in cells]
            if frames_kept and frames_kept[-1][0] == entries:
                frames_kept[-1][1] += duration
            else:
                frames_kept.append([entries, duration])
        if len(frames_kept) > 1 and frames_kept[0][0] == frames_kept[-1][0]:
            frames_kept[0][1] += frames_kept.pop()[1]
        lists = []
        for entries, _ in frames_kept:
            lists.append(len(anim))
            # (tile_anim_geometry: columns, rows, 1 for (tile, attribute) pairs, then the pairs a column at a
            #  time, top to bottom; blit_pairs adds the main plane's tile base to each code)
            anim += be16(w) + be16(h) + be16(1)
            for code, attr in entries:
                anim += be16(code - MAIN_BLIT_BASE) + be16(attr)
        # the records (tile_anim_tick): u16 duration, u16 frame, u32 the frame's tile list; the last one's frame
        # negative, and the record to go back to after its list
        first_record = len(anim)
        for i, (_, duration) in enumerate(frames_kept):
            last = i == len(frames_kept) - 1
            anim += be16(max(1, duration)) + be16(0x8000 if last else 0) + be32(PACK_BASE + lists[i])
        anim += be32(PACK_BASE + first_record)
        table_at = len(anim)
        anim += be16(first_record - table_at)    # (variant 0's record, from the table)
        # the object list entry (stage_entry_fill): pool, variant, type, step, plane (0: the main plane),
        # spawn parameter, the variant table's offset (unk0e), x and y: tile_slice_main takes the map's x
        # and its y inverted
        pos_x = map_column * TILE
        pos_y = ~(map_row * TILE) & 0xFFFF
        objects.append(bytes([ANIM_POOL, 0, ANIM_OBJ_TYPE, 0, 0, 0]) + be16(table_at) + be16(pos_x) + be16(pos_y))
        print("animated part at map (%2d,%2d) %dx%d cells, %d frames" % (map_column, map_row, w, h, len(frames_kept)))
    assert len(objects) <= ANIM_LIST_SLOTS
    object_list = be16(len(objects) - 1) + b"".join(objects)
    anim[: len(object_list)] = object_list

    # --- the palette rows ---
    page = bytearray()
    for row in range(PALETTE_ROWS):
        for pen in range(16):
            if pen == PENS:
                page += be16(0)
            else:
                r, g, b = (int(v) for v in palettes[row][pen])
                page += be16(0xF000 | r << 8 | g << 4 | b)

    # --- the pack ---
    out = bytearray(b"SPK2" if factors else b"SPK1")
    out += be16(PACK_ID) + be16(MUSIC_ID)
    out += b"".join(be16(w) for w in CAMERA_RECORD)
    out += b"".join(be16(w) for w in BOUNDS) + be16(GROUND_Y)
    out += bytes(PLANE_PARAMS)
    out += be16(LAYER_CTRL) + be16(OBJ_PRI) + be16(PUT_BANK)
    out += be16(gfx_word) + be16(ROWSCROLL)
    out += be16(MUSIC_LATER_ID) + be16(REFERENCE_STAGE)

    def add(data):
        at = len(out)
        out.extend(data)
        return at, len(data)

    sections = [
        add(b""),                                   # layer B's page: the reference stage's
        add(bytes(page)),                           # the main page's last rows
        add(blank_window(BLANK_A)),
        add(window_main),
        add(blank_window(BLANK_B)),
        add(b""),                                   # layer A's tiles: none
        add(b"".join(tiles)),
        add(b""),                                   # layer B's tiles: none
        add(bytes(anim)),
    ]
    if factors:
        # (SPK2's tenth section: the main plane's map rows' depth factors, 0x400 of them, each (factor - 1) in
        #  1/4096ths as an s16; the rows the picture does not reach take its nearest row's, the top's above it)
        rows = []
        for map_row in range(0x400):
            picture_row = map_row - MAP_Y_SCREEN + view_top    # (map_y_of's inverse)
            picture_row = min(max(picture_row, 0), height - 1)
            rows.append(be16(int(round((factors[picture_row] - 1.0) * 4096))))
        sections.append(add(b"".join(rows)))
    for at, size in sections:
        out += be32(at) + be32(size)
    out += be32(0) + be32(GFX_MAIN_BASE) + be32(0)
    with open(args.out, "wb") as f:
        f.write(out)
    print("wrote %s: %d bytes (%d main tiles, codes %04X-%04X; anim area %d bytes, %d objects)"
          % (args.out, len(out), len(tiles), MAIN_FIRST_CODE, MAIN_FIRST_CODE + len(tiles) - 1, len(anim), len(objects)))


if __name__ == "__main__":
    main()
