#!/usr/bin/env python3
"""training_stage.py: the training stage's picture, for the stage pack converter (tools/stage_poc.py).

A room in the modern games' training style: a back wall and a floor, each a grid, with a red line across the
floor where the fighters stand and one up the middle. Drawn as the camera sees it from the middle of its travel,
with each picture row's depth factor: what the stage's row scroll moves the row by for each pixel the camera moves
(1 where the fighters stand, more below, the wall's rows all the wall's own, less than 1). The game moves each row
by its factor (src/system/stage_pack.cpp), so the floor and wall turn as a room does as the camera passes.

Writes PICTURE.png (1024 wide: the main plane's map, the middle of the screen at column 512 with the camera in the
middle; VIDEO_H + RISE rows high, the screen's bottom at the picture's) and PICTURE.json (the depth factor of each
of its rows), for: python3 tools/stage_poc.py --gif PICTURE.png --fit none --depths PICTURE.json

The floor's lines are counted from the fighters' red line, and the back wall stands a whole number of the large
squares behind it (--wall-squares), so that every square from the red line to the wall is whole.

Usage: python3 tools/training_stage.py [--out assets/training_stage] [--style night] [--wall-squares N]
Needs Pillow and NumPy.
"""

import argparse
import json
import math

import numpy as np
from PIL import Image

WIDTH = 1024              # the main plane's map width: the camera's travel and a screen, with room for the floor's
VIDEO_H = 224             # nearest rows, which move furthest
RISE = 16                 # rows above the screen, seen when the camera rises on jumps
FEET = 200                # the screen row the fighters stand on: factor 1
HORIZON = 110             # the eye's row
EYE = FEET - HORIZON      # the eye's height above the floor (pixels at the fighters' depth)
FOCAL = 400.0             # the camera's distance to the fighters (its focal length, the factor 1 there)
WALL_SQUARES = 4          # the back wall's distance behind the fighters' line, in the floor's large squares

STYLES = {
    "night": dict(wall_top=(18, 22, 34), wall_foot=(34, 40, 58), floor_far=(40, 46, 66), floor_near=(58, 66, 92),
                  line=(70, 150, 220), red=(255, 70, 90), minor=32, major=128, minor_ink=0.45, major_ink=0.95),
    "classic": dict(wall_top=(96, 98, 102), wall_foot=(128, 130, 134), floor_far=(150, 160, 164),
                    floor_near=(176, 186, 190), line=(58, 60, 64), red=(230, 20, 24), minor=32, major=128,
                    minor_ink=0.35, major_ink=0.85),
}


def place_wall(squares, major):
    """the back wall 'squares' large squares behind the fighters' line: its depth, and the first floor row in
    front of it"""
    global WALL_DEPTH, WALL_FOOT
    WALL_DEPTH = FOCAL + squares * major
    WALL_FOOT = math.ceil(HORIZON + FOCAL * EYE / WALL_DEPTH)


def factor_of(y):
    """the depth factor of screen row y (negative: above the screen): the wall's rows all the wall's"""
    if y < WALL_FOOT:
        return FOCAL / WALL_DEPTH
    return (y - HORIZON) / EYE


def mix(a, b, t):
    return np.array(a, float) * (1 - t) + np.array(b, float) * t


def draw(style):
    s = STYLES[style]
    line, red = np.array(s["line"], float), np.array(s["red"], float)
    major, minor = s["major"], s["minor"]
    out = np.zeros((VIDEO_H + RISE, WIDTH, 3))
    xs = np.arange(WIDTH) - WIDTH / 2
    for picture_y in range(VIDEO_H + RISE):
        y = picture_y - RISE
        k = factor_of(y)
        row = out[picture_y]
        if y < WALL_FOOT:
            height = EYE - (y - HORIZON) * WALL_DEPTH / FOCAL
            row[:] = mix(s["wall_top"], s["wall_foot"], (y + RISE) / (WALL_FOOT + RISE))
            step = WALL_DEPTH / FOCAL
            for spacing, ink in ((major, s["major_ink"]), (minor, s["minor_ink"])):
                if height % spacing < step:
                    row[:] = row * (1 - ink) + line * ink
                    break
        else:
            depth = FOCAL * EYE / (y - HORIZON)
            depth_next = FOCAL * EYE / (y + 1 - HORIZON)
            row[:] = mix(s["floor_far"], s["floor_near"], np.clip((y - WALL_FOOT) / (VIDEO_H - WALL_FOOT), 0, 1))
            for spacing, ink, least in ((major, s["major_ink"], 3.0), (minor, s["minor_ink"], 5.0)):
                gap = FOCAL * EYE / max(depth - spacing, 1e-3) - FOCAL * EYE / depth
                if gap < least:
                    continue
                # (a line where a multiple of 'spacing' behind the red line falls between this row's depth and
                #  the next's)
                if np.floor((depth - FOCAL) / spacing) > np.floor((depth_next - FOCAL) / spacing) \
                        or (depth - FOCAL) % spacing == 0:
                    row[:] = row * (1 - ink) + line * ink
                    break
            if depth_next <= FOCAL <= depth:
                row[:] = red
        # the lines along: world x = n * minor, each where the row's own factor puts it; a line along the floor
        # covers the span to where it is on the next row, so that it has no gaps where it lies shallow
        reach = WIDTH / 2 / k + minor
        for n in range(int(-reach // minor), int(reach // minor) + 1):
            world_x = n * minor
            is_major = n % (major // minor) == 0
            if not is_major and minor * k < 3:
                continue
            x = WIDTH / 2 + world_x * k
            x_next = WIDTH / 2 + world_x * factor_of(y + 1) if WALL_FOOT <= y < VIDEO_H - 1 else x
            first, last = sorted((int(round(x)), int(round(x_next))))
            last = max(first, last - 1)
            colour, ink = (red, 1.0) if world_x == 0 else (line, s["major_ink"] if is_major else s["minor_ink"])
            for px in range(first, last + 1):
                if 0 <= px < WIDTH:
                    row[px] = row[px] * (1 - ink) + colour * ink
            if world_x == 0 and y >= WALL_FOOT and k > 0.8 and 0 <= int(round(x)) + 1 < WIDTH:
                row[int(round(x)) + 1] = red
    return np.clip(out, 0, 255).astype(np.uint8), [factor_of(p - RISE) for p in range(VIDEO_H + RISE)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="assets/training_stage", help="the picture's path, less .png / .json")
    ap.add_argument("--style", choices=sorted(STYLES), default="night")
    ap.add_argument("--wall-squares", type=int, default=WALL_SQUARES, metavar="N",
                    help="the back wall's distance behind the fighters' red line, in large squares (default 4)")
    args = ap.parse_args()
    if not 1 <= args.wall_squares <= 12:
        ap.error("--wall-squares: 1 to 12")
    place_wall(args.wall_squares, STYLES[args.style]["major"])
    picture, factors = draw(args.style)
    Image.fromarray(picture).save(args.out + ".png")
    with open(args.out + ".json", "w") as f:
        json.dump({"factors": factors, "feet_row": FEET + RISE}, f)
    print("wrote %s.png (%dx%d) and %s.json" % (args.out, WIDTH, VIDEO_H + RISE, args.out))


if __name__ == "__main__":
    main()
