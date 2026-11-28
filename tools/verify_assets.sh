#!/bin/bash
# Name:        verify_assets.sh
# Description: the game run from the extracted assets (game/assets.h) against the same game run from the ROM set,
#              frame by frame: each control script's state, picture and sound hashes, on the decompiled sound
#              program's two boards (the window's), which must be the same
# Created:     17-11-2026
#
#   tools/verify_assets.sh [SCRIPT...]      (all of tests/controls by default; ROM: the set, rom/ by default)
# The assets are extracted into build/assets_check first (build/bin/ssf2t_extract). The ROM runs are the ones
# A script the same here runs from the assets as from the set.
# Exits 1 if any differs.
cd "$(dirname "$0")/.." || exit 2
out=build/verify_assets
assets=build/assets_check
mkdir -p "$out"
rm -rf "$assets"
build/bin/ssf2t_extract "${ROM:-rom}" "$assets" > "$out/extract.log" 2>&1 || { cat "$out/extract.log"; exit 1; }
scripts=("$@")
[ ${#scripts[@]} -eq 0 ] && scripts=(tests/controls/*.txt)
failed=0
for script in "${scripts[@]}"; do
    name=$(basename "$script" .txt)
    for board in sound sequencer; do
        game=build/bin/ssf2t_game_headless_$board
        [ -x "$game" ] || continue
        for source in rom assets; do
            what=(--rom "${ROM:-rom}"); [ $source = assets ] && what=(--assets "$assets")
            tools/timed_run.sh "$script" "$game" "${what[@]}" --script "$script" --hashes "$out/$name.$board.$source" \
                --video-hashes "$out/$name.$board.$source.video" --sound-hashes "$out/$name.$board.$source.sound" \
                > "$out/$name.$board.$source.log" 2>&1 &
        done
        wait
        frames=$(wc -l < "$out/$name.$board.rom")
        same=yes
        for kind in "" .video .sound; do
            cmp -s "$out/$name.$board.rom$kind" "$out/$name.$board.assets$kind" || same=no
        done
        if [ $same = yes ] && [ "$frames" -gt 0 ]; then
            printf "%-14s %-10s %6d frames  the same (state, picture, sound)\n" "$name" "$board" "$frames"
        else
            printf "%-14s %-10s %6d frames  DIFFERS\n" "$name" "$board" "$frames"
            failed=1
        fi
    done
done
exit $failed
