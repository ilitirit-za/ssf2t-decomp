#!/bin/bash
# Name:        timed_run.sh
# Description: runs one script's check (the headless game) with a time budget from the script's frame count, so a
#              build that loops forever stops the gate instead of holding it for hours
# Created:     14-11-2026
#
#   tools/timed_run.sh SCRIPT COMMAND [ARGUMENT...]     (MIN_FPS: the slowest rate taken as working, 50 by default)
# The script's frames are its "N end" line's N + 1. MIN_FPS is not the game's frame rate (about 59.6 Hz): the runs
# are not throttled, and a build does a few hundred frames a second (about 430 alone, four at once somewhat
# less). 50 is a floor a little under real time, so the budget (30 s, then a second for every MIN_FPS frames) is
# about as long as playing the script at the board's speed, some five to ten times what a working run takes. Past it the command is killed and the line "TIMED OUT" goes to stderr; the exit
# status is timeout's, 124.
script=$1; shift
frames=$(awk '$2 == "end" { print $1 + 1 }' "$script" | tail -1)
[ -n "$frames" ] || frames=20001    # (a script with no end runs to the checker's own limit)
budget=$((30 + frames / ${MIN_FPS:-50}))
timeout --kill-after=10 "$budget" "$@"
status=$?
[ $status = 124 ] && echo "TIMED OUT: $(basename "$1") on $(basename "$script") after ${budget}s (the budget for $frames frames)" >&2
exit $status
